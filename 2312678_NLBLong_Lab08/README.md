# Lab 08 – Mở rộng ngõ ra với 74HC595

## Mục tiêu

Giao tiếp nối tiếp đồng bộ đơn giản (shift-out), mở rộng 8 ngõ ra chỉ với 3 chân GPIO.

## Linh kiện và sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| 74HC595 | DS / SHCP / STCP | GPIO11 / GPIO12 / GPIO10 |
| Nút nhấn FX | 1 / 2 | GPIO4 / GND (`INPUT_PULLUP`) |
| LED bar graph | A1..A8 | Q0..Q7 của 74HC595 |

*Nguồn: VCC → 3V3, GND → GND (đã nối sẵn trong `diagram.json`).*

## Cách chạy

1. Mở thư mục lab bằng VS Code, chạy `PlatformIO: Build`.
2. `F1 › Wokwi: Start Simulator`.

## Kiến thức chính

Dữ liệu được dịch từng bit qua DS theo xung SHCP, sau đó xung STCP chốt cả 8 bit ra Q0..Q7 cùng lúc. Có thể nối tầng nhiều IC qua chân Q7S.

## Thử nghiệm trên Wokwi

Quan sát 4 hiệu ứng trên LED bar graph, nhấn FX để chuyển.

### Bài gốc – Điều khiển 8 LED bằng 74HC595

**Thư mục:** `Lab08_shift_register_74hc595/`

- **Mô tả:** Dùng một IC 74HC595 để điều khiển 8 LED qua ba chân GPIO11, GPIO12 và GPIO10. Chương trình có bốn hiệu ứng: Knight Rider, đếm nhị phân, làm đầy và nhấp nháy xen kẽ. Nhấn nút FX để chuyển hiệu ứng; mỗi khung hình cách nhau 120 ms.
- **Kết quả:** Mô phỏng hiển thị thanh LED hoạt động qua một IC 74HC595. Khi nhấn FX, Serial Monitor ghi nhận đủ bốn hiệu ứng Knight Rider, đếm nhị phân, làm đầy và nhấp nháy, sau đó quay lại Knight Rider.

**Hình ảnh kết quả:**

![Bài gốc – thanh LED hoạt động và Serial Monitor ghi nhận các hiệu ứng.](img/KQ.png)

*Hình 1. Bài gốc – thanh LED hoạt động và Serial Monitor ghi nhận các hiệu ứng.*

## Bài tập mở rộng

### 1. Nối tầng 2 IC 74HC595 để điều khiển 16 LED

**Thư mục:** `Lab08_BaiTapMoRong1/`

- **Mô tả:** Thêm IC 74HC595 thứ hai và một LED bar graph. Nối Q7S của IC thứ nhất sang DS của IC thứ hai; hai IC dùng chung SHCP và STCP. Chương trình gửi byte cao trước, byte thấp sau rồi chốt đồng thời 16 ngõ ra. Nút FX chuyển giữa bốn hiệu ứng được mở rộng cho 16 LED.
- **Kết quả:** Mô phỏng có hai IC 74HC595 và hai thanh LED cùng hiển thị, mỗi thanh sử dụng 8 đoạn. Serial Monitor ghi nhận việc chuyển đủ bốn hiệu ứng bằng nút FX.

**Hình ảnh kết quả:**

![Bài mở rộng 1 – nối tầng hai IC 74HC595 điều khiển hai thanh LED.](img/KQ_BTMR1.png)

*Hình 2. Bài mở rộng 1 – nối tầng hai IC 74HC595 điều khiển hai thanh LED.*

### 2. Hiển thị giá trị biến trở dạng thanh VU

**Thư mục:** `Lab08_BaiTapMoRong2/`

- **Mô tả:** Giữ một IC 74HC595 và thanh 8 LED, thêm biến trở có SIG nối GPIO1, VCC nối 3V3 và GND nối GND. Đọc ADC 12 bit mỗi 20 ms, quy đổi giá trị 0–4095 thành mức sáng từ 0 đến 8 LED. Các LED sáng liên tiếp từ Q0 trở lên. Nút FX giữ trong sơ đồ nhưng không dùng trong bài này.
- **Kết quả:** Khi xoay biến trở, Serial Monitor ghi nhận đủ các mức từ 0/8 đến 8/8 LED, tương ứng mẫu HEX từ `0x00` đến `0xFF`. Tại ADC 2050, mức VU là 4/8 LED (`0x0F`); tại ADC 3823, mức VU là 8/8 LED (`0xFF`) và thanh LED sáng đủ 8 đoạn.

**Hình ảnh kết quả:**

![Bài mở rộng 2 – thay đổi mức VU theo ADC của biến trở.](img/KQ_BTMR2.png)

*Hình 3. Bài mở rộng 2 – thay đổi mức VU theo ADC của biến trở.*

### 3. Viết hàm shiftOut thủ công thay hàm có sẵn

**Thư mục:** `Lab08_BaiTapMoRong3/`

- **Mô tả:** Giữ nguyên sơ đồ bài gốc, thay `shiftOut()` có sẵn bằng hàm `shiftOutManual()`. Hàm tự đưa từng bit lên DS và tạo 8 xung SHCP để gửi một byte, sau đó STCP chốt dữ liệu ra LED. Hàm hỗ trợ cả `MSBFIRST` và `LSBFIRST`; chương trình sử dụng `MSBFIRST` để chạy bốn hiệu ứng như bài gốc.
- **Kết quả:** Mô phỏng hiển thị thanh LED hoạt động với chương trình dùng hàm dịch bit thủ công. Serial Monitor ghi nhận đủ bốn hiệu ứng và tiếp tục chuyển vòng khi nhấn FX, tương tự bài gốc.

**Hình ảnh kết quả:**

![Bài mở rộng 3 – chạy các hiệu ứng bằng hàm shiftOut thủ công.](img/KQ_BTMR3.png)

*Hình 4. Bài mở rộng 3 – chạy các hiệu ứng bằng hàm shiftOut thủ công.*

