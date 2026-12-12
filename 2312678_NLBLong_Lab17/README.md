# Lab 17 – Vòng LED NeoPixel – Hiệu ứng ánh sáng

**Thiết bị:** ESP32-S3 DevKitC-1 · **Môi trường:** VS Code, PlatformIO, Wokwi

## 1. Mục tiêu

Điều khiển vòng 16 LED NeoPixel (WS2812), tạo các hiệu ứng ánh sáng không chặn bằng `millis()`, sử dụng nút nhấn để chuyển hiệu ứng và biến trở để điều chỉnh tốc độ. Thực hiện ba bài tập mở rộng: mô phỏng ngọn lửa ngẫu nhiên, VU Meter theo tín hiệu ADC và đồng hồ ba kim đồng bộ thời gian NTP.

## 2. Linh kiện và sơ đồ nối chân

| Linh kiện | Chân linh kiện | ESP32-S3 |
|---|---|---|
| NeoPixel Ring 16 LED | DIN | GPIO38 |
| NeoPixel Ring | VCC / GND | 3V3 / GND |
| Nút nhấn FX | Hai chân nút | GPIO4 / GND (`INPUT_PULLUP`) |
| Biến trở | SIG | GPIO1 (ADC1) |
| Biến trở | VCC / GND | 3V3 / GND |

Các kết nối đã có trong `diagram.json`. Ba bài mở rộng tiếp tục sử dụng sơ đồ này; bài mở rộng 3 kết nối Wi-Fi bằng phần cứng tích hợp của ESP32-S3.

## 3. Thư viện và công cụ

- Thư viện NeoPixel: `adafruit/Adafruit NeoPixel@^1.12.3` (khai báo trong `platformio.ini`).
- Bài mở rộng 3 sử dụng thêm `WiFi.h`, `time.h` của Arduino-ESP32.
- Tốc độ Serial Monitor: **115200 baud**.

## 4. Cách chạy

1. Mở từng thư mục `Lab17_neopixel_ring` hoặc `Lab17_BaiTapMoRong1/2/3` bằng VS Code.
2. Chạy **PlatformIO: Build** để biên dịch.
3. Nhấn **F1 → Wokwi: Start Simulator**.
4. Nhấn và thả nút **FX** để chuyển hiệu ứng; điều chỉnh biến trở và xem thông báo trong **Wokwi Terminal**.
5. Với bài mở rộng 3, kiểm tra kết nối Wi-Fi và các dòng thời gian NTP trong Terminal.

## 5. Kiến thức chính

- NeoPixel WS2812 là LED địa chỉ hóa: từng LED có thể nhận màu riêng. `setPixelColor()` thiết lập màu và `show()` cập nhật toàn bộ vòng LED.
- `millis()` giúp thay đổi khung hình liên tục mà không dùng `delay()` trong vòng lặp chính.
- Nút FX nối theo `INPUT_PULLUP`: nhả nút là `HIGH`, nhấn nút là `LOW`.
- `analogRead(GPIO1)` đọc giá trị ADC từ **0 đến 4095**; chương trình ánh xạ giá trị này thành thời gian khung hình hoặc số LED sáng tùy chế độ.
- Đồng hồ NTP dùng thời gian mạng với múi giờ **UTC+7**, chuyển vị trí giờ/phút/giây lên vòng 16 LED.

## 6. Thử nghiệm trên Wokwi – Bài chính

**Thư mục:** `Lab17_neopixel_ring/`

Chương trình gồm **5 hiệu ứng**: `Rainbow`, `Comet`, `Color wipe`, `Theater chase`, `Dong ho giay`. Nút FX chuyển qua các hiệu ứng theo thứ tự; biến trở điều chỉnh chu kỳ khung hình trong khoảng **10–200 ms**. Theo cách ánh xạ hiện tại, giá trị ADC lớn làm chu kỳ dài hơn nên hiệu ứng chuyển động **chậm hơn**.

**Kết quả đã kiểm thử:** Vòng 16 LED hiển thị Rainbow; nhấn FX chuyển sang Comet và Terminal ghi tên hiệu ứng; khi xoay biến trở, người thực hiện quan sát Comet chạy chậm hơn.

**Ảnh 1 – Hiệu ứng Rainbow:**

![LAB 17 - Rainbow](img/KQ1.png)

**Ảnh 2 – Chuyển sang Comet bằng nút FX:**

![LAB 17 - Comet](img/KQ2.png)

**Ảnh 3 – Điều chỉnh biến trở, kiểm tra tốc độ Comet:**

![LAB 17 - Biến trở điều chỉnh tốc độ](img/KQ3.png)

## 7. Bài tập mở rộng

### 7.1. Mở rộng 1 – Hiệu ứng lửa ngẫu nhiên

