# LAB 55 – FEDERATED LEARNING QUA MQTT (ESP32-S3 + PYTHON)

**Môn học:** Internet of Things (IoT)  
**Sinh viên:** Nguyễn Lê Bảo Long – **MSSV:** 2312678 – **Lớp:** CTK47MMT  
**Ngày kiểm chứng:** 05/11/2026  
**Môi trường:** ESP32-S3, VS Code, PlatformIO, Wokwi, Python 3.12, MQTT.

## 1. Mục tiêu

Thực hành **Federated Learning (FL)** với ESP32-S3 và Python Server. ESP32 thu thập nhiệt độ, độ ẩm từ DHT22, tính nhãn Heat Index (HI) và huấn luyện mô hình hồi quy tuyến tính bằng SGD trên dữ liệu cục bộ. Thiết bị gửi các **tham số mô hình** lên MQTT để server tổng hợp bằng FedAvg, sau đó nhận mô hình toàn cục và phản hồi ACK.

Ba bài tập mở rộng gồm: thêm đặc trưng **T²**, áp dụng **FedProx** khi dữ liệu non-IID, và đánh giá tác động của **giới hạn cập nhật (L2 clipping) kết hợp nhiễu Gaussian**.

> Trong bài này, server không nhận trực tiếp các mẫu nhiệt độ/độ ẩm ở mỗi vòng cập nhật, nhưng trọng số, số mẫu và loss vẫn có nguy cơ tiết lộ thông tin. Đây là mô hình thực hành, không phải hệ thống bảo mật riêng tư hoàn chỉnh.

## 2. Linh kiện và sơ đồ nối chân

| Linh kiện | Nối ESP32-S3 | Ghi chú |
|---|---|---|
| LCD1602 I2C (địa chỉ `0x27`) | SDA `GPIO41`, SCL `GPIO40` | Hiển thị trạng thái FL, HI và ACK |
| DHT22 | DATA `GPIO14` | Cảm biến nhiệt độ và độ ẩm |
| LED xanh + điện trở 220 Ω | `GPIO17` | Đèn báo trạng thái |
| Nút CLEAR | `GPIO4` – GND | `INPUT_PULLUP`, xóa dữ liệu mẫu cục bộ |

Lắp nguồn, GND theo `diagram.json` của từng dự án. ESP32-S3 dùng mức logic GPIO **3,3 V**.

## 3. Cấu trúc bài nộp

```text
2312678_NLBLong_Lab55/
├── Lab55_federated_learning_mqtt/     # Bài chính: FedAvg
├── Lab55_BaiTapMoRong1/              # T²: 4 đặc trưng
├── Lab55_BaiTapMoRong2/              # FedProx
├── Lab55_BaiTapMoRong3/              # Clipping + Gaussian
├── img/                               # 7 ảnh minh chứng, giữ nguyên tên gốc
├── README.md
├── BAT_DAU_LAB55.md
├── BAO_CAO_RA_SOAT_LAB55.md
└── kiem_tra_mqtt_offline.py
```

Mỗi dự án có `src/main.cpp`, `diagram.json`, `platformio.ini`, `wokwi.toml`, `python/fl_server.py` và `python/requirements.txt`.

**Lưu ý:** File ảnh bài chính người dùng đã cung cấp tên **`KQ.png`**, không phải `KQ1.png`. README dùng chính xác tên đã có trong `img/`.

## 4. Cài đặt và cách chạy

**ESP32:** Mở riêng thư mục dự án trong VS Code → **PlatformIO: Build** → **Wokwi: Start Simulator**. Chờ nhận đủ **10 mẫu DHT22** và thông báo `[ESP READY]`. Không bấm nút CLEAR trong khi huấn luyện.

**Python:** Mở Terminal tại **thư mục của dự án đang chạy**, thực hiện:

```bash
python3.12 -m venv .venv
source .venv/bin/activate
python -m pip install -r python/requirements.txt
python python/fl_server.py --rounds 15 --sim-clients 3 --ready-timeout 240 --wait 90
```

