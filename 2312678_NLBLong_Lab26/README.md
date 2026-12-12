# Lab 26 – DS18B20 – bộ điều nhiệt có trễ

*Phần 3 – Cảm biến trên Wokwi* · Board: **ESP32-S3-DevKitC-1** (Wokwi + PlatformIO)

## Mục tiêu

Giao tiếp 1-Wire, đọc không chặn, cài đặt điều khiển ON/OFF có vùng trễ (hysteresis).

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| LCD1602 I2C (0x27) | SDA / SCL | GPIO41 / GPIO40 |
| DS18B20 (1-Wire) | DQ (+ R kéo lên 4k7) | GPIO14 |
| Relay module | IN | GPIO39 (tải mô phỏng = LED vàng) |
| Biến trở nhiệt độ đặt | SIG | GPIO1 (ADC1) |

Nguồn: VCC → `3V3`, GND → `GND` (đã nối sẵn trong `diagram.json`).

## Thư viện (tự cài qua `lib_deps`)

- `marcoschwartz/LiquidCrystal_I2C@^1.1.4`
- `paulstoffregen/OneWire@^2.3.8`
- `milesburton/DallasTemperature@^3.11.0`

## Cách chạy

1. Mở thư mục lab này bằng VS Code (đã cài PlatformIO IDE và Wokwi Simulator).
2. `PlatformIO: Build` (hoặc `pio run`).
3. `F1 → Wokwi: Start Simulator` – Wokwi đọc `wokwi.toml` và `diagram.json`.

Mở riêng từng thư mục dự án có `platformio.ini`:

| Nội dung | Thư mục |
|---|---|
| Bài gốc | `Lab26_ds18b20_thermostat` |
| Bài mở rộng 1 | `Lab26_BaiTapMoRong1` |
| Bài mở rộng 2 | `Lab26_BaiTapMoRong2` |
| Bài mở rộng 3 | `Lab26_BaiTapMoRong3` |

Theo dõi LCD và Serial ở **115200 baud**. Bấm vào DS18B20 để chỉnh nhiệt độ, xoay biến trở để đổi SP trong khoảng 15–35°C.

**Tình trạng thực hiện:** Đã có ảnh mô phỏng bài gốc và ba bài mở rộng. Bài gốc, BMR1 và BMR2 chạy bằng Wokwi trong VS Code; BMR3 xuất dữ liệu trong VS Code và hiển thị đồ thị trên Wokwi web. Các kết quả bên dưới được đối chiếu trực tiếp từ 9 ảnh trong thư mục `img`.

## Kiến thức chính

Điều khiển ON/OFF thuần sẽ bật tắt liên tục quanh điểm đặt. Vùng trễ ±0.5 °C: bật khi T < SP−0.5, tắt khi T > SP+0.5.

## Thử nghiệm trên Wokwi

Đặt nhiệt độ bằng biến trở, kéo nhiệt độ DS18B20 lên xuống quanh điểm đặt; quan sát LED tải của relay.

### Bài gốc – Bộ điều nhiệt có trễ

**Mô tả:** DS18B20 giao tiếp 1-Wire qua GPIO14, đọc nhiệt độ ở độ phân giải 12 bit. Chương trình yêu cầu chuyển đổi không chặn và nhận số đo sau khoảng 800 ms. Biến trở GPIO1 điều chỉnh điểm đặt SP từ 15–35°C. LCD và Serial hiển thị nhiệt độ, điểm đặt và trạng thái sưởi.

**Nguyên tắc điều khiển:** Bật sưởi khi `T < SP − 0,5°C`, tắt khi `T > SP + 0,5°C`; trong vùng trễ, giữ trạng thái trước đó. Với SP = 35°C, hai ngưỡng là 34,5°C và 35,5°C.

**Thực hiện:** Giữ điểm đặt ở 35°C, tăng nhiệt độ cảm biến từ mức thấp lên trên ngưỡng tắt, sau đó giảm về vùng trễ. Quan sát LCD, biến `heater` trên Serial và LED tải.

