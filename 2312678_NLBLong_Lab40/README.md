# Lab 40 – Web dashboard cảm biến + biểu đồ lịch sử

**Sinh viên:** Nguyễn Lê Bảo Long · **MSSV:** 2312678 · **Lớp:** CTK47MMT

*Phần 4 – Web, WebSocket, MQTT (phát triển từ project mẫu)* · Board: **ESP32-S3-DevKitC-1** (Wokwi + PlatformIO)

## Mục tiêu

Xây dựng dashboard đọc API định kỳ, lưu lịch sử trong RAM, vẽ biểu đồ bằng `<canvas>` thuần (không cần Internet phía trình duyệt).

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| LCD1602 I2C (0x27) | SDA / SCL | GPIO41 / GPIO40 |
| DHT22 | SDA (DATA) | GPIO14 |
| Cảm biến ánh sáng (LDR) | AO | GPIO2 (ADC1) |
| Biến trở | SIG | GPIO1 (ADC1) |

Nguồn: VCC → `3V3`, GND → `GND` (đã nối sẵn trong `diagram.json`).

## Thư viện (tự cài qua `lib_deps`)

- `marcoschwartz/LiquidCrystal_I2C@^1.1.4`
- `adafruit/DHT sensor library@^1.4.6`
- `adafruit/Adafruit Unified Sensor@^1.1.15`
- `bblanchon/ArduinoJson@^7.2.1`

## Cách chạy

1. Mở thư mục lab này bằng VS Code (đã cài PlatformIO IDE và Wokwi Simulator).
2. `PlatformIO: Build` (hoặc `pio run`).
3. `F1 → Wokwi: Start Simulator` – Wokwi đọc `wokwi.toml` và `diagram.json`.
4. Mở trình duyệt `http://localhost:8180` (Wokwi chuyển tiếp tới cổng 80 của ESP32).

## Cấu trúc bài nộp

Mở riêng từng thư mục có `platformio.ini` để Build và chạy. Bài gốc giữ nguyên mã nguồn, cấu hình và sơ đồ từ ZIP đề bài.

| Nội dung | Thư mục |
|---|---|
| Bài gốc | `Lab40_web_sensor_dashboard` |
| Mở rộng 1 – Tải CSV | `Lab40_BaiTapMoRong1` |
| Mở rộng 2 – Vùng cảnh báo | `Lab40_BaiTapMoRong2` |
| Mở rộng 3 – So sánh polling | `Lab40_BaiTapMoRong3` |

Ba bài mở rộng độc lập, mỗi bản thực hiện một yêu cầu. `README.md` ở thư mục chung, `img` chứa ảnh kết quả bài gốc và ba bài mở rộng. Đã bỏ dữ liệu Build khỏi gói nộp.

**Kiểm tra thực hiện ngày 24/10/2026:** Đã chạy Wokwi và xem dashboard bằng trình duyệt. Bài gốc hiển thị cảm biến và biểu đồ; BTMR1 tải được lịch sử CSV; BTMR2 hiển thị vùng và thẻ cảnh báo khi vượt ngưỡng. BTMR3 đã có hai lượt đo 200 ms và 2000 ms với kết quả heap, tốc độ API, độ trễ và số lỗi. CPU vẫn trả `N/A` (0 mẫu CPU hợp lệ), do đó chưa có kết quả so sánh tải CPU. Các ảnh bên dưới là kết quả quan sát, không coi `N/A` là CPU 0%.

## Kiến thức chính

Polling: trình duyệt hỏi mỗi 2 s. Đơn giản nhưng tốn băng thông và có độ trễ – Lab 42 sẽ thay bằng WebSocket. Giá trị NaN được trả về `null` để JSON hợp lệ.

## Thử nghiệm trên Wokwi

Mở trang, thay đổi DHT22/LDR/biến trở trên Wokwi; chọn đại lượng trong ô biểu đồ.

## Bài tập mở rộng

1. Thêm nút tải lịch sử dạng CSV (`/api/history.csv`).
2. Tô vùng cảnh báo khi vượt ngưỡng.
3. So sánh tải CPU/heap khi polling 200 ms và 2 s.

### Bài gốc – Dashboard cảm biến

**Mô tả:** ESP32 đọc DHT22, LDR và biến trở mỗi 2 giây, cập nhật LCD và giữ tối đa 60 mẫu trong RAM. Trình duyệt lấy `/api/sensors` mỗi 2 giây, `/api/history` mỗi 4 giây và vẽ bằng canvas. Không cần CDN hoặc thư viện biểu đồ bên ngoài.

