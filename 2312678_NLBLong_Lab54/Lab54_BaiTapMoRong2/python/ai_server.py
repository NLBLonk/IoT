"""
Lab 54 - AI server phát hiện bất thường bằng IsolationForest (học không giám sát).
Giai đoạn 1 (train):  thu N mẫu đầu tiên khi máy chạy BÌNH THƯỜNG -> huấn luyện.
Giai đoạn 2 (detect): chấm điểm từng mẫu mới, gửi kết quả về ESP32.

Chạy:  pip install -r requirements.txt
       python ai_server.py --id sv01 --train 60
       (lần sau có thể dùng lại mô hình: python ai_server.py --id sv01 --load model.joblib)
"""
import argparse, json, time
from anomaly_guard import TrainingEnvelope
import numpy as np, joblib
import paho.mqtt.client as mqtt
from sklearn.ensemble import IsolationForest
from sklearn.preprocessing import StandardScaler
from sklearn.pipeline import make_pipeline

ap = argparse.ArgumentParser()
ap.add_argument("--id", default="2312678-lab54-b2")
ap.add_argument("--host", default="broker.hivemq.com")
ap.add_argument("--train", type=int, default=60, help="so mau de huan luyen")
ap.add_argument("--load", default=None, help="file mo hinh da luu")
args = ap.parse_args()
BASE = f"dlu/iot/{args.id}/ml"
FEATURES = ["temp", "hum", "gas", "vib",
            "temp_mean", "temp_std", "hum_mean", "hum_std",
            "gas_mean", "gas_std", "vib_mean", "vib_std"]

if args.train < 10: ap.error('--train >=10')
buffer, model, envelope = [], None, None
if args.load:
    saved = joblib.load(args.load)
    if isinstance(saved, dict) and 'model' in saved:
        model = saved['model']; envelope = saved.get('envelope')
    else:
        model = saved
    if envelope is None:
        print('[WARN] Model cu khong co range guard; nen huan luyen lai')
    print('Da nap mo hinh', args.load)

def reply(client, **kw):
    client.publish(f"{BASE}/result", json.dumps(kw))

def on_connect(client, userdata, flags, rc, props):
    print("Ket noi broker:", rc); client.subscribe(f"{BASE}/features")

def on_message(client, userdata, msg):
    global model, envelope
    try:
        d = json.loads(msg.payload)
        x = [float(d[k]) for k in FEATURES]
        if not np.isfinite(x).all(): raise ValueError('NaN/Inf')
    except (KeyError, ValueError, TypeError, json.JSONDecodeError) as exc:
        print('[WARN] Mau MQTT khong hop le:', exc)
        return
    if model is None:
        buffer.append(x)
        print(f"[train] {len(buffer)}/{args.train} {x}")
        reply(client, phase="train", n=len(buffer), anomaly=0, score=0)
        if len(buffer) >= args.train:
            # Chuẩn hoá + IsolationForest; contamination = tỉ lệ ngoại lai giả định trong dữ liệu train
            model = make_pipeline(StandardScaler(), IsolationForest(n_estimators=150, contamination=0.02, random_state=0))
            model.fit(np.array(buffer))
            envelope = TrainingEnvelope.from_samples(buffer)
            joblib.dump({'model': model, 'envelope': envelope}, 'model.joblib')
            if envelope.nearly_constant():
                print('[WARN] Train gan nhu khong doi; dung range guard cho 4 gia tri raw')
            print(">>> Huan luyen xong, da luu model.joblib. Chuyen sang phat hien.")
        return
    score = float(model.decision_function([x])[0])     # < 0: bất thường, càng âm càng bất thường
    guard, triggered = envelope.check(x[:4]) if envelope is not None else (False, [])
    source = ('ISOLATION_FOREST' if score < 0 else 'RANGE_GUARD' if guard else 'NORMAL')
    anomaly = int(score < 0 or guard)
    tag = 'BAT THUONG' if anomaly else 'ok'
    print(f"[detect] seq={d.get('seq')} vib={x[3]:.0f} "
          f"vib_mean={x[10]:.1f} vib_std={x[11]:.1f} "
          f"score={score:+.3f} {tag} source={source} triggered={triggered}")
    reply(client, phase='detect', anomaly=anomaly, score=round(score, 3),
          msg=tag, source=source, guard_features=triggered)

client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=f"ai-server-{args.id}-{int(time.time())}")
client.on_connect, client.on_message = on_connect, on_message
client.connect(args.host, 1883, 60)
print(f"AI server lang nghe {BASE}/features ...")
client.loop_forever()
