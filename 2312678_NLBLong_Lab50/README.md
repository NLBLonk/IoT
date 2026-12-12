# Lab 50 – Học trên thiết bị – k-NN nhận dạng tư thế (MPU6050)

*Phần học – AIoT và học máy trên thiết bị* · Board: **ESP32-S3-DevKitC-1** (Wokwi + PlatformIO)

## Mục tiêu

Thu thập dữ liệu gia tốc từ MPU6050, trích đặc trưng trên cửa sổ trượt 0,5 giây và dùng k-NN (**k = 3**) để nhận dạng tư thế trực tiếp trên ESP32-S3. Thực hành bổ sung đặc trưng con quay gyro, đánh giá leave-one-out và gửi dataset lên MQTT để phục vụ huấn luyện trên server.

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| OLED SSD1306 128×64 (địa chỉ `0x3C`) | SDA / SCL | GPIO41 / GPIO40 |
| MPU6050 (địa chỉ `0x68`) | SDA / SCL | GPIO41 / GPIO40 |
| Buzzer | + / − | GPIO18 / GND |
| Nút nhấn REC | Một chân / chân đối diện | GPIO4 / GND (`INPUT_PULLUP`) |
| Nút nhấn CLASS | Một chân / chân đối diện | GPIO5 / GND (`INPUT_PULLUP`) |
| Nút nhấn SAVE | Một chân / chân đối diện | GPIO6 / GND (`INPUT_PULLUP`) |

OLED và MPU6050 dùng chung bus I²C. Nguồn thiết bị lấy từ **3V3/GND**. Bài chính và ba bài tập mở rộng giữ nguyên sơ đồ nối dây.

## Cách chạy

1. Mở từng thư mục project bằng VS Code (có PlatformIO IDE và Wokwi Simulator).
2. Chọn **PlatformIO: Build** hoặc chạy `pio run` để biên dịch.
3. Nhấn **F1 → Wokwi: Start Simulator** để chạy `diagram.json` và `wokwi.toml`.
4. Nhấp vào MPU6050 để chỉnh gia tốc hoặc vận tốc góc; nhấn **CLASS** để chọn lớp, **REC** để ghi mẫu, **SAVE** (nhấn ngắn) để lưu flash. Giữ **SAVE hơn 2 giây** sẽ xóa dataset, vì vậy chỉ thao tác khi thật sự cần.
5. Quan sát OLED và Terminal/Serial Monitor (baud `115200`).

## Kiến thức chính

Dữ liệu MPU6050 được lấy mẫu khoảng **50 Hz**, tạo cửa sổ **25 mẫu (~0,5 giây)**. Đặc trưng gốc gồm gia tốc trung bình ba trục `(ax, ay, az)` theo đơn vị **g** và độ lệch chuẩn độ lớn gia tốc. Thuật toán **k-NN (k=3)** phân loại bằng các mẫu đã ghi nhớ; khoảng cách quá lớn sẽ cho kết quả **Không rõ**. Dataset được lưu vào bộ nhớ flash thông qua `Preferences` (NVS), tối đa **60 mẫu**.

## Thử nghiệm trên Wokwi

### Bài chính – Thu thập và nhận dạng 4 tư thế

**Thư mục:** `Lab50_ondevice_learning_knn_imu/`

- **Mô tả:** Chỉnh gia tốc MPU6050, chọn lần lượt các lớp **Nằm phẳng**, **Nghiêng trái**, **Nghiêng phải**, **Đứng**; ghi mẫu bằng REC và nhấn SAVE để lưu flash. Theo dõi dự đoán k-NN trên OLED.
- **Kết quả:** Đã ghi **22 mẫu** (3 Nằm phẳng, 5 Nghiêng trái, 7 Nghiêng phải, 7 Đứng), Terminal xác nhận `Da luu 22 mau`. OLED nhận dạng tư thế **Nằm phẳng** với độ tin cậy hiển thị **100%** trong lần thử đã chụp.

**Hình ảnh kết quả:**

![Bài chính – ghi mẫu Nằm phẳng](img/KQ1.png)

*Hình 1. Ghi dữ liệu huấn luyện cho lớp Nằm phẳng.*

![Bài chính – ghi mẫu Nghiêng trái](img/KQ2.png)

*Hình 2. Ghi dữ liệu cho lớp Nghiêng trái.*

![Bài chính – ghi mẫu Nghiêng phải](img/KQ3.png)

*Hình 3. Ghi dữ liệu cho lớp Nghiêng phải.*

![Bài chính – ghi mẫu Đứng](img/KQ4.png)

*Hình 4. Hoàn thành 22 mẫu thuộc bốn lớp tư thế.*

![Bài chính – lưu dataset vào flash](img/KQ5.png)