**Cách thử:** Mở riêng `Lab40_web_sensor_dashboard`, Build, chạy Wokwi rồi truy cập `http://localhost:8180`. Thay đổi DHT22/LDR/biến trở, đợi vài chu kỳ và lần lượt chọn bốn đại lượng. Chỉ chạy một mô phỏng sử dụng cổng 8180 tại một thời điểm.

**Kết quả cần quan sát:** Các thẻ hiển thị giá trị cảm biến, LCD cập nhật và biểu đồ thay đổi. Sau khoảng hai phút mô phỏng, mẫu mới thay mẫu cũ. Dừng/khởi động lại ESP32 sẽ mất lịch sử. 

**Kết quả thực hiện:** Dashboard mở tại `localhost:8180`, hiển thị nhiệt độ 43,0°C, độ ẩm 65,0%, ánh sáng 329,6 lux và biến trở 1805 ADC. LCD hiển thị nhiệt độ/độ ẩm tương ứng; biểu đồ ghi nhận nhiệt độ tăng từ 28°C lên 43°C.

![Kết quả bài gốc](img/KQ.png)

*Hình 1. Dashboard và LCD hiển thị cảm biến; biểu đồ lưu lại thay đổi nhiệt độ.*

### Bài mở rộng 1 – Tải lịch sử dạng CSV

**Mô tả:** Nút **Tải lịch sử CSV** gọi `GET /api/history.csv`, trả `text/csv; charset=utf-8` cùng tên tải `history.csv`. File lấy tối đa 60 mẫu đang có, từ cũ đến mới; không ghi vào flash hoặc thẻ nhớ. Mỗi mẫu lưu thời gian lấy mẫu theo uptime, không phải giờ thực.

```csv
uptime_s,temperature_c,humidity_pct,lux,pot_adc
```

Mẫu nhiệt độ, độ ẩm hoặc ánh sáng không hợp lệ được để trống ở cột tương ứng. Khi chưa có mẫu, CSV vẫn có dòng tiêu đề. Tải nhiều lần không xoá lịch sử. Bản mở rộng gửi `null` cho số không hữu hạn trong JSON và không nối đường biểu đồ qua mẫu `null`. ADC LDR ở hai đầu 0/4095 được xem là bão hoà, không suy ra một giá trị lux giả.

**Cách thử:**

1. Mở `Lab40_BaiTapMoRong1`, Build, chạy Wokwi và mở `http://localhost:8180`.
2. Đợi khoảng 10 giây mô phỏng, thay đổi cảm biến rồi nhấn **Tải lịch sử CSV**.
3. Mở file bằng Excel hoặc trình soạn thảo; kiểm tra tiêu đề, năm cột và uptime tăng theo thứ tự.
4. Chạy hơn 120 giây mô phỏng rồi tải lại: tối đa 60 dòng dữ liệu, cộng một dòng tiêu đề. Có thể đối chiếu trực tiếp với `/api/history`.

**Kết quả mong đợi:** Trình duyệt tải `history.csv`, dữ liệu mới nhất khớp lịch sử RAM tại thời điểm tải. 

**Kết quả thực hiện:** Dashboard có nút **Tải lịch sử CSV** và biểu đồ nhiệt độ tăng từ 28°C lên 35,1°C. File `history.csv` tải về mở được bằng Excel, có tiêu đề đủ năm trường và 30 mẫu từ giây 2 đến giây 60. Các dòng từ giây 46 có nhiệt độ 35,1°C, phù hợp thay đổi trên biểu đồ. Độ ẩm 65,0%, ánh sáng 904,6 lux và biến trở 0 ADC. Excel chưa tách dấu phẩy nên các trường đang nằm chung trong cột A; nội dung CSV vẫn giữ đủ năm trường.

![Dashboard bài mở rộng 1](img/KQ_BTMR1_1.png)

*Hình 2. Dashboard BTMR1 có nút tải CSV và lịch sử nhiệt độ thay đổi.*

![File CSV bài mở rộng 1](img/KQ_BTMR1_2.png)

*Hình 3. File history.csv tải về có tiêu đề và 30 mẫu dữ liệu.*

### Bài mở rộng 2 – Tô vùng cảnh báo vượt ngưỡng

**Mô tả:** Biểu đồ có hai ngưỡng riêng cho từng đại lượng. Vùng thấp hơn ngưỡng dưới và cao hơn ngưỡng trên được tô đỏ nhạt; các đường ngưỡng nét đứt màu đỏ. Thẻ giá trị cũng đổi màu khi mẫu hiện tại nằm ngoài khoảng. Giá trị bằng ngưỡng vẫn thuộc khoảng cho phép.

