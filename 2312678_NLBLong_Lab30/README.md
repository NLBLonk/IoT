# Lab 30 – Joystick + OLED – trò chơi ăn mồi

## Mục tiêu

Đọc 2 trục analog, chuẩn hoá có vùng chết (dead zone), xây dựng vòng lặp trò chơi.

**Board sử dụng:** ESP32-S3-DevKitC-1.

## Linh kiện và sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
| --- | --- | --- |
| OLED SSD1306 128x64 (0x3C) | SDA / SCL | GPIO41 / GPIO40 |
| Joystick | VERT / HORZ / SEL | GPIO1 / GPIO2 / GPIO4 |
| Buzzer | + / − | GPIO18 / GND |

*Nguồn: VCC → 3V3, GND → GND (đã nối sẵn trong diagram.json).*

## Thư viện

- `adafruit/Adafruit SSD1306@^2.5.13`
- `adafruit/Adafruit GFX Library@^1.12.1`

## Cách chạy

1. Mở thư mục của bài cần chạy bằng VS Code, chạy **PlatformIO: Build**.
2. Để joystick ở giữa khi khởi động, nhấn **F1 → Wokwi: Start Simulator**.
3. Kéo joystick theo các hướng để điều khiển. Nhấn giữa joystick để sử dụng nút **SEL**. Xem Serial Monitor ở tốc độ **115200 baud**.

## Kiến thức chính

Joystick là 2 biến trở + 1 nút. Đo tâm khi khởi động để bù lệch; vùng chết ±8% loại rung nhỏ quanh tâm.

## Thử nghiệm trên Wokwi

Kéo joystick để di chuyển ô vuông, ăn chấm tròn; hết 30 s nhấn joystick để chơi lại.

### Bài gốc – Trò chơi ăn mồi

**Thư mục:** `Lab30_joystick_oled_game/`

- **Mô tả:** Hai trục joystick điều khiển ô vuông trên OLED để ăn các chấm tròn. Mỗi mồi tăng một điểm, chương trình gọi âm báo qua buzzer. OLED hiển thị điểm và thời gian còn lại. Ván chơi kéo dài 30 giây; hết giờ hiện `GAME OVER`, nhấn SEL để chơi lại.
- **Kết quả:** Mô phỏng hiển thị ô vuông và mồi trên OLED. Serial báo `Het gio! Diem: 7`, ghi nhận lượt chơi kết thúc với 7 điểm.
- **Ghi nhận khi chạy:** Terminal còn báo `LEDC is not initialized` ở bài gốc và hai bài mở rộng đầu; phần âm thanh buzzer chưa được xác nhận đầy đủ.

**Hình ảnh kết quả:**

![Kết quả mô phỏng trò chơi ăn mồi](img/KQ.png)

*Hình 1. Trò chơi ăn mồi trên OLED và Serial báo kết quả 7 điểm của lượt đã kết thúc.*

## Bài tập mở rộng

### 1. Lưu điểm cao nhất vào Preferences.

**Thư mục:** `Lab30_BaiTapMoRong1/`

- **Mô tả:** Bổ sung Preferences để đọc điểm cao nhất từ NVS khi khởi động. Khi hết ván, chỉ ghi lại nếu điểm mới vượt kỷ lục. OLED hiển thị `S` là điểm hiện tại và `H` là điểm cao nhất. Nhấn SEL để bắt đầu lượt mới.
- **Kết quả:** Ba lượt chơi lần lượt đạt 30, 34 và 26 điểm. Kỷ lục được cập nhật từ 30 lên 34, Serial báo `Da luu ky luc moi.` khi vượt kỷ lục. Ở lượt đạt 26 điểm, `H` vẫn giữ 34, khớp với thông tin trên Serial.

**Hình ảnh kết quả:**

![Lượt chơi đạt 30 điểm và lưu kỷ lục](img/KQ_BTMR1_1.png)

*Hình 2. Lượt đầu đạt 30 điểm, OLED hiển thị S:30 và H:30.*

![Cập nhật kỷ lục lên 34 điểm](img/KQ_BTMR1_2.png)

*Hình 3. Lượt tiếp theo đạt 34 điểm và chương trình báo lưu kỷ lục mới.*

![Giữ kỷ lục 34 khi lượt sau đạt 26 điểm](img/KQ_BTMR1_3.png)

*Hình 4. Điểm lượt chơi là 26, thấp hơn kỷ lục nên H vẫn bằng 34.*

### 2. Viết game rắn săn mồi (Snake).

**Thư mục:** `Lab30_BaiTapMoRong2/`

- **Mô tả:** Joystick đổi hướng di chuyển của rắn trên bàn 32×12 ô. Rắn ban đầu dài 3 ô, tự tiến theo hướng hiện tại và không được quay ngược 180° trực tiếp. Mỗi mồi tăng một điểm và một ô chiều dài. Đụng tường hoặc thân sẽ hiện `GAME OVER`; nhấn SEL để chơi lại. Bài Snake không giới hạn thời gian 30 giây.
- **Kết quả:** Ảnh kết thúc lượt chơi hiển thị `S:37 Len:40`, khớp Serial `THUA | Diem: 37 | Do dai: 40`. Ảnh ở lượt chơi tiếp theo hiển thị rắn, mồi và `S:7 Len:10`. Cả hai kết quả đều đúng quan hệ chiều dài bằng số điểm cộng 3 ô ban đầu.

**Hình ảnh kết quả:**

![Game Snake kết thúc với 37 điểm và chiều dài 40](img/KQ_BTMR2_1.png)

*Hình 5. Màn hình GAME OVER và kết quả 37 điểm, chiều dài 40 ô.*

![Game Snake đang chơi với 7 điểm và chiều dài 10](img/KQ_BTMR2_2.png)

*Hình 6. Lượt chơi mới có 7 điểm, rắn dài 10 ô và mồi xuất hiện trên OLED.*

### 3. Điều khiển servo pan-tilt bằng joystick.

**Thư mục:** `Lab30_BaiTapMoRong3/`

- **Mô tả:** Thêm hai servo vào `diagram.json`: PAN nối GPIO16, TILT nối GPIO17; nguồn servo nối 5V và GND chung với ESP32. Trục ngang thay đổi góc PAN, trục dọc thay đổi góc TILT. Giữ joystick để quay dần, thả về tâm để giữ góc hiện tại. Góc được giới hạn 0–180°, nhấn SEL đưa cả hai về 90°. OLED hiển thị hai góc đặt; servo được điều khiển bằng PWM LEDC 50 Hz.
- **Kết quả:** Ảnh đầu cho thấy hai tay servo ở các vị trí khác nhau, tương ứng với hai góc đặt khác nhau trên OLED. Sau khi nhấn SEL, màn hình hiển thị `PAN:90` và `TILT:90`, hai servo trở về vị trí giữa.

**Hình ảnh kết quả:**

![Hai servo ở các góc khác nhau sau khi điều khiển bằng joystick](img/KQ_BTMR3_1.png)

*Hình 7. Điều khiển PAN và TILT đến các vị trí khác nhau bằng joystick.*

![Hai servo trở về 90 độ sau khi nhấn SEL](img/KQ_BTMR3_2.png)

*Hình 8. Nhấn SEL đưa hai góc đặt PAN và TILT về 90°.*
