# Lab 51 – Phát hiện bất thường tại biên (EWMA z-score)

*Phần 5 – Tích hợp AI* · Board: **ESP32-S3-DevKitC-1** (PlatformIO + Wokwi)

## Mục tiêu

Xây dựng hệ thống giám sát nhiệt độ, khí gas và độ rung; dùng EWMA z-score phát hiện bất thường thích nghi ngay trên ESP32-S3 mà không cần tập huấn luyện trước. Ba bài tập mở rộng bổ sung phát hiện tốc độ thay đổi, khoảng cách Mahalanobis đa biến và so sánh với IsolationForest trên máy chủ.

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| LCD1602 I2C (0x27) | SDA / SCL | GPIO41 / GPIO40 |
| NTC 10k (β=3950) | OUT | GPIO2 (ADC1) |
| Cảm biến khí MQ-2 | AOUT | GPIO9 |
| Biến trở (giả lập độ rung) | SIG | GPIO1 (ADC1) |
| LED đỏ (`led1`) | Anode qua điện trở 220Ω | GPIO17 |
| Buzzer | (+) / (−) | GPIO18 / GND |
| Nút RELEARN | Một chân / chân đối diện | GPIO4 / GND (`INPUT_PULLUP`) |

Nguồn các module nối vào `3V3` và `GND` theo `diagram.json`. Bài chính và ba bài mở rộng giữ nguyên sơ đồ nối chân.

## Cách chạy

1. Mở thư mục dự án tương ứng bằng VS Code (đã cài PlatformIO và Wokwi Simulator).
2. Chạy **PlatformIO: Build** (hoặc `pio run`).
3. Nhấn `F1 → Wokwi: Start Simulator` để chạy mô phỏng.
4. Quan sát LCD, LED, buzzer và Serial Monitor (baud `115200`). Nhấn **RELEARN** để học lại nền khi cần.

**Thư viện:** `marcoschwartz/LiquidCrystal_I2C@^1.1.4`; BTMR3 dùng thêm `PubSubClient` trên ESP32 và các gói Python liệt kê trong `server/requirements.txt`.

## Kiến thức chính

Mỗi kênh ước lượng trung bình `μ`, phương sai `σ²` bằng EWMA, rồi tính `z = |x − μ| / max(σ, σ_min)`. Khi `z > 4` trong 3 mẫu liên tiếp, hệ thống cảnh báo và không đưa mẫu bất thường vào thống kê nền. Thời gian học nền ban đầu khoảng **3 giây**; sàn độ lệch chuẩn giúp tránh chia cho 0.

## Thử nghiệm trên Wokwi

### Bài chính – Phát hiện bất thường bằng EWMA z-score

**Thư mục:** `Lab51_edge_anomaly_detection/`

- **Mô tả:** Giữ cảm biến ổn định để học nền, sau đó thay đổi đột ngột độ rung, khí gas hoặc nhiệt độ; theo dõi `z_vib`, `z_gas`, `z_temp` trên Serial Monitor.
- **Kết quả thực tế:** Cả ba trường hợp đều phát cảnh báo riêng, LCD hiển thị `!!` tương ứng, LED đỏ sáng và buzzer hoạt động trong Wokwi.

**Hình ảnh kết quả:**

![Bài chính – cảnh báo độ rung](img/KQ1.png)

*Hình 1. Thay đổi độ rung: `z_vib = 64.2`, LCD hiển thị `R:!!`.*

![Bài chính – cảnh báo khí gas](img/KQ2.png)

*Hình 2. Tăng khí gas: `z_gas = 11.7`, LCD hiển thị `G:!!`.*

![Bài chính – cảnh báo nhiệt độ](img/KQ3.png)

*Hình 3. Tăng nhiệt độ lên khoảng 57,8 °C: `z_temp = 169.0`, LCD hiển thị `N:!!`.*

## Bài tập mở rộng

### 1. Phát hiện tốc độ thay đổi (đạo hàm) cho cháy âm ỉ

**Thư mục:** `Lab51_BaiTapMoRong1/`

- **Mô tả:** Lưu cửa sổ 50 mẫu (~5 giây), tính tốc độ thay đổi nhiệt độ/khí (`dtemp`, `dgas`) và dùng điều kiện duy trì xu hướng để phát hiện dấu hiệu tăng nhanh hoặc tích lũy. Kết hợp với cảnh báo EWMA của bài chính.
- **Kết quả thực tế:** Khi tăng nhiệt độ, Serial hiển thị `trend:1 alarm:1`, `dtemp` khoảng `1.99`; LCD hiển thị `TREND: CANH BAO`, LED đỏ và buzzer hoạt động. Lần thử trước đó cho `EWMA: CANH BAO` nhưng `trend:0`, đã được phân biệt với phát hiện xu hướng.

**Hình ảnh kết quả:**

![Bài mở rộng 1 – phát hiện xu hướng tăng](img/KQ_BTMR1.png)

