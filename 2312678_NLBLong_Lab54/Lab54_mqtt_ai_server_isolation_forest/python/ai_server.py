"""
Lab 54 - AI server phát hiện bất thường bằng IsolationForest (học không giám sát).
Giai đoạn 1 (train):  thu N mẫu đầu tiên khi máy chạy BÌNH THƯỜNG -> huấn luyện.
Giai đoạn 2 (detect): chấm điểm từng mẫu mới, gửi kết quả về ESP32.

Chạy:  pip install -r requirements.txt
       python ai_server.py --id sv01 --train 60
       (lần sau có thể dùng lại mô hình: python ai_server.py --id sv01 --load model.joblib)
"""
import argparse, json, time
import numpy as np, joblib
import paho.mqtt.client as mqtt
from sklearn.ensemble import IsolationForest
from sklearn.preprocessing import StandardScaler
from sklearn.pipeline import make_pipeline

ap = argparse.ArgumentParser()
ap.add_argument("--id", default="sv01")
ap.add_argument("--host", default="broker.hivemq.com")
ap.add_argument("--train", type=int, default=60, help="so mau de huan luyen")
ap.add_argument("--load", default=None, help="file mo hinh da luu")
args = ap.parse_args()
BASE = f"dlu/iot/{args.id}/ml"
FEATURES = ["temp", "hum", "gas", "vib"]

buffer, model = [], None
train_min, train_max = None, None
if args.load:
    saved = joblib.load(args.load)
    if isinstance(saved, dict) and "model" in saved:
        model = saved["model"]
        train_min = np.asarray(saved["train_min"], dtype=float)
        train_max = np.asarray(saved["train_max"], dtype=float)
    else:
        # Tuong thich voi model.joblib cu, nhung khong co thong ke mien train.
        model = saved
        print("[WARN] Model cu khong co train_min/train_max; de bat kiem tra OOD, hay train lai.")
    print("Da nap mo hinh", args.load)

def reply(client, **kw):
    client.publish(f"{BASE}/result", json.dumps(kw))

def on_connect(client, userdata, flags, rc, props):
    print("Ket noi broker:", rc); client.subscribe(f"{BASE}/features")

def on_message(client, userdata, msg):
    global model, train_min, train_max
    d = json.loads(msg.payload)
    x = [float(d[k]) for k in FEATURES]
    if model is None:
        buffer.append(x)
        print(f"[train] {len(buffer)}/{args.train} {x}")
        reply(client, phase="train", n=len(buffer), anomaly=0, score=0)
        if len(buffer) >= args.train:
            # Chuẩn hoá + IsolationForest; contamination = tỉ lệ ngoại lai giả định trong dữ liệu train
            model = make_pipeline(StandardScaler(), IsolationForest(n_estimators=150, contamination=0.02, random_state=0))
            model.fit(np.array(buffer))
            train_data = np.asarray(buffer, dtype=float)
            train_min = train_data.min(axis=0)
            train_max = train_data.max(axis=0)
            joblib.dump({"model": model, "train_min": train_min, "train_max": train_max}, "model.joblib")
            if np.all((train_max - train_min) < np.array([0.5, 2.0, 100.0, 100.0])):
                print("[WARN] Du lieu train gan nhu khong doi: IsolationForest khong du thong tin de phat hien anomaly.")
                print("[WARN] Bat che do canh bao ngoai mien train (range guard) de bu lai.")
            print(">>> Huan luyen xong, da luu model.joblib. Chuyen sang phat hien.")
        return
    score = float(model.decision_function([x])[0])     # < 0: bất thường, càng âm càng bất thường
    # IsolationForest khong the hoc du lieu hanh vi khi tat ca mau train giong nhau.
    # Range guard la kiem tra ngoai mien train, KHONG phai diem du doan AI.
    outside_train = False
    if train_min is not None and train_max is not None:
        values = np.asarray(x, dtype=float)
        span = train_max - train_min
        # Muc dung sai (temp C, hum %, gas ADC, vib ADC) cho thi nghiem Wokwi.
        margin = np.maximum(0.25 * span, np.array([2.0, 10.0, 500.0, 500.0]))
        outside_train = bool(np.any((values < train_min - margin) | (values > train_max + margin)))

    if score < 0:
        source = "ISOLATION_FOREST"
    elif outside_train:
        source = "RANGE_GUARD"
    else:
        source = "NORMAL"
    anomaly = int(score < 0 or outside_train)
    tag = "BAT THUONG" if anomaly else "ok"
    print(f"[detect] seq={d.get('seq')} {dict(zip(FEATURES, x))} score={score:+.3f} {tag} source={source}")
    reply(client, phase="detect", anomaly=anomaly, score=round(score, 3),
          msg=tag, source=source)

client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=f"ai-server-{args.id}-{int(time.time())}")
client.on_connect, client.on_message = on_connect, on_message
client.connect(args.host, 1883, 60)
print(f"AI server lang nghe {BASE}/features ...")
client.loop_forever()
