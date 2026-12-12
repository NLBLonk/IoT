"""Lab55 — Server FedAvg va thi nghiem BTMR (nhap VARIANT tu file du an).

Du lieu cam bien DHT22 khong gui len server. Client chi gui tham so mo hinh,
so mau va thong ke loss; cac tham so do van co the lam ro ri thong tin.

Che do offline su dung du lieu tong hop do script tao, KHONG phai Wokwi.
"""
import argparse
import csv
import json
import math
import threading
import time
from pathlib import Path

import numpy as np

VARIANT = 'base'  # cau hinh RIENG cho Lab55_federated_learning_mqtt
SESSION_DEFAULT = "dlu-2312678-lab55-main"
FEATURES = 4 if VARIANT == "t2" else 3


def heat_index_c(t, h):
    """Cong thuc HI dung trong ma server bai goc; ket qua do C."""
    T = t * 1.8 + 32
    hi = 0.5 * (T + 61.0 + (T - 68.0) * 1.2 + h * 0.094)
    if hi > 79:
        hi = (-42.379 + 2.04901523 * T + 10.14333127 * h - 0.22475541 * T * h - 0.00683783 * T * T
              - 0.05481717 * h * h + 0.00122874 * T * T * h + 0.00085282 * T * h * h
              - 0.00000199 * T * T * h * h)
        if h < 13 and 80 <= T <= 112:
            hi -= ((13 - h) * 0.25) * math.sqrt((17 - abs(T - 95)) * 0.05882)
        elif h > 85 and 80 <= T <= 87:
            hi += ((h - 85) * 0.1) * ((87 - T) * 0.2)
    return (hi - 32) / 1.8


def make_xy(T, H, feature_count):
    x0, x1 = T / 50.0, H / 100.0
    cols = [x0, x1, x0 * x1]
    if feature_count == 4:
        cols.append(x0 * x0)  # BTMR1: T^2 da duoc chuan hoa
    X = np.stack(cols, axis=1)
    y = np.array([heat_index_c(a, b) for a, b in zip(T, H)], float) / 50.0
    return X, y


def get_data(seed, n_clients, strong):
    rng = np.random.default_rng(seed)
    if strong:
        configs = [((12, 19), (82, 97), 120), ((31, 39), (52, 75), 150), ((19, 25), (32, 56), 100)]
    else:
        configs = [((12, 24), (70, 95), 120), ((27, 36), (55, 85), 150), ((10, 38), (40, 90), 100)]
    names = ["sim-dalat", "sim-saigon", "sim-hanoi"]
    datasets = []
    for name, (tt, hh, n) in list(zip(names, configs))[:n_clients]:
        T = rng.uniform(*tt, n)
        H = rng.uniform(*hh, n)
        datasets.append((name, T, H))
    Tt = rng.uniform(10, 38, 800)
    Ht = rng.uniform(40, 95, 800)
    return datasets, (Tt, Ht)


def rmse_c(w, X, y):
    return float(np.sqrt(np.mean((X @ w[:-1] + w[-1] - y)**2)) * 50.0)


def mse(w, X, y):
    return float(np.mean((X @ w[:-1] + w[-1] - y)**2))


def local_sgd(w_global, X, y, lr, epochs, rng, mu=0.0):
    """Minimize (1/2)MSE + mu/2 ||w-w_global||^2. FedAvg co mu=0."""
    w = np.asarray(w_global, float).copy()
    for _ in range(epochs):
        for i in rng.permutation(len(y)):
            err = float(X[i] @ w[:-1] + w[-1] - y[i])
            w[:-1] -= lr * (err * X[i] + mu * (w[:-1] - w_global[:-1]))
            w[-1] -= lr * (err + mu * (w[-1] - w_global[-1]))
    return w


def noisy_update(w_local, w_global, clip_norm, noise_std, rng):
    """Clip L2 delta va cong Gaussian cho tung he so. Chua accountant DP."""
    delta = w_local - w_global
    norm = float(np.linalg.norm(delta))
    if norm > clip_norm:
        delta = delta * (clip_norm / norm)
    return w_global + delta + rng.normal(0.0, noise_std, size=len(w_global))


def fedavg(updates, size):
    valid = []
    for u in updates:
        n = u.get("n")
        try:
            ww = np.asarray(u["w"], dtype=float)
            if not isinstance(n, int) or isinstance(n, bool) or not (0 < n <= 1000000):
                continue
            if ww.shape != (size,) or not np.all(np.isfinite(ww)):
                continue
            valid.append((n, ww))
        except (TypeError, ValueError, KeyError):
            continue
    if not valid:
        raise ValueError("Khong co update hop le")
    weight_sum = sum(n for n, _ in valid)
    return sum((n / weight_sum) * ww for n, ww in valid)