**Thư mục:** `Lab17_BaiTapMoRong1/`

**Yêu cầu:** Tạo hiệu ứng lửa với các LED thay đổi độ sáng và màu sắc ngẫu nhiên.

**Cách thực hiện:** Bổ sung hiệu ứng thứ 6, `Lua ngau nhien`, sau năm hiệu ứng gốc. Chương trình tạo giá trị nhiệt ngẫu nhiên cho từng LED, làm mượt giữa các khung hình và chuyển thành dải màu đỏ–cam–vàng. Nhấn **FX 5 lần** từ Rainbow để chọn hiệu ứng lửa; biến trở điều chỉnh tốc độ cập nhật khung hình.

**Kết quả đã kiểm thử:** Terminal xuất hiện `Hieu ung: Lua ngau nhien`; vòng LED chuyển sang tông đỏ/cam, và ảnh sau khi xoay biến trở thể hiện trạng thái hiển thị khác. Ảnh tĩnh không đo được tần suất nhấp nháy thực tế.

**Ảnh 4 – Kích hoạt hiệu ứng lửa:**

![MR1 - Hiệu ứng lửa ngẫu nhiên](img/KQ_BTMR1_1.png)

**Ảnh 5 – Hiệu ứng lửa sau khi điều chỉnh biến trở:**

![MR1 - Điều chỉnh biến trở](img/KQ_BTMR1_2.png)

### 7.2. Mở rộng 2 – VU Meter theo biến trở

**Thư mục:** `Lab17_BaiTapMoRong2/`

**Yêu cầu:** Hiển thị mức tín hiệu từ biến trở dưới dạng số LED sáng, phân màu từ xanh lá sang vàng/cam rồi đỏ.

**Cách thực hiện:** Bổ sung chế độ thứ 6 là `VU meter`. Nhấn **FX 5 lần** từ Rainbow để kích hoạt. Giá trị ADC của GPIO1 (0–4095) được quy đổi thành **0–16 LED**. Trong chế độ này, biến trở thay đổi **mức hiển thị**, không phải tốc độ; chu kỳ cập nhật là 40 ms.

**Kết quả đã kiểm thử trên Wokwi:**

| Mức thử | ADC | Số LED sáng | Quan sát |
|---|---:|---:|---|
| Thấp | 881 | 3/16 | Vùng xanh lá |
| Trung bình | 2610 | 10/16 | Xanh lá và vàng/cam |
| Cao nhất | 4095 | 16/16 | Đủ 16 LED, có vùng đỏ |

Số LED tăng theo giá trị biến trở, khớp dữ liệu `VU: ADC=... LED=.../16` trong Terminal.

**Ảnh 6 – VU Meter mức thấp (3/16 LED):**

![MR2 - VU Meter mức thấp](img/KQ_BTMR2_1.png)

**Ảnh 7 – VU Meter mức trung bình (10/16 LED):**

![MR2 - VU Meter mức trung bình](img/KQ_BTMR2_2.png)

**Ảnh 8 – VU Meter mức cao (16/16 LED):**

![MR2 - VU Meter mức cao](img/KQ_BTMR2_3.png)

### 7.3. Mở rộng 3 – Đồng hồ giờ/phút/giây bằng ba màu (NTP)

**Thư mục:** `Lab17_BaiTapMoRong3/`

**Yêu cầu:** Thể hiện đồng hồ bằng ba kim LED màu khác nhau và đồng bộ thời gian NTP.

**Cách thực hiện:** Giữ năm hiệu ứng gốc, thêm chế độ thứ 6 `Dong ho NTP H/M/S`. ESP32-S3 kết nối Wi-Fi `Wokwi-GUEST`, lấy giờ NTP từ `pool.ntp.org` hoặc `time.google.com` với múi giờ **UTC+7**. Các kim được quy đổi sang 16 vị trí LED: **đỏ – giờ, xanh lá – phút, xanh dương – giây**. Khi kim trùng vị trí, các thành phần màu được cộng lại. Có thể nhập `TIME 08:30:00` để đặt giờ thủ công khi cần; nhập `NTP` để trở về chế độ thời gian mạng.

**Kết quả đã kiểm thử:** Terminal xác nhận chế độ `Dong ho NTP H/M/S` và in thời gian từ **10:28:09 đến 10:28:13** với tiền tố `NTP`. Vị trí kim được cập nhật, trong đó kim giây chuyển từ `S=2` sang `S=3`; vòng LED hiển thị các điểm màu tương ứng. Các giá trị `H`, `M`, `S` sau dấu `|` là **chỉ số vị trí LED**, không phải thời gian thật.

**Ảnh 9 – Đồng hồ NeoPixel ba kim đồng bộ NTP:**

![MR3 - Đồng hồ ba kim NTP](img/KQ_BTMR3.png)