**Kết quả:** Sưởi bật ở 25,81°C; tắt ở 35,69°C; tiếp tục tắt khi nhiệt độ giảm về 35,31°C trong vùng trễ. LED tải khớp với trạng thái hiển thị trong các ảnh.

![Bài gốc: sưởi bật khi nhiệt độ thấp hơn ngưỡng dưới](img/KQ1.png)

*Hình 1. Nhiệt độ 25,81°C, SP = 35°C; do T < 34,5°C, sưởi bật, Serial báo `heater:1` và LED tải sáng.*

![Bài gốc: sưởi tắt khi vượt ngưỡng trên](img/KQ2.png)

*Hình 2. Nhiệt độ 35,69°C vượt ngưỡng 35,5°C; LCD báo TAT, Serial báo `heater:0` và LED tải tắt.*

![Bài gốc: giữ trạng thái tắt trong vùng trễ](img/KQ3.png)

*Hình 3. Nhiệt độ giảm về 35,31°C, nằm trong vùng 34,5–35,5°C; sưởi vẫn tắt vì chưa giảm xuống dưới ngưỡng bật 34,5°C.*

## Bài tập mở rộng

1. Nhiều cảm biến DS18B20 trên cùng một dây (đọc theo địa chỉ ROM).
2. Thay ON/OFF bằng PID điều khiển PWM.
3. Vẽ đồ thị temp/setpoint trên Serial Plotter.

### Bài mở rộng 1 – Nhiều cảm biến DS18B20 trên cùng một dây

**Mô tả:** Hai DS18B20 dùng chung đường DQ tại GPIO14 và điện trở kéo lên 4,7 kΩ. Mỗi cảm biến được nhận diện bằng địa chỉ ROM riêng. Chương trình kiểm tra CRC, sắp xếp địa chỉ và đọc nhiệt độ theo ROM; T1 dùng điều khiển sưởi, T2 giám sát độc lập. LCD luân phiên hiển thị T1 và T2 mỗi 2 giây; Serial xuất đồng thời hai số đo và ROM tương ứng.

**Thực hiện:** Đặt T1 = 22°C, T2 khoảng 40°C và SP khoảng 28,8°C. Theo dõi danh sách cảm biến hợp lệ, đối chiếu số đo trên Serial với hai trang LCD.

**Kết quả:** Nhận đủ hai cảm biến hợp lệ: T1 có ROM `281111111111117E`, nhiệt độ 22,00°C; T2 có ROM `28222222222222DE`, nhiệt độ 40,69°C. Điểm đặt 28,78°C. Sưởi bật theo T1; nhiệt độ T2 lớn hơn SP không làm tắt sưởi vì T2 chỉ dùng giám sát.

**Điều chỉnh đã thực hiện khi mô phỏng:** Mức điều khiển relay trong bản mở rộng ban đầu bị ngược với LED tải. Đã đổi hằng số trong `src/main.cpp` của BMR1 và BMR3 thành:

```cpp
constexpr uint8_t RELAY_ON_LEVEL = HIGH, RELAY_OFF_LEVEL = LOW;
```

Đây là mức điều khiển được đối chiếu với sơ đồ đang dùng trong bài. Sau khi lưu, Build và chạy lại, LED tải khớp trạng thái BAT/TAT. Nếu dùng ZIP chuẩn bị trước buổi mô phỏng, cần áp dụng sửa đổi này vào cả hai dự án mở rộng.

![BMR1: LCD hiển thị cảm biến T1](img/KQ_BTMR1_1.png)

*Hình 4. LCD hiển thị T1 = 22,00°C, SP khoảng 28,8°C và trạng thái BAT. Serial nhận hai ROM hợp lệ, đồng thời ghi T1 = 22,00°C và T2 = 40,69°C. LED tải sáng.*

![BMR1: LCD luân phiên sang cảm biến T2](img/KQ_BTMR1_2.png)

*Hình 5. LCD chuyển sang T2 = 40,69°C; sưởi vẫn bật theo T1 = 22,00°C. Hai trang hiển thị cho thấy chương trình đọc riêng từng cảm biến trên cùng bus 1-Wire.*

