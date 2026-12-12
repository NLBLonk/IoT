# Lab 13 – OLED SSD1306 – chữ, hình, bitmap, animation

*Phần 2 – Hiển thị (LCD, OLED, LED matrix, TFT)* · Board: **ESP32-S3-DevKitC-1** (Wokwi + PlatformIO)

## Mục tiêu

Làm quen thư viện đồ hoạ Adafruit GFX: bộ đệm khung hình, `display()`, hệ toạ độ điểm ảnh. Mở rộng thực hành bitmap 1-bit, font tuỳ chỉnh và đo tốc độ khung hình (FPS).

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| OLED SSD1306 128×64 (0x3C) | SDA / SCL | GPIO41 / GPIO40 |
| OLED SSD1306 128×64 | VCC / GND | 3V3 / GND |

Cả bài gốc và ba bài mở rộng đều dùng cùng một sơ đồ; không cần thêm linh kiện.

## Thư viện (tự cài qua `lib_deps`)

- `adafruit/Adafruit SSD1306@^2.5.13`
- `adafruit/Adafruit GFX Library@^1.12.1`

## Cách chạy

1. Mở riêng từng thư mục dự án bằng VS Code có PlatformIO IDE và Wokwi Simulator.
2. Chạy **PlatformIO: Build** (hoặc `pio run`) để tạo firmware cho dự án đang mở.
3. Nhấn **F1 → Wokwi: Start Simulator**; Wokwi dùng `wokwi.toml` và `diagram.json` trong thư mục dự án.
4. Quan sát các trang tự chuyển, đồng thời mở Wokwi Serial Monitor ở **115200 baud** khi kiểm tra bài mở rộng 3.

## Kiến thức chính

SSD1306 giữ bộ đệm 128×64 bit trong RAM; các hàm vẽ cập nhật bộ đệm, `display()` truyền nội dung qua I2C. `PROGMEM` lưu dữ liệu bitmap trong bộ nhớ chương trình. Adafruit GFX hỗ trợ `drawBitmap()` và font tuỳ chỉnh trong `Fonts/`. FPS được tính từ số khung hình thực sự xử lý chia cho thời gian thực tế.

## Thử nghiệm trên Wokwi

### Bài chính – Chữ, hình, bitmap và animation

**Thư mục:** `Lab13_oled_ssd1306_basic/`

- **Chức năng:** Màn hình tự lần lượt hiển thị 5 trang: chữ nhiều cỡ, hình học, bitmap ngôi nhà, bóng nảy và chế độ đảo màu.
- **Kết quả mong đợi:** Nội dung các trang hiển thị đúng; bóng di chuyển và phản xạ tại viền màn hình. Chương trình gốc được giữ nguyên.
- **Kết quả mô phỏng:** OLED hiển thị đủ năm trang theo thứ tự, bao gồm chữ ở nhiều kích thước, hình học, bitmap ngôi nhà, quả bóng nảy trong khung và đảo màu. Các ảnh chụp ghi nhận từng trang hiển thị.

**Trang 1 – Hiển thị chữ với nhiều kích thước:**

![Trang chữ trên OLED](img/KQ1.png)

**Trang 2 – Vẽ hình học (chữ nhật, tròn, tam giác):**

![Trang hình học OLED](img/KQ2.png)

**Trang 3 – Bitmap ngôi nhà và Smart Home Lab:**

![Trang bitmap ngôi nhà](img/KQ3.png)

**Trang 4 – Khung hoạt hình bóng nảy:**

![Khung hình animation quả bóng](img/KQ4.png)

**Trang 5 – Đảo màu màn hình:**

![Trang đảo màu OLED](img/KQ5.png)

## Bài tập mở rộng

### 1. Tự vẽ logo DLU và hiển thị bằng bitmap

**Thư mục:** `Lab13_BaiTapMoRong1/`

