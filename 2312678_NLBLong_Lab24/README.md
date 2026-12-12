# LAB 24 – MPU6050: Góc nghiêng và thước bọt khí

**Học phần:** IoT  
**Vi điều khiển:** ESP32-S3 DevKitC-1  
**Môi trường:** VS Code + PlatformIO + Wokwi  
**Bài làm:** Bài chính và 03 bài tập mở rộng

## 1. Mục tiêu

- Đọc dữ liệu gia tốc 3 trục và con quay hồi chuyển của MPU6050 thông qua giao tiếp I2C.
- Tính **Roll** và **Pitch** từ vectơ gia tốc trọng trường, hiển thị thước bọt khí trên OLED SSD1306.
- Sử dụng hai thiết bị có địa chỉ khác nhau trên cùng bus I2C.
- Thực hành bộ lọc bù (Complementary Filter), phát hiện rơi tự do và đếm bước chân bằng ngưỡng gia tốc.

## 2. Linh kiện và sơ đồ nối chân

| Linh kiện | Chân linh kiện | ESP32-S3 | Địa chỉ I2C |
|---|---|---|---|
| OLED SSD1306 128×64 | SDA / SCL | GPIO41 / GPIO40 | `0x3C` |
| MPU6050 | SDA / SCL | GPIO41 / GPIO40 | `0x68` |
| OLED và MPU6050 | VCC / GND | 3V3 / GND | — |

Cả OLED và MPU6050 cùng dùng SDA (GPIO41), SCL (GPIO40) nhưng không xung đột do có **địa chỉ I2C riêng**. Sơ đồ đã được khai báo trong `diagram.json` của từng project.

## 3. Thư viện

Các thư viện được quản lý qua `platformio.ini`:

```ini
lib_deps =
    adafruit/Adafruit SSD1306@^2.5.13
    adafruit/Adafruit GFX Library@^1.12.1
    adafruit/Adafruit MPU6050@^2.2.6
```

Ngoài ra, chương trình sử dụng `Wire.h`, `Arduino.h` và các hàm toán học của C++.

## 4. Cấu trúc thư mục

```text
2312678_NLBLong_Lab24/
├── Lab24_mpu6050_tilt_level/  # Bài chính
├── Lab24_BaiTapMoRong1/     # Bộ lọc bù
├── Lab24_BaiTapMoRong2/     # Phát hiện rơi tự do
├── Lab24_BaiTapMoRong3/     # Đếm bước chân
├── img/                     # Ảnh kết quả Wokwi
└── README.md
```

Mỗi project có riêng `src/main.cpp`, `platformio.ini`, `diagram.json` và `wokwi.toml`. **Bài chính sử dụng mã nguồn gốc được cung cấp**, các bài mở rộng được thực hiện riêng để không làm ảnh hưởng bài chính.

## 5. Cách chạy

1. Mở **một thư mục project** trong VS Code.
2. Chạy **PlatformIO: Build** để biên dịch và tải thư viện nếu cần.
3. Nhấn `F1` → **Wokwi: Start Simulator**.
4. Nhấn vào MPU6050 để thay đổi gia tốc các trục X/Y/Z hoặc tốc độ góc, rồi quan sát OLED và Wokwi Terminal.
5. Terminal sử dụng baud rate `115200`.

**Đơn vị:** Trong Wokwi, gia tốc được thiết lập theo `g`; thư viện Adafruit trả về `m/s²`. Tốc độ góc từ thư viện là `rad/s`, cần đổi sang độ/giây khi tích phân để tính góc.

## 6. Kiến thức chính

Với gia tốc ba trục `(ax, ay, az)`, góc nghiêng được tính theo:

\[
\mathrm{Roll}=\operatorname{atan2}(a_y,a_z)\,\frac{180}{\pi}
\]

\[
\mathrm{Pitch}=\operatorname{atan2}(-a_x,\sqrt{a_y^2+a_z^2})\,\frac{180}{\pi}
\]

Độ lớn vectơ gia tốc:

\[
|a|=\sqrt{a_x^2+a_y^2+a_z^2}
\]

Khi cảm biến đứng yên, `|a| ≈ 9,81 m/s² ≈ 1g`. Gia tốc kế thích hợp để ước lượng góc khi tĩnh; gyro đo tốc độ quay, hỗ trợ theo dõi biến thiên góc trong thời gian ngắn. Các bài mở rộng kết hợp hoặc khai thác những dữ liệu này.

## 7. Bài chính – Góc nghiêng và thước bọt khí

