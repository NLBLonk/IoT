# LAB 18 – Màn hình TFT ILI9341 – Dashboard đồng hồ đo

**Môn học:** Internet of Things (IoT)  
**Vi điều khiển:** ESP32-S3 DevKitC  
**Môi trường:** VS Code, PlatformIO, Wokwi Simulator  
**Ngày kiểm thử:** 03/11/2026

## 1. Mục tiêu

Thiết kế dashboard màu trên TFT ILI9341 để hiển thị dữ liệu ADC dưới dạng kim đồng hồ, số và thanh tiến trình; cập nhật từng vùng để hạn chế nhấp nháy. Thực hiện ba bài mở rộng: đồ thị lịch sử 60 giây, nút cảm ứng PAUSE/RESUME và hai đồng hồ đo nhiệt độ DHT22 – ánh sáng LDR.

## 2. Linh kiện và kết nối

| Linh kiện | Kết nối với ESP32-S3 | Sử dụng |
|---|---|---|
| TFT ILI9341 SPI | CS=GPIO10, DC=GPIO9, RST=GPIO8; MOSI=GPIO11, SCK=GPIO12, MISO=GPIO13 | Bài chính, MR1, MR2, MR3 |
| Biến trở | SIG → GPIO1 (ADC1) | Bài chính, MR1, MR2 |
| TFT cảm ứng điện dung FT6206 | SDA → GPIO41, SCL → GPIO40 | MR2 |
| DHT22 | DATA → **GPIO15** | MR3 – bản đã sửa và kiểm thử |
| LDR module | AO → GPIO2 (ADC1) | MR3 |

Nguồn các linh kiện được nối về **3V3** và **GND** theo `diagram.json` của từng project. Riêng MR3 sử dụng bản sửa DHT22 **GPIO15** kèm điện trở kéo lên đường DATA; bản trước ở GPIO14 đã xảy ra lỗi `TIMEOUT` trên Wokwi.

## 3. Thư viện

- `adafruit/Adafruit ILI9341@^1.6.1`
- `adafruit/Adafruit GFX Library@^1.12.1`
- MR2: `adafruit/Adafruit FT6206 Library@^1.1.1`
- MR3: `beegee-tokyo/DHT sensor library for ESPx@^1.19`

Các thư viện được khai báo trong `platformio.ini` của từng project.

## 4. Cách chạy mô phỏng

1. Mở **đúng thư mục project** trong VS Code.
2. Chạy **PlatformIO: Build**.
3. Nhấn `F1` → **Wokwi: Start Simulator**.
4. Quan sát màn hình TFT và Terminal (baud `115200`); thực hiện thao tác theo từng phần bên dưới.

## 5. Bài chính – Dashboard đồng hồ đo

**Thư mục:** `Lab18_tft_ili9341_dashboard/`

Chương trình đọc biến trở trên GPIO1, hiển thị phần trăm, giá trị ADC, điện áp quy đổi 0–3,3 V, kim đồng hồ và thanh tiến trình. Việc vẽ lại theo vùng giúp màn hình không nhấp nháy toàn bộ khi dữ liệu thay đổi.

**Kết quả đã kiểm thử trên Wokwi:**

| Mức biến trở | Giá trị quan sát | Minh chứng |
|---|---|---|
| 0% | ADC `0`, `0.00 V`, dashboard khởi động bình thường | `KQ1.png` |
| Khoảng 50% | `50.1%`, ADC `2050`, `1.65 V`; kim và thanh tiến trình thay đổi | `KQ2.png` |
| 100% | `100.0%`, ADC `4095`, `3.30 V`; thanh tiến trình đầy | `KQ3.png` |
| 90% | `90.0%`, ADC `3687`, `2.97 V`; kim hiển thị trở lại | `KQ4.png` |

Khi xoay biến trở, màn hình **không bị nhấp nháy toàn bộ**. Tại đúng 100%, kim đồng hồ không thấy hiển thị trong ảnh, dù số đo và thanh tiến trình vẫn đúng; đây là điểm cần lưu ý nếu tiếp tục hoàn thiện đồ họa.

![Dashboard tại 0%](img/KQ1.png)

![Dashboard tại 50%](img/KQ2.png)

![Dashboard tại 100%](img/KQ3.png)

![Dashboard tại 90%](img/KQ4.png)

## 6. Bài tập mở rộng 1 – Đồ thị lịch sử 60 giây

**Thư mục:** `Lab18_BaiTapMoRong1/`

Chương trình lấy một mẫu ADC mỗi giây, quy đổi thành phần trăm và lưu tối đa **60 mẫu** bằng bộ đệm vòng. Phần dưới của TFT thể hiện đồ thị lịch sử, trong khi đồng hồ và thanh tiến trình tiếp tục cập nhật.

