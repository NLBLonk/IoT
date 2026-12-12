"""BTMR3: IsolationForest + giải thích Gemini khi phát hiện bất thường."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
import time
import joblib
import numpy as np
import paho.mqtt.client as mqtt
from sklearn.pipeline import make_pipeline
from sklearn.ensemble import IsolationForest
from sklearn.preprocessing import StandardScaler
from gemini_explainer import DEFAULT_MODEL, explain_with_gemini
from anomaly_guard import TrainingEnvelope

FEATURES = ('temp', 'hum', 'gas', 'vib')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--id', default='2312678-lab54-b3')
    ap.add_argument('--host', default='broker.hivemq.com')
    ap.add_argument('--train', type=int, default=60)
    ap.add_argument('--load', default=None)
    ap.add_argument('--gemini-model', default=DEFAULT_MODEL)
    ap.add_argument('--cooldown', type=int, default=30, help='Khoảng cách tối thiểu giữa 2 lần gọi Gemini (giây)')
    args = ap.parse_args()
    if args.train < 10 or args.cooldown < 1: ap.error('--train >=10, --cooldown >=1')
    base = f'dlu/iot/{args.id}/ml'
    samples = []
    model, envelope = None, None
    if args.load:
        saved = joblib.load(args.load)
        if isinstance(saved, dict) and 'model' in saved:
            model, envelope = saved['model'], saved.get('envelope')
        else:
            model = saved
        if envelope is None:
            print('[WARN] Model cu khong co range guard; nen train lai')
    key_available = bool(os.getenv('GEMINI_API_KEY'))
    if not key_available: print('[Gemini] Chưa có GEMINI_API_KEY; chỉ dùng IsolationForest')
    executor = ThreadPoolExecutor(max_workers=1)
    pending = None
    last_explanation_request = 0.0
    latest_anomaly = False

    def reply(client, topic_suffix='/result', **kw):
        # Gửi kết quả IsolationForest ngay, không đợi Gemini hoàn thành.
        return client.publish(base + topic_suffix, json.dumps(kw, ensure_ascii=False))

    def on_connect(client, userdata, flags, rc, props):
        print('MQTT connect:', rc)
        client.subscribe(base + '/features')

    def on_message(client, userdata, msg):
        nonlocal model, envelope, pending, last_explanation_request, latest_anomaly
        try:
            d = json.loads(msg.payload)
            x = [float(d[k]) for k in FEATURES]
            if not np.isfinite(x).all(): raise ValueError('NaN/inf')
            if model is None:
                samples.append(x)
                reply(client, phase='train', n=len(samples), anomaly=0, score=0)
                if len(samples) == args.train:
                    model = make_pipeline(StandardScaler(), IsolationForest(
                        n_estimators=150, contamination=0.02, random_state=0))
                    model.fit(np.asarray(samples))
                    envelope = TrainingEnvelope.from_samples(samples)
                    joblib.dump({'model': model, 'envelope': envelope}, 'model.joblib')
                    if envelope.nearly_constant():
                        print('[WARN] Train gan nhu khong doi; kich hoat range guard')
                    print('[train] Huan luyen xong', len(samples))
                return
            score = float(model.decision_function([x])[0])
            guard, triggered = envelope.check(x) if envelope is not None else (False, [])
            source = ('ISOLATION_FOREST' if score < 0 else 'RANGE_GUARD' if guard else 'NORMAL')
            anomaly = int(score < 0 or guard)
            latest_anomaly = bool(anomaly)
            reply(client, phase='detect', anomaly=anomaly, score=round(score, 3),
                  msg='BAT THUONG' if anomaly else 'ok', source=source,
                  guard_features=triggered)
            print(f"[detect] seq={d.get('seq')} vib={x[3]:.0f} anomaly={anomaly} "
                  f"score={score:+.3f} source={source} triggered={triggered}")
            # Giải thích bất đồng bộ, giới hạn tần suất để không spam API / broker.
            now = time.monotonic()
            if (anomaly and key_available and pending is None
                    and (last_explanation_request == 0 or now - last_explanation_request >= args.cooldown)):
                snapshot = dict(zip(FEATURES, x))
                sequence = d.get('seq')
                pending = executor.submit(explain_with_gemini, snapshot, score,
                                          source=source, model=args.gemini_model)
                last_explanation_request = now
                print('[Gemini] Dang yeu cau giai thich seq=', sequence)
                # Gắn seq vào future; chỉ nhận kết quả trong callback MQTT chính.
                pending.seq = sequence
                pending.detection_source = source
        except (KeyError, ValueError, TypeError, json.JSONDecodeError) as e:
            print('[WARN] Mau khong hop le:', e)

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2,
                         client_id=f'gemini-{args.id}-{int(time.time())}')
    client.on_connect, client.on_message = on_connect, on_message
    client.connect(args.host, 1883, 60)
    print('Subscribe:', base + '/features', '| explanations:', base + '/explanation')
    client.loop_start()  # Paho tự duy trì kết nối và thử reconnect qua network loop.
    try:
        while True:
            time.sleep(0.2)
            if pending is not None and pending.done():
                try:
                    explanation = pending.result()
                    if not latest_anomaly:
                        print('[Gemini] Bo qua giai thich cu: trang thai da ve binh thuong')
                    elif client.is_connected():
                        pub = reply(client, '/explanation', seq=pending.seq, source='Gemini',
                                    detection_source=pending.detection_source, explanation=explanation)
                        print('[Gemini] Publish status=', pub.rc, '| text=', explanation)
                    else:
                        print('[Gemini] MQTT offline; khong the gui giai thich')
                except Exception as e:
                    # Không mạo nhận là câu trả lời của Gemini khi API lỗi.
                    print('[Gemini] Loi API, khong gui giai thich:', str(e)[:200])
                pending = None
    except KeyboardInterrupt:
        print('Dung server')
    finally:
        client.disconnect()
        client.loop_stop()
        executor.shutdown(wait=False, cancel_futures=True)

if __name__ == '__main__': main()
