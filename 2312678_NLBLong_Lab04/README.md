
# Lab 04 – Ngắt ngoài, bộ đếm và nhấn giữ

*Phần 1 – GPIO & ngoại vi cơ bản* · Board: **ESP32-S3-DevKitC-1** (Wokwi + PlatformIO)

## Mục tiêu

Sử dụng ngắt ngoài `attachInterrupt()`, biến `volatile` và vùng tới hạn để xử lý nút nhấn. Thực hành tăng/giảm bộ đếm, nhận biết nhấn giữ, lưu dữ liệu bằng `Preferences`, chống dội bằng timer phần mềm và tự động tăng khi giữ nút.

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| LED đỏ (`led1`) | Anode (qua R 220Ω) | GPIO17 |
| LED đỏ (`led1`) | Cathode | GND |
| Nút nhấn +1 | Một chân / chân đối diện | GPIO4 / GND (`INPUT_PULLUP`) |
| Nút nhấn -1 | Một chân / chân đối diện | GPIO5 / GND (`INPUT_PULLUP`) |
| Nút nhấn RST | Một chân / chân đối diện | GPIO6 / GND (`INPUT_PULLUP`) |

Cả bài chính và ba bài mở rộng sử dụng cùng một sơ đồ mạch. Các nút dùng điện trở kéo lên nội nên không cần đường cấp nguồn `3V3` riêng trong sơ đồ này.

## Cách chạy

1. Mở thư mục project tương ứng bằng VS Code (đã cài PlatformIO IDE và Wokwi Simulator).
2. Chạy `PlatformIO: Build` (hoặc lệnh `pio run`) để biên dịch.
3. Nhấn `F1 → Wokwi: Start Simulator` để chạy mô phỏng theo `wokwi.toml` và `diagram.json`.
4. Nhấn các nút và quan sát kết quả trên Serial Monitor (baud rate `115200`) cùng LED.

## Kiến thức chính

Hàm ngắt ISR nên xử lý ngắn gọn, sử dụng `IRAM_ATTR` và không in `Serial` bên trong ISR. Biến dùng chung giữa ISR và `loop()` được khai báo `volatile`, đồng thời sử dụng `noInterrupts()/interrupts()` khi truy cập dữ liệu cần bảo vệ. Chương trình dùng `millis()` để quản lý thời gian mà không dùng `delay()`.

## Thử nghiệm trên Wokwi

### Bài chính – Ngắt ngoài, bộ đếm và nhấn giữ

**Thư mục:** `Lab04_interrupt_counter/`

- **Mô tả:** Nút +1 tăng bộ đếm, nút -1 giảm bộ đếm nhưng không nhỏ hơn 0. Hai nút sử dụng ngắt ngoài với thời gian lọc dội `150 ms`. Giữ nút RST hơn `2 giây` để đưa bộ đếm về 0.
- **Kết quả:** Serial Monitor hiển thị giá trị bộ đếm sau mỗi lần thay đổi. LED nháy theo giá trị bộ đếm, tối đa 10 lần; khi reset bằng nút RST, LED nháy 3 lần.

**Hình ảnh kết quả:**

![Kết quả LAB 04 bài chính](img/KQ.png)

*Hình 1. Mô phỏng bài chính – tăng/giảm bộ đếm và reset bằng nút nhấn giữ.*

## Bài tập mở rộng

### 1. Lưu bộ đếm bằng Preferences

**Thư mục:** `Lab04_BaiTapMoRong1/`

- **Mô tả:** Sử dụng thư viện `Preferences` để lưu giá trị bộ đếm vào bộ nhớ NVS khi có thay đổi. Khi ESP32 khởi động lại, chương trình đọc và khôi phục giá trị đã lưu.
- **Kiểm tra:** Nhấn +1 để tăng bộ đếm, sau đó gửi ký tự `R` qua Serial Monitor để khởi động lại ESP32 bằng `ESP.restart()`.
- **Kết quả:** Bộ đếm đã lưu ở giá trị `3` được khôi phục thành `3` sau khi khởi động lại. Nhấn giữ RST vẫn đưa bộ đếm về 0 và lưu lại giá trị mới.

**Hình ảnh kết quả:**

![Kết quả bài mở rộng 1 – Preferences](img/KQ_BTMR1.png)

*Hình 2. Bài mở rộng 1 – lưu bộ đếm vào Preferences và khôi phục sau khi khởi động lại.*

### 2. Chống dội bằng timer phần mềm

**Thư mục:** `Lab04_BaiTapMoRong2/`

- **Mô tả:** Chuyển phần chống dội nút +1 và -1 ra khỏi ISR. ISR chỉ đặt cờ ngắt; hàm `updateButton()` trong `loop()` kiểm tra tín hiệu ổn định trong `40 ms` bằng `millis()` rồi mới thay đổi bộ đếm.
- **Kết quả:** Bộ đếm tăng/giảm theo từng lần nhấn hợp lệ, không giảm dưới 0; giữ RST hơn 2 giây để reset. Serial Monitor hiển thị giá trị bộ đếm tương ứng.

**Hình ảnh kết quả:**

![Kết quả bài mở rộng 2 – timer debounce](img/KQ_BTMR2.png)

*Hình 3. Bài mở rộng 2 – xử lý chống dội bằng timer phần mềm và kiểm tra bộ đếm.*

### 3. Nhấn giữ +1 để tự động tăng nhanh (Auto-repeat)

**Thư mục:** `Lab04_BaiTapMoRong3/`

- **Mô tả:** Nhấn nút +1 một lần để tăng bộ đếm 1 đơn vị. Khi giữ nút từ `700 ms`, bộ đếm tự động tăng mỗi `150 ms` cho đến khi thả nút. Nút -1 và chức năng giữ RST hơn 2 giây vẫn hoạt động.
- **Kết quả:** Serial Monitor hiển thị thông báo bắt đầu và kết thúc `AUTO-REPEAT`, các giá trị bộ đếm tăng liên tục khi giữ +1. LED được điều khiển nháy theo bộ đếm, tối đa 10 lần, và cập nhật theo giá trị cuối khi thả nút.

**Hình ảnh kết quả:**

![Kết quả bài mở rộng 3 – auto-repeat](img/KQ_BTMR3.png)

*Hình 4. Bài mở rộng 3 – tự động tăng bộ đếm khi giữ nút +1 và reset bằng nhấn giữ.*
