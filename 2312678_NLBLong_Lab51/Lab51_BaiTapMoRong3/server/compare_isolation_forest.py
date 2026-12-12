#!/usr/bin/env python3
"""Lab51 BTMR3 - đối chiếu cảnh báo EWMA ESP32 và IsolationForest ở server.

Chế độ offline (có thể dùng log Wokwi):
    python compare_isolation_forest.py --csv samples.csv --baseline 60
Chế độ trực tiếp qua MQTT:
    python compare_isolation_forest.py --mqtt --topic 'dlu/lab51/2312678/+/telemetry'

KHÔNG tính accuracy khi thiếu ground truth! Báo tỉ lệ đồng ý giữa hai detector.
"""
import argparse
import csv
import json
import math
import os
import sys
from collections import Counter
from dataclasses import dataclass
from typing import Optional
from sklearn.ensemble import IsolationForest
from sklearn.preprocessing import StandardScaler


@dataclass
class Reading:
    ms: int
    temp: float
    gas: float
    vib: float
    ewma_alert: int

    @classmethod
    def from_mapping(cls, data):
        item = cls(int(data['ms']), float(data['temp']), float(data['gas']),
                   float(data['vib']), int(data['ewma_alert']))
        if not all(map(math.isfinite, (item.temp, item.gas, item.vib))):
            raise ValueError('Gia tri khong huu han')
        if item.ewma_alert not in (0, 1):
            raise ValueError('ewma_alert phai la 0 hoac 1')
        return item

    def vector(self):
        return [self.temp, self.gas, self.vib]


class Comparer:
    def __init__(self, baseline=60, contamination=0.05):
        if baseline < 20:
            raise ValueError('baseline phai >= 20 mau')
        self.baseline = baseline
        self.contamination = contamination
        self.normal = []
        self.scaler: Optional[StandardScaler] = None
        self.model: Optional[IsolationForest] = None
        self.total = 0
        self.agree = 0
        self.confusion = Counter()

    def feed(self, r: Reading):
        # Chỉ lấy mẫu gắn nhãn 'bình thường' từ giai đoạn đầu để học nền.
        # Mô hình IF được đóng băng để tránh data leakage vào tập đánh giá.
        if self.model is None:
            if r.ewma_alert == 0:
                self.normal.append(r.vector())
            if len(self.normal) >= self.baseline:
                self.scaler = StandardScaler()
                features = self.scaler.fit_transform(self.normal)
                self.model = IsolationForest(n_estimators=120,
                    contamination=self.contamination, random_state=51)
                self.model.fit(features)
                print(f'[IF] Da huan luyen bang {len(self.normal)} mau nen; bat dau so sanh mau MOI.')
            return None
        assert self.scaler is not None
        vec = self.scaler.transform([r.vector()])
        score = float(self.model.decision_function(vec)[0])
        isolated = int(self.model.predict(vec)[0] == -1)
        self.total += 1
        self.agree += int(isolated == r.ewma_alert)
        self.confusion[(r.ewma_alert, isolated)] += 1
        return {
            'ms': r.ms, 'temp': r.temp, 'gas': r.gas, 'vib': r.vib,
            'ewma_alert': r.ewma_alert, 'if_alert': isolated,
            'if_score': round(score, 6), 'agree': int(isolated == r.ewma_alert),
        }

    def summary(self):
        if not self.total:
            return f'Chua co mau kiem tra; da co {len(self.normal)}/{self.baseline} mau nen.'
        return (f'Mau kiem tra={self.total}, dong y={self.agree}/{self.total} '
                f'({self.agree*100/self.total:.1f}%); '
                f'EWMA=1 IF=1: {self.confusion[(1,1)]}; '
                f'EWMA=1 IF=0: {self.confusion[(1,0)]}; '
                f'EWMA=0 IF=1: {self.confusion[(0,1)]}; '
                f'EWMA=0 IF=0: {self.confusion[(0,0)]}. '
                'Day la do dong thuan, KHONG PHAI accuracy.')