def simulate_update(name, w, X, y, lr, epochs, mu, clip_norm, noise_std, rng, noise_rng):
    local = local_sgd(w, X, y, lr, epochs, rng, mu=mu)
    if clip_norm is not None:
        sent = noisy_update(local, w, clip_norm, noise_std, noise_rng)
    else:
        sent = local
    return dict(client=name, n=len(y), w=sent.tolist(),
                loss_before=mse(w, X, y), loss_after=mse(sent, X, y))


def one_experiment(params, datasets, test, feat, mu, noise_std, do_clip, trial_seed):
    Xy = [(name, *make_xy(T, H, feat)) for name, T, H in datasets]
    Xtest, ytest = make_xy(*test, feat)
    w = np.zeros(feat + 1, float)
    lrngs = [np.random.default_rng(trial_seed + 101*i) for i in range(len(Xy))]
    nrngs = [np.random.default_rng(trial_seed + 50000 + 101*i) for i in range(len(Xy))]
    scores = []
    for r in range(1, params.rounds + 1):
        ups = []
        for i, (name, X, y) in enumerate(Xy):
            ups.append(simulate_update(name, w, X, y, params.lr, params.epochs,
                                       mu, params.clip_norm if do_clip else None,
                                       noise_std, lrngs[i], nrngs[i]))
        w = fedavg(ups, feat + 1)
        scores.append((r, rmse_c(w, Xtest, ytest)))
    return scores, w


