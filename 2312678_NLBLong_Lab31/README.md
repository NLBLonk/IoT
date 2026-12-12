# Lab 31 – Rotary encoder – menu chỉnh thông số

## Mục tiêu

Giải mã encoder quay bằng ngắt, xây dựng menu chọn–chỉnh giá trị.

**Board sử dụng:** ESP32-S3-DevKitC-1.

## Linh kiện và sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
| --- | --- | --- |
| LCD1602 I2C (0x27) | SDA / SCL | GPIO41 / GPIO40 |
| Rotary encoder KY-040 | CLK / DT / SW | GPIO4 / GPIO5 / GPIO6 |
| LED red (led1) | Anode (qua R 220Ω) | GPIO17 |
| Buzzer | + / − | GPIO18 / GND |

*Nguồn: VCC → 3V3, GND → GND (đã nối sẵn trong diagram.json).*

## Thư viện

- `marcoschwartz/LiquidCrystal_I2C@^1.1.4`

## Cách chạy

1. Mở thư mục của bài cần chạy bằng VS Code, chạy **PlatformIO: Build**.
2. Nhấn **F1 → Wokwi: Start Simulator**.
3. Xoay encoder để chọn mục, nhấn núm để vào chỉnh, xoay để thay đổi giá trị rồi nhấn lần nữa để thoát. Theo dõi Serial Monitor ở tốc độ **115200 baud**.

## Kiến thức chính

Encoder tạo 2 tín hiệu lệch pha (CLK, DT). Tại cạnh xuống CLK: DT = HIGH ⇒ quay thuận, DT = LOW ⇒ quay ngược.

## Thử nghiệm trên Wokwi

Xoay encoder chọn mục, nhấn để vào chỉnh (dấu \*), xoay đổi giá trị; bật “Bip” để nghe buzzer theo tần số.

### Bài gốc – Menu chỉnh thông số

**Thư mục:** `Lab31_rotary_encoder_menu/`

- **Mô tả:** Menu gồm độ sáng LED 0–100% với bước 5%, tần số còi 200–4000 Hz với bước 100 Hz và Bip 0/1 để tắt hoặc bật còi. Dấu `>` thể hiện chế độ chọn mục, dấu `*` thể hiện chế độ chỉnh. Giá trị thay đổi được áp dụng lên ngõ ra và in trên Serial.
- **Kết quả:** Serial ghi độ sáng LED tăng từ 55% lên 60%, tần số còi giảm 900 → 800 → 700 Hz và Bip được đặt bằng 1. LCD hiển thị mục Bip với giá trị 1, LED sáng và buzzer có biểu tượng phát âm trong mô phỏng.

**Hình ảnh kết quả:**

![Menu bài gốc và các thông số trên Serial](img/KQ.png)

*Hình 1. Điều chỉnh độ sáng, tần số còi và bật Bip bằng encoder.*

## Bài tập mở rộng

### 1. Tăng bước nhảy khi xoay nhanh (acceleration).

**Thư mục:** `Lab31_BaiTapMoRong1/`

- **Mô tả:** Đo thời gian giữa các nấc xoay cùng chiều để chọn hệ số tăng bước. Khi đang chỉnh, xoay chậm dùng x1, khoảng cách dưới 150 ms dùng x2, dưới 50 ms dùng x5. Nấc đầu khi vào chỉnh hoặc đổi chiều dùng x1. LCD hiển thị hệ số; thao tác chọn mục vẫn theo từng nấc.
- **Kết quả:** Ảnh chỉnh độ sáng hiển thị 60% và x5; Serial có bước 65 → 90 và 85 → 60, tương ứng 25%. Ảnh chỉnh tần số hiển thị 2700 Hz và x2; Serial có bước 2500 → 2700 Hz, tương ứng 200 Hz.

**Hình ảnh kết quả:**

![Điều chỉnh độ sáng LED với hệ số x5](img/KQ_BTMR1_1.png)

*Hình 2. Hệ số x5 làm bước độ sáng tăng từ 5% lên 25%.*

![Điều chỉnh tần số còi với hệ số x2](img/KQ_BTMR1_2.png)

*Hình 3. Hệ số x2 làm bước tần số tăng từ 100 Hz lên 200 Hz.*

### 2. Lưu menu vào Preferences.

**Thư mục:** `Lab31_BaiTapMoRong2/`

- **Mô tả:** Lưu ba thông số độ sáng, tần số và Bip vào NVS bằng Preferences. Chương trình chỉ ghi khi nhấn thoát chỉnh và có thay đổi so với lần lưu trước. Khi khởi động, chương trình đọc và kiểm tra bản ghi trước khi áp dụng; nếu chưa có dữ liệu thì dùng giá trị mặc định.
- **Kết quả:** Serial ghi độ sáng LED đạt 75%, tần số còi 1500 Hz và Bip bằng 1, kèm thông báo `Da luu menu.` sau khi thoát chỉnh. LCD hiển thị giá trị tương ứng của mục đang chọn. Dòng `settings NOT_FOUND` xuất hiện trước lần lưu đầu tiên khi chưa có bản ghi; sau đó chương trình báo lưu thành công. Chưa kiểm tra khôi phục sau reset.

**Hình ảnh kết quả:**

![Menu đã chỉnh đủ ba thông số và báo lưu](img/KQ_BTMR2_1.png)

*Hình 4. Serial ghi các thông số 75%, 1500 Hz, Bip = 1 và thông báo lưu menu.*

![LCD hiển thị tần số còi 1500 Hz sau khi lưu](img/KQ_BTMR2_2.png)

*Hình 5. Mục tần số còi hiển thị 1500 Hz, Serial báo lưu sau khi thoát chỉnh.*

![LCD hiển thị Bip bằng 1 và thông báo lưu menu](img/KQ_BTMR2_3.png)

*Hình 6. Bật Bip = 1 và ghi lại bộ thông số bằng Preferences.*

### 3. Dùng encoder điều khiển servo (Lab 32).

**Thư mục:** `Lab31_BaiTapMoRong3/`

- **Mô tả:** Thêm servo vào `diagram.json`, nối PWM tới GPIO16, V+ tới 5V và GND chung với ESP32. Menu có thêm mục thứ tư `Goc servo`, góc ban đầu 90°, bước chỉnh 5° và giới hạn 0–180°. Nhấn encoder để vào chỉnh, xoay đổi góc rồi nhấn để thoát. Servo dùng PWM LEDC 50 Hz; LCD và Serial hiển thị góc đặt.
- **Kết quả:** Ở ảnh đầu, LCD hiển thị góc 125° tại mục [4/4], khớp Serial `Goc servo = 125`. Sau khi xoay ngược, LCD và Serial cùng hiển thị 45°. Tay servo ở hai vị trí khác nhau, phù hợp với thay đổi góc điều khiển.

**Hình ảnh kết quả:**

![Encoder đặt góc servo 125 độ](img/KQ_BTMR3_1.png)

*Hình 7. LCD và Serial hiển thị góc đặt 125°, tay servo quay khỏi vị trí giữa.*

![Encoder đặt góc servo 45 độ](img/KQ_BTMR3_2.png)

*Hình 8. Xoay encoder giảm góc đặt về 45°, tay servo đổi sang vị trí khác.*