**Thư mục:** `Lab24_mpu6050_tilt_level`

Chương trình đọc MPU6050 qua I2C, tính Roll/Pitch và vẽ thước bọt khí trên OLED. Khi `|Roll| < 2°` và `|Pitch| < 2°`, OLED hiện **`CAN BANG`**. Khi thay đổi gia tốc X/Y, góc nghiêng và vị trí bọt khí thay đổi tương ứng.

**Kết quả đã thử trên Wokwi:**

| Trường hợp | Giá trị ghi nhận | Nhận xét |
|---|---|---|
| Đặt cân bằng | Roll ≈ 0°, Pitch ≈ 0° | Bọt khí ở tâm, hiển thị `CAN BANG` |
| Nghiêng trục X | Pitch ≈ −26,6°, Roll ≈ 0° | Bọt khí dịch chuyển theo Pitch |
| Nghiêng trục Y | Roll ≈ +26,6°, Pitch ≈ 0° | Bọt khí dịch chuyển theo Roll |

**Ảnh minh chứng:**

![Bài chính – Trạng thái cân bằng, Roll và Pitch gần 0 độ](img/KQ1.png)

*Hình 1. MPU6050 cân bằng, bọt khí ở tâm và góc nghiêng gần 0°.*

![Bài chính – Nghiêng theo trục X, Pitch âm 26,6 độ](img/KQ2.png)

*Hình 2. Khi thay đổi gia tốc trục X, Pitch khoảng −26,6°.*

![Bài chính – Nghiêng theo trục Y, Roll dương 26,6 độ](img/KQ3.png)

*Hình 3. Khi thay đổi gia tốc trục Y, Roll khoảng +26,6°.*

## 8. Bài tập mở rộng

### 8.1. Bài tập mở rộng 1 – Bộ lọc bù (Complementary Filter)

**Thư mục:** `Lab24_BaiTapMoRong1`

Bộ lọc bù kết hợp góc dự đoán từ gyro và góc suy ra từ gia tốc kế:

\[
\theta = 0.98\,(\theta_{\text{trước}}+\omega\,\Delta t)+0.02\,\theta_{\text{acc}}
\]

Trong chương trình, `dt` được tính từ `micros()` và gyro được đổi từ `rad/s` sang độ/s. Khi độ lớn gia tốc quá nhỏ (`|a| ≤ 4 m/s²`), code tạm chỉ tích phân gyro để tránh dùng góc gia tốc không đáng tin cậy. OLED hiển thị góc đã lọc; Terminal hiển thị đồng thời `ACC R/P`, `LOC R/P` và `dt`.

**Kết quả đã thử trên Wokwi:**

| Thử nghiệm | Kết quả ghi nhận |
|---|---|
| Cân bằng | Góc gia tốc và góc lọc gần 0°; `dt ≈ 0,073 s` |
| Nghiêng X | `ACC P = −26,6°`, `LOC P` hội tụ từ khoảng −25,7° đến −26,2° |
| Nghiêng Y | `ACC R = +26,6°`, `LOC R` tăng dần từ khoảng +23,5° đến +25,2° |
| Tác động gyro X | Khi duy trì tốc độ góc, `LOC R` tăng lên khoảng 62° trong khi `ACC R` vẫn +26,6° |
| Đưa gyro X về 0 | Đã quan sát trong buổi thử nghiệm góc lọc trở về khoảng +26,6° (ảnh phục hồi chưa nằm trong ZIP minh chứng này) |

**Ảnh minh chứng:**

![Mở rộng 1 – Cân bằng, góc gia tốc và góc lọc gần 0](img/KQ_BTMR1_1.png)

*Hình 4. Khởi động ở trạng thái cân bằng, góc sau lọc gần 0°.*

![Mở rộng 1 – Lọc bù góc Pitch khi nghiêng trục X](img/KQ_BTMR1_2.png)

*Hình 5. Khi nghiêng X, góc Pitch lọc tiến dần về −26,6°.*

![Mở rộng 1 – Lọc bù góc Roll khi nghiêng trục Y](img/KQ_BTMR1_3.png)

*Hình 6. Khi nghiêng Y, góc Roll lọc tiến dần về +26,6°.*

![Mở rộng 1 – Góc lọc thay đổi khi tác động gyro](img/KQ_BTMR1_4.png)

*Hình 7. Thử gyro: `LOC R` khoảng 62° khi `ACC R` khoảng 26,6°.*

