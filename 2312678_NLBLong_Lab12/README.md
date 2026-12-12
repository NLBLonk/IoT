# Lab 12 – LCD2004 dashboard và thanh bar

## Mục tiêu

Thiết kế màn hình nhiều trang, vẽ thanh bar mịn bằng 5 ký tự tự tạo, in thông tin hệ thống ESP32.

**Board sử dụng:** ESP32-S3-DevKitC-1.

## Linh kiện và sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| LCD2004 I2C (0x27) | SDA / SCL | GPIO41 / GPIO40 |
| Biến trở | SIG | GPIO1 (ADC1) |
| Nút nhấn PAGE | 1 / 2 | GPIO4 / GND (`INPUT_PULLUP`) |

*Nguồn: VCC → 3V3, GND → GND (đã nối sẵn trong `diagram.json`).*

## Thư viện

- `marcoschwartz/LiquidCrystal_I2C@^1.1.4`

## Cách chạy

1. Mở thư mục lab bằng VS Code, chạy `PlatformIO: Build`.
2. `F1 › Wokwi: Start Simulator`.

Mở riêng từng thư mục dự án có `platformio.ini` để chạy bài gốc hoặc bài mở rộng. Xoay biến trở để đổi giá trị; nhấn rồi thả PAGE để chuyển trang. Serial Monitor dùng tốc độ 115200 baud.

## Kiến thức chính

Mỗi ô có 5 cột điểm → thanh 16 ô có độ phân giải 80 mức. `ESP.getFreeHeap()`, `ESP.getCpuFreqMHz()` cho thông tin chẩn đoán.

## Thử nghiệm trên Wokwi

Xoay biến trở, thanh bar chạy mượt; nhấn PAGE xem trang hệ thống.

### Bài gốc – Dashboard ADC và thông tin hệ thống

**Thư mục:** `Lab12_lcd2004_dashboard/`

- **Mô tả:** LCD có hai trang. Trang ADC hiển thị giá trị biến trở, điện áp quy đổi, phần trăm, thanh bar ngang 16 ô và giá trị min/max đã ghi nhận. Năm ký tự tự tạo biểu diễn độ đầy từ 1 đến 5 cột điểm trong mỗi ô. Trang hệ thống hiển thị thời gian hoạt động, bộ nhớ heap còn trống, tần số CPU và số mẫu. Dữ liệu cập nhật mỗi 150 ms, không dùng `delay()`.
- **Kết quả:** Trang ADC hiển thị ADC 2986, điện áp quy đổi 2,41 V, mức 72% và thanh bar tương ứng; min/max ghi nhận là 1561/3290. Sau khi nhấn PAGE, LCD hiển thị trang hệ thống với Uptime 00:00:10, Heap 372276 B, CPU 240 MHz và số mẫu n=42.

**Hình ảnh kết quả:**

![Trang ADC của bài gốc Lab 12 ở mức 72%](img/KQ1.png)

*Hình 1. Dashboard ADC, điện áp, thanh bar ngang và giá trị min/max.*

![Trang hệ thống ESP32 với Uptime, Heap, CPU và số mẫu](img/KQ2.png)

*Hình 2. Trang thông tin hệ thống sau khi nhấn PAGE.*

## Bài tập mở rộng

### 1. Thêm trang thứ 3 hiển thị cường độ WiFi (RSSI) sau khi nối Wokwi-GUEST

**Thư mục:** `Lab12_BaiTapMoRong1/`

- **Mô tả:** Giữ mạch gốc, kết nối WiFi `Wokwi-GUEST` không mật khẩu và thêm trang WiFi. PAGE chuyển lần lượt qua ADC → Hệ thống → WiFi → ADC. Khi kết nối thành công, LCD hiển thị SSID, RSSI theo dBm và địa chỉ IP. Khi chưa kết nối, màn hình báo đang kết nối và chương trình thử lại mỗi 10 giây mà không chặn vòng lặp.
- **Kết quả:** ESP32 kết nối được Wokwi-GUEST; Serial thông báo đã kết nối và nhận IP `10.13.37.2`. Trang WiFi thứ ba hiển thị SSID, RSSI và cùng địa chỉ IP. Tại thời điểm chụp, LCD hiển thị RSSI 16 dBm; đây là giá trị chương trình nhận trong phiên mô phỏng.

**Hình ảnh kết quả:**

![Trang WiFi thứ ba hiển thị Wokwi-GUEST, RSSI và IP](img/KQ_BTMR1.png)

*Hình 3. Kết nối WiFi và hiển thị thông tin trên LCD2004.*

### 2. Vẽ thanh bar dọc (8 mức) cho 4 kênh

**Thư mục:** `Lab12_BaiTapMoRong2/`

- **Mô tả:** Giữ biến trở CH1 ở GPIO1, thêm ba biến trở CH2, CH3 và CH4 có chân SIG lần lượt nối GPIO2, GPIO5 và GPIO6; nguồn và GND dùng chung như mạch gốc. `diagram.json` đã bổ sung các linh kiện này. LCD hiển thị bốn thanh bar dọc độc lập kèm phần trăm từng kênh. Mỗi thanh cao hai ô, rộng ba ô, có 8 mức sáng và mức 0 tắt hoàn toàn. PAGE chuyển giữa trang bốn kênh và trang hệ thống.
- **Kết quả:** Bốn kênh CH1, CH2, CH3 và CH4 hiển thị lần lượt 0%, 32%, 65% và 100%. Thanh CH1 rỗng, các thanh còn lại có chiều cao tăng dần phù hợp với mức hiển thị, CH4 đầy cả hai ô theo chiều dọc.

**Hình ảnh kết quả:**

![Bốn thanh bar dọc ở mức 0%, 32%, 65% và 100%](img/KQ_BTMR2.png)

*Hình 4. Hiển thị bốn kênh biến trở bằng thanh bar dọc.*

### 3. Thêm cảnh báo nhấp nháy khi vượt 90%

**Thư mục:** `Lab12_BaiTapMoRong3/`

- **Mô tả:** Giữ mạch gốc và hai trang ADC, hệ thống. Khi giá trị biến trở vượt 90%, dòng đầu LCD hiển thị cảnh báo `!! CANH BAO >90% !!` và luân phiên hiện/ẩn mỗi 500 ms bằng `millis()`. Dữ liệu bên dưới vẫn cập nhật và PAGE vẫn đổi trang. Khi giá trị giảm về ngưỡng hoặc thấp hơn, cảnh báo dừng và tiêu đề trang được khôi phục.
- **Kết quả:** Khi giá trị vượt ngưỡng, LCD hiển thị mức 94% và dòng `!! CANH BAO >90% !!`; Serial báo `VUOT 90%`. Sau khi giảm biến trở, Serial ghi `BINH THUONG` và ảnh tiếp theo cho thấy LCD ở mức 56%, tiêu đề ADC được khôi phục, không còn dòng cảnh báo.

**Hình ảnh kết quả:**

![Cảnh báo trên LCD khi giá trị vượt 90%](img/KQ_BTMR3_1.png)

*Hình 5. Cảnh báo vượt ngưỡng và thông báo trên Serial Monitor.*

![LCD trở lại trạng thái bình thường khi giảm xuống 56%](img/KQ_BTMR3_2.png)

*Hình 6. Ngừng cảnh báo khi giá trị giảm xuống dưới ngưỡng.*
