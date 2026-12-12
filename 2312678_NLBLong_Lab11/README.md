# Lab 11 – Menu LCD 3 nút + lưu cấu hình Preferences

*Phần 2 – Hiển thị (LCD, OLED, LED matrix, TFT)* · Board: **ESP32-S3-DevKitC-1** (Wokwi + PlatformIO)

## Mục tiêu

Xây dựng menu trên LCD1602 để điều chỉnh chế độ LED, tốc độ nháy và độ sáng; lưu cấu hình bền vững vào NVS bằng `Preferences`. Thực hành khôi phục mặc định, tăng nhanh khi giữ nút và tự tắt đèn nền LCD.

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| LCD1602 I2C (`0x27`) | SDA / SCL | GPIO41 / GPIO40 |
| LED đỏ (`led1`) | Anode (qua điện trở 220Ω) / Cathode | GPIO17 / GND |
| Nút MENU | 1 / 2 | GPIO4 / GND (`INPUT_PULLUP`) |
| Nút CHANGE | 1 / 2 | GPIO5 / GND (`INPUT_PULLUP`) |
| Nút SAVE | 1 / 2 | GPIO6 / GND (`INPUT_PULLUP`) |

LCD: VCC → `3V3`, GND → `GND`. Cả bốn project dùng chung sơ đồ gốc, **không cần thêm linh kiện**.

## Thư viện

- `marcoschwartz/LiquidCrystal_I2C@^1.1.4` (cài tự động theo `platformio.ini`).
- `Preferences` và `Wire` thuộc framework Arduino-ESP32.

## Cách chạy

1. Mở **từng thư mục project** bằng VS Code có PlatformIO IDE và Wokwi Simulator.
2. Chạy `PlatformIO: Build` (hoặc `pio run`) để biên dịch firmware.
3. Nhấn `F1 → Wokwi: Start Simulator` để chạy theo `wokwi.toml` và `diagram.json`.
4. Quan sát LCD, đèn LED và Serial Monitor ở `115200` baud; thử MENU, CHANGE, SAVE.

## Kiến thức chính

- LCD1602 giao tiếp I2C tại `0x27`; ESP32-S3 dùng `Wire.begin(41, 40)`.
- `Preferences` đọc/ghi khóa–giá trị trong NVS: `begin()`, `get...()`, `put...()`, `clear()` và `end()`.
- PWM LEDC điều chỉnh độ sáng; `millis()` cho phép xử lý nút và nháy LED mà không chặn chương trình.
- Cấu hình mặc định: **NHAY**, khoảng đổi trạng thái **500 ms**, độ sáng **80%**.

## Thử nghiệm trên Wokwi

### Bài chính – Menu LCD và lưu cấu hình

**Project:** `Lab11_lcd_menu_preferences/`

- **MENU (GPIO4):** Chuyển giữa ba mục `Che do`, `Toc do nhay` và `Do sang`.
- **CHANGE (GPIO5):** Điều chỉnh chế độ LED (`TAT`, `BAT`, `NHAY`), tốc độ nháy và độ sáng.
- **SAVE (GPIO6):** Lưu cấu hình vào NVS bằng `Preferences`. Dấu `*` trên LCD báo giá trị chưa lưu.
- **Kết quả thực hiện:** LCD hiển thị và chuyển menu đúng; thay đổi được chế độ `NHAY`, tốc độ `500 ms`, độ sáng từ `80%` xuống `50%`. Khi nhấn SAVE, LCD hiện `DA LUU` và Serial báo `Da luu cau hinh vao NVS`. Người thực hiện cũng đã xác nhận cấu hình được khôi phục sau khi khởi động lại.

**Hình ảnh kết quả:**

![Bài chính – Menu chế độ LED](img/KQ1.png)

*Hình 1. Menu chọn chế độ LED NHAY trên LCD1602.*

![Bài chính – Menu tốc độ nháy](img/KQ2.png)

*Hình 2. Mục tốc độ nháy hiển thị 500 ms.*

![Bài chính – Điều chỉnh độ sáng ban đầu](img/KQ3.png)

*Hình 3. Mục độ sáng hiển thị 80%.*

![Bài chính – Đổi độ sáng xuống 50 phần trăm](img/KQ4.png)