def run_offline(params):
    datasets, test = get_data(params.seed, params.sim_clients, params.non_iid_strong)
    if not datasets:
        raise SystemExit("Chay offline can --sim-clients >= 1")
    # Cac cap phep thu cung du lieu va seed -> co so so sanh cong bang.
    if VARIANT == "t2":
        experiments = [("baseline_3features", 3, 0.0, 0.0, False),
                       ("T2_4features", 4, 0.0, 0.0, False)] if params.compare else [
                       ("T2_4features", 4, 0.0, 0.0, False)]
    elif VARIANT == "fedprox":
        experiments = [("FedAvg", 3, 0.0, 0.0, False),
                       ("FedProx", 3, params.mu, 0.0, False)] if params.compare else [
                       ("FedProx", 3, params.mu, 0.0, False)]
    elif VARIANT == "dp":
        experiments = [("clip_only", 3, 0.0, 0.0, True),
                       ("clip_plus_Gaussian", 3, 0.0, params.noise_std, True)] if params.compare else [
                       ("clip_plus_Gaussian", 3, 0.0, params.noise_std, True)]
    if VARIANT == "base":
        experiments = [("FedAvg", 3, 0.0, 0.0, False)]
    out = Path(params.output)
    with out.open("w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        writer.writerow(["mode", "trial", "round", "rmse_c"])
        summary = {}
        for name, feat, mu, noise, clip in experiments:
            finals = []
            for trial in range(params.trials):
                scores, w = one_experiment(params, datasets, test, feat, mu, noise, clip,
                                           params.seed + 10000 + 1000*trial)
                for r, score in scores:
                    writer.writerow([name, trial+1, r, f"{score:.6f}"])
                finals.append(scores[-1][1])
                print(f"{name:21s} thu {trial+1}: RMSE cuoi {finals[-1]:.3f} °C")
            summary[name] = float(np.mean(finals))
            print(f"{name:21s} TB {params.trials} thu: {summary[name]:.3f} °C")
    print("KET QUA chi tren tap KIEM THU TONG HOP; khong suy ra so do Wokwi/thuc dia.")
    if len(summary) == 2:
        names = list(summary)
        print(f"Hieu RMSE (thu 2 - thu 1) = {summary[names[1]]-summary[names[0]]:+.3f} °C")
    print(f"Da ghi {out.resolve()}")


def run_online(params):
    try:
        import paho.mqtt.client as mqtt
    except ImportError as exc:
        raise SystemExit("Can pip install -r python/requirements.txt (paho-mqtt>=2.0)") from exc

    datasets, test = get_data(params.seed, params.sim_clients, params.non_iid_strong)
    Xy = [(name, *make_xy(T, H, FEATURES)) for name, T, H in datasets]
    Xtest, ytest = make_xy(*test, FEATURES)
    rngs = [np.random.default_rng(params.seed + 1000 + 101*i) for i in range(len(Xy))]
    noise_rngs = [np.random.default_rng(params.seed + 51000 + 101*i) for i in range(len(Xy))]
    base = f"dlu/fl/{params.session}"
    lock = threading.Lock()
    received = []
    ready = set()
    current_round = [-1]
    run_id = f"{params.seed}-{int(time.time()*1000)}"
    expected_esp = not params.no_esp
    esp_prefix = "esp32-"
    print(f"[FL CONFIG] VARIANT={VARIANT} SESSION={params.session} FEATURES={FEATURES}; waiting for ESP READY", flush=True)

    def on_connect(client, userdata, flags, reason_code, properties):
        if reason_code == 0:  # Paho MQTT v2: ReasonCode so sanh duoc voi 0, khong ep int()
            client.subscribe([(f"{base}/update", 1), (f"{base}/ready", 1)])
            print(f"MQTT OK; subscribe {base}/update va /ready; run_id={run_id}", flush=True)
        else:
            print(f"MQTT loi: {reason_code}", flush=True)

    def on_message(client, userdata, msg):
        if msg.topic not in (f"{base}/ready", f"{base}/update"):
            return
        try:
            d = json.loads(msg.payload)
            if not isinstance(d, dict):
                return
            name = d.get("client")
            n = d.get("n")
            if not isinstance(name, str) or not name.startswith(esp_prefix) or len(name) > 80:
                return
            if type(n) is not int or not (10 <= n <= 200):
                return
            if msg.topic.endswith("/ready"):
                if d.get("features") != FEATURES:
                    print(f"[READY REJECT] client={name} features={d.get('features')} != expected={FEATURES}; check Wokwi project and Python VARIANT", flush=True)
                    return
                with lock:
                    if name not in ready:
                        print(f"[READY] ESP={name} n={n} features={FEATURES}", flush=True)
                    ready.add(name)
                return
            if d.get("run_id") != run_id:
                return
            w = d.get("w")
            if d.get("round") != current_round[0]:
                return
            if not isinstance(w, list) or len(w) != FEATURES+1:
                return
            ww = np.asarray(w, dtype=float)
            if not np.all(np.isfinite(ww)) or np.any(np.abs(ww) > 1000):
                return
            for key in ("loss_before", "loss_after"):
                if not isinstance(d.get(key), (int, float)) or not np.isfinite(d[key]):
                    return
            with lock:
                if d.get("round") != current_round[0] or any(u["client"] == name for u in received):
                    return
                received.append(d)
                print(f"[ESP UPDATE] round={d['round']} client={name} n={n} loss={d['loss_before']:.5f}->{d['loss_after']:.5f}", flush=True)
            ack = {"run_id": run_id, "round": d["round"], "client": name, "accepted": True}
            client.publish(f"{base}/ack", json.dumps(ack), qos=1, retain=False)
        except (ValueError, TypeError, KeyError, UnicodeDecodeError, OverflowError):
            return

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2,
                         client_id=f"fl-server-2312678-{int(time.time()*1000)}")
    client.on_connect, client.on_message = on_connect, on_message
    client.connect(params.host, 1883, 60)
    client.loop_start()
    try:
        t0 = time.monotonic()
        while not client.is_connected() and time.monotonic() - t0 < 15:
            time.sleep(0.1)
        if not client.is_connected():
            raise RuntimeError("MQTT chua ket noi: kiem tra host va TCP port 1883")
        if expected_esp:
            print("[WAIT ESP] Bat Wokwi truoc; cho >=10 mau DHT22 va tin READY. Chua tinh vong neu thieu ESP.", flush=True)
            t0 = time.monotonic()
            while time.monotonic() - t0 < params.ready_timeout:
                with lock:
                    if ready: break
                time.sleep(0.2)
            with lock:
                is_ready = bool(ready)
            if not is_ready:
                raise RuntimeError("Khong nhan ESP READY; KHONG tinh la da kiem chung Wokwi. Xem Serial ESP, session, MQTT, toc do Wokwi.")

        w = np.zeros(FEATURES + 1)
        out = Path(params.output)
        with out.open("w", newline="", encoding="utf-8") as f:
            wr = csv.writer(f)
            wr.writerow(["round", "rmse_c_synthetic_test", "esp_updates", "sim_updates", "all_updates", "run_id", *[f"w{i}" for i in range(FEATURES)], "bias"])
            for r in range(params.rounds):
                with lock:
                    current_round[0] = r
                    received.clear()
                global_msg = dict(round=r, run_id=run_id, w=w.tolist(), lr=params.lr, epochs=params.epochs)
                if VARIANT == "fedprox":
                    global_msg["mu"] = params.mu
                elif VARIANT == "dp":
                    global_msg.update(clip_norm=params.clip_norm, noise_std=params.noise_std)
                status = client.publish(f"{base}/global", json.dumps(global_msg), qos=1, retain=True)
                status.wait_for_publish(timeout=10)
                if not status.is_published():
                    raise RuntimeError(f"Vong {r}: khong publish duoc global")
                sim_ups = [simulate_update(name, w, X, y, params.lr, params.epochs,
                             params.mu if VARIANT=="fedprox" else 0.0,
                             params.clip_norm if VARIANT=="dp" else None,
                             params.noise_std if VARIANT=="dp" else 0.0,
                             rngs[i], noise_rngs[i]) for i, (name,X,y) in enumerate(Xy)]
                if expected_esp:
                    t1 = time.monotonic()
                    while time.monotonic() - t1 < params.wait:
                        with lock:
                            if received:
                                break
                        time.sleep(0.15)
                with lock:
                    esp_ups = received.copy()
                if expected_esp and not esp_ups:
                    print(f"[WARN] Vong {r+1}: 0 ESP UPDATE! Chi co {len(sim_ups)} client mo phong; khong du bang chung FL dau-cuoi.", flush=True)
                ups = sim_ups + esp_ups
                if not ups:
                    raise RuntimeError(f"Vong {r}: khong co bat ky update nao")
                w = fedavg(ups, FEATURES+1)
                score = rmse_c(w, Xtest, ytest)
                print(f"[ROUND {r+1}/{params.rounds}] ESP={len(esp_ups)} SIM={len(sim_ups)} ALL={len(ups)} RMSE_SYNTHETIC={score:.3f} C", flush=True)
                wr.writerow([r+1, f"{score:.6f}", len(esp_ups), len(sim_ups), len(ups), run_id, *[f"{v:.8f}" for v in w]])
                f.flush()
            print(f"Da ghi {out.resolve()} ; so vong co ESP: (xem cot esp_updates, phai >=1)", flush=True)
    finally:
        # Clear only our own retained global, even on exception.
        if client.is_connected():
            try:
                client.publish(f"{base}/global", b"", qos=1, retain=True).wait_for_publish(timeout=5)
            except Exception:
                pass
        client.loop_stop()
        client.disconnect()

