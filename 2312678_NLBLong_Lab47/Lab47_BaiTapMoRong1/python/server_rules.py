"""LAB 47 - MO RONG 1: MQTT -> InfluxDB 2.x -> luat canh bao -> MQTT.
Run: pip install -r requirements.txt; python server_rules.py --id sv01
Required: INFLUX_URL, INFLUX_ORG, INFLUX_BUCKET, INFLUX_TOKEN environment variables.
"""
import argparse
import json
import os
import time

import paho.mqtt.client as mqtt
from influxdb_client import InfluxDBClient, Point, WritePrecision
from influxdb_client.client.write_api import SYNCHRONOUS


def get_reasons(data, temp_max, gas_max):
    reasons = []
    if data.get('temp') is not None and float(data['temp']) > temp_max:
        reasons.append('NONG')
    if data.get('gas') is not None and float(data['gas']) > gas_max:
        reasons.append('GAS')
    return reasons


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--id', default='sv01', help='Trung STUDENT_ID trong src/main.cpp')
    ap.add_argument('--host', default='broker.hivemq.com')
    ap.add_argument('--temp-max', type=float, default=32.0)
    ap.add_argument('--gas-max', type=int, default=2500)
    args = ap.parse_args()
    url = os.getenv('INFLUX_URL', 'http://localhost:8086')
    org = os.getenv('INFLUX_ORG', 'dlu')
    bucket = os.getenv('INFLUX_BUCKET', 'iot_lab47')
    token = os.getenv('INFLUX_TOKEN', '')
    if not token:
        ap.error('Thieu INFLUX_TOKEN. Xem README va .env.example')

    influx = InfluxDBClient(url=url, org=org, token=token, timeout=10000)
    writer = influx.write_api(write_options=SYNCHRONOUS)
    base = f'dlu/iot/{args.id}'
    alarm_state = None

    def send_cmd(client, reasons):
        alarm = bool(reasons)
        cmd = {'buzzer': int(alarm), 'led': int(alarm),
               'msg': 'CANH BAO ' + '+'.join(reasons) if alarm else 'Binh thuong'}
        client.publish(f'{base}/cmd', json.dumps(cmd), qos=1)
        print('  -> CMD', cmd, flush=True)

    def on_connect(client, userdata, flags, reason_code, properties):
        print('Ket noi broker:', reason_code, flush=True)
        client.subscribe([(f'{base}/sensors', 1), (f'{base}/status', 1)])

    def on_message(client, userdata, msg):
        nonlocal alarm_state
        if msg.topic == f'{base}/status':
            print('Thiet bi:', msg.payload.decode('utf-8', errors='replace')); return
        if msg.topic != f'{base}/sensors':
            return
        try:
            data = json.loads(msg.payload)
            if not isinstance(data, dict):
                raise ValueError('JSON phai la object')
            point = Point('sensors').tag('device_id', args.id).time(time.time_ns(), WritePrecision.NS)
            # InfluxDB fields must be numeric; ignore absent or invalid measurements.
            for key in ('temp', 'hum', 'gas'):
                value = data.get(key)
                if isinstance(value, (int, float)) and not isinstance(value, bool):
                    point.field(key, float(value))
            if isinstance(data.get('seq'), int):
                point.field('seq', int(data['seq']))
            if not any(isinstance(data.get(k), (int, float)) for k in ('temp', 'hum', 'gas')):
                print('Bo qua ban tin khong co so do'); return
            writer.write(bucket=bucket, org=org, record=point)
            print(f"[{time.strftime('%H:%M:%S')}] InfluxDB <- {data}", flush=True)
            reasons = get_reasons(data, args.temp_max, args.gas_max)
            new_state = bool(reasons)
            if new_state != alarm_state:
                alarm_state = new_state
                send_cmd(client, reasons)
        except (json.JSONDecodeError, ValueError, TypeError) as exc:
            print('Du lieu MQTT khong hop le:', exc, flush=True)
        except Exception as exc:
            print('Loi ghi InfluxDB:', exc, flush=True)

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2,
                         client_id=f'py-l47-influx-{args.id}-{int(time.time())}')
    client.on_connect = on_connect
    client.on_message = on_message
    try:
        client.connect(args.host, 1883, 60)
        print(f'Lang nghe {base}/sensors; ghi InfluxDB {bucket} / {org}', flush=True)
        client.loop_forever()
    finally:
        influx.close()


if __name__ == '__main__':
    main()