def parse_wokwi_csv(line):
    line = line.strip()
    # Hỗ trợ log Serial của chương trình: CSV,<ms>,<temp>,<gas>,<vib>,<ewma_alert>
    if line.startswith('CSV,'):
        values = next(csv.reader([line]))
        if values[1] == 'ms':
            return None
        if len(values) != 6:
            raise ValueError('CSV: can 5 cot du lieu')
        return Reading.from_mapping(dict(zip(
            ('ms','temp','gas','vib','ewma_alert'), values[1:])))
    # Hỗ trợ CSV có dòng header ms,temp,gas,vib,ewma_alert
    if line.startswith('ms,') or not line or line.startswith('#'):
        return None
    values = next(csv.reader([line]))
    if len(values) == 5:
        return Reading.from_mapping(dict(zip(
            ('ms','temp','gas','vib','ewma_alert'), values)))
    return None


def add_row(comparer, reading, writer=None):
    row = comparer.feed(reading)
    if row:
        print('[SO SANH] ms=%s EWMA=%s IF=%s score=%s %s' % (
            row['ms'],row['ewma_alert'],row['if_alert'],row['if_score'],
            'DONG Y' if row['agree'] else 'KHAC NHAU'))
        if writer:
            writer.writerow(row)


def offline(args):
    comparer = Comparer(args.baseline,args.contamination)
    with open(args.csv,encoding='utf-8',errors='replace') as file:
        with open(args.output,'w',newline='',encoding='utf-8') as target:
            writer=csv.DictWriter(target,fieldnames=[
                'ms','temp','gas','vib','ewma_alert','if_alert','if_score','agree'])
            writer.writeheader()
            for line in file:
                try:
                    reading=parse_wokwi_csv(line)
                    if reading is not None:
                        add_row(comparer,reading,writer)
                except (ValueError, KeyError, TypeError) as exc:
                    print(f'[SKIP] {exc}: {line.strip()[:100]}',file=sys.stderr)
    print(comparer.summary())
    print(f'Ket qua duoc luu tai: {args.output}')


def live(args):
    try:
        import paho.mqtt.client as mqtt
    except ImportError as exc:
        raise SystemExit('Can cai: pip install -r requirements.txt') from exc
    comparers = {}  # mỗi topic (mỗi thiết bị) sử dụng mô hình riêng
    def on_connect(client,userdata,flags,reason_code,properties):
        if reason_code == 0:
            print(f'[MQTT] Subscribed: {args.topic}')
            client.subscribe(args.topic,qos=0)
        else:
            print(f'[MQTT] Ket noi that bai: {reason_code}')
    def on_message(client,userdata,msg):
        try:
            data=json.loads(msg.payload.decode('utf-8'))
            reading=Reading.from_mapping(data)
            if msg.topic not in comparers:
                comparers[msg.topic]=Comparer(args.baseline,args.contamination)
                print('[MQTT] Nguon moi:',msg.topic)
            add_row(comparers[msg.topic],reading)
            if comparers[msg.topic].total and comparers[msg.topic].total%20==0:
                print(f'[{msg.topic}] {comparers[msg.topic].summary()}')
        except (UnicodeDecodeError,ValueError,KeyError,TypeError) as exc:
            print('[MQTT] Bo qua goi loi:',exc)
    client=mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    client.on_connect=on_connect
    client.on_message=on_message
    print(f'[MQTT] Ket noi broker {args.broker}:1883 (public, khong ma hoa)')
    client.connect(args.broker,1883,60)
    try:
        client.loop_forever()
    except KeyboardInterrupt:
        for topic,cmp in comparers.items():
            print(f'[{topic}] {cmp.summary()}')
        client.disconnect()


def main():
    p=argparse.ArgumentParser(description=__doc__)
    group=p.add_mutually_exclusive_group(required=True)
    group.add_argument('--csv',help='Duong dan log Serial/CSV de kiem thu offline')
    group.add_argument('--mqtt',action='store_true',help='Nhan telemetry truc tiep qua broker')
    p.add_argument('--baseline',type=int,default=60,help='So mau binh thuong de huan luyen')
    p.add_argument('--contamination',type=float,default=0.05,
                   help='Ti le bat thuong ky vong trong tap nen (0,0.5]')
    p.add_argument('--broker',default='broker.hivemq.com')
    p.add_argument('--topic',default='dlu/lab51/2312678/+/telemetry')
    p.add_argument('--output',default='ketqua_so_sanh.csv')
    args=p.parse_args()
    if not (0 < args.contamination <= .5): p.error('contamination phai trong (0,0.5]')
    if args.baseline<20: p.error('baseline phai >= 20')
    if args.mqtt: live(args)
    else: offline(args)


if __name__=='__main__':
    main()
