"""Monitor alarm topic (broker public). python -m pip install paho-mqtt>=2,<3"""
import json
import paho.mqtt.client as mqtt

TOPIC = "dlu/iot/2312678/lab23/alert"

def connected(client, userdata, flags, reason_code, properties):
    if reason_code == 0:
        client.subscribe(TOPIC, qos=0)
        print("[MQTT] Da subscribe:", TOPIC, flush=True)
    else:
        print("[MQTT] Ket noi loi:", reason_code, flush=True)

def received(client, userdata, msg):
    raw = msg.payload.decode("utf-8", errors="replace")
    try:
        data = json.loads(raw)
    except json.JSONDecodeError:
        data = raw
    print("[ALARM RECEIVED]", msg.topic, data, flush=True)

client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
client.on_connect = connected
client.on_message = received
client.connect("broker.hivemq.com", 1883, 60)
try:
    print("Dang cho canh bao MQTT (Ctrl+C de dung)...")
    client.loop_forever()
except KeyboardInterrupt:
    pass
finally:
    client.disconnect()
