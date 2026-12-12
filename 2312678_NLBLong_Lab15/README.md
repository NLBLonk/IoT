# Lab 15 – Đồng hồ bấm giờ trên LED 7 đoạn TM1637

*Phần 2 – Hiển thị (LCD, OLED, LED matrix, TFT)* · Board: **ESP32-S3-DevKitC-1** (Wokwi + PlatformIO)

## Mục tiêu

Điều khiển module LED 7 đoạn TM1637 4 số, thực hành nhấn ngắn/nhấn giữ, tính thời gian bằng `millis()`. Mở rộng thêm hẹn giờ đếm ngược, bộ nhớ 5 lần đo (lap) và điều chỉnh độ sáng qua biến trở.

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| TM1637 4 số | CLK / DIO | GPIO6 / GPIO7 |
| TM1637 4 số | VCC / GND | 3V3 / GND |
| Buzzer | + / − | GPIO18 / GND |
| Nút START | 1 / 2 | GPIO4 / GND (`INPUT_PULLUP`) |
| Nút RESET | 1 / 2 | GPIO5 / GND (`INPUT_PULLUP`) |
| Biến trở (chỉ mở rộng 3) | SIG / VCC / GND | GPIO1 (ADC1) / 3V3 / GND |

Ba bài đầu dùng nguyên mạch của giáo viên; chỉ bài mở rộng 3 thêm biến trở vào `diagram.json` riêng.

## Thư viện

- `https://github.com/avishorp/TM1637.git` (đã khai báo trong `platformio.ini`).

## Cách chạy

1. Mở **một trong bốn thư mục project** bằng VS Code có PlatformIO IDE và Wokwi Simulator.
2. Chạy `PlatformIO: Build` hoặc `pio run` để tạo firmware.
3. Nhấn `F1 → Wokwi: Start Simulator` để khởi chạy từ `wokwi.toml` và `diagram.json`.
4. Quan sát màn hình 7 đoạn, buzzer và Terminal/Serial Monitor (`115200`). Chạy riêng từng project khi thử nghiệm.

## Kiến thức chính

TM1637 sử dụng giao tiếp 2 dây CLK/DIO, không phải I2C có địa chỉ. Hàm `showNumberDecEx(value, dots, leadingZero)` dùng bit `0x40` để hiển thị dấu `:`. `millis()` dùng để cộng dồn thời gian chạy và xử lý sự kiện không chặn; hàm `setBrightness(level)` nhận mức từ 0 (mờ nhất) đến 7 (sáng nhất).

## Thử nghiệm trên Wokwi

### Bài chính – Đồng hồ bấm giờ

**Thư mục:** `Lab15_tm1637_stopwatch/`

- **Yêu cầu:** Nhấn START để chạy/tạm dừng, nhấn RESET để đưa đồng hồ về 0; giữ RESET khoảng 1 giây để chuyển kiểu hiển thị `mm:ss` và `ss.cc` (giây và phần trăm giây).
- **Cách thực hiện:** Mã nguồn, sơ đồ kết nối và cấu hình của giáo viên **được giữ nguyên**, chỉ đưa README ra thư mục tổng.
- **Kết quả mong đợi:** LED 7 đoạn hiển thị thời gian tăng; dấu `:` nhấp nháy trong lúc chạy. START/STOP có âm báo ngắn.
- **Kết quả trên Wokwi:** START/STOP ghi nhận thời gian dừng tại `1.88 s`; RESET đưa bộ đếm về 0 và giữ RESET chuyển sang `Che do 1`.

![Bài chính – START và STOP đồng hồ](img/KQ1.png)

*Hình 1. Bấm giờ và tạm dừng bằng START.*

![Bài chính – RESET đồng hồ](img/KQ2.png)

*Hình 2. Nhấn RESET đưa đồng hồ về 0.*

![Bài chính – Chuyển chế độ bằng giữ RESET](img/KQ3.png)

*Hình 3. Giữ RESET để đổi kiểu hiển thị, Serial ghi nhận `Che do 1`.*

## Bài tập mở rộng

### 1. Thêm chế độ hẹn giờ đếm ngược, hết giờ kêu buzzer

**Thư mục:** `Lab15_BaiTapMoRong1/`

