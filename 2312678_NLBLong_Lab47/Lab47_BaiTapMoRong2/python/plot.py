"""Ve du lieu tu 2+ ESP32, moi ID la mot duong tren mot bieu do."""
import sqlite3
import datetime
from collections import defaultdict
import matplotlib.pyplot as plt

rows = sqlite3.connect('sensors_multi.db').execute(
    'SELECT ts, device_id, temp, hum, gas FROM readings ORDER BY ts').fetchall()
if not rows:
    raise SystemExit('Chua co du lieu, hay chay server_rules.py truoc')
by_id = defaultdict(list)
for row in rows:
    by_id[row[1]].append(row)
fig, axes = plt.subplots(3, 1, sharex=True, figsize=(9, 7))
for device_id, records in sorted(by_id.items()):
    times = [datetime.datetime.fromtimestamp(r[0]) for r in records]
    for ax, index in zip(axes, (2, 3, 4)):
        ax.plot(times, [r[index] for r in records], label=device_id)
for ax, label in zip(axes, ('Nhiet do (C)', 'Do am (%)', 'Gas (ADC)')):
    ax.set_ylabel(label); ax.grid(alpha=.3); ax.legend()
fig.tight_layout()
plt.show()