*Hình 4. BTMR1 – cảnh báo theo tốc độ tăng nhiệt độ (`TREND: CANH BAO`).*

### 2. Kết hợp đa biến bằng khoảng cách Mahalanobis

**Thư mục:** `Lab51_BaiTapMoRong2/`

- **Mô tả:** Từ dữ liệu nhiệt độ, khí gas và độ rung, ước lượng vector trung bình cùng ma trận hiệp phương sai có điều chuẩn; tính khoảng cách Mahalanobis để phát hiện mẫu lệch nền khi xem xét nhiều kênh cùng lúc. Vẫn giữ EWMA để đối chiếu.
- **Kết quả thực tế:** Khi tăng đồng thời nhiệt độ và rung, Serial ghi `mahal:74.86 ewma:1 multi:1 alarm:1`; LCD hiển thị `MAHAL: CANH BAO`, LED và buzzer được kích hoạt. Lần thử này hai bộ phát hiện đều cảnh báo, chưa chứng minh ưu thế riêng của Mahalanobis.

**Hình ảnh kết quả:**

![Bài mở rộng 2 – phát hiện đa biến Mahalanobis](img/KQ_BTMR2.png)

*Hình 5. BTMR2 – khoảng cách Mahalanobis đạt 74,86 và kích hoạt cảnh báo đa biến.*

### 3. So sánh EWMA với IsolationForest trên server (liên hệ Lab54)

**Thư mục:** `Lab51_BaiTapMoRong3/`

- **Mô tả:** ESP32 truyền các giá trị nhiệt độ, gas, rung và nhãn cảnh báo EWMA qua MQTT. Python server dùng **60 mẫu nền** để huấn luyện IsolationForest, rồi so sánh dự đoán hai phương pháp trên các mẫu tiếp theo.
- **Kết quả thực tế:** Server kết nối broker và nhận telemetry, sau đó in `[SO SANH]`. Trong trạng thái nền, `EWMA=0 IF=0` (đồng ý). Khi tăng nhiệt độ, xuất hiện `EWMA=1 IF=0` (khác nhau), `score=0.0`. Kết quả trên 20 mẫu đầu là **14/20 đồng thuận (70%)**; đây **không phải độ chính xác**, vì không có nhãn thực tế. IsolationForest chưa phát hiện được sự kiện nhiệt độ này với tập nền đã thu thập.

**Chạy server (Python 3.10+):**

```bash
cd Lab51_BaiTapMoRong3/server
python3 -m pip install -r requirements.txt
python3 compare_isolation_forest.py --mqtt --topic 'dlu/lab51/2312678/+/telemetry'
```

Giữ Wokwi chạy, để cảm biến ổn định khi server học 60 mẫu đầu, sau đó tăng nhiệt độ/khí hoặc rung để so sánh. Broker dùng trong mô phỏng: `broker.hivemq.com:1883`.

**Chế độ thử offline:** Lưu các dòng Serial dạng `CSV,...` vào file `samples.csv`, sau đó chạy:

```bash
python3 compare_isolation_forest.py --csv samples.csv --baseline 60 --output ketqua_so_sanh.csv
```

**Hình ảnh kết quả:**

![Bài mở rộng 3 – so sánh EWMA và IsolationForest](img/KQ_BTMR3.png)

*Hình 6. BTMR3 – EWMA phát hiện bất thường, IsolationForest chưa phát hiện; tỷ lệ đồng thuận ghi nhận 70%.*

*Lưu ý:* Phần so sánh server là bản triển khai độc lập trong BTMR3; chưa xác nhận chạy liên thông trực tiếp với mã Lab54. Với dữ liệu nền ít biến thiên, điểm số `score=0.0` có thể ít thông tin. MQTT trên broker công cộng không dành cho dữ liệu nhạy cảm.

## Kết quả kiểm tra và hạn chế

| Nội dung | Trạng thái |
|---|---|
| Bài chính trên Wokwi | Đã quan sát cảnh báo rung, khí và nhiệt độ (KQ1–KQ3) |
| BTMR1 trên Wokwi | Đã quan sát `trend:1 alarm:1` và cảnh báo tốc độ tăng |
| BTMR2 trên Wokwi | Đã quan sát `mahal:74.86`, `multi:1` |
| BTMR3 + Python server | Đã kết nối MQTT, học 60 mẫu nền và so sánh được EWMA/IF |
| Cảnh báo âm thanh | Quan sát buzzer trong mô phỏng; Terminal từng xuất hiện cảnh báo `LEDC is not initialized`, cần xem xét nếu triển khai phần cứng |
| Mức độ chính xác trên dữ liệu thực, tính tương thích Lab54 | Chưa kiểm chứng |

Ảnh chụp là kết quả mô phỏng do sinh viên thực hiện. Không suy diễn tỷ lệ đồng thuận thành độ chính xác phân loại.