**Kết quả đã kiểm thử:** Đồ thị thay đổi theo quá trình tăng biến trở từ **0% → 50% → khoảng 89%**. Terminal tăng số mẫu theo từng giây; ảnh minh chứng ghi `24/60` mẫu, ADC `3639`, điện áp `2.93 V` ở mức `88.9%`. Chức năng cập nhật và vẽ đồ thị đã hoạt động; **chưa kiểm thử thực tế việc ghi đè khi vượt 60 mẫu**.

![Đồ thị lịch sử ghi dữ liệu theo biến trở](img/KQ_BTMR1.png)

## 7. Bài tập mở rộng 2 – Nút cảm ứng PAUSE/RESUME

**Thư mục:** `Lab18_BaiTapMoRong2/`

Sử dụng màn hình ILI9341 có cảm ứng FT6206 qua I2C để tạo nút ảo. Nhấn **PAUSE** sẽ giữ nguyên dữ liệu đang hiển thị; nhấn **RESUME** để cập nhật lại theo giá trị cảm biến hiện tại.

**Lỗi đã sửa:** Ban đầu FT6206 nhận được chạm nhưng nút không đổi trạng thái do trục Y của cảm ứng ngược với tọa độ TFT. Đã đảo chiều bằng công thức:

```cpp
int x = p.x;
int y = tft.height() - 1 - p.y;
```

**Kết quả đã kiểm thử:**

- Khi **PAUSE**, nút chuyển sang `RESUME` màu xanh lá. Dù xoay biến trở lên khoảng 90%, màn hình vẫn giữ `50.1%`, ADC `2050`, `1.65 V` và Terminal báo `Dashboard: PAUSE`.
- Khi **RESUME**, nút chuyển về `PAUSE` màu xanh dương; giá trị cập nhật thành `91.1%`, ADC `3731`, `3.01 V` và Terminal báo `Dashboard: RESUME`.

![Tạm dừng cập nhật bằng nút cảm ứng](img/KQ_BTMR2_1.png)

![Tiếp tục cập nhật bằng nút cảm ứng](img/KQ_BTMR2_2.png)

## 8. Bài tập mở rộng 3 – Hai đồng hồ DHT22 và LDR

**Thư mục:** `Lab18_BaiTapMoRong3/`

TFT hiển thị đồng thời hai đồng hồ: **nhiệt độ từ DHT22** và **mức ánh sáng tương đối từ LDR**. Chương trình đọc DHT22 theo chu kỳ khoảng 2 giây và LDR khoảng 200 ms; Serial in nhiệt độ, độ ẩm và ADC ánh sáng. Giá trị LDR là phần trăm theo ADC, **không phải đơn vị lux đã hiệu chuẩn**.

**Lỗi đã sửa:** DHT22 từng liên tục báo `status=TIMEOUT` trên GPIO14. Sau khi sửa đồng bộ chân DATA trong `diagram.json` và `src/main.cpp` sang **GPIO15**, Wokwi đã đọc thành công.

**Kết quả đã kiểm thử:**

| Tình huống | Kết quả quan sát | Minh chứng |
|---|---|---|
| Khởi động cảm biến | Nhiệt độ `26.0°C`, độ ẩm `55.0%`, LDR ADC `1001`; không còn `TIMEOUT` | `KQ_BTMR3_1.png` |
| Tăng nhiệt độ DHT22 | Giá trị tăng qua `30.7°C`, `35.5°C` đến `36.8°C`; kim nhiệt độ thay đổi | `KQ_BTMR3_2.png` |
| Thay đổi ánh sáng LDR | ADC thay đổi từ `1001` lên `1913`, với các mức trung gian `905`, `1234`, `1783`; kim ánh sáng cập nhật | `KQ_BTMR3_3.png` |

![DHT22 và LDR hoạt động sau khi sửa GPIO15](img/KQ_BTMR3_1.png)

![Nhiệt độ DHT22 tăng và đồng hồ cập nhật](img/KQ_BTMR3_2.png)

![Giá trị ánh sáng LDR thay đổi](img/KQ_BTMR3_3.png)

## 9. Tổng kết

Đã chạy và kiểm thử trên Wokwi **bài chính cùng cả ba bài mở rộng**. Bài chính hiển thị dashboard theo biến trở; MR1 vẽ được đồ thị lịch sử; MR2 điều khiển PAUSE/RESUME qua cảm ứng sau khi sửa tọa độ; MR3 đọc và hiển thị DHT22/LDR sau khi chuyển DHT22 sang GPIO15.

**Lưu ý khi nộp:** Sử dụng **mã đã sửa** cho MR2 và MR3, không thay lại bằng các bản chưa sửa. Đặt `README.md` ngang cấp với thư mục `img/` để toàn bộ **10 ảnh** hiển thị đúng qua các đường dẫn tương đối ở trên.
