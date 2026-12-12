"""
Lab 55 - Federated Learning server (FedAvg) qua MQTT + các client mô phỏng (non-IID).

Mỗi client (ESP32 thật trên Wokwi + các client Python mô phỏng ở Đà Lạt / TP.HCM / Hà Nội) huấn luyện
hồi quy Heat Index trên DỮ LIỆU RIÊNG, chỉ gửi trọng số. Server lấy trung bình có trọng số theo số mẫu.

Chạy cùng ESP32:   python fl_server.py --session dlu-sv01 --rounds 15 --sim-clients 3
Chạy không mạng:   python fl_server.py --offline --rounds 15 --sim-clients 3
So sánh không FL:  thêm --no-fedavg để xem mỗi client chỉ học cục bộ thì sai số trên dữ liệu chung ra sao.
"""
import argparse, json, threading, time, csv
import numpy as np

ap = argparse.ArgumentParser()
ap.add_argument("--session", default="dlu-sv01")
ap.add_argument("--host", default="broker.hivemq.com")
ap.add_argument("--rounds", type=int, default=15)
ap.add_argument("--sim-clients", type=int, default=3, help="so client mo phong (0..3)")
ap.add_argument("--wait", type=float, default=20, help="giay cho cap nhat moi vong")
ap.add_argument("--lr", type=float, default=0.1)
ap.add_argument("--epochs", type=int, default=5)
ap.add_argument("--offline", action="store_true", help="chay toan bo trong may, khong can MQTT/ESP32")
ap.add_argument("--no-fedavg", action="store_true", help="bao cao them baseline hoc cuc bo")
args = ap.parse_args()
rng = np.random.default_rng(0)

# ---------------- dữ liệu & mô hình (giống hệt phía ESP32) ----------------
def heat_index_c(t, h):
    T = t * 1.8 + 32
    hi = 0.5 * (T + 61.0 + (T - 68.0) * 1.2 + h * 0.094)
    if hi > 79:
        hi = (-42.379 + 2.04901523 * T + 10.14333127 * h - 0.22475541 * T * h - 0.00683783 * T * T
              - 0.05481717 * h * h + 0.00122874 * T * T * h + 0.00085282 * T * h * h - 0.00000199 * T * T * h * h)
        if h < 13 and 80 <= T <= 112:
            hi -= ((13 - h) * 0.25) * np.sqrt((17 - abs(T - 95)) * 0.05882)
        elif h > 85 and 80 <= T <= 87:
            hi += ((h - 85) * 0.1) * ((87 - T) * 0.2)
    return (hi - 32) / 1.8

def make_xy(T, H):
    x0, x1 = T / 50, H / 100
    X = np.stack([x0, x1, x0 * x1], 1)
    y = np.array([heat_index_c(a, b) for a, b in zip(T, H)]) / 50
    return X, y

def mse(w, X, y): return float(np.mean((X @ w[:3] + w[3] - y) ** 2))

def sgd(w, X, y, lr, epochs):
    w = w.copy()
    for _ in range(epochs):
        for i in rng.permutation(len(y)):
            e = X[i] @ w[:3] + w[3] - y[i]
            w[:3] -= lr * e * X[i]; w[3] -= lr * e
    return w

# Khí hậu khác nhau -> dữ liệu non-IID
CLIMATES = {
    "sim-dalat":   dict(t=(12, 24), h=(70, 95), n=120),
    "sim-saigon":  dict(t=(27, 36), h=(55, 85), n=150),
    "sim-hanoi":   dict(t=(10, 38), h=(40, 90), n=100),
}
def client_data(c):
    T = rng.uniform(*c["t"], c["n"]); H = rng.uniform(*c["h"], c["n"]); return make_xy(T, H)
SIMS = {name: client_data(c) for name, c in list(CLIMATES.items())[:args.sim_clients]}
Tt = rng.uniform(10, 38, 800); Ht = rng.uniform(40, 95, 800)
X_test, y_test = make_xy(Tt, Ht)            # tập kiểm thử chung của "server" (chỉ để đánh giá)

def rmse_c(w): return np.sqrt(mse(w, X_test, y_test)) * 50   # sai số theo °C

