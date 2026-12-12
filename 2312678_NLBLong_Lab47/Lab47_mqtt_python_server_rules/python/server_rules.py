"""
Lab 47 - Server Python: nhận dữ liệu MQTT từ ESP32, lưu SQLite, áp dụng luật, gửi lệnh ngược.
Chạy:  pip install -r requirements.txt
       python server_rules.py --id 2312678
"""
import argparse, json, sqlite3, time
import paho.mqtt.client as mqtt

ap = argparse.ArgumentParser()
ap.add_argument("--id", default="2312678", help="STUDENT_ID trong main.cpp")
ap.add_argument("--host", default="broker.hivemq.com")
ap.add_argument("--temp-max", type=float, default=32.0)
ap.add_argument("--gas-max", type=int, default=2500)
args = ap.parse_args()
BASE = f"dlu/iot/{args.id}"

db = sqlite3.connect("sensors.db", check_same_thread=False)
db.execute("CREATE TABLE IF NOT EXISTS readings(ts REAL, seq INT, temp REAL, hum REAL, gas INT)")
db.commit()
alarm_state = None   # nhớ trạng thái để chỉ gửi lệnh khi THAY ĐỔI (tránh spam)


def send_cmd(client, **cmd):
    client.publish(f"{BASE}/cmd", json.dumps(cmd), qos=1)
    print("  -> CMD", cmd)


def on_connect(client, userdata, flags, reason_code, properties):
    print("Ket noi broker:", reason_code)
    client.subscribe(f"{BASE}/#")


def on_message(client, userdata, msg):
    global alarm_state
    if msg.topic.endswith("/status"):
        print("Thiet bi:", msg.payload.decode()); return
    if not msg.topic.endswith("/sensors"):
        return
    d = json.loads(msg.payload)
    db.execute("INSERT INTO readings VALUES(?,?,?,?,?)", (time.time(), d.get("seq"), d.get("temp"), d.get("hum"), d.get("gas")))
    db.commit()
    print(f"[{time.strftime('%H:%M:%S')}] {d}")
    # ---- Luật (rule engine) đơn giản ----
    reasons = []
    if d.get("temp") is not None and d["temp"] > args.temp_max: reasons.append("NONG")
    if d.get("gas", 0) > args.gas_max: reasons.append("GAS")
    new_state = bool(reasons)
    if new_state != alarm_state:
        alarm_state = new_state
        if new_state:
            send_cmd(client, buzzer=1, led=1, msg="CANH BAO " + "+".join(reasons))
        else:
            send_cmd(client, buzzer=0, led=0, msg="Binh thuong")


client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=f"py-server-{args.id}-{int(time.time())}")
client.on_connect = on_connect
client.on_message = on_message
client.connect(args.host, 1883, 60)
print(f"Lang nghe {BASE}/#  (Ctrl+C de dung)")
client.loop_forever()
