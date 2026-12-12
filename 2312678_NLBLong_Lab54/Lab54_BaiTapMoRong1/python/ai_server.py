"""BTMR1: So sánh IsolationForest / One-Class SVM / Keras Autoencoder trực tuyến."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import json
from pathlib import Path
import time
import numpy as np
from model_compare import FEATURES, ThreeModelDetector


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--id', default='2312678-lab54-b1', help='phải giống STUDENT_ID trên ESP32')
    ap.add_argument('--host', default='broker.hivemq.com')
    ap.add_argument('--train', type=int, default=60)
    ap.add_argument('--epochs', type=int, default=60)
    ap.add_argument('--csv', default='comparison.csv')
    ap.add_argument('--load', default=None, help='Đường dẫn tiền tố bộ mô hình đã lưu (.joblib/.keras)')
    ap.add_argument('--save', default='compare_model', help='Tiền tố cho tệp mô hình')
    args = ap.parse_args()
    if args.train < 10 or args.epochs < 1: ap.error('--train >=10, --epochs >=1')
    import paho.mqtt.client as mqtt
    base = f'dlu/iot/{args.id}/ml'
    samples = []
    model = ThreeModelDetector.load(args.load) if args.load else None
    training_future = None
    executor = ThreadPoolExecutor(max_workers=1)
    with open(args.csv, 'w', newline='', encoding='utf-8') as f:
        writer = csv.writer(f)
        writer.writerow(['seq', *FEATURES, 'iforest', 'ocsvm', 'autoencoder',
                         'iforest_score', 'ocsvm_score', 'reconstruction_mse', 'agreement',
                         'votes', 'range_guard', 'decision', 'source', 'guard_features'])

    def respond(client, **msg):
        client.publish(base + '/result', json.dumps(msg, separators=(',', ':')))

    def on_connect(client, userdata, flags, reason_code, properties):
        print('MQTT connect:', reason_code)
        client.subscribe(base + '/features')

    def on_message(client, userdata, msg):
        nonlocal model, training_future
        try:
            d = json.loads(msg.payload)
            values = [float(d[k]) for k in FEATURES]
            if not np.isfinite(values).all(): raise ValueError('NaN/inf')
            if model is None:
                if training_future is not None and training_future.done():
                    try:
                        model = training_future.result()
                        model.save(args.save)
                        print('[train] Da hoc va luu 3 model:', args.save)
                    except Exception as exc:
                        print('[ERROR] Khong train duoc 3 model:', str(exc))
                        training_future = None
                        samples.clear()
                if model is None:
                    if training_future is None:
                        samples.append(values)
                        if len(samples) == args.train:
                            print('[train] Dang hoc 3 mo hinh tren worker, MQTT tiep tuc hoat dong')
                            training_future = executor.submit(ThreeModelDetector(epochs=args.epochs).fit,
                                                             list(samples))
                    respond(client, phase='train', n=len(samples), anomaly=0, score=0)
                    return
            r = model.score(values)
            votes = r['iforest'] + r['ocsvm'] + r['autoencoder']
            agreement = int(len({r['iforest'], r['ocsvm'], r['autoencoder']}) == 1)
            majority = votes >= 2
            guard = bool(r.get('range_guard', 0))
            anomaly = int(majority or guard)
            source = ('MAJORITY+RANGE_GUARD' if majority and guard else
                      'MAJORITY' if majority else 'RANGE_GUARD' if guard else 'NORMAL')
            print(f"[compare] seq={d.get('seq')} IF={r['iforest']} OCSVM={r['ocsvm']} AE={r['autoencoder']} agree={agreement} vote={votes}/3 anomaly={anomaly} source={source}")
            with open(args.csv, 'a', newline='', encoding='utf-8') as f:
                csv.writer(f).writerow([d.get('seq'), *values,
                    r['iforest'], r['ocsvm'], r['autoencoder'],
                    r['iforest_score'], r['ocsvm_score'], r['reconstruction_mse'], agreement,
                    votes, int(guard), anomaly, source, '|'.join(r.get('guard_features', []))])
            # LCD/LED/buzzer theo bo phieu 2/3, hoac range guard du phong.
            # score van la diem cua IsolationForest: khong gia mao diem AI.
            respond(client, phase='detect', anomaly=anomaly, score=round(r['iforest_score'], 3),
                    msg='BAT THUONG' if anomaly else 'ok', source=source,
                    votes=votes, agree=agreement, iforest=r['iforest'],
                    ocsvm=r['ocsvm'], autoencoder=r['autoencoder'])
        except (ValueError, KeyError, TypeError, json.JSONDecodeError) as e:
            print('[WARN] Mau khong hop le:', e)

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2,
                         client_id=f'compare-{args.id}-{int(time.time())}')
    client.on_connect, client.on_message = on_connect, on_message
    client.connect(args.host, 1883, 60)
    print('Subscribe:', base + '/features', '| CSV:', args.csv)
    try:
        client.loop_forever()
    finally:
        executor.shutdown(wait=False, cancel_futures=True)

if __name__ == '__main__': main()
