"""Plot du lieu InfluxDB (bai mo rong 1). Grafana la cach xem chinh."""
import os
from collections import defaultdict
import matplotlib.pyplot as plt
from influxdb_client import InfluxDBClient

url = os.getenv('INFLUX_URL', 'http://localhost:8086')
org = os.getenv('INFLUX_ORG', 'dlu')
bucket = os.getenv('INFLUX_BUCKET', 'iot_lab47')
token = os.getenv('INFLUX_TOKEN', '')
if not token:
    raise SystemExit('Thieu INFLUX_TOKEN')

# Bucket name comes from local configuration, not from an untrusted MQTT payload.
flux = f"""from(bucket: "{bucket}")
  |> range(start: -1h)
  |> filter(fn: (r) => r._measurement == "sensors")
  |> filter(fn: (r) => r._field == "temp" or r._field == "hum" or r._field == "gas")"""
series = defaultdict(list)
with InfluxDBClient(url=url, org=org, token=token) as db:
    for table in db.query_api().query(org=org, query=flux):
        for record in table.records:
            series[(record.values.get('device_id', '?'), record.get_field())].append(
                (record.get_time(), record.get_value()))
if not series:
    raise SystemExit('Chua co du lieu trong InfluxDB')
for field, label in [('temp', 'Nhiet do C'), ('hum', 'Do am %'), ('gas', 'Gas ADC')]:
    fig, ax = plt.subplots(figsize=(9, 3))
    for (device, fld), points in series.items():
        if fld == field:
            points.sort(key=lambda x:x[0]); ax.plot([x[0] for x in points], [x[1] for x in points], label=device)
    ax.set_ylabel(label); ax.set_xlabel('Thoi gian'); ax.grid(alpha=.3); ax.legend()
    fig.tight_layout()
plt.show()