def fedavg(updates):
    n = np.array([u["n"] for u in updates], float)
    W = np.array([u["w"] for u in updates], float)
    return (W * n[:, None]).sum(0) / n.sum()

history = []
def log_round(r, w, ups):
    names = ", ".join(f"{u['client']}(n={u['n']})" for u in ups)
    print(f"Vong {r:2d}: RMSE test = {rmse_c(w):6.3f} °C | {len(ups)} client: {names}")
    history.append([r, rmse_c(w), len(ups)] + list(w))

# ---------------- chế độ offline ----------------
if args.offline:
    w = np.zeros(4)
    print(f"OFFLINE: {len(SIMS)} client mo phong, {args.rounds} vong. RMSE ban dau {rmse_c(w):.3f} °C")
    for r in range(args.rounds):
        ups = [dict(client=k, n=len(y), w=sgd(w, X, y, args.lr, args.epochs)) for k, (X, y) in SIMS.items()]
        w = fedavg(ups); log_round(r + 1, w, ups)
    if args.no_fedavg:
        print("\nBaseline hoc cuc bo (moi client tu hoc, cung tong so epoch):")
        for k, (X, y) in SIMS.items():
            wl = sgd(np.zeros(4), X, y, args.lr, args.epochs * args.rounds)
            print(f"  {k:12s}: RMSE tren tap chung = {rmse_c(wl):.3f} °C")
    print(f"\nMo hinh toan cuc: HI/50 = {w[0]:.3f}*T/50 + {w[1]:.3f}*H/100 + {w[2]:.3f}*(T/50)(H/100) + {w[3]:.3f}")
else:
    import paho.mqtt.client as mqtt
    BASE = f"dlu/fl/{args.session}"
    updates, lock, cur_round = [], threading.Lock(), [-1]

    def on_connect(c, u, f, rc, p): c.subscribe(f"{BASE}/update"); c.subscribe(f"{BASE}/global")

    def on_message(c, u, msg):
        d = json.loads(msg.payload)
        if msg.topic.endswith("/update"):
            with lock:
                if d.get("round") == cur_round[0] and all(x["client"] != d["client"] for x in updates):
                    updates.append(d)
                    print(f"   + update tu {d['client']} (n={d['n']}, loss {d.get('loss_before', 0):.5f} -> {d.get('loss_after', 0):.5f})")
        elif msg.topic.endswith("/global"):
            # Client mô phỏng phản hồi giống hệt ESP32
            for k, (X, y) in SIMS.items():
                wg = np.array(d["w"], float)
                wl = sgd(wg, X, y, d.get("lr", 0.1), d.get("epochs", 5))
                c.publish(f"{BASE}/update", json.dumps(dict(client=k, round=d["round"], n=len(y), w=wl.tolist(),
                                                             loss_before=mse(wg, X, y), loss_after=mse(wl, X, y))))

    cl = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=f"fl-server-{int(time.time())}")
    cl.on_connect, cl.on_message = on_connect, on_message
    cl.connect(args.host, 1883, 60); cl.loop_start(); time.sleep(1.5)
    w = np.zeros(4)
    print(f"FL server '{BASE}', {args.rounds} vong, {len(SIMS)} client mo phong + ESP32. RMSE ban dau {rmse_c(w):.3f} °C")
    for r in range(args.rounds):
        with lock: updates.clear(); cur_round[0] = r
        cl.publish(f"{BASE}/global", json.dumps(dict(round=r, w=w.tolist(), lr=args.lr, epochs=args.epochs)), qos=1, retain=True)
        t0 = time.time(); expected = len(SIMS) + 1
        while time.time() - t0 < args.wait:
            with lock:
                if len(updates) >= expected: break
            time.sleep(0.2)
        with lock: ups = list(updates)
        if not ups: print(f"Vong {r}: khong co cap nhat nao"); continue
        w = fedavg(ups); log_round(r, w, ups)
    cl.publish(f"{BASE}/global", json.dumps(dict(round=args.rounds, w=w.tolist(), lr=args.lr, epochs=0)), retain=True)
    time.sleep(1); cl.loop_stop()

with open("fl_history.csv", "w", newline="") as f:
    wr = csv.writer(f); wr.writerow(["round", "rmse_c", "clients", "w0", "w1", "w2", "b"]); wr.writerows(history)
print("Da ghi fl_history.csv")