Nếu `.venv` đã được thiết lập, chỉ cần `source .venv/bin/activate` rồi chạy server. Cấu hình session có sẵn cho từng dự án:

| Dự án | `VARIANT` | MQTT session |
|---|---|---|
| Bài chính | `base` | `dlu-2312678-lab55-main` |
| BTMR1 | `t2` | `dlu-2312678-lab55-btmr1` |
| BTMR2 | `fedprox` | `dlu-2312678-lab55-btmr2` |
| BTMR3 | `dp` | `dlu-2312678-lab55-btmr3` |

Hệ thống sử dụng `Wokwi-GUEST` và broker MQTT `broker.hivemq.com:1883`. Không chạy nhiều server với cùng session một lúc.

**Tiêu chí kiểm chứng thực tế:** Wokwi hiện `[ESP READY]`, Python Server hiển thị `[READY]`, `[ESP UPDATE]` và `[ROUND ...] ESP=1 SIM=3 ALL=4`, sau đó ESP32 nhận `[SERVER ACK]` hoặc LCD hiện `SERVER ACK`. RMSE do Python in ra là **RMSE trên tập kiểm thử tổng hợp**, không phải sai số đo trên Wokwi.

## 5. Bài chính – FedAvg qua MQTT

**Thư mục:** `Lab55_federated_learning_mqtt/`.

Hệ thống sử dụng các đặc trưng chuẩn hóa `T/50`, `H/100`, `(T/50)×(H/100)` và hệ số chệch. Mỗi client huấn luyện cục bộ, server tổng hợp trọng số theo số mẫu:

\[
w_{global}=\frac{\sum_k n_k w_k}{\sum_k n_k}
\]

**Kết quả kiểm chứng:** Wokwi và Python Server chạy **15/15 vòng**, trong log có `ESP=1 SIM=3 ALL=4`, các dòng `[ESP UPDATE]`, LCD thể hiện `SERVER ACK`; đã tạo `fl_comparison.csv` trên máy thực hành.

**Ảnh minh chứng – KQ.png:**

![KQ – Lab55 bài chính, FedAvg 15 vòng và Server ACK](img/KQ.png)

## 6. Bài tập mở rộng 1 – Bổ sung đặc trưng T²

**Thư mục:** `Lab55_BaiTapMoRong1/`.

Thêm đặc trưng `x3 = (T/50)²` vào mô hình; tổng cộng **4 đặc trưng và 1 bias**, số trọng số truyền qua MQTT tăng từ 4 lên 5. Python và ESP32 dùng `VARIANT='t2'`, session BTMR1.

**Kiểm chứng Wokwi:** Hoàn thành **15/15 vòng**, server nhận cập nhật từ **1 ESP32 + 3 client Python**, LCD hiển thị `SERVER ACK`.

![KQ BTMR1-1 – ESP32 gửi update, server hoàn thành 15 vòng và nhận ACK](img/KQ_BTMR1_1.png)

**So sánh offline bằng dữ liệu tổng hợp:**

```bash
python python/fl_server.py --offline --compare --trials 3 --rounds 15 --output btmr1_compare_offline.csv
```

| Cấu hình | RMSE trung bình 3 lần thử |
|---|---:|
| Mô hình gốc (3 đặc trưng) | 4,761 °C |
| Bổ sung T² (4 đặc trưng) | **4,311 °C** |
| Chênh lệch | **−0,450 °C** |

Trong phép thử offline đã thực hiện, T² giúp giảm RMSE 0,450 °C. **Không suy ra** đây là mức giảm trên các mẫu từ DHT22 của Wokwi.

![KQ BTMR1-2 – So sánh RMSE mô hình 3 đặc trưng và T²](img/KQ_BTMR1_2.png)

## 7. Bài tập mở rộng 2 – FedProx trên dữ liệu non-IID

**Thư mục:** `Lab55_BaiTapMoRong2/`.

FedProx bổ sung thành phần proximal `μ/2 × ||w − w_global||²` vào bài toán tối ưu cục bộ, hạn chế độ lệch quá lớn khỏi mô hình toàn cục. Sử dụng `μ = 0,01` trong lần thử; các client mô phỏng có phân phối dữ liệu khác nhau (**non-IID**).

