
# Lab 03 – Nút nhấn bật/tắt LED có chống dội

*Phần 1 – GPIO & ngoại vi cơ bản* · Board: **ESP32-S3-DevKitC-1** (Wokwi + PlatformIO)

## Mục tiêu

Đọc ngõ vào số bằng `INPUT_PULLUP`, phát hiện cạnh nhấn và chống dội phím bằng phần mềm với `millis()`. Thực hành nhận biết hiện tượng dội phím, xử lý nhấn đúp và đóng gói chương trình thành `class Button`.

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| LED đỏ (`led1`) | Anode (qua R 220Ω) | GPIO17 |
| LED đỏ (`led1`) | Cathode | GND |
| Nút nhấn `BTN1` | `1.l` / `2.l` | GPIO4 / GND |

Nút sử dụng `INPUT_PULLUP`: khi thả nút đọc `HIGH`, khi nhấn đọc `LOW`. Không cần nối dây cấp nguồn 3V3 riêng cho nút hoặc LED trong sơ đồ này. Cả bài chính và ba bài mở rộng đều sử dụng cùng một mạch.

## Cách chạy

1. Mở thư mục project tương ứng bằng VS Code (đã cài PlatformIO IDE và Wokwi Simulator).
2. Chọn `PlatformIO: Build` (hoặc chạy `pio run`).
3. Nhấn `F1 → Wokwi: Start Simulator` để chạy theo cấu hình `wokwi.toml` và `diagram.json`.
4. Nhấn `BTN1`, quan sát LED và Serial Monitor (baud rate `115200`).

## Kiến thức chính

Tiếp điểm cơ khí có thể tạo nhiều xung trong một lần nhấn. Chống dội bằng phần mềm chỉ chấp nhận trạng thái mới khi tín hiệu ổn định lâu hơn `DEBOUNCE_MS`. Chương trình sử dụng `millis()` để kiểm tra thời gian, không dùng `delay()`.

## Thử nghiệm trên Wokwi

### Bài chính – Nút nhấn bật/tắt LED có chống dội

**Thư mục:** `Lab03_button_debounce/`

- **Mô tả:** Sử dụng `DEBOUNCE_MS = 40` để lọc dội phím. Mỗi lần nhấn hợp lệ tại GPIO4 sẽ đảo trạng thái LED ở GPIO17.
- **Kết quả:** LED bật/tắt luân phiên; Serial Monitor hiển thị số lần nhấn và trạng thái `BAT` hoặc `TAT`.

**Hình ảnh kết quả:**

![Kết quả bài chính LAB 03](img/KQ.png)

*Hình 1. Mô phỏng bài chính – nút nhấn điều khiển LED và hiển thị kết quả trên Serial Monitor.*

## Bài tập mở rộng

### 1. Quan sát hiện tượng dội phím

**Thư mục:** `Lab03_BaiTapMoRong1/`

- **Mô tả:** Đặt `DEBOUNCE_MS = 0` và mô phỏng dội phím của nút nhấn trên Wokwi để quan sát việc nhiều xung được ghi nhận từ một lần bấm.
- **Kết quả:** Khi thử nghiệm, số lần nhấn được Serial Monitor ghi nhận nhiều hơn số lần bấm thực tế, cho thấy hiện tượng dội phím khi không có thời gian lọc.

**Hình ảnh kết quả:**

![Kết quả bài mở rộng 1 – dội phím](img/KQ_BTMR1.png)

*Hình 2. Bài mở rộng 1 – Serial Monitor ghi nhận các lần thay đổi trạng thái khi tắt chống dội.*

### 2. Nhấn đúp để LED nháy nhanh

**Thư mục:** `Lab03_BaiTapMoRong2/`

- **Mô tả:** Nhấn một lần để đổi trạng thái LED (sau khoảng chờ nhận diện 400 ms). Nếu nhấn hai lần trong vòng `400 ms`, LED nháy nhanh **5 lần**, mỗi lần sáng `100 ms` và tắt `100 ms`.
- **Xử lý:** Chống dội `40 ms`; dùng `millis()` và đưa LED về trạng thái trước khi nháy sau khi hoàn tất.
- **Kết quả:** Serial Monitor phân biệt lần nhấn đơn với nhấn đúp, đồng thời thông báo bắt đầu và kết thúc nháy nhanh.

**Hình ảnh kết quả:**

![Kết quả bài mở rộng 2 – nhấn đúp](img/KQ_BTMR2.png)

*Hình 3. Bài mở rộng 2 – nhận diện nhấn đúp và thông báo nháy nhanh trên Serial Monitor.*

### 3. Đóng gói logic chống dội thành `class Button`

**Thư mục:** `Lab03_BaiTapMoRong3/`

- **Mô tả:** Đưa phần đọc nút và chống dội `40 ms` vào `class Button`, gồm các hàm `begin()` và `wasPressed()`.
- **Hoạt động:** Khi `wasPressed()` phát hiện một lần nhấn hợp lệ, chương trình đảo trạng thái LED và tăng bộ đếm.
- **Kết quả:** LED bật/tắt luân phiên khi nhấn BTN1; Serial Monitor hiển thị đúng số thứ tự lần nhấn và trạng thái LED.

**Hình ảnh kết quả:**

![Kết quả bài mở rộng 3 – class Button](img/KQ_BTMR3.png)

*Hình 4. Bài mở rộng 3 – điều khiển LED thông qua lớp Button.*
