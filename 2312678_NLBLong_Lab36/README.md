# Lab 36 – Data logger DHT22 → thẻ microSD (CSV)

*Phần 3 – Cảm biến trên Wokwi* · Board: **ESP32-S3-DevKitC-1** (Wokwi + PlatformIO)

## Mục tiêu

Làm việc với hệ thống file FAT trên thẻ SD qua SPI, ghi CSV, nhận lệnh từ Serial.

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| Thẻ microSD (SPI) | CS / DI / SCK / DO | GPIO10 / 11 / 12 / 13 |
| DHT22 | SDA (DATA) | GPIO14 |
| LED green (led1) | Anode (qua R 220Ω) | GPIO17 |
| Nút nhấn DUMP | 1 / 2 | GPIO4 / GND (INPUT_PULLUP) |

Nguồn: VCC → `3V3`, GND → `GND` (đã nối sẵn trong `diagram.json`).

## Thư viện (tự cài qua `lib_deps`)

- `adafruit/DHT sensor library@^1.4.6`
- `adafruit/Adafruit Unified Sensor@^1.1.15`

## Cách chạy

1. Mở thư mục lab này bằng VS Code (đã cài PlatformIO IDE và Wokwi Simulator).
2. `PlatformIO: Build` (hoặc `pio run`).
3. `F1 → Wokwi: Start Simulator` – Wokwi đọc `wokwi.toml` và `diagram.json`.

## Cấu trúc nộp bài

Mở riêng từng thư mục có `platformio.ini` để Build và chạy:

| Nội dung | Thư mục |
|---|---|
| Bài gốc | `Lab36_sd_datalogger` |
| Bài mở rộng 1 | `Lab36_BaiTapMoRong1` |
| Bài mở rộng 2 | `Lab36_BaiTapMoRong2` |
| Bài mở rộng 3 | `Lab36_BaiTapMoRong3` |

`README.md` và thư mục `img` nằm ở thư mục `2312678_NLBLong_Lab36`. Thư mục `img` chứa 5 ảnh kết quả mô phỏng do sinh viên cung cấp. Bài gốc được giữ nguyên mã nguồn và sơ đồ trong ZIP đề bài.

**Tình trạng kiểm tra:** Bài gốc và ba bài mở rộng đã có kết quả chạy Wokwi do sinh viên thực hiện ngày 24/10/2026. Ảnh xác nhận ghi/đọc CSV, timestamp RTC, đổi tên file qua ngày và tải CSV qua web. Trước đó, bản chuẩn bị đã Build cả bốn dự án và chạy 92 kiểm tra C++ bằng API giả lập. Sau khi gặp lỗi `Invalid mbox` trên Wokwi ở BTMR3, đã sửa khởi tạo WiFi trước và chỉ mở HTTP server khi có kết nối; ảnh mới xác nhận web và tải file hoạt động. Bản đóng gói cập nhật cùng cách khởi tạo này, chưa Build lại trong lượt đóng gói. Các kết quả mô phỏng không thay thế kiểm tra trên phần cứng thật.

**Gửi lệnh Serial:** Với bài gốc/BTMR1/BTMR2 trong Wokwi VS Code trên macOS, dùng Ctrl + J sau lệnh nếu Enter không gửi được. BTMR3 đã nhận cả CR và LF nên dùng Enter hoặc Ctrl + J.

## Kiến thức chính

Mở file chế độ `FILE_APPEND`, ghi rồi đóng ngay để tránh mất dữ liệu khi mất điện. CSV dễ phân tích bằng Excel/Python.

## Thử nghiệm trên Wokwi

Chờ vài chu kỳ 5 s, gõ `dump` trong Serial Monitor (hoặc nhấn DUMP) để xem file log.csv.

### Bài gốc – Ghi CSV theo thời gian hoạt động

**Mô tả:** Mỗi 5 giây, chương trình đọc DHT22 và nối thêm một dòng vào `/log.csv` gồm `uptime_s,temperature_c,humidity_pct`. LED GPIO17 bật trong lúc ghi. Lệnh `dump` hoặc nút DUMP in nội dung file, `ls` liệt kê thư mục gốc và `clear` xoá dữ liệu log rồi tạo lại tiêu đề.

**Cách thử:** Chạy khoảng 15–20 giây mô phỏng, nhập `dump` rồi Ctrl + J. Bấm DHT22, đổi nhiệt độ/độ ẩm; đợi thêm ít nhất một chu kỳ 5 giây rồi nhập `dump` lần nữa. Có thể nhấn DUMP thay cho lệnh.

**Kết quả cần quan sát:** File có một dòng tiêu đề và các dòng đo, giá trị mới thay đổi theo cảm biến. Xung LED bài gốc rất ngắn do chỉ bật trong lúc ghi; không dùng ảnh LED tắt để kết luận chương trình chưa ghi. 

**Kết quả thực hiện:** Serial báo thẻ SD sẵn sàng. File `/log.csv` có tiêu đề và ba mẫu ở giây 5, 10, 15; nhiệt độ 28°C, độ ẩm 65%.

