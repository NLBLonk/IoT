"""LAB47 MO RONG 3: MQTT + SQLite + canh bao Telegram Bot API.
Credentials come ONLY from environment variables, never from project files.
"""
import argparse
import json
import os
import sqlite3
import time
import paho.mqtt.client as mqtt
from telegram_alerts import TelegramNotifier


def get_reasons(data, temp_max, gas_max):
    reasons = []
    if data.get('temp') is not None and float(data['temp']) > temp_max:
        reasons.append('NONG')
    if data.get('gas') is not None and float(data['gas']) > gas_max:
        reasons.append('GAS')
    return reasons


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--id', default='sv01', help='Trung STUDENT_ID trong main.cpp')
    ap.add_argument('--host', default='broker.hivemq.com')
    ap.add_argument('--temp-max', type=float, default=32)
    ap.add_argument('--gas-max', type=int, default=2500)
    args = ap.parse_args()

    token = os.getenv('TELEGRAM_BOT_TOKEN', '')
    chat_id = os.getenv('TELEGRAM_CHAT_ID', '')
    if not token or not chat_id:
        ap.error('Can dat TELEGRAM_BOT_TOKEN va TELEGRAM_CHAT_ID (xem README)')
    notifier = TelegramNotifier(token, chat_id)

    base = f'dlu/iot/{args.id}'
    db = sqlite3.connect('sensors.db')
    db.execute('CREATE TABLE IF NOT EXISTS readings(ts REAL, seq INT, temp REAL, hum REAL, gas INT)')
    db.commit()
    alarm_state = None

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
            reasons = get_reasons(data, args.temp_max, args.gas_max)
            db.execute('INSERT INTO readings VALUES(?,?,?,?,?)',
                       (time.time(), data.get('seq'), data.get('temp'), data.get('hum'), data.get('gas')))
            db.commit()
            print(f"[{time.strftime('%H:%M:%S')}] {data}", flush=True)
            new_state = bool(reasons)
            if new_state != alarm_state:
                old_state = alarm_state
                alarm_state = new_state
                cmd = {'buzzer': int(new_state), 'led': int(new_state),
                       'msg': 'CANH BAO ' + '+'.join(reasons) if new_state else 'Binh thuong'}
                client.publish(f'{base}/cmd', json.dumps(cmd), qos=1)
                print('  -> CMD', cmd, flush=True)
                if new_state:
                    notifier.notify(f'[LAB47 {args.id}] CANH BAO: {" + ".join(reasons)} | '
                                    f'T={data.get("temp")} C, GAS={data.get("gas")} ADC')
                elif old_state is True:
                    notifier.notify(f'[LAB47 {args.id}] Da tro ve binh thuong')
        except (ValueError, TypeError, json.JSONDecodeError, sqlite3.Error) as exc:
            print('Du lieu MQTT loi:', exc, flush=True)

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2,
                         client_id=f'py-l47-telegram-{args.id}-{int(time.time())}')
    client.on_connect, client.on_message = on_connect, on_message
    try:
        client.connect(args.host, 1883, 60)
        print(f'Lang nghe {base}/sensors va Telegram', flush=True)
        client.loop_forever()
    finally:
        db.close()


if __name__ == '__main__':
    main()