*Hình 4. Điều chỉnh độ sáng còn 50%, đánh dấu cấu hình chưa lưu.*

![Bài chính – Lưu cấu hình vào NVS](img/KQ5.png)

*Hình 5. Màn hình hiển thị DA LUU và Serial xác nhận đã lưu NVS.*

## Bài tập mở rộng

### 1. Thêm mục “Khôi phục mặc định” (`prefs.clear()`)

**Project:** `Lab11_BaiTapMoRong1/`

- **Yêu cầu:** Bổ sung lựa chọn khôi phục cấu hình ban đầu trong menu LCD.
- **Thực hiện:** Dùng MENU đến `Khoi phuc goc`, nhấn CHANGE để gọi `prefs.clear()` và đặt lại chế độ `NHAY`, tốc độ `500 ms`, độ sáng `80%`.
- **Kết quả:** Đã thay đổi độ sáng xuống `50%` và nhấn SAVE; màn hình hiển thị `DA KHOI PHUC`, Serial xuất hiện `Da khoi phuc mac dinh va xoa NVS`.

**Hình ảnh kết quả:**

![Mở rộng 1 – Cấu hình đã thay đổi và lưu](img/KQ_BTMR1_1.png)

*Hình 6. Điều chỉnh độ sáng còn 50% và lưu cấu hình.*

![Mở rộng 1 – Chọn khôi phục gốc](img/KQ_BTMR1_2.png)

*Hình 7. Chọn mục Khoi phuc goc và chuẩn bị nhấn CHANGE.*

![Mở rộng 1 – Đã khôi phục mặc định](img/KQ_BTMR1_3.png)

*Hình 8. LCD thông báo DA KHOI PHUC; Serial xác nhận xóa NVS.*

### 2. Nhấn giữ CHANGE để tăng nhanh

**Project:** `Lab11_BaiTapMoRong2/`

- **Yêu cầu:** Tự động tăng giá trị liên tục khi giữ nút CHANGE.
- **Thực hiện:** Nhấn ngắn CHANGE thay đổi một bước; giữ từ `600 ms` chương trình tự lặp mỗi `120 ms`, có chống dội nút `40 ms` và sử dụng `millis()`.
- **Kết quả:** Khi giữ CHANGE tại mục tốc độ nháy, LCD thay đổi từ `500 ms` lên `1200 ms` mà không phải nhấn nhiều lần. Thả nút để dừng tăng.

**Hình ảnh kết quả:**

![Mở rộng 2 – Trước khi nhấn giữ](img/KQ_BTMR2_1.png)

*Hình 9. Giá trị tốc độ nháy ban đầu 500 ms.*

![Mở rộng 2 – Sau khi nhấn giữ](img/KQ_BTMR2_2.png)

*Hình 10. Tốc độ nháy tăng lên 1200 ms sau khi giữ CHANGE.*

### 3. Tự tắt đèn nền LCD sau 15 giây không thao tác

**Project:** `Lab11_BaiTapMoRong3/`

- **Yêu cầu:** Tắt đèn nền LCD sau 15 giây không thao tác, nhấn nút để bật lại.
- **Thực hiện:** Theo dõi hoạt động của MENU, CHANGE và SAVE bằng `millis()`. Sau `15.000 ms` không thao tác, gọi `lcd.noBacklight()`; khi có thao tác mới, gọi `lcd.backlight()`.
- **Kết quả:** LCD sáng khi bắt đầu, tắt đèn nền sau khoảng 15 giây mà vẫn giữ nội dung, rồi sáng trở lại khi nhấn nút. Serial ghi nhận `LCD: tat den nen sau 15 giay` và `Da bat lai den nen LCD`.

**Hình ảnh kết quả:**

![Mở rộng 3 – LCD sáng ban đầu](img/KQ_BTMR3_1.png)

*Hình 11. LCD sáng trước khi tự tắt đèn nền.*

![Mở rộng 3 – LCD tự tắt đèn nền](img/KQ_BTMR3_2.png)

*Hình 12. LCD tắt đèn nền khi không thao tác đủ 15 giây.*

![Mở rộng 3 – LCD sáng lại](img/KQ_BTMR3_3.png)

*Hình 13. Đèn nền LCD bật lại sau khi người dùng nhấn nút.*