| Đại lượng | Ngưỡng dưới mặc định | Ngưỡng trên mặc định |
|---|---:|---:|
| Nhiệt độ | 18 °C | 30 °C |
| Độ ẩm | 30 %RH | 70 %RH |
| Ánh sáng | 100 lux | 1000 lux |
| Biến trở | 0 ADC | 3000 ADC |

Đây là ngưỡng minh hoạ cho bài học. Có thể sửa hai ô rồi nhấn **Áp dụng**; chỉ nhận hai số hữu hạn với ngưỡng dưới nhỏ hơn ngưỡng trên. Ngưỡng nằm trong RAM của trang trình duyệt; tải lại trang trả về mặc định. Vùng cảnh báo vẫn hiển thị khi toàn bộ mẫu nằm trong khoảng; trục tung tự mở rộng để bao gồm hai ngưỡng.

**Cách thử:**

1. Mở `Lab40_BaiTapMoRong2`, Build, chạy Wokwi và mở dashboard.
2. Chọn nhiệt độ, đặt DHT22 khoảng 25 °C: thẻ bình thường. Đổi lên 35 °C, đợi ít nhất một chu kỳ lấy mẫu và cập nhật trang tự động.
3. Quan sát điểm đo nằm trong vùng đỏ phía trên, thẻ nhiệt độ đổi màu và dòng trạng thái cảnh báo.
4. Đặt nhiệt độ xuống 15 °C để thử vùng dưới. Thử nhập ngưỡng dưới lớn hơn ngưỡng trên để kiểm tra từ chối.

**Kết quả mong đợi:** Vùng đỏ và cảnh báo thay đổi đúng theo đại lượng đang chọn; giá trị lỗi hiện `--`, không biến thành 0 trên đường biểu đồ. 

**Kết quả thực hiện:** Đặt ngưỡng nhiệt độ 18–30°C và tăng DHT22 lên 35°C. Thẻ nhiệt độ đổi nền/viền đỏ, xuất hiện thông báo **Cảnh báo: ngoài ngưỡng**. Biểu đồ có đường ngưỡng đỏ nét đứt tại 30°C và vùng đỏ nhạt phía trên; đường nhiệt độ tăng vào vùng cảnh báo. Ảnh xác nhận trường hợp vượt ngưỡng trên, chưa dùng để kết luận đã kiểm thử cả ngưỡng dưới hoặc dữ liệu nhập sai.

![Cảnh báo bài mở rộng 2](img/KQ_BTMR2.png)

*Hình 4. Nhiệt độ 35°C vượt ngưỡng trên 30°C, thẻ và vùng biểu đồ chuyển cảnh báo.*

### Bài mở rộng 3 – So sánh polling 200 ms và 2 giây

**Mô tả:** Có bộ chọn chu kỳ và nút **Đo chế độ đang chọn (70 giây)**. Hai chế độ dùng cùng giao diện, cùng lịch sử 60 mẫu và cùng nhịp đọc cảm biến 2 giây. Mỗi lượt polling gọi lần lượt `/api/sensors` và `/api/history`; không tạo yêu cầu polling chồng nhau. Khi mạng chậm, chu kỳ thực tế có thể dài hơn lựa chọn. Polling nhanh không làm DHT22 lấy mẫu nhanh hơn.

`GET /api/metrics` cung cấp:

| Trường | Ý nghĩa |
|---|---|
| `cpu_cores_pct` | Phần trăm bận của từng lõi theo chênh lệch thời gian tác vụ idle |
| `cpu_avg_pct` | Trung bình tải của các lõi, không cộng thành thang 200% |
| `cpu_window_ms`, `cpu_stamp_ms` | Cửa sổ đo 5 giây và mốc cập nhật theo ESP32 |
| `heap_free` | Heap còn trống ở thời điểm yêu cầu, đơn vị byte |
| `heap_min_boot` | Heap trống thấp nhất từ khi khởi động, không đặt lại giữa hai lượt |
| `sensor_requests`, `history_requests` | Tổng số yêu cầu từng API kể từ khi khởi động |

CPU được tính từ `uxTaskGetSystemState()` và idle task của từng lõi: `100 × (1 − Δidle / Δruntime)`. Dùng hiệu giữa hai lần đo, xử lý một lần tràn bộ đếm; chưa đủ hai mẫu, không thấy idle task hoặc không lấy được thống kê sẽ trả `null`. Mảng thống kê giới hạn 48 tác vụ; vượt khả năng này sẽ báo chưa sẵn sàng. Hai chế độ cùng nhường CPU bằng `delay(1)` trong vòng lặp. Các tác vụ WiFi, cảm biến và phần đo cũng nằm trong tải CPU đo được.

**Cách thử:**