- **Yêu cầu:** Ngoài bấm giờ, có thể chọn chế độ TIMER đếm ngược, khi về `00:00` phát buzzer một lần.
- **Cách thực hiện:** Khi đồng hồ đang dừng, **giữ START từ 1 giây**, rồi thả để chuyển giữa `STOPWATCH` và `TIMER`. TIMER mặc định 30 giây. Nhấn **RESET ngắn khi TIMER đang dừng** để cộng mỗi lần 10 giây (tối đa 10 phút rồi quay về 10 giây). Nhấn START ngắn để chạy/tạm dừng. Nhấn RESET ngắn khi TIMER đang chạy để dừng và đặt lại thời gian cài. Giữ RESET từ 1 giây để chuyển kiểu hiển thị.
- **Kết quả mong đợi:** TIMER giảm đều theo thời gian thực, dừng tại 0, Serial báo `HET GIO!`, buzzer phát âm 1800 Hz trong 600 ms và không lặp lại âm báo khi ở 0. Tất cả xử lý chính dùng `millis()`.
- **Kết quả trên Wokwi:** Đã chuyển sang TIMER 30 giây, khởi động đếm ngược và quan sát Serial báo `HET GIO! Buzzer bao.` khi hết giờ.

![Mở rộng 1 – TIMER đếm ngược và báo hết giờ](img/KQ_BTMR1.png)

*Hình 4. Chức năng đếm ngược và kích hoạt âm báo khi hết giờ.*

### 2. Lưu 5 lần đo gần nhất (lap) và in ra Serial

**Thư mục:** `Lab15_BaiTapMoRong2/`

- **Yêu cầu:** Ghi tối đa năm lần đo gần nhất và hiển thị danh sách trên Serial Monitor.
- **Cách thực hiện:** Nhấn START để chạy đồng hồ. Trong Terminal Wokwi, nhập **`L` rồi Enter** để ghi lap; nhập **`P`** để in lại danh sách, hoặc **`C`** để xóa lịch sử. Chương trình dùng mảng vòng 5 phần tử; từ lần thứ sáu sẽ thay bản ghi cũ nhất. Mỗi lap in thời gian tính từ khi bắt đầu và thời gian của đoạn vừa đo. Các nút START, RESET và nhấn giữ RESET vẫn có chức năng gốc.
- **Kết quả mong đợi:** Sau khi bấm `L` sáu lần, Serial chỉ còn hiển thị năm lap gần nhất theo thứ tự thời gian. Danh sách lưu trong RAM, **không giữ qua reset board**. Khi RESET đồng hồ, lịch sử vẫn được lưu để xem lại bằng `P`.
- **Kết quả trên Wokwi:** Sau khi ghi 6 LAP, Serial hiển thị 5 lần gần nhất, từ LAP #2 đến LAP #6, kèm thời gian mốc và thời gian từng đoạn.

![Mở rộng 2 – Danh sách 5 LAP gần nhất](img/KQ_BTMR2.png)

*Hình 5. Bộ nhớ vòng chỉ giữ 5 LAP gần nhất.*

### 3. Điều chỉnh độ sáng bằng biến trở

**Thư mục:** `Lab15_BaiTapMoRong3/`

- **Yêu cầu:** Xoay biến trở để thay đổi độ sáng màn hình TM1637.
- **Cách thực hiện:** Bổ sung biến trở tại GPIO1 (ADC1) vào `diagram.json`. Đọc ADC độ phân giải 12 bit (`0–4095`) mỗi 100 ms, quy đổi sang tám mức độ sáng `0–7` và gọi `disp.setBrightness()` khi mức thay đổi. Chức năng START/STOP, RESET và đổi kiểu hiển thị vẫn giữ nguyên.
- **Kết quả mong đợi:** Màn hình thay đổi độ sáng theo vị trí biến trở; Serial in `ADC` và `brightness=0..7`. Lưu ý: độ sáng **0 là mức thấp nhất, không phải tắt màn hình**.
- **Kết quả trên Wokwi:** Khi xoay biến trở, Serial ghi nhận ADC tăng và độ sáng TM1637 đổi lần lượt từ `0/7`, `1/7` đến `3/7`, `5/7`, `6/7`.

![Mở rộng 3 – Độ sáng thấp](img/KQ_BTMR3_1.png)

*Hình 6. Biến trở ở mức thấp, TM1637 có độ sáng thấp.*

![Mở rộng 3 – Độ sáng cao](img/KQ_BTMR3_2.png)

*Hình 7. Xoay biến trở tăng, độ sáng TM1637 tăng tương ứng.*