**Kiểm chứng Wokwi:** Hoàn thành **15/15 vòng**, `ESP=1 SIM=3 ALL=4`, có `[ESP UPDATE]` và `SERVER ACK`.

![KQ BTMR2-1 – FedProx 15 vòng, ESP32 tham gia và có ACK](img/KQ_BTMR2_1.png)

**So sánh offline bằng dữ liệu tổng hợp:**

```bash
python python/fl_server.py --offline --compare --non-iid-strong --mu 0.01 --trials 3 --rounds 15 --output btmr2_compare_offline.csv
```

| Thuật toán | RMSE trung bình 3 lần thử |
|---|---:|
| FedAvg | 4,533 °C |
| FedProx | **4,317 °C** |
| Chênh lệch | **−0,216 °C** |

FedProx cho RMSE thấp hơn trong phép thử tổng hợp này, nhưng **không bảo đảm** luôn tốt hơn FedAvg ở mọi bộ dữ liệu.

![KQ BTMR2-2 – So sánh RMSE FedAvg và FedProx](img/KQ_BTMR2_2.png)

## 8. Bài tập mở rộng 3 – Clipping và Gaussian Noise

**Thư mục:** `Lab55_BaiTapMoRong3/`.

Sau khi SGD cục bộ, lấy `Δw = w_local − w_global`; giới hạn chuẩn L2 của cập nhật rồi cộng nhiễu Gaussian trước khi gửi trọng số. Lần thử sử dụng **clip-norm = 0,5** và **noise-std = 0,03**.

**Kiểm chứng Wokwi:** Hoàn thành **15/15 vòng**, `ESP=1 SIM=3 ALL=4`, có `[ESP UPDATE]` và LCD hiển thị `SERVER ACK`.

![KQ BTMR3-1 – Clipping + Gaussian, FL hai chiều qua MQTT](img/KQ_BTMR3_1.png)

**So sánh offline bằng dữ liệu tổng hợp:**

```bash
python python/fl_server.py --offline --compare --trials 3 --rounds 15 --clip-norm 0.5 --noise-std 0.03 --output btmr3_compare_offline.csv
```

| Phương pháp | RMSE trung bình 3 lần thử |
|---|---:|
| Chỉ Clipping | 4,762 °C |
| Clipping + Gaussian | **4,568 °C** |
| Chênh lệch | **−0,194 °C** |

Trong lần thử trên dữ liệu tổng hợp, thêm nhiễu Gaussian có RMSE thấp hơn 0,194 °C. Kết quả không có nghĩa thêm nhiễu luôn làm mô hình chính xác hơn. **Đây chỉ là mô phỏng clipping và nhiễu Gaussian**, chưa xác lập ngân sách riêng tư `(ε, δ)` nên **không tuyên bố đã đạt Differential Privacy đầy đủ**.

![KQ BTMR3-2 – So sánh RMSE Clipping Only và Clipping + Gaussian](img/KQ_BTMR3_2.png)

## 9. Tổng kết và tự rút ra

- Đã kiểm chứng trên **Wokwi + Python FL Server** cả bài chính và 3 bài mở rộng; mỗi bài hoàn thành **15 vòng**, có bản cập nhật thực từ ESP32 và phản hồi ACK của Server.
- Đã thực hiện ba phép so sánh **offline trên dữ liệu tổng hợp**, mỗi phép thử lặp lại ba lần. Kết quả RMSE được ghi riêng, tránh nhầm với dữ liệu cảm biến thực.
- Hiểu cơ chế FedAvg/FedProx, đặc trưng phi tuyến T², giới hạn chuẩn L2 và tác động của nhiễu Gaussian.
- Trong quá trình thực hành cần đồng bộ **session MQTT**, số đặc trưng giữa ESP32 và Python, đồng thời kiểm tra ACK để không nhầm một phiên huấn luyện chỉ có client giả lập là kết quả từ ESP32.
