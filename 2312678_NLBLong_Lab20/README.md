# Lab 20 – Nhiệt điện trở NTC – đo nhiệt analog

**Mục tiêu:** Chuyển giá trị ADC sang nhiệt độ bằng phương trình Beta, lọc trung bình, hiển thị nhiệt kế đồ hoạ.

**Board sử dụng:** ESP32-S3-DevKitC-1.

## Linh kiện và sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| OLED SSD1306 128x64 (0x3C) | SDA / SCL | GPIO41 / GPIO40 |
| NTC 10k (β=3950) | OUT | GPIO2 (ADC1) |
| Nút nhấn RESET | 1 / 2 | GPIO4 / GND (INPUT_PULLUP) |

*Nguồn: VCC → 3V3, GND → GND (đã nối sẵn trong diagram.json).*

## Thư viện

- `adafruit/Adafruit SSD1306@^2.5.13`
- `adafruit/Adafruit GFX Library@^1.12.1`

Bài mở rộng 1 bổ sung `adafruit/DHT sensor library@^1.4.6` và `adafruit/Adafruit Unified Sensor@^1.1.15` để đọc DHT22.

## Cách chạy

1. Mở thư mục lab bằng VS Code, chạy **PlatformIO: Build**.
2. **F1 › Wokwi: Start Simulator**.

Mở riêng từng thư mục dự án:

| Nội dung | Thư mục |
|---|---|
| Bài gốc | `Lab20_ntc_thermistor_oled` |
| Bài mở rộng 1 | `Lab20_BaiTapMoRong1` |
| Bài mở rộng 2 | `Lab20_BaiTapMoRong2` |
| Bài mở rộng 3 | `Lab20_BaiTapMoRong3` |

Theo dõi OLED và Serial ở **115200 baud**. Bấm vào NTC để thay đổi nhiệt độ. Nút RESET màu xanh xoá min/max ở bài gốc, bài 1 và bài 2; ở bài 3, nút này xoá thống kê sai số và giữ giá trị REF.

## Kiến thức chính

NTC giảm điện trở khi nóng. Với cầu phân áp 10k, T = 1/(ln(R/R0)/β + 1/T0). Công thức trong code là dạng rút gọn Wokwi khuyến nghị cho ADC 12 bit.

## Thử nghiệm trên Wokwi

Kéo thanh trượt nhiệt độ của NTC, so sánh với giá trị OLED; nhấn RESET xoá min/max.

### Bài gốc

**Mô tả:** Đọc trung bình 16 mẫu ADC, tính nhiệt độ bằng phương trình Beta với β = 3950. Chương trình cập nhật mỗi 500 ms, hiển thị nhiệt độ, min/max và thanh nhiệt kế trên OLED.

**Kết quả:** Khi NTC ở mức 25°C, Serial hiển thị khoảng 24,99°C, OLED làm tròn thành 25,0°C. Min/max lưu các mức đã đo; sau khi nhấn RESET, cả hai trở về nhiệt độ hiện tại.

![Bài gốc trước khi RESET](img/KQ1.png)

**Hình 1.** OLED hiển thị 25,0°C, Serial khoảng 24,99°C; min/max vẫn giữ các mức nhiệt độ đã ghi nhận trước đó.

![Bài gốc sau khi RESET](img/KQ2.png)

**Hình 2.** Sau khi nhấn RESET tại mức 25°C, min và max đều hiển thị 25,0°C, xác nhận thống kê được xoá và bắt đầu lại.

## Bài tập mở rộng

1. So sánh NTC và DHT22 đặt cùng lúc.
2. Dùng phương trình Steinhart–Hart 3 hệ số.
3. Đo sai số khi bỏ bộ lọc 16 mẫu.

### Bài mở rộng 1 – So sánh NTC và DHT22 đặt cùng lúc

**Mô tả:** Thêm DHT22 có DATA nối GPIO14, VCC nối 3V3 và GND nối GND. Mỗi 2 giây, chương trình đọc NTC và DHT22, hiển thị hai nhiệt độ cùng độ chênh `dT = T_NTC − T_DHT22` trên OLED và Serial.

**Cách chạy:** Chỉnh cả hai cảm biến về 35°C, đợi số đo ổn định để so sánh. Sau đó giữ DHT22 ở 35°C và tăng nhiệt độ NTC. Trong Wokwi, cần chỉnh riêng từng cảm biến.

**Kết quả:** Khi cả hai cùng 35°C, dT bằng 0°C. Khi NTC đo được 42,405°C và DHT22 vẫn 35,000°C, dT tăng lên +7,405°C. Đây là độ chênh giữa hai cảm biến, không phải sai số so với nhiệt kế chuẩn.

![Hai cảm biến cùng ở mức 35 độ C](img/KQ_BTMR1_1.png)

**Hình 3.** NTC và DHT22 cùng đo 35,000°C, dT = +0,000°C. Các dòng DHT22 34,7°C và 34,3°C phía trên Serial là số đo trước khi điều chỉnh ổn định về 35°C.

![NTC nóng hơn DHT22](img/KQ_BTMR1_2.png)

**Hình 4.** NTC đo 42,405°C, DHT22 đo 35,000°C nên dT = +7,405°C; OLED làm tròn lần lượt thành 42,41°C, 35,00°C và +7,41°C.

### Bài mở rộng 2 – Dùng phương trình Steinhart–Hart 3 hệ số

**Mô tả:** Tính điện trở từ trung bình 16 mẫu ADC, sau đó chuyển sang nhiệt độ bằng phương trình Steinhart–Hart. Chương trình hiển thị thêm kết quả Beta trên cùng dữ liệu để đối chiếu.

```text
R = 10000 × ADC / (4095 − ADC)
T(°C) = 1 / (A + B × ln(R) + C × ln(R)^3) − 273.15
```

| Hệ số | Giá trị |
|---|---|
| A | 1.129148e-3 |
| B | 2.34125e-4 |
| C | 8.76741e-8 |

Bộ hệ số dùng để minh hoạ, chưa được hiệu chuẩn riêng cho NTC Wokwi β = 3950 nên OLED ghi `TI coeff: DEMO`.

**Cách chạy:** Đặt NTC lần lượt ở 25°C và 50°C, chờ số đo ổn định rồi đối chiếu SH, Beta và `dT = SH − Beta`.

**Kết quả:** Ở mức 25°C, hai phương pháp cùng cho khoảng 24,989°C. Ở mức 50°C, SH cho 50,106°C và Beta cho 50,012°C, chênh lệch +0,094°C. Kết quả cho thấy hai mô hình có thể lệch nhau; chưa thể kết luận SH chính xác hơn với bộ hệ số minh hoạ.

![So sánh Steinhart Hart và Beta ở 25 độ C](img/KQ_BTMR2_1.png)

**Hình 5.** Tại mức 25°C, ADC trung bình bằng 2048, điện trở khoảng 10004,88 Ω; SH và Beta cùng hiển thị 24,989°C. Giá trị dT = −0,000°C do làm tròn một độ chênh âm rất nhỏ.

![So sánh Steinhart Hart và Beta ở 50 độ C](img/KQ_BTMR2_2.png)

**Hình 6.** Tại mức 50°C, ADC trung bình bằng 1081, điện trở khoảng 3586,60 Ω; SH = 50,106°C, Beta = 50,012°C và dT = +0,094°C.

### Bài mở rộng 3 – Đo sai số khi bỏ bộ lọc 16 mẫu

**Mô tả:** Mỗi 500 ms, chương trình đọc một nhóm 16 mẫu ADC. Nhánh RAW dùng mẫu đầu tiên; nhánh AVG16 lấy trung bình cả nhóm rồi đổi sang nhiệt độ bằng cùng phương trình Beta. Cả hai được so sánh với REF bằng nhiệt độ đặt trên NTC.

OLED tự chuyển trang mỗi 4 giây để hiển thị số đo và thống kê. N là số cặp mẫu hợp lệ kể từ lần xoá gần nhất; R/F lần lượt tương ứng RAW/AVG16.

| Chỉ số | Ý nghĩa |
|---|---|
| Bias | Trung bình sai số có dấu |
| MAE | Trung bình trị tuyệt đối sai số |
| RMSE | Căn bậc hai của trung bình bình phương sai số |
| SD | Độ lệch chuẩn của sai số, thể hiện độ dao động |

**Cách chạy:**

1. Đặt NTC ở 25°C, chờ ổn định, gửi `REF 25` rồi Enter qua Serial của mô phỏng. Chờ N ≥ 20 và ghi kết quả.
2. Đặt NTC ở 50°C, chờ ổn định, gửi `REF 50` rồi Enter. Lệnh này cập nhật REF và xoá thống kê để bắt đầu lượt đo mới.
3. Chờ N ≥ 20 rồi so sánh RAW và AVG16. Có thể nhấn RESET hoặc gửi `RESET` để xoá thống kê, giữ nguyên REF.

**Kết quả:** Hai lượt đo cho kết quả như sau; các chỉ số sai số có đơn vị °C.

| REF | N | RAW | AVG16 | Bias RAW/AVG16 | MAE RAW/AVG16 | RMSE RAW/AVG16 | SD RAW/AVG16 |
|---|---|---|---|---|---|---|---|
| 25°C | 47 | 24,989°C | 24,989°C | −0,0110 / −0,0110 | 0,0110 / 0,0110 | 0,0110 / 0,0110 | 0 / 0 |
| 50°C | 25 | 50,012°C | 50,012°C | +0,0117 / +0,0117 | 0,0117 / 0,0117 | 0,0117 / 0,0117 | 0 / 0 |

RAW và AVG16 trùng nhau vì các mẫu ADC trong hai lượt mô phỏng ổn định, chưa có dao động để thể hiện tác dụng giảm nhiễu của bộ lọc. SD bằng 0 cho biết các số đo không thay đổi trong lượt thống kê, không có nghĩa là sai số so với REF bằng 0.

![Sai số RAW và AVG16 ở REF 25 độ C](img/KQ_BTMR3_1.png)

**Hình 7.** REF = 25°C, N = 47; RAW và AVG16 cùng đo 24,989°C. Bias khoảng −0,0110°C, MAE/RMSE khoảng 0,0110°C và SD = 0 ở cả hai nhánh.

![Sai số RAW và AVG16 ở REF 50 độ C](img/KQ_BTMR3_2.png)

**Hình 8.** REF = 50°C, N = 25; RAW và AVG16 cùng đo 50,012°C. Bias, MAE và RMSE khoảng 0,0117°C; SD = 0. Chênh lệch nhỏ giữa giá trị nhiệt độ in ra và thống kê là do số chữ số làm tròn khác nhau.

