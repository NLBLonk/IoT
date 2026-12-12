# Lab 48 – CAPSTONE – Nhà thông minh (Web + WebSocket + MQTT)

*Phần 4 – Web, WebSocket, MQTT (phát triển từ project mẫu)* · Board: **ESP32-S3-DevKitC-1** (Wokwi + PlatformIO)

## Mục tiêu

Tích hợp toàn bộ kiến thức: nhiều cảm biến, luật tự động AUTO/MANUAL, điều khiển cục bộ (WebSocket) và từ xa (MQTT) với cùng một định dạng lệnh, lưu ngưỡng vào NVS, ưu tiên an toàn.

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| LCD1602 I2C (0x27) | SDA / SCL | GPIO41 / GPIO40 |
| DHT22 | SDA (DATA) | GPIO14 |
| Cảm biến ánh sáng (LDR) | AO | GPIO2 (ADC1) |
| Cảm biến khí MQ-2 | AOUT | GPIO9 |
| PIR | OUT | GPIO13 |
| LED white (light1) | Anode (qua R 220Ω) | GPIO17 |
| Relay module | IN | GPIO39 (tải mô phỏng = LED vàng) |
| Servo | PWM | GPIO38 (LEDC 50 Hz) |
| Buzzer | + / - | GPIO18 / GND |
| Nút nhấn MODE | 1 / 2 | GPIO4 / GND (INPUT_PULLUP) |

Nguồn: VCC → `3V3`, GND → `GND` (đã nối sẵn trong `diagram.json`).

## Thư viện (tự cài qua `lib_deps`)

- `marcoschwartz/LiquidCrystal_I2C@^1.1.4`
- `adafruit/DHT sensor library@^1.4.6`
- `adafruit/Adafruit Unified Sensor@^1.1.15`
- `bblanchon/ArduinoJson@^7.2.1`
- `links2004/WebSockets@^2.6.1`
- `knolleary/PubSubClient@^2.8`

## Cách chạy

1. Mở thư mục lab này bằng VS Code (đã cài PlatformIO IDE và Wokwi Simulator).
2. `PlatformIO: Build` (hoặc `pio run`).
3. `F1 → Wokwi: Start Simulator` – Wokwi đọc `wokwi.toml` và `diagram.json`.
4. Mở trình duyệt `http://localhost:8180` (Wokwi chuyển tiếp tới cổng 80 của ESP32).
5. Mở trình duyệt `http://localhost:8181` (Wokwi chuyển tiếp tới cổng 81 của ESP32).
6. Điều khiển từ xa: mở `web/home_mqtt.html`.

## Kiến thức chính

Kiến trúc: đọc cảm biến → tự động hoá → điều khiển ngõ ra → phát trạng thái (WS + MQTT) khi có thay đổi. Rò rỉ gas luôn ưu tiên (mở cửa, bật quạt, còi) bất kể chế độ.

## Thử nghiệm trên Wokwi

AUTO: hạ lux < 50 và kích PIR → đèn sáng 30 s; tăng nhiệt > 30 °C → quạt; tăng gas → báo động. Điều khiển tay qua web `localhost:8180` hoặc `web/home_mqtt.html`.

## Ghi chú

Broker công cộng `broker.hivemq.com` không bảo mật, ai cũng đọc được: **bắt buộc đổi `STUDENT_ID`** (ví dụ MSSV) và không gửi dữ liệu nhạy cảm. Trên Wokwi, ESP32 ra Internet qua Wokwi-GUEST nên kết nối broker trực tiếp được.

## Bài tập mở rộng

1. Thêm lịch hẹn giờ (NTP) cho đèn/quạt.
2. Gắn khoá cửa keypad (Lab 33).
3. Viết báo cáo: sơ đồ khối, sơ đồ trạng thái, bảng topic MQTT, kịch bản kiểm thử.


> **Cập nhật:** Xem `../README.md` để biết pin keypad, cách kiểm thử, JSON lệnh, cấu hình riêng và trạng thái kiểm chứng.