- **Yêu cầu:** Tạo bitmap đơn sắc và hiển thị biểu trưng DLU trên OLED.
- **Cách thực hiện:** Tự dựng **biểu trưng DLU cách điệu** (vòng tròn, ngôi sao, đồi núi) thành PNG 56×56, chuyển thành mảng byte **1-bit định dạng tương đương image2cpp**, lưu tại `include/dlu_logo.h` trong `PROGMEM`. Hiển thị bằng `oled.drawBitmap()` ở trang bitmap. PNG nguồn lưu ở `assets/dlu_logo_monochrome.png`, **không phải ảnh chụp kết quả**.
- **Lưu ý:** Đây là phiên bản đơn sắc cách điệu theo đặc trưng nhận diện của trường, không phải bản sao chính xác logo DLU chính thức; môi trường hiện tại không tải được tệp logo chính thức từ trang trường và không trực tiếp chạy ứng dụng image2cpp.
- **Kết quả mong đợi:** OLED hiển thị biểu trưng, chữ `DLU`, `DA LAT`, `UNIVERSITY`; các trang còn lại vẫn hoạt động.
- **Kết quả mô phỏng:** Biểu trưng DLU đơn sắc cách điệu được hiển thị cùng các dòng chữ trên OLED; hình nằm trong vùng hiển thị.

![Biểu trưng DLU cách điệu trên OLED](img/KQ_BTMR1.png)

### 2. Dùng font FreeSans9pt7b

**Thư mục:** `Lab13_BaiTapMoRong2/`

- **Yêu cầu:** Dùng font trong `Fonts/FreeSans9pt7b.h` để hiển thị chữ trên OLED.
- **Cách thực hiện:** Include `Fonts/FreeSans9pt7b.h`, gọi `oled.setFont(&FreeSans9pt7b)` và căn vị trí chữ theo **đường cơ sở (baseline)**. Sau đó đặt lại font mặc định bằng `oled.setFont(NULL)` để không ảnh hưởng các trang khác.
- **Kết quả mong đợi:** Trang chữ hiển thị ba dòng `DLU OLED`, `FreeSans 9pt`, `ESP32-S3` bằng font FreeSans; trang hình, bitmap, animation và đảo màu vẫn hoạt động.
- **Kết quả mô phỏng:** OLED hiển thị được các dòng `DLU OLED`, `FreeSans 9pt` và `ESP32-S3` khi ở chế độ nền đen cũng như nền trắng. Font được cấu hình trong mã nguồn bằng `FreeSans9pt7b.h`.

**Nền đen, chữ trắng:**

![Font FreeSans nền đen](img/KQ_BTMR2_1.png)

**Nền trắng, chữ đen:**

![Font FreeSans nền trắng](img/KQ_BTMR2_2.png)

### 3. Đo FPS của animation

**Thư mục:** `Lab13_BaiTapMoRong3/`

- **Yêu cầu:** Tính và hiển thị tốc độ khung hình của hoạt cảnh bóng nảy.
- **Cách thực hiện:** Đếm số khung hình và đo thời gian bằng `millis()`, tính `FPS = số khung hình × 1000 / thời gian (ms)`. Cập nhật FPS theo cửa sổ khoảng 1 giây trên OLED/Serial, cuối 60 khung hình in FPS trung bình. Giữ `delay(30)` của bài gốc làm mốc so sánh; phép đo tính cả thời gian truyền I2C và delay.
- **Kết quả mong đợi:** Ở trang bóng nảy, Serial Monitor xuất các dòng `FPS hien tai` và `FPS trung binh` với **giá trị đo được**, không ấn định số FPS trước khi mô phỏng.
- **Kết quả mô phỏng:** FPS hiện tại hiển thị khoảng **16,11–16,14 khung hình/giây**; FPS trung bình được in trên Serial là **16,12 FPS (60 khung hình / 3722 ms)**. Đây là các số đo quan sát được trong lần chạy Wokwi, không phải giới hạn cố định của phần cứng.

**Hiển thị FPS hiện tại trên OLED và Serial Monitor:**

![FPS hiện tại trong mô phỏng](img/KQ_BTMR3_1.png)

**Hiển thị FPS trung bình trên Serial Monitor:**

![FPS trung bình trong mô phỏng](img/KQ_BTMR3_2.png)
