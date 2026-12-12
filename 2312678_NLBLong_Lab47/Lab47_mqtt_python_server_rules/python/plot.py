"""Vẽ dữ liệu đã lưu trong sensors.db.  Chạy: python plot.py"""
import sqlite3, datetime
import matplotlib.pyplot as plt

rows = sqlite3.connect("sensors.db").execute("SELECT ts, temp, hum, gas FROM readings ORDER BY ts").fetchall()
if not rows:
    raise SystemExit("Chua co du lieu - hay chay server_rules.py truoc")
t = [datetime.datetime.fromtimestamp(r[0]) for r in rows]
fig, ax = plt.subplots(3, 1, sharex=True, figsize=(9, 7))
for a, idx, name in zip(ax, (1, 2, 3), ("Nhiet do (C)", "Do am (%)", "Gas (ADC)")):
    a.plot(t, [r[idx] for r in rows]); a.set_ylabel(name); a.grid(alpha=.3)
fig.suptitle("Du lieu ESP32 qua MQTT"); plt.tight_layout(); plt.show()