*Hình 5. Terminal xác nhận đã lưu 22 mẫu vào flash.*

![Bài chính – kết quả k-NN](img/KQ6.png)

*Hình 6. OLED hiển thị kết quả nhận dạng tư thế Nằm phẳng.*

## Bài tập mở rộng

### 1. Bổ sung gyro để nhận dạng cử chỉ Lắc và Xoay

**Thư mục:** `Lab50_BaiTapMoRong1/`

- **Mô tả:** Bổ sung sáu đặc trưng gyro (trung bình có dấu và trung bình trị tuyệt đối theo ba trục) vào bốn đặc trưng gia tốc; mở rộng thành **6 lớp**, gồm bốn tư thế gốc, **Lắc** và **Xoay**. Vẫn dùng k-NN với `k = 3` và lưu dataset riêng vào flash.
- **Kết quả:** Đã thu **18 mẫu (3 mẫu/lớp)**; Terminal có đặc trưng gyro ở hai lớp mới và thông báo `Luu dataset gyro vao flash: OK`. OLED hiển thị **Xoay** khi cung cấp tín hiệu quay theo trục Z. Đây là thử nghiệm các tín hiệu gyro mô phỏng; chưa kiểm chứng đầy đủ động tác lắc qua lại ngoài thực tế.

**Hình ảnh kết quả:**

![Bài tập mở rộng 1 – nhận dạng Xoay và lưu gyro](img/BTMR1_1.png)

*Hình 7. Bài mở rộng 1 – dữ liệu gyro và lưu dataset của sáu lớp vào flash.*

### 2. Đánh giá chéo Leave-One-Out trên ESP32

**Thư mục:** `Lab50_BaiTapMoRong2/`

- **Mô tả:** Với mỗi mẫu, loại chính mẫu đó khỏi tập tham chiếu, dùng các mẫu còn lại để dự đoán bằng k-NN. ESP32 tự tính tỷ lệ chính xác và **confusion matrix** (ma trận nhầm lẫn) trên Serial Monitor.
- **Kết quả:** Với dataset thử nghiệm **12 mẫu (3 mẫu/lớp)**, chương trình hiển thị **12/12 chính xác = 100,0%**, **Không rõ: 0**; sau đó xác nhận `NVS: da luu` và `Da luu 12 mau`. Tỷ lệ này chỉ áp dụng cho bộ mẫu mô phỏng đã thử, không đại diện cho độ chính xác trên dữ liệu mới.

**Hình ảnh kết quả:**

![Bài tập mở rộng 2 – độ chính xác leave-one-out](img/BTMR2_1.png)

*Hình 8. Kết quả Leave-One-Out và confusion matrix trên Terminal.*

![Bài tập mở rộng 2 – lưu 12 mẫu NVS](img/BTMR2_2.png)

*Hình 9. Dataset 12 mẫu được lưu vào NVS sau khi đánh giá.*

### 3. Gửi dataset lên MQTT

**Thư mục:** `Lab50_BaiTapMoRong3/`

- **Mô tả:** Kết nối ESP32-S3 qua Wi-Fi `Wokwi-GUEST` tới broker MQTT; khi nhấn SAVE, lưu flash rồi publish dataset JSON theo chuỗi bản tin `begin` → các `sample` → `end`. Mỗi batch mang `session` riêng để phía server tập hợp mẫu. Không cần bổ sung linh kiện.
- **Kết quả:** Đã thu và lưu **12 mẫu**, kết nối thành công tới `broker.hivemq.com:1883`. Terminal xác nhận `[MQTT] Da publish batch 53289 (12 mau) - QoS0, chua co ACK ung dung`. Việc publish thành công **chưa chứng minh subscriber/server đã nhận và lưu dữ liệu**, vì chưa có xác nhận từ ứng dụng nhận.
- **Topic sử dụng:** `dlu/lab50/2312678/<client-id>/dataset`. Đây là broker MQTT công khai, chỉ sử dụng cho dữ liệu mô phỏng không nhạy cảm.

**Hình ảnh kết quả:**

![Bài tập mở rộng 3 – publish dataset lên MQTT](img/KQ_BTMR3.png)

*Hình 10. Terminal xác nhận đã publish batch 12 mẫu lên MQTT (QoS 0).*

**Lưu ý kiểm thử:** Các kết quả trên được ghi nhận từ những lần chạy Wokwi và ảnh minh chứng đã cung cấp. Bài 3 mới xác nhận publish phía ESP32; nếu cần đánh giá đầu-cuối, phải dùng MQTT subscriber để xác nhận nhận đủ các bản tin. Không suy diễn kết quả huấn luyện mô hình ở server từ bước gửi dataset.
