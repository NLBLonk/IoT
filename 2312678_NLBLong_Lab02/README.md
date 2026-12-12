
# Lab 02 – Đèn giao thông – máy trạng thái

*Phần 1 – GPIO & ngoại vi cơ bản* · Board: **ESP32-S3-DevKitC-1** (Wokwi + PlatformIO)

## Mục tiêu

Thiết kế chương trình điều khiển đèn giao thông bằng **máy trạng thái hữu hạn (FSM)**, quản lý thời gian với `millis()` thay cho `delay()`. Thực hành mở rộng hệ thống với chế độ đêm, nút dành cho người đi bộ và ngã tư hai hướng.

## Linh kiện & sơ đồ nối chân

Mạch cơ bản sử dụng một ESP32-S3, ba LED (đỏ, vàng, xanh) và ba điện trở 220Ω.

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| LED đỏ (`led_r`) | Anode (qua R 220Ω) | GPIO17 |
| LED vàng (`led_y`) | Anode (qua R 220Ω) | GPIO16 |
| LED xanh (`led_g`) | Anode (qua R 220Ω) | GPIO15 |

Chân âm (Cathode) của các LED nối về `GND`. Các bài mở rộng 1 và 2 giữ nguyên ba LED này; bài mở rộng 2 bổ sung nút nhấn, còn bài mở rộng 3 bổ sung ba LED cho hướng thứ hai.

## Cách chạy

1. Mở **thư mục project tương ứng** bằng VS Code (đã cài PlatformIO IDE và Wokwi Simulator).
2. Chạy `PlatformIO: Build` (hoặc lệnh `pio run`) để biên dịch chương trình.
3. Nhấn `F1 → Wokwi: Start Simulator`. Wokwi sử dụng `wokwi.toml` và `diagram.json` để chạy mô phỏng.
4. Quan sát LED và Serial Monitor (baud rate **115200**) để kiểm tra hoạt động.

## Kiến thức chính

Mỗi trạng thái đèn có thời lượng riêng và tự chuyển khi hết thời gian. Sử dụng `millis()` giúp chương trình quản lý thời gian mà không chặn vòng lặp bằng `delay()`. Serial Monitor hiển thị trạng thái đèn và thông tin đếm ngược.

## Thử nghiệm trên Wokwi

### Bài chính – Đèn giao thông 3 LED

**Thư mục:** `Lab02_traffic_light/`

- **Mô tả:** Điều khiển ba LED theo chu trình **ĐỎ 5 giây → XANH 4 giây → VÀNG 2 giây**, sau đó lặp lại.
- **Kết quả:** Tại mỗi thời điểm chỉ một LED sáng; Serial Monitor hiển thị màu đèn và số giây còn lại.

**Hình ảnh kết quả:**

![Kết quả mô phỏng bài chính - ảnh 1](img/Ketqua1.png)

*Hình 1. Kết quả mô phỏng bài chính (ảnh 1).*

![Kết quả mô phỏng bài chính - ảnh 2](img/Ketqua2.png)

*Hình 2. Kết quả mô phỏng bài chính (ảnh 2).*

![Kết quả mô phỏng bài chính - ảnh 3](img/Ketqua3.png)

*Hình 3. Kết quả mô phỏng bài chính (ảnh 3).*

## Bài tập mở rộng

### 1. Chế độ đêm – LED vàng nhấp nháy

**Thư mục:** `Lab02_BaiTapMoRong_1/`

- **Mô tả:** Bổ sung chế độ đêm, trong đó LED đỏ và xanh tắt, LED vàng nhấp nháy theo chu kỳ **500 ms sáng – 500 ms tắt**.
- **Điều khiển:** Gửi `N` hoặc `n` trên Serial Monitor để bật chế độ đêm; gửi `D` hoặc `d` để trở về chế độ bình thường, bắt đầu lại từ đèn đỏ.
- **Kết quả:** LED vàng nhấp nháy khi bật chế độ đêm; Serial Monitor hiển thị trạng thái bật/tắt và thời gian tương ứng.

**Hình ảnh kết quả:**

![Kết quả bài mở rộng 1 - ảnh 1](img/KQ_BTMR1_1.png)

*Hình 4. Bài mở rộng 1 – mô phỏng chế độ đêm.*

![Kết quả bài mở rộng 1 - ảnh 2](img/KQ_BTMR1_2.png)

*Hình 5. Bài mở rộng 1 – mô phỏng và theo dõi trạng thái đèn.*

### 2. Nút cho người đi bộ

**Thư mục:** `Lab02_BaiTapMoRong_2/`

- **Linh kiện bổ sung:** Một nút nhấn nối **GPIO4 – GND**, sử dụng `INPUT_PULLUP`.
- **Mô tả:** Chu trình bình thường vẫn là **ĐỎ 5 giây → XANH 4 giây → VÀNG 2 giây**. Khi nhấn nút trong lúc đèn xanh, thời gian xanh còn lại được rút xuống **tối đa 1 giây**. Nếu chỉ còn 1 giây hoặc ít hơn, chương trình không kéo dài thời gian.
- **Xử lý nút:** Bỏ qua yêu cầu khi đèn đỏ hoặc vàng; chống dội nút **50 ms** bằng `millis()` và không lặp yêu cầu khi giữ nút.
- **Kết quả:** Serial Monitor hiển thị sự kiện nhấn nút, thời điểm xử lý và thời gian còn lại.

**Hình ảnh kết quả:**

![Kết quả bài mở rộng 2 - nút người đi bộ](img/KQ_BTMR2.png)

*Hình 6. Bài mở rộng 2 – mô phỏng nút cho người đi bộ.*

### 3. Ngã tư hai hướng với 6 LED

**Thư mục:** `Lab02_BaiTapMoRong_3/`

- **Mô tả:** Điều khiển hai hướng giao thông; mỗi hướng có ba LED đỏ, vàng, xanh. Hai hướng không được bật đèn xanh cùng lúc.
- **Kết nối:** Hướng 1 dùng GPIO **17 (đỏ), 16 (vàng), 15 (xanh)**; hướng 2 dùng GPIO **40 (đỏ), 39 (vàng), 38 (xanh)**. Mỗi LED nối qua điện trở 220Ω và chân âm về GND.
- **Hoạt động:** Hệ thống chuyển theo bốn giai đoạn dưới đây và lặp lại liên tục.

| Giai đoạn | Hướng 1 (Bắc – Nam) | Hướng 2 (Đông – Tây) | Thời gian |
|---|---|---|---|
| 1 | Xanh | Đỏ | 4 giây |
| 2 | Vàng | Đỏ | 2 giây |
| 3 | Đỏ | Xanh | 4 giây |
| 4 | Đỏ | Vàng | 2 giây |

- **Kết quả:** Tổng chu kỳ **12 giây**; Serial Monitor hiển thị trạng thái hai hướng và đếm ngược theo từng giây.

**Hình ảnh kết quả:**

![Bài mở rộng 3 - hướng 1 xanh, hướng 2 đỏ](img/KQ_BTMR3_1.png)

*Hình 7. Hướng 1 xanh – hướng 2 đỏ.*

![Bài mở rộng 3 - hướng 1 vàng, hướng 2 đỏ](img/KQ_BTMR3_2.png)

*Hình 8. Hướng 1 vàng – hướng 2 đỏ.*

![Bài mở rộng 3 - hướng 1 đỏ, hướng 2 xanh](img/KQ_BTMR3_3.png)

*Hình 9. Hướng 1 đỏ – hướng 2 xanh.*