### Bài mở rộng 2 – PID điều khiển PWM

**Mô tả:** Thay relay bằng LED vàng nối GPIO39 qua điện trở 220 Ω để biểu diễn công suất sưởi. PID dùng Kp = 35, Ki = 1,5 và Kd = 8; ngõ ra được giới hạn 0–255, điều khiển PWM LEDC 5 kHz, 8 bit. Chương trình cập nhật PID khi có số đo mới, giới hạn tích phân và hiển thị phần trăm công suất trên LCD/Serial.

**Thực hiện:** Giữ SP = 25,81°C. Thử nhiệt độ thấp 15°C, nhiệt độ cao 41,50°C, sau đó đưa về 24°C để quan sát mức công suất trung gian.

**Kết quả:** Ở 15°C, công suất đạt 100%; ở 41,50°C, công suất về 0%; tại 24°C, ảnh ghi nhận PWM = 46,6%. Ngõ ra có mức trung gian thay vì chỉ bật hoặc tắt.

**Nhận xét:** PWM phụ thuộc sai lệch nhiệt độ, tích phân và tốc độ thay đổi nhiệt độ, nên không cố định chỉ theo một số đo. LED mô phỏng không tự làm nóng DS18B20; nhiệt độ được điều chỉnh thủ công. Các ảnh xác nhận thay đổi ngõ ra PID, chưa đủ để đánh giá chất lượng điều khiển một hệ nhiệt khép kín.

![BMR2: công suất PWM tối đa](img/KQ_BTMR2_1.png)

*Hình 6. T = 15,00°C, SP = 25,81°C; PID xuất PWM = 100%, LED sáng mạnh.*

![BMR2: công suất PWM bằng không](img/KQ_BTMR2_2.png)

*Hình 7. T = 41,50°C lớn hơn SP = 25,81°C; ngõ ra PWM = 0%, LED tắt.*

![BMR2: công suất PWM trung gian](img/KQ_BTMR2_3.png)

*Hình 8. T = 24,00°C, SP = 25,81°C; LCD ghi PWM = 46,6%. Serial ghi các mức công suất trung gian thay đổi theo quá trình tính PID.*

### Bài mở rộng 3 – Đồ thị temp/setpoint trên Serial Plotter

**Mô tả:** Giữ điều khiển ON/OFF có trễ và xuất một dòng gồm hai trường `temp` và `setpoint`, cách nhau bằng tab, sau mỗi lần nhận số đo hợp lệ (khoảng 800 ms). Không chèn thông báo khác vào luồng dữ liệu đồ thị.

```text
temp:28.00    setpoint:25.81
```

**Thực hiện:** Build và chạy trong VS Code để kiểm tra dữ liệu Serial. Trong buổi thử, môi trường này chỉ hiện dữ liệu trong Terminal, nên chuyển sang Wokwi web để hiển thị đồ thị: chép `src/main.cpp` đã sửa mức relay vào `sketch.ino`, chép `diagram.json`, thêm OneWire, DallasTemperature và LiquidCrystal I2C bằng Library Manager rồi chạy mô phỏng.

Cấu hình trong `diagram.json`:

```json
"serialMonitor": {
  "display": "plotter",
  "newline": "lf"
}
```

**Kết quả:** Wokwi web hiển thị hai đường: `temp` màu xanh và `setpoint` màu cam. Ảnh cập nhật ghi T = 28,00°C và SP = 25,81°C; do T > SP + 0,5°C, LCD báo TAT và LED tải tắt. Nhãn trong tooltip giúp đối chiếu hai giá trị trên đồ thị với LCD.

![BMR3: hai đường nhiệt độ và điểm đặt trên Wokwi web](img/KQ_BTMR3.png)

*Hình 9. Serial Plotter hiển thị `temp = 28°C` và `setpoint = 25,81°C`. Đường xanh biểu diễn nhiệt độ, đường cam biểu diễn điểm đặt; trạng thái sưởi TAT trên LCD khớp LED tải tắt. Đây là ảnh BMR3 cập nhật lúc 13:44:28, thay cho ảnh thử trước đó.*