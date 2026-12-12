"""LAB47 MO RONG 2: multi ESP32, subscribe dlu/iot/+/sensors.
Run: python server_rules.py (receives all IDs; SQLite stores device_id).
"""
import argparse
import json
import re
import sqlite3
import time

import paho.mqtt.client as mqtt


def get_reasons(data, temp_max, gas_max):
    reasons = []
    if data.get('temp') is not None and float(data['temp']) > temp_max:
        reasons.append('NONG')
    if data.get('gas') is not None and float(data['gas']) > gas_max:
        reasons.append('GAS')
    return reasons


def identify(topic, kind):
    parts = topic.split('/')
    if len(parts) != 4 or parts[0:2] != ['dlu', 'iot'] or parts[3] != kind:
        return None
    if not re.fullmatch(r'[A-Za-z0-9_-]+', parts[2]):
        return None
    return parts[2]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--host', default='broker.hivemq.com')
    ap.add_argument('--temp-max', type=float, default=32.0)
    ap.add_argument('--gas-max', type=int, default=2500)
    args = ap.parse_args()

    db = sqlite3.connect('sensors_multi.db')
    db.execute('CREATE TABLE IF NOT EXISTS readings('
               'ts REAL, device_id TEXT, seq INT, temp REAL, hum REAL, gas INT)')
    db.commit()
    alarm_states = {}  # device_id -> bool (independent of all other ESP32 nodes)

    def on_connect(client, userdata, flags, reason_code, properties):
        print('Ket noi broker:', reason_code, flush=True)
        client.subscribe([('dlu/iot/+/sensors', 1), ('dlu/iot/+/status', 1)])
        print('Subscribe: dlu/iot/+/sensors', flush=True)

    def on_message(client, userdata, msg):
        device_id = identify(msg.topic, 'sensors')
        if device_id is None:
            device_id = identify(msg.topic, 'status')
            if device_id:
                print(f'[{device_id}] status: {msg.payload.decode("utf-8", errors="replace")}')
            return
        try:
            data = json.loads(msg.payload)
            if not isinstance(data, dict):
                raise ValueError('payload is not JSON object')
            reasons = get_reasons(data, args.temp_max, args.gas_max)
            db.execute('INSERT INTO readings VALUES(?,?,?,?,?,?)',
                       (time.time(), device_id, data.get('seq'), data.get('temp'),
                        data.get('hum'), data.get('gas')))
            db.commit()
            print(f'[{device_id}] {data}', flush=True)
            new_state = bool(reasons)
            if new_state != alarm_states.get(device_id):
                alarm_states[device_id] = new_state
                cmd = {'buzzer': int(new_state), 'led': int(new_state),
                       'msg': 'CANH BAO ' + '+'.join(reasons) if new_state else 'Binh thuong'}
                client.publish(f'dlu/iot/{device_id}/cmd', json.dumps(cmd), qos=1)
                print(f'  -> [{device_id}] CMD {cmd}', flush=True)
        except (ValueError, TypeError, json.JSONDecodeError, sqlite3.Error) as exc:
            print('Du lieu loi:', exc, flush=True)

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2,
                         client_id=f'py-l47-multi-{int(time.time())}')
    client.on_connect, client.on_message = on_connect, on_message
    try:
        client.connect(args.host, 1883, 60)
        client.loop_forever()
    finally:
        db.close()


if __name__ == '__main__':
    main()