![Kết quả bài gốc](img/KQ.png)

*Hình 1. Ghi dữ liệu DHT22 và in nội dung log.csv trên Serial.*

## Bài tập mở rộng

1. Thêm cột thời gian thực (RTC/NTP).
2. Tạo file mới mỗi ngày (log_YYYYMMDD.csv).
3. Phục vụ file CSV qua web server để tải về.
### Bài mở rộng 1 – Thêm thời gian thực từ RTC

**Mô tả:** Thêm DS1307 trên bus I2C; chương trình đọc trực tiếp các thanh ghi bằng `Wire`, không cần cài thêm RTClib. Mỗi dòng `/log.csv` có bốn cột:

```text
timestamp,uptime_s,temperature_c,humidity_pct
```

Cột `timestamp` ghi ngày giờ dạng `YYYY-MM-DDTHH:MM:SS+07:00`. RTC được quy ước lưu giờ địa phương Việt Nam (UTC+07:00). `uptime_s` vẫn là thời gian từ khi ESP32 khởi động. Một lần đọc RTC cung cấp cả nhãn thời gian và, ở BMR2, tên file để tránh lấy hai ngày khác nhau khi qua nửa đêm.

**Nối chân bổ sung trong mô phỏng:**

| DS1307 | ESP32-S3 |
|---|---|
| SDA | GPIO41 |
| SCL | GPIO40 |
| 5V | 5V |
| GND | GND |

Các chân SD, DHT22, LED và DUMP giữ như bài gốc. DS1307 là phần tử bổ sung dùng nguồn 5V; GPIO ESP32-S3 vẫn là mức 3,3V. Sơ đồ này dùng cho Wokwi; khi dùng module RTC thật phải bảo đảm pull-up I2C không kéo SDA/SCL lên 5V.

**Cách thực hiện:**

1. Mở `Lab36_BaiTapMoRong1`, Build và chạy Wokwi. Sơ đồ đặt mốc RTC minh hoạ là 23/10/2026 lúc 13:00:00; không xem mốc này là giờ hiện tại tự đồng bộ.
2. Nhập `TIME 2026-10-23 13:00:00` rồi Ctrl + J để đặt chính xác giờ dùng trong bài thử. Có thể thay bằng ngày giờ thực tại thời điểm thực hiện. Lệnh `time` in thời gian RTC.
3. Chờ khoảng 15 giây mô phỏng, nhập `dump` hoặc nhấn DUMP.
4. Thay đổi DHT22, chờ thêm một chu kỳ rồi xem lại CSV.

**Xử lý:** Ngày không hợp lệ, giờ ngoài phạm vi và lệnh quá dài bị từ chối. Nếu RTC mất kết nối, dừng dao động hoặc trả ngày giờ sai, chương trình bỏ mẫu thay vì ghi thời gian giả. Chỉ chấp nhận năm 2000–2099. File được mở nối thêm và đóng sau mỗi lần ghi; tiêu đề chỉ thêm khi file rỗng. Mẫu DHT lỗi không được ghi thành `NaN`. LED nháy khoảng 100 ms khi ghi đủ một dòng.

**Kết quả mong đợi:** CSV có ngày giờ đầy đủ, tăng theo RTC, cùng hai cột nhiệt độ/độ ẩm và thời gian hoạt động. Đặt lại giờ chỉ thực hiện khi có lệnh; chương trình không tự ghi đè một RTC đang chạy trong `setup()`. 

**Kết quả thực hiện:** Wokwi nhận DS1307. Nội dung `/log.csv` có cột `timestamp` với ngày 23/10/2026, múi giờ `+07:00`, cùng uptime, nhiệt độ 28°C và độ ẩm 65%.

![Kết quả bài mở rộng 1](img/KQ_BTMR1.png)

*Hình 2. CSV có nhãn thời gian thực lấy từ RTC DS1307.*

### Bài mở rộng 2 – Tạo file mới mỗi ngày

**Mô tả:** Dùng DS1307 và các chân bổ sung như BMR1. Mỗi chu kỳ ghi, lấy ngày từ RTC và tạo tên `/log_YYYYMMDD.csv`. Nếu đã có file của ngày đó thì tiếp tục nối dữ liệu; nếu chưa có thì tạo file và tiêu đề. Không xoá file ngày trước khi chuyển ngày.

**Cách thực hiện:**

1. Mở `Lab36_BaiTapMoRong2`, Build và chạy Wokwi.
2. Nhập `TIME 2026-10-23 23:59:40` rồi Ctrl + J.
3. Đợi ít nhất 30 giây **mô phỏng** để có mẫu trước và sau nửa đêm.
4. Nhập `ls` để kiểm tra cả `/log_20261023.csv` và `/log_20261024.csv`.
5. Nhập `dump` hoặc nhấn DUMP để in file ứng với ngày RTC hiện tại. Muốn xem file 23/10, đặt RTC về 23/10 rồi nhập `dump` ngay; không cần đợi chu kỳ ghi.