1. Mở `Lab40_BaiTapMoRong3`, Build, chạy Wokwi và mở **một tab** tại `http://localhost:8180`. Đóng các tab dashboard/API khác để tránh làm tăng bộ đếm yêu cầu.
2. Chọn **2 giây**, nhấn nút đo. Trang chờ ổn định 10 giây rồi ghi nhận trong 60 giây theo đồng hồ trình duyệt; giữ tab hoạt động.
3. Đợi một dòng kết quả xuất hiện, chọn **200 ms** và đo tiếp với cùng điều kiện cảm biến.
4. Có thể đo lại theo thứ tự ngược để đánh giá ảnh hưởng thứ tự và biến động mạng.

Bảng kết quả ghi CPU trung bình của các cửa sổ hợp lệ, heap trung bình/thấp nhất trong các lần lấy mẫu, số yêu cầu hai API mỗi giây, độ trễ trung bình của **cả cặp** yêu cầu polling và số lượt lỗi. Trang đọc metrics khoảng mỗi 5 giây; chỉ thêm mẫu CPU khi mốc cập nhật thay đổi để tránh đếm lặp khi mô phỏng chậm. Heap thấp nhất trong bảng là thấp nhất trong các mẫu lấy của lượt, không phải cực tiểu liên tục. `heap_min_boot` chỉ hiển thị tham khảo riêng. Số req/s không bao gồm `/api/metrics`, nhưng phần đo metrics vẫn tạo một lượng tải ở cả hai chế độ.

**Cách nhận xét:** Với mạng đủ nhanh và chỉ một tab, hai API/lượt tương ứng xấp xỉ 1 req/s ở chế độ 2 giây và 10 req/s ở chế độ 200 ms. Đây là mức lý thuyết, không phải kết quả đã đo. So sánh CPU, heap, độ trễ và lỗi từ hai dòng thực tế; không kết luận heap chắc chắn giảm hay CPU chắc chắn tăng theo một tỷ lệ cố định. Mô phỏng chậm, tab nền, WiFi và kích thước lịch sử có thể ảnh hưởng kết quả. Để đánh giá thiết bị thật, cần chạy cùng firmware trên ESP32-S3 thật.

Nguồn API thống kê: [Espressif – FreeRTOS task utilities](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/system/freertos_idf.html). API đo CPU phụ thuộc cấu hình thống kê runtime của framework. Trong lần chạy của sinh viên, CPU chưa thu được mẫu hợp lệ; chưa xác định đầy đủ nguyên nhân từ ảnh kết quả. Đã sửa kiểu bộ đếm để tương thích bằng `decltype(TaskStatus_t{}.ulRunTimeCounter)`, nhưng thay kiểu dữ liệu không tự bật thống kê runtime trong kernel.

**Kết quả thực hiện:** Đã đo cả hai chế độ trên Wokwi, mỗi lượt có 10 giây ổn định và khoảng 60 giây thu thập theo đồng hồ trình duyệt. Kết quả từ ảnh cuối:

| Chỉ số | Polling 200 ms | Polling 2000 ms |
|---|---:|---:|
| CPU trung bình hai lõi | N/A | N/A |
| Heap trống trung bình (byte) | 271834 | 272416 |
| Heap trống thấp nhất trong các mẫu (byte) | 270016 | 268020 |
| Số yêu cầu API mỗi giây | 2,83 | 1,00 |
| Độ trễ trung bình mỗi cặp yêu cầu (ms) | 701,5 | 549,3 |
| Số lượt polling lỗi | 0 | 0 |

**Nhận xét:** Trong lần đo này, polling 200 ms tạo số yêu cầu API cao hơn khoảng 2,83 lần và có độ trễ trung bình cao hơn chế độ 2 giây. Do mỗi vòng chờ hai yêu cầu hoàn thành, chế độ 200 ms không đạt mức lý thuyết 10 yêu cầu/giây. Heap trung bình ở chế độ 200 ms thấp hơn 582 byte, nhưng heap thấp nhất trong các mẫu lại cao hơn; không suy ra xu hướng bộ nhớ chung từ một lượt đo. Cả hai lượt không ghi nhận lỗi polling.

**Giới hạn kết quả:** CPU hiển thị `N/A`, thông báo 0 mẫu CPU hợp lệ. Vì vậy chỉ có dữ liệu so sánh heap, lưu lượng API và độ trễ; phần so sánh tải CPU chưa hoàn tất. Giữ nguyên kết quả thực tế, không tự điền số CPU. Theo lựa chọn khi thực hiện, dừng tại kết quả này và không đo lại với cùng code.

![So sánh polling bài mở rộng 3](img/KQ_BTMR3.png)

*Hình 5. Hai chế độ 200 ms và 2000 ms đã có kết quả heap/API/độ trễ; CPU chưa có số đo hợp lệ.*
