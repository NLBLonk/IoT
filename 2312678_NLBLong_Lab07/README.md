# Lab 07 – Buzzer – mini piano và giai điệu

*Phần 1 – GPIO & ngoại vi cơ bản* · Board: **ESP32-S3-DevKitC-1** (Wokwi + PlatformIO)

## Mục tiêu

Tạo nốt nhạc bằng `tone()/noTone()`, biểu diễn giai điệu bằng mảng tần số và thời lượng. Thực hành phát nhạc không chặn bằng `millis()`, chọn quãng tám bằng biến trở và ghi/phát lại chuỗi phím.

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| Buzzer thụ động | + / − | GPIO18 / GND |
| Nút DO | Một chân / chân đối diện | GPIO4 / GND (`INPUT_PULLUP`) |
| Nút MI | Một chân / chân đối diện | GPIO5 / GND (`INPUT_PULLUP`) |
| Nút SOL | Một chân / chân đối diện | GPIO6 / GND (`INPUT_PULLUP`) |
| Biến trở *(chỉ bài mở rộng 2)* | SIG / VCC / GND | GPIO1 (ADC1) / 3V3 / GND |

Mạch gốc và các bài mở rộng 1, 3 dùng chung ba nút và buzzer. Bài mở rộng 2 được bổ sung một biến trở trong `diagram.json`.

## Cách chạy

1. Mở riêng thư mục dự án cần chạy trong VS Code (đã cài PlatformIO IDE và Wokwi Simulator).
2. Chạy **PlatformIO: Build** hoặc `pio run`.
3. Nhấn `F1 → Wokwi: Start Simulator`; Wokwi đọc `wokwi.toml` và `diagram.json`.
4. Thử các nút trên sơ đồ, quan sát Serial Monitor ở **115200 baud** và nghe buzzer.

## Kiến thức chính

Buzzer thụ động phát nốt nhạc theo tần số: **DO4 = 262 Hz**, **MI4 = 330 Hz**, **SOL4 = 392 Hz**. Mỗi phần tử giai điệu gồm tần số và thời lượng, với `0` biểu thị nốt nghỉ. `millis()` cho phép lập lịch mà không chặn vòng lặp; đọc ADC của biến trở giúp chọn quãng tám.

## Thử nghiệm trên Wokwi

### Bài chính – Mini piano và Happy Birthday

**Thư mục:** `Lab07_buzzer_piano/`

- **Chức năng:** Nhấn DO, MI hoặc SOL để phát nốt tương ứng. Nhấn đồng thời **DO + SOL** để phát giai điệu *Happy Birthday* bằng hai mảng `MELODY[]` và `DUR[]`.
- **Kết quả trên Wokwi:** Các nút phát nốt được xác nhận qua Serial, tổ hợp **DO + SOL** hiển thị `Phat Happy Birthday...`. Người thực hiện đã xác nhận nghe được buzzer phát giai điệu. Code gốc dùng `delay()` khi phát nhạc và được **giữ nguyên**.

![Bài chính - phát Happy Birthday trên Wokwi](img/KQ.png)

*Hình 1. Mô phỏng bài chính: ba nút DO/MI/SOL, buzzer và Serial Monitor khi phát Happy Birthday.*

## Bài tập mở rộng

### 1. Viết lại `playMelody()` không chặn

**Thư mục:** `Lab07_BaiTapMoRong1/`

- **Yêu cầu:** Phát giai điệu bằng `millis()`, không dùng `delay()`.
- **Cách thực hiện:** Dùng máy trạng thái theo dõi nốt đang phát và khoảng nghỉ 40 ms giữa các nốt. Nhấn **DO + SOL** để bắt đầu, chỉ kích hoạt một lần cho mỗi lần giữ tổ hợp. Các nút đơn hoạt động lại sau khi phát xong.
- **Kết quả trên Wokwi:** Đã quan sát các dòng `Phat Happy Birthday...`, `Ket thuc Happy Birthday` và có thể kích hoạt phát lại. Chương trình dùng `millis()` để lập lịch phát các nốt và không dùng `delay()` trong phần phát giai điệu. Khi đang phát nhạc, chương trình ưu tiên giai điệu, chưa xử lý nốt bấm riêng lẻ; đây là thiết kế hiện tại, không có nghĩa `loop()` bị chặn.

![Bài mở rộng 1 - phát Happy Birthday bằng millis](img/KQ_BTMR1.png)

*Hình 2. Bài mở rộng 1: Serial Monitor ghi nhận phát và kết thúc giai điệu.*

### 2. Thêm biến trở để chuyển quãng tám

**Thư mục:** `Lab07_BaiTapMoRong2/`

- **Yêu cầu:** Dùng biến trở chọn quãng tám của các nốt nhạc.
- **Cách thực hiện:** Bổ sung biến trở có chân SIG nối **GPIO1 (ADC1)**, cấp nguồn 3V3/GND. Chia ADC 12 bit thành ba vùng: **0–1364 → quãng 3**, **1365–2729 → quãng 4**, **2730–4095 → quãng 5**. Ba nút piano và giai điệu Happy Birthday đều dùng quãng tám được chọn trước lúc phát.
- **Kết quả trên Wokwi:** Biến trở đã chuyển được giữa quãng tám 3, 4 và 5; Serial ghi nhận các nốt **DO3 = 131 Hz**, **MI3 = 165 Hz**, **SOL3 = 196 Hz**, **DO5 = 523 Hz**, **MI5 = 659 Hz**, **SOL5 = 784 Hz**. Bài này giữ cách phát Happy Birthday bằng `delay()` của code gốc vì yêu cầu chỉ thay đổi quãng tám.

![Bài mở rộng 2 - quãng tám thấp](img/KQ_BTMR2_1.png)

*Hình 3. Bài mở rộng 2: thay đổi biến trở và kiểm tra tần số các nốt ở quãng tám thấp.*

![Bài mở rộng 2 - quãng tám cao](img/KQ_BTMR2_2.png)

*Hình 4. Bài mở rộng 2: Serial Monitor xác nhận chuyển quãng tám và tần số nốt ở quãng tám 5.*

### 3. Ghi lại chuỗi phím và phát lại

**Thư mục:** `Lab07_BaiTapMoRong3/`

- **Yêu cầu:** Ghi lại các nốt đã nhấn, sau đó phát lại.
- **Cách thực hiện:** Mỗi lần nhấn/thả nút đơn sẽ lưu **tên nốt, thời gian giữ và khoảng nghỉ** vào mảng RAM (tối đa **32 nốt**); chống dội 40 ms. Nhấn đồng thời **DO + MI** để phát lại bằng `millis()`. Tổ hợp **DO + SOL** vẫn dùng để phát Happy Birthday.
- **Kết quả trên Wokwi:** Đã ghi đủ **5 nốt** theo thứ tự **DO → MI → SOL → DO → SOL**, mỗi nốt có thời lượng riêng trong Serial. Tổ hợp **DO + MI** kích hoạt thông báo `Phat lai 5 not da ghi...`. Ảnh tĩnh chưa chứng minh thời điểm kết thúc hoặc chất lượng âm thanh của toàn chuỗi phát lại. Dữ liệu được lưu trong RAM nên sẽ mất khi khởi động lại ESP32.

![Bài mở rộng 3 - ghi và phát lại 5 nốt](img/KQ_BTMR3.png)

*Hình 5. Bài mở rộng 3: Serial ghi nhận 5 nốt và trạng thái bắt đầu phát lại.*

