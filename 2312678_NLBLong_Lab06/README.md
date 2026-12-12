# Lab 06 – LED RGB – trộn màu và cầu vồng HSV

*Phần 1 – GPIO & ngoại vi cơ bản* · Board: **ESP32-S3-DevKitC-1** (Wokwi + PlatformIO)

## Mục tiêu

Điều khiển đồng thời 3 kênh PWM 8 bit của LED RGB cathode chung và chuyển màu theo HSV. Thực hành nhập màu HEX từ Serial, trộn màu trực tiếp bằng 3 biến trở và tạo hiệu ứng nhịp thở.

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| LED RGB (cathode chung) | R / G / B | GPIO17 / GPIO16 / GPIO15 |
| LED RGB | COM | GND |
| Biến trở độ sáng | SIG / VCC / GND | GPIO1 (ADC1) / 3V3 / GND |
| Nút MODE | Hai chân đối diện | GPIO4 / GND (`INPUT_PULLUP`) |

Các kết nối trên áp dụng cho bài gốc, mở rộng 1 và mở rộng 3. Riêng mở rộng 2 thêm ba biến trở:

| Biến trở mới | SIG | VCC / GND | Công dụng |
|---|---|---|---|
| `potR` | GPIO2 (ADC1) | 3V3 / GND | Điều chỉnh kênh đỏ |
| `potG` | GPIO5 (ADC1) | 3V3 / GND | Điều chỉnh kênh xanh lá |
| `potB` | GPIO6 (ADC1) | 3V3 / GND | Điều chỉnh kênh xanh dương |

Các biến trở mới được nối sẵn trong `Lab06_BaiTapMoRong2/diagram.json`.

## Cách chạy

1. Trong VS Code (có PlatformIO và Wokwi Simulator), mở **riêng thư mục project** muốn thử.
2. Chạy **PlatformIO: Build** (`pio run`) để tạo firmware.
3. Nhấn `F1` → **Wokwi: Start Simulator** (sử dụng `wokwi.toml` và `diagram.json`).
4. Quan sát LED RGB và Serial Monitor ở tốc độ **115200 baud**; thực hiện đúng thao tác cho từng bài bên dưới.

## Kiến thức chính

LED RGB cathode chung nối COM về GND, mỗi kênh màu R/G/B điều khiển bằng PWM 8 bit (`0–255`). Cách biểu diễn HSV giúp đổi sắc màu (Hue) tuần hoàn, trong khi biến trở GPIO1 điều chỉnh độ sáng tổng. Chương trình sử dụng `millis()` để đổi trạng thái mà không dùng `delay()`.

## Thử nghiệm trên Wokwi

### Bài chính – Trộn màu RGB và cầu vồng HSV

**Thư mục:** `Lab06_rgb_led/`

- **Mô tả:** Nhấn MODE để chọn lần lượt 7 màu cố định (đỏ, xanh lá, xanh dương, vàng, tím, cyan, trắng) rồi cầu vồng HSV; nhấn tiếp để lặp lại. Xoay biến trở GPIO1 để chỉnh độ sáng tổng.
- **Kết quả mong đợi:** RGB thay đổi theo màu/chế độ; cầu vồng tự chuyển sắc, độ sáng thay đổi theo biến trở; Serial hiện tên màu khi nhấn MODE.

**Kết quả thử trên Wokwi:** LED RGB phát sáng và thay đổi chế độ theo nút MODE; Serial Monitor ghi nhận lần lượt các màu đỏ, xanh lá, xanh dương, vàng, tím, cyan, trắng và cầu vồng HSV. Đã xoay biến trở để quan sát thay đổi độ sáng.

![Bài chính – LED RGB, biến trở và chế độ màu trong Wokwi](img/KQ.png)

*Hình 1. Kết quả mô phỏng bài chính – trộn màu RGB và cầu vồng HSV.*

## Bài tập mở rộng

### 1. Nhập mã màu HEX qua Serial

**Thư mục:** `Lab06_BaiTapMoRong1/`

