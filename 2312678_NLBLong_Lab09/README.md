# Lab 09 – DIP switch – số nhị phân

## Mục tiêu

Đọc nhiều ngõ vào, ghép bit, biểu diễn BIN/DEC/HEX.

## Linh kiện và sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| DIP switch 8 | 1a..8a | GPIO4 GPIO5 GPIO6 GPIO7 GPIO15 GPIO16 GPIO18 GPIO8 (bật = LOW) |
| LED red (`led1`) | Anode (qua R 220Ω) | GPIO17 |

*Nguồn: VCC → 3V3, GND → GND (đã nối sẵn trong `diagram.json`).*

## Cách chạy

1. Mở thư mục lab bằng VS Code, chạy `PlatformIO: Build`.
2. `F1 › Wokwi: Start Simulator`.

## Kiến thức chính

Mỗi công tắc là một bit. Ghép bằng dịch trái và OR: `v = (v << 1) | bit`.

## Thử nghiệm trên Wokwi

Gạt các công tắc, Serial in giá trị; LED nháy nhanh/chậm theo giá trị.

### Bài gốc – Đọc DIP switch và biểu diễn BIN/DEC/HEX

**Thư mục:** `Lab09_dip_switch_binary/`

- **Mô tả:** Đọc 8 công tắc bằng `INPUT_PULLUP`, gạt ON đọc LOW và được quy đổi thành bit 1. DIP1 là bit 7 (MSB), DIP8 là bit 0 (LSB), tạo giá trị từ 0 đến 255. Serial Monitor in BIN, DEC và HEX khi giá trị thay đổi. LED GPIO17 đổi trạng thái mỗi `giá trị × 10 ms`; giá trị bằng 0 thì LED tắt. Một chu kỳ sáng–tắt đầy đủ dài gấp đôi khoảng đổi trạng thái này.
- **Kết quả:** Khi lần lượt bật các DIP, Serial Monitor hiển thị các giá trị 128, 192, 224, 240, 248, 252, 254 và 255. Khi bật đủ 8 công tắc, kết quả là BIN `11111111`, DEC 255, HEX `0xFF`; khoảng đổi trạng thái LED được in là 2550 ms.

**Hình ảnh kết quả:**

![Kết quả bài gốc Lab 09 với cả 8 DIP bật](img/KQ.png)

*Hình 1. Đọc DIP switch và hiển thị giá trị BIN/DEC/HEX trên Serial Monitor.*

## Bài tập mở rộng

### 1. Dùng DIP để chọn địa chỉ thiết bị (device ID) cho các lab MQTT phía sau

**Thư mục:** `Lab09_BaiTapMoRong1/`

- **Mô tả:** Dùng giá trị 8 bit của DIP làm device ID từ 0 đến 255. Sau khi công tắc ổn định 40 ms, chương trình tạo client ID dạng `esp32s3-XXX` và topic `iot/device/XXX/data` để dùng trong các lab MQTT sau. LED17 vẫn nháy theo giá trị DIP. Bài này chuẩn bị định danh, chưa kết nối broker hoặc gửi bản tin MQTT.
- **Kết quả:** Khi thay đổi DIP, device ID lần lượt nhận các giá trị 0, 64, 72 và 73; client ID và topic được cập nhật tương ứng. Với BIN `01001001`, chương trình hiển thị DEC 73, HEX `0x49`, `CLIENT_ID: esp32s3-073` và `TOPIC: iot/device/073/data`.

**Hình ảnh kết quả:**

![Dùng DIP chọn device ID 73 và tạo client ID, topic MQTT](img/KQ_BTMR1.png)

*Hình 2. Device ID, client ID và topic thay đổi theo giá trị DIP.*

### 2. Hiển thị giá trị ra 74HC595 của Lab 08

**Thư mục:** `Lab09_BaiTapMoRong2/`

- **Mô tả:** Giữ DIP và LED17, thêm một IC 74HC595 cùng thanh LED. DS nối GPIO11, SHCP nối GPIO12 và STCP nối GPIO10 như Lab 08. Q0..Q7 nối qua điện trở 220Ω riêng từng kênh tới 8 đoạn LED. Chương trình dịch và chốt giá trị DIP ra ngõ ra: DIP8 tương ứng Q0/A1, DIP1 tương ứng Q7/A8. Thanh LED hiển thị trạng thái từng bit, còn LED17 vẫn nháy theo giá trị DIP.
- **Kết quả:** Serial Monitor hiển thị BIN `01010111`, DEC 87, HEX `0x57` và thông báo đã xuất dữ liệu ra Q7..Q0. Thanh LED có 5 đoạn sáng tương ứng các bit 1 của giá trị này.

**Hình ảnh kết quả:**

![Xuất giá trị DIP 87 qua 74HC595 lên thanh LED](img/KQ_BTMR2.png)

*Hình 3. Hiển thị mẫu bit của DIP switch qua IC 74HC595.*

### 3. Kiểm tra bit chẵn lẻ (parity) và báo lỗi

**Thư mục:** `Lab09_BaiTapMoRong3/`

- **Mô tả:** Quy ước DIP1..7 là 7 bit dữ liệu và DIP8 là bit parity nhận được. Chương trình mặc định kiểm tra parity chẵn: tổng số bit 1 của cả 8 DIP phải là số chẵn. Tính bit parity cần có từ dữ liệu rồi so sánh với DIP8. Khi sai, LED17 sáng liên tục và Serial báo `LOI PARITY`; khi đúng, LED tắt và Serial báo `OK`. Bài này dùng LED để báo lỗi, không nháy theo giá trị DIP.
- **Kết quả:** Với khung `00000010`, dữ liệu bằng 1 nhưng bit parity nhận là 0, trong khi bit cần có là 1; Serial báo `LOI PARITY` và LED đỏ sáng. Bật thêm DIP8 tạo khung `00000011`, bit parity nhận và bit cần có đều bằng 1; Serial báo `OK` và LED đỏ tắt.

**Hình ảnh kết quả:**

![Khung 00000010 sai parity, LED đỏ sáng](img/KQ_BTMR3_1.png)

*Hình 4. Phát hiện lỗi parity và bật LED báo lỗi.*

![Khung 00000011 đúng parity, LED đỏ tắt](img/KQ_BTMR3_2.png)

*Hình 5. Bit parity hợp lệ, Serial báo OK và LED tắt.*