![Mở rộng 1 – Ảnh bổ sung giai đoạn tác động gyro](img/KQ_BTMR1_5.png)

*Hình 8. Ảnh bổ sung ghi nhận `LOC R` khoảng 62° trong giai đoạn thử gyro (không phải ảnh góc hồi về).* 

### 8.2. Bài tập mở rộng 2 – Phát hiện rơi tự do

**Thư mục:** `Lab24_BaiTapMoRong2`

Chương trình tính `|a|` theo ba trục gia tốc. Khi `|a| < 0,30g` liên tục ít nhất **150 ms**, hệ thống phát hiện `ROI TU DO` và tăng bộ đếm sự kiện. Khi `|a| > 0,50g`, trạng thái trở về `BINH THUONG`. Hai ngưỡng khác nhau giúp hạn chế thay đổi trạng thái liên tục.

**Kết quả đã thử trên Wokwi:**

| Giai đoạn | Gia tốc | Trạng thái | Bộ đếm |
|---|---|---|---:|
| Ban đầu | 9,81 m/s² (1,00g) | `BINH THUONG` | 0 |
| Mô phỏng rơi tự do | 0,00 m/s² (0,00g) | `ROI TU DO` | 1 |
| Phục hồi | 9,81 m/s² (1,00g) | `BINH THUONG` | 1 |

Bộ đếm không tự tăng liên tục trong cùng một lần rơi. Thử nghiệm được thực hiện bằng thay đổi thông số MPU6050 trong Wokwi, **không làm rơi phần cứng thật**.

**Ảnh minh chứng:**

![Mở rộng 2 – Gia tốc bình thường và bộ đếm 0](img/KQ_BTMR2_1.png)

*Hình 9. Ban đầu cảm biến chịu 1g, trạng thái bình thường, `dem:0`.*

![Mở rộng 2 – Gia tốc bằng 0 và phát hiện rơi tự do](img/KQ_BTMR2_2.png)

*Hình 10. Khi ba trục gia tốc đều bằng 0, hệ thống báo `ROI TU DO`, `dem:1`.*

![Mở rộng 2 – Khôi phục gia tốc 1g, duy trì bộ đếm 1](img/KQ_BTMR2_3.png)

*Hình 11. Sau khi phục hồi về 1g, trạng thái trở lại bình thường và bộ đếm vẫn bằng 1.*

### 8.3. Bài tập mở rộng 3 – Đếm bước chân đơn giản

**Thư mục:** `Lab24_BaiTapMoRong3`

Chương trình đếm một bước khi `|a| ≥ 1,18g` trong trạng thái sẵn sàng. Chỉ cho phép đếm bước mới sau khi gia tốc giảm về `|a| ≤ 1,08g`, đồng thời yêu cầu tối thiểu **300 ms** giữa hai bước hợp lệ. Cơ chế này giúp tránh đếm lặp khi giữ cảm biến ở mức gia tốc cao.

**Cách thử:** Giữ `accelX = accelY = 0g`, lần lượt đổi `accelZ` từ `1,0g` lên `1,5g` rồi trở về `1,0g`. Lặp lại các xung cách nhau đủ thời gian.

**Kết quả đã thử trên Wokwi:**

| Giai đoạn | `|a|` | Bộ đếm | Trạng thái |
|---|---|---:|---|
| Đứng yên | 1,00g | 0 | `SAN SANG` |
| Một xung gia tốc | 1,50g | 1 | `CHO HA` |
| Ba xung hợp lệ | 1,50g | 3 | `CHO HA` |

Khi giữ `1,50g`, số bước không tăng liên tục. Đây là **thuật toán mô phỏng đếm bước theo ngưỡng**, chưa phải bộ đếm bước có hiệu chuẩn cho chuyển động đi bộ thực tế.

**Ảnh minh chứng:**

![Mở rộng 3 – Đứng yên 1g, chưa đếm bước](img/KQ_BTMR3_1.png)

*Hình 12. Gia tốc 1g, hệ thống ở trạng thái sẵn sàng và `steps:0`.*

![Mở rộng 3 – Phát hiện bước đầu tiên](img/KQ_BTMR3_2.png)

*Hình 13. Tăng gia tốc lên 1,5g, bộ đếm tăng thành `steps:1` và chờ hạ gia tốc.*

![Mở rộng 3 – Đếm đủ ba bước và không đếm trùng](img/KQ_BTMR3_3.png)

*Hình 14. Sau ba xung hợp lệ, bộ đếm đạt `steps:3`; giữ 1,5g không làm tăng thêm bước.*