Các lệnh `dump`, `clear` và nút DUMP áp dụng cho file của ngày hiện tại. `clear` chỉ xoá dữ liệu file ngày đó và tạo lại tiêu đề; không xoá các file ngày khác. Nếu đặt RTC lùi về một ngày đã ghi, dữ liệu tiếp tục nối vào file ngày đó.

**Kết quả mong đợi:** Sau khi qua nửa đêm, Serial thông báo ghi sang file ngày mới. `ls` cho thấy hai file CSV riêng; mỗi file có một tiêu đề. Giá trị trong cột `timestamp` và ngày trong tên file khớp nhau. 

**Kết quả thực hiện:** Ảnh cho thấy chương trình ghi chuyển từ ngày 23 sang ngày 24, `ls` liệt kê `log_20261023.csv` và `log_20261024.csv`. Trong lần thử này, file ngày 24 ban đầu chưa hiện tiêu đề trong bản dump; đã chạy `clear` để tạo lại tiêu đề rồi chờ ghi thêm mẫu. Kết quả cuối cho thấy file ngày 24 có tiêu đề và ba dòng dữ liệu. Ảnh xác nhận đổi file qua ngày; không dùng ảnh này để khẳng định tiêu đề đã tự tạo đúng ở lần chuyển ngày đầu tiên.

![Kết quả bài mở rộng 2](img/KQ_BTMR2.png)

*Hình 3. Hai file theo ngày và nội dung CSV ngày 24 sau khi tạo lại tiêu đề.*

### Bài mở rộng 3 – Tải CSV qua web server

**Mô tả:** Bản này thực hiện độc lập từ bài gốc, không cần RTC. ESP32-S3 ghi `/log.csv` mỗi 5 giây và kết nối `Wokwi-GUEST` để phục vụ HTTP. CSV giữ ba cột `uptime_s,temperature_c,humidity_pct` như bài gốc. Có thể tiếp tục dùng `dump`, `ls`, `clear` và nút DUMP.

**Cách thực hiện:**

1. Mở `Lab36_BaiTapMoRong3`, Build và chạy Wokwi trong VS Code.
2. Chờ Serial báo `WiFi OK`, giữ mô phỏng đang chạy và chờ ít nhất một chu kỳ ghi.
3. Mở trình duyệt tại `http://localhost:8180`.
4. Chọn **Tai log.csv** hoặc truy cập `http://localhost:8180/download` để tải CSV. Đường dẫn `/csv` trả nội dung dạng `text/plain` để xem trực tiếp trên trình duyệt; `/download` trả `text/csv` kèm tên tải về.
5. Đổi DHT22, chờ thêm 5 giây mô phỏng rồi tải lại. Đối chiếu nội dung tải với lệnh `dump` ở cùng thời điểm; bản tải sau có thể có thêm dòng nếu vừa tới chu kỳ ghi.

`wokwi.toml` đã có cấu hình chuyển tiếp cổng:

```toml
[[net.forward]]
from = "localhost:8180"
to = "target:80"
```

Nếu cổng 8180 đang được một mô phỏng khác sử dụng, dừng mô phỏng đó trước. Với ESP32 thật kết nối mạng riêng, dùng địa chỉ IP Serial thông báo thay cho `localhost`. Mã WiFi đang đặt cho mạng mô phỏng `Wokwi-GUEST`.

**Cách xử lý:** Việc chờ WiFi không dùng vòng lặp chặn ghi SD; chương trình thử kết nối lại theo chu kỳ. `/download` gửi kiểu `text/csv` cùng tên tải `log.csv`, đọc theo luồng từ thẻ thay vì nạp toàn bộ file vào RAM. Khi thẻ chưa sẵn sàng trả HTTP 503; khi chưa có file trả HTTP 404. Tải file lớn có thể kéo dài lần xử lý HTTP và làm chậm một chu kỳ ghi vì chương trình chạy tuần tự.

**Kết quả mong đợi:** Trang chủ mở được, tải về CSV chứa dòng tiêu đề và dữ liệu DHT22; file tải lại sau có thêm dữ liệu mới. 

**Kết quả thực hiện:** Trang `http://localhost:8180` mở thành công, Serial báo `WiFi OK` và ghi các mẫu đến giây 50. Nhấn **Tải log.csv**, mở file bằng Excel: có tiêu đề `uptime_s,temperature_c,humidity_pct` và 10 mẫu từ giây 5 đến 50, nhiệt độ 28°C, độ ẩm 65%, khớp Serial. Excel đang hiển thị mỗi dòng CSV trong một ô cột A do chưa tách theo dấu phẩy; nội dung file tải vẫn có đủ ba trường.

![Web và Serial bài mở rộng 3](img/KQ_BTMR3_1.png)

*Hình 4. Web server hoạt động đồng thời với ghi CSV vào thẻ SD.*

![CSV tải về bài mở rộng 3](img/KQ_BTMR3_2.png)

*Hình 5. File CSV tải qua web có tiêu đề và 10 mẫu dữ liệu.*
