# Lab 10 – LCD1602 I2C – chữ, ký tự tự tạo, chữ chạy

*Phần 2 – Hiển thị (LCD, OLED, LED matrix, TFT)* · Board: **ESP32-S3-DevKitC-1** (Wokwi + PlatformIO)

## Mục tiêu

Sử dụng LCD1602 I2C địa chỉ `0x27` với **SDA GPIO41, SCL GPIO40**, tạo ký tự CGRAM và hiển thị chữ chạy. Mở rộng bằng biểu tượng pin 5 mức, số lớn 2 dòng và chức năng quét địa chỉ I2C.

## Linh kiện & sơ đồ nối chân

| Project | Linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| Bài chính và cả ba mở rộng | LCD1602 I2C (`0x27`) – SDA / SCL | GPIO41 / GPIO40 |
| Bài chính và cả ba mở rộng | LCD1602 I2C – VCC / GND | 3V3 / GND |
| Chỉ bài mở rộng 1 | Biến trở – SIG / VCC / GND | GPIO1 (ADC1) / 3V3 / GND |

Các project dùng chung cấu hình LCD ban đầu. **Chỉ mở rộng 1 thêm biến trở** vào `diagram.json`.

## Thư viện

- `marcoschwartz/LiquidCrystal_I2C@^1.1.4` (được khai báo trong `platformio.ini`).

## Cách chạy

1. Mở riêng thư mục project cần thử bằng VS Code (đã cài PlatformIO IDE và Wokwi Simulator).
2. Chạy **PlatformIO: Build** hoặc `pio run`.
3. Chọn `F1 → Wokwi: Start Simulator` để mô phỏng bằng `wokwi.toml` và `diagram.json`.
4. Quan sát LCD và Serial Monitor ở tốc độ **115200 baud**. Với mở rộng 1, xoay thêm biến trở `pot1`.

## Kiến thức chính

LCD HD44780 hỗ trợ **8 vị trí ký tự tự tạo** trong CGRAM, mỗi ký tự gồm ma trận 5×8 điểm. Chương trình khai báo chân I2C bằng `Wire.begin(SDA_PIN, SCL_PIN)`. LCD sử dụng chữ tiếng Việt **không dấu** để tránh giới hạn bảng mã. Bộ đếm và việc cập nhật giao diện được xử lý bằng `millis()`.

## Thử nghiệm trên Wokwi

### Bài chính – Chữ, ký tự tự tạo và chữ chạy

**Thư mục:** `Lab10_lcd1602_basic/`

- **Mô tả:** Hiển thị màn hình chào với biểu tượng trái tim, mặt cười, WiFi và ký tự độ; sau đó dòng đầu chạy nội dung giới thiệu, dòng thứ hai hiển thị thời gian hoạt động (`Uptime`).
- **Kết quả trên Wokwi:** LCD hiển thị màn hình chào có các ký tự tự tạo và dòng `Nhiet do: 25°C` (giá trị mẫu trong chương trình). Sau đó, dòng đầu chạy chữ giới thiệu, dòng dưới hiển thị `Uptime` tăng theo thời gian.

**Hình ảnh kết quả:**

![Bài chính - Màn hình chào và ký tự tự tạo trên LCD1602](img/KQ1.png)

*Hình 1. Màn hình chào với ký tự tự tạo và nhiệt độ minh họa.*

![Bài chính - Chữ chạy và thời gian Uptime](img/KQ2.png)

*Hình 2. Dòng chữ chạy và bộ đếm Uptime trên LCD1602.*

## Bài tập mở rộng

### 1. Tạo ký tự pin (battery) 5 mức theo biến trở

**Thư mục:** `Lab10_BaiTapMoRong1/`

- **Yêu cầu:** Tạo 5 biểu tượng pin bằng `lcd.createChar()` và đổi mức hiển thị theo biến trở.
- **Thực hiện:** Thêm biến trở vào **GPIO1 (ADC1)**; đọc ADC 12 bit (`0–4095`) và chia thành 5 mức `0–4`. Tạo 5 hình pin trong CGRAM, cập nhật màn hình mỗi 100 ms.
- **Kết quả trên Wokwi:** LCD hiển thị biểu tượng pin, giá trị ADC, mức pin và phần trăm tương ứng. Khi xoay biến trở, Serial Monitor ghi nhận đủ các mức `PIN=0/4` đến `PIN=4/4` (ví dụ ADC 620 ở mức 0/4 và ADC 4051 ở mức 4/4).

**Hình ảnh kết quả:**

![Bài mở rộng 1 - Biểu tượng pin 5 mức theo biến trở](img/KQ_BTMR1.png)

*Hình 3. Thay đổi mức pin bằng biến trở và quan sát kết quả trên LCD/Serial.*

### 2. Viết hàm hiển thị số lớn chiếm 2 dòng

**Thư mục:** `Lab10_BaiTapMoRong2/`

- **Yêu cầu:** Viết hàm in chữ số lớn (`big digits`) bằng cả hai dòng LCD1602.
- **Thực hiện:** Tạo các nét số bằng ký tự CGRAM; hàm `printBigDigit()` hiển thị mỗi số trên vùng **3 cột × 2 dòng**. Hàm `printBigNumber()` hiển thị **4 chữ số** trên LCD.
- **Kết quả trên Wokwi:** LCD hiển thị chữ số lớn ghép từ các ký tự tự tạo, sử dụng cả hai dòng màn hình. Bộ đếm tăng mỗi giây; Serial Monitor ghi nhận các giá trị từ `0001` đến `0010` trong ảnh kết quả. Không cần thêm linh kiện.

**Hình ảnh kết quả:**

![Bài mở rộng 2 - Bộ đếm số lớn hai dòng LCD](img/KQ_BTMR2.png)

*Hình 4. Số lớn hiển thị trên hai dòng LCD và bộ đếm qua Serial Monitor.*

### 3. Quét địa chỉ I2C (I2C scanner)

**Thư mục:** `Lab10_BaiTapMoRong3/`

- **Yêu cầu:** Dò tìm các thiết bị trên bus I2C và in địa chỉ qua Serial Monitor.
- **Thực hiện:** Dùng `Wire.beginTransmission()` / `Wire.endTransmission()` quét địa chỉ `0x01–0x7E` khi khởi động và mỗi 10 giây; giữ chức năng chữ chạy và đếm Uptime của bài chính.
- **Kết quả trên Wokwi:** Serial Monitor báo quét bus I2C với SDA GPIO41, SCL GPIO40, phát hiện thiết bị ở địa chỉ **`0x27`** và hiển thị `Tong so thiet bi: 1`. LCD tiếp tục hiển thị chữ chạy và `Uptime` của bài chính.

**Hình ảnh kết quả:**

![Bài mở rộng 3 - I2C Scanner tìm LCD tại địa chỉ 0x27](img/KQ_BTMR3.png)

*Hình 5. Kết quả quét I2C phát hiện LCD1602 tại địa chỉ 0x27.*