def main():
    ap = argparse.ArgumentParser(description=f"Lab55 {VARIANT}: Federated Learning FedAvg ESP + Python")
    ap.add_argument("--session", default=SESSION_DEFAULT)
    ap.add_argument("--host", default="broker.hivemq.com")
    ap.add_argument("--rounds", type=int, default=15)
    ap.add_argument("--sim-clients", type=int, default=3, help="so client gia lap (0..3)")
    ap.add_argument("--wait", type=float, default=60.0, help="thoi gian cho ESP moi vong")
    ap.add_argument("--lr", type=float, default=0.1)
    ap.add_argument("--epochs", type=int, default=5)
    ap.add_argument("--mu", type=float, default=0.01, help="he so FedProx (BTMR2)")
    ap.add_argument("--clip-norm", type=float, default=0.5, help="gioi han L2 delta (BTMR3)")
    ap.add_argument("--noise-std", type=float, default=0.03, help="do lech chuan Gaussian moi he so (BTMR3)")
    ap.add_argument("--non-iid-strong", action="store_true")
    ap.add_argument("--offline", action="store_true")
    ap.add_argument("--compare", action="store_true", help="so sanh 2 phuong an, chi offline")
    ap.add_argument("--ready-timeout", type=float, default=180.0, help="giay cho ESP san sang voi >=10 mau DHT22")
    ap.add_argument("--no-esp", action="store_true", help="online: chi dung client mo phong, khong cho ESP")
    ap.add_argument("--trials", type=int, default=3, help="so phep lap lai offline")
    ap.add_argument("--seed", type=int, default=2312678)
    ap.add_argument("--output", default="fl_comparison.csv", help="file CSV dau ra")
    p = ap.parse_args()
    if not (0 <= p.sim_clients <= 3) or p.rounds < 1 or p.epochs < 1 or p.trials < 1 or p.wait <= 0 or p.ready_timeout <= 0:
        ap.error("can 0<=sim-clients<=3, rounds/epochs/trials >=1, wait/ready-timeout >0")
    if not (0 < p.lr <= 1 and p.mu >= 0 and 0 < p.clip_norm <= 10 and 0 <= p.noise_std <= 2):
        ap.error("lr, mu, clip-norm hoac noise-std khong hop le")
    if p.compare and not p.offline:
        ap.error("--compare hien chi ho tro --offline de so sanh cong bang")
    if p.offline:
        run_offline(p)
    else:
        if p.sim_clients == 0 and p.no_esp:
            ap.error("Khong co client nao de tong hop")
        run_online(p)


if __name__ == "__main__":
    main()
