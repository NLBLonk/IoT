# Lab 14 – Đồ thị thời gian thực trên OLED

## Mục tiêu

Thu thập dữ liệu định kỳ vào bộ đệm vòng (ring buffer) và vẽ đồ thị cuộn.

**Board sử dụng:** ESP32-S3-DevKitC-1.

## Linh kiện và sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
| --- | --- | --- |
| OLED SSD1306 128x64 (0x3C) | SDA / SCL | GPIO41 / GPIO40 |
| Biến trở | SIG | GPIO1 (ADC1) |
| Nút nhấn PAUSE | 1 / 2 | GPIO4 / GND (INPUT_PULLUP) |

*Nguồn: VCC → 3V3, GND → GND (đã nối sẵn trong diagram.json).*

## Thư viện

- `adafruit/Adafruit SSD1306@^2.5.13`
- `adafruit/Adafruit GFX Library@^1.12.1`

## Cách chạy

1. Mở thư mục của bài cần chạy bằng VS Code, chạy **PlatformIO: Build**.
2. Nhấn **F1 → Wokwi: Start Simulator**.
3. Xoay biến trở để thay đổi tín hiệu. Nhấn **PAUSE** để dừng hoặc tiếp tục thu thập và vẽ dữ liệu.

## Kiến thức chính

Bộ đệm vòng lưu N mẫu gần nhất với chỉ số head quay vòng theo modulo, không cần dịch mảng. Định dạng `tên:giá_trị` dùng được với Serial Plotter.

## Thử nghiệm trên Wokwi

Xoay biến trở thấy đồ thị cuộn sang trái; đường nét đứt là trung bình.

### Bài gốc – Đồ thị tín hiệu biến trở

**Thư mục:** `Lab14_oled_realtime_graph/`

- **Mô tả:** Đọc giá trị biến trở tại GPIO1 theo khoảng lấy mẫu 50 ms, lưu 128 mẫu gần nhất vào bộ đệm vòng và vẽ lên OLED với trục Y từ 0 đến 4095. Đường liền biểu diễn tín hiệu, đường ngang nét đứt biểu diễn giá trị trung bình của các mẫu đang lưu. Serial in giá trị theo dạng `pot:giá_trị`.
- **Kết quả:** OLED hiển thị đồ thị thay đổi theo tín hiệu biến trở và đường trung bình. Serial có giá trị `pot:2398`. Ở ảnh thứ hai, màn hình hiển thị giá trị cuối là 0 và trạng thái `PAUSE`.

**Hình ảnh kết quả:**

![Đồ thị biến trở và dữ liệu Serial của bài gốc](img/KQ1.png)

*Hình 1. Đồ thị tín hiệu biến trở trên OLED và giá trị đọc được trên Serial.*

![Bài gốc ở trạng thái PAUSE](img/KQ2.png)

*Hình 2. Màn hình hiển thị PAUSE sau khi nhấn nút tạm dừng.*

## Bài tập mở rộng

### 1. Tự động co giãn trục Y theo min/max.

**Thư mục:** `Lab14_BaiTapMoRong1/`

- **Mô tả:** Tìm giá trị nhỏ nhất và lớn nhất trong các mẫu đang lưu để tự điều chỉnh trục Y. Màn hình hiển thị khoảng trục theo dạng `Y:min..max`. Khi các mẫu bằng nhau, chương trình mở rộng khoảng hiển thị để tránh chia cho 0.
- **Kết quả:** OLED hiển thị khoảng trục Y theo dữ liệu trong bộ đệm, đồ thị và đường trung bình. Ảnh kết quả cho thấy giá trị hiện tại là 833, trung bình là 1222 và trạng thái `PAUSE`.

**Hình ảnh kết quả:**

![Đồ thị với trục Y tự động theo min và max](img/KQ_BTMR1.png)

*Hình 3. Trục Y được xác định theo min/max của các mẫu đang lưu.*

### 2. Vẽ 2 kênh (biến trở + LDR) cùng lúc.

**Thư mục:** `Lab14_BaiTapMoRong2/`

- **Mô tả:** Giữ biến trở ở GPIO1, thêm cảm biến ánh sáng LDR với chân AO nối GPIO2, VCC nối 3V3 và GND nối GND. Hai kênh được lấy mẫu cùng lúc và lưu vào hai bộ đệm vòng. Đường liền biểu diễn biến trở, các điểm cách quãng biểu diễn LDR; Serial in cả `pot` và `ldr`.
- **Kết quả:** OLED hiển thị đồng thời hai đường tín hiệu. Giá trị `P1533 L861` trên màn hình khớp với `pot:1533 ldr:861` trên Serial. Ảnh chụp cho thấy chương trình đang ở trạng thái `PAUSE`.

**Hình ảnh kết quả:**

![Mô hình hai kênh biến trở và LDR](img/KQ_BTMR2_1.png)

*Hình 4. Mô hình có thêm LDR và dữ liệu của hai kênh trên Serial.*

![Cận cảnh OLED hiển thị hai kênh](img/KQ_BTMR2_2.png)

*Hình 5. OLED hiển thị đồng thời tín hiệu biến trở và LDR.*

### 3. Thêm bộ lọc trung bình trượt và so sánh với tín hiệu thô.

**Thư mục:** `Lab14_BaiTapMoRong3/`

- **Mô tả:** Tính trung bình trượt của 8 mẫu biến trở gần nhất. Khi chưa đủ 8 mẫu, lấy trung bình theo số mẫu thực tế. Vẽ tín hiệu thô bằng các điểm cách quãng và tín hiệu đã lọc bằng đường liền; Serial in hai giá trị `raw` và `filtered` để so sánh.
- **Kết quả:** Đường tín hiệu đã lọc có chuyển tiếp mượt hơn và phản ứng chậm hơn khi tín hiệu thô thay đổi đột ngột. Serial cho thấy khi `raw` đạt 3747, `filtered` tăng dần rồi đạt 3747. Khi tín hiệu ổn định, OLED hiển thị `R3747 F3747 PAUSE`.

**Hình ảnh kết quả:**

![Mô hình và dữ liệu tín hiệu thô so với tín hiệu đã lọc](img/KQ_BTMR3_1.png)

*Hình 6. Serial hiển thị tín hiệu thô và kết quả lọc trung bình trượt.*

![Cận cảnh đồ thị so sánh tín hiệu thô và tín hiệu đã lọc](img/KQ_BTMR3_2.png)

*Hình 7. OLED hiển thị hai đường tín hiệu; giá trị thô và đã lọc bằng nhau khi đầu vào ổn định.*