- **Yêu cầu:** Nhập mã màu dạng `#RRGGBB` qua Serial để đặt màu LED.
- **Cách thực hiện:** Nhập ví dụ `#FF8000` rồi nhấn Enter trong Wokwi Terminal. Chương trình xác thực đủ 6 chữ số HEX, tách R/G/B và hiển thị màu vừa nhập. Nhập sai sẽ báo lỗi, giữ nguyên màu đang hiển thị; nhấn MODE để trở về các màu cài sẵn và cầu vồng. Biến trở GPIO1 vẫn điều chỉnh độ sáng.
- **Kết quả mong đợi:** `#FF0000` cho màu đỏ; `#00FF00` cho xanh lá; `#0000FF` cho xanh dương; Serial hiển thị mã RGB được chấp nhận.

**Kết quả thử trên Wokwi:** Nhập mã `#FF8000`, Serial Monitor hiển thị `Mau tu chon: #FF8000 (R=255 G=128 B=0)` và LED sáng màu cam. Trường hợp nhập mã HEX không hợp lệ chưa được xác nhận bằng ảnh.

![Bài mở rộng 1 – Nhập mã HEX FF8000 qua Serial](img/KQ_BTMR1.png)

*Hình 2. Đặt màu cam bằng mã HEX và quan sát giá trị RGB trên Serial Monitor.*

### 2. Thêm 3 biến trở điều chỉnh trực tiếp R, G, B

**Thư mục:** `Lab06_BaiTapMoRong2/`

- **Yêu cầu:** Thêm ba biến trở điều chỉnh riêng từng kênh màu RGB.
- **Cách thực hiện:** Thêm `potR` (GPIO2), `potG` (GPIO5), `potB` (GPIO6), sử dụng ADC1 12 bit để quy đổi từng kênh về PWM 8 bit. Nhấn MODE qua 7 màu cố định, cầu vồng HSV, rồi đến **RGB TRỰC TIẾP** (từ màu đỏ ban đầu nhấn 8 lần). Ở chế độ này, xoay từng biến trở tương ứng; GPIO1 vẫn chỉnh độ sáng chung.
- **Kết quả mong đợi:** Các kênh R/G/B điều chỉnh độc lập; Wokwi thể hiện màu trộn theo vị trí ba biến trở; Serial hiện các giá trị `R`, `G`, `B` khoảng mỗi 500 ms.

**Kết quả thử trên Wokwi:** Mạch hiển thị đủ 4 biến trở; Serial Monitor ghi nhận riêng các giá trị RGB và độ sáng tổng thay đổi khi xoay biến trở, ví dụ `R=180 G=197 B=92 | Sang tong=59%`. LED hiển thị màu trộn tương ứng.

![Bài mở rộng 2 – Điều chỉnh trực tiếp RGB bằng 3 biến trở](img/KQ_BTMR2.png)

*Hình 3. Điều chỉnh riêng các kênh đỏ, xanh lá, xanh dương và độ sáng tổng.*

### 3. Hiệu ứng nhịp thở theo màu đang chọn

**Thư mục:** `Lab06_BaiTapMoRong3/`

- **Yêu cầu:** Tạo hiệu ứng LED sáng dần và tối dần theo màu được chọn.
- **Cách thực hiện:** Giữ 7 màu và cầu vồng HSV như bài chính, bổ sung đường cong cosine để nhân độ sáng từ 0 lên tối đa rồi về 0 trong chu kỳ **2 giây**. Biến trở GPIO1 quyết định mức sáng tối đa; nhấn MODE để đổi màu mà không dừng hiệu ứng.
- **Kết quả mong đợi:** LED RGB sáng dần–tối dần liên tục, giữ đúng tỷ lệ màu đang chọn; chế độ cầu vồng vẫn đổi sắc kết hợp nhịp thở.

**Kết quả thử trên Wokwi:** MODE chuyển được từ màu đỏ sang xanh lá. Ba ảnh chụp ở những thời điểm khác nhau cho thấy LED đổi độ sáng, trong đó ảnh cuối có độ sáng giảm rõ. Ảnh tĩnh chưa thể chứng minh trọn vẹn tính lặp lại liên tục của hiệu ứng.

![Nhịp thở LED – ảnh 1](img/KQ_BTMR3_1.png)

*Hình 4. Nhịp thở LED RGB – thời điểm thứ nhất.*

![Nhịp thở LED – ảnh 2](img/KQ_BTMR3_2.png)

*Hình 5. Nhịp thở LED RGB – thời điểm thứ hai.*

![Nhịp thở LED – ảnh 3](img/KQ_BTMR3_3.png)

*Hình 6. Nhịp thở LED RGB – thời điểm thứ ba, mức sáng giảm.*
