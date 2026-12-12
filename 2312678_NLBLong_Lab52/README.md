# Lab 52 – Gemini API – Trợ lý môi trường từ dữ liệu cảm biến

*Phần 5 – Tích hợp AI* · Board: **ESP32-S3-DevKitC-1** · Môi trường: **VS Code + PlatformIO + Wokwi**

## Mục tiêu

Xây dựng trợ lý môi trường đọc dữ liệu cảm biến bằng ESP32-S3, tạo prompt gửi Gemini và hiển thị lời khuyên trên LCD2004. Thực hành REST API, JSON, giới hạn token, hiển thị tiếng Việt không dấu và kiểm tra phản hồi. Ba bài mở rộng gồm: tự động hỏi AI khi có cảnh báo, nhận JSON có cấu trúc, và đo độ trễ/số token.

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| LCD2004 I2C (`0x27`) | SDA / SCL | GPIO41 / GPIO40 |
| DHT22 | DATA | GPIO14 |
| Cảm biến ánh sáng LDR | AO | GPIO2 (ADC1) |
| Cảm biến khí MQ-2 | AOUT | GPIO9 |
| Nút nhấn ASK | 1 / 2 | GPIO4 / GND (`INPUT_PULLUP`) |
| Nút nhấn SCROLL | 1 / 2 | GPIO5 / GND (`INPUT_PULLUP`) |

Nguồn cấp và GND của các module nối theo `diagram.json`. Các dự án dùng cùng sơ đồ phần cứng.

## Thư viện

- `marcoschwartz/LiquidCrystal_I2C@^1.1.4`
- `adafruit/DHT sensor library@^1.4.6`
- `adafruit/Adafruit Unified Sensor@^1.1.15`
- `bblanchon/ArduinoJson@^7.2.1`
- Thư viện Wi-Fi và HTTPClient có sẵn trong framework Arduino-ESP32.

## Cách chạy

**Chú ý về cấu hình đã thử nghiệm:** Trong lần thực hành ngày **04/11/2026**, ESP32 trên Wokwi gặp lỗi bắt tay TLS (`-80`, `-29312`) khi gọi HTTPS trực tiếp tới Google, dù thử TLS với `example.com` thành công. Để kiểm thử hoàn chỉnh, hệ thống đã dùng đường vòng **ESP32 → HTTP cục bộ qua Wokwi Private Gateway → Python Proxy trên Mac → HTTPS tới Gemini API**. Vì vậy, lần chạy thực tế **không phải** HTTPS trực tiếp từ ESP32 như mục tiêu ban đầu.

1. Mở Terminal trên Mac tại thư mục gốc của bộ Lab52, chạy `python3 tools/gemini_proxy.py`.
2. Nhập Gemini API key tại lời nhắc ẩn ký tự. **Không lưu key trong mã nguồn ESP32, ảnh hoặc ZIP nộp bài.** Nếu key đã từng bị lộ, phải thu hồi và tạo key mới.
3. Giữ Terminal Proxy đang chạy. Mở một trong bốn thư mục dự án bằng VS Code.
4. Chạy **PlatformIO: Build** → nhấn `F1` → **Wokwi: Start Simulator**.
5. Đợi LCD hiện `San sang!`; nhấn **ASK** để gọi Gemini, nhấn **SCROLL** để đọc tiếp lời khuyên. Mở Serial Monitor (115200 baud) để xem phản hồi và thông số.
6. Muốn chạy bài mở rộng khác, chuyển sang thư mục tương ứng và thực hiện lại Build/Wokwi. **Không cần dừng Python Proxy** khi chuyển bài.

**Model dùng trong lần chạy minh chứng:** `gemini-3.5-flash-lite` (theo kết quả thử thực tế của buổi lab); tên và quyền truy cập model có thể thay đổi. Bộ mã dùng `thinkingLevel = "low"`. Nếu muốn sử dụng HTTPS trực tiếp từ ESP32 trên phần cứng thật, cần triển khai và kiểm thử lại TLS/xác thực chứng chỉ thay vì dùng bản Proxy.

## Kiến thức chính

- **Gemini REST API:** Tạo nội dung `generateContent` bằng ArduinoJson, kết hợp `system_instruction`, dữ liệu cảm biến và `generationConfig`.
- **Hiển thị LCD:** Hàm `viToAscii` bỏ dấu tiếng Việt cho LCD HD44780; chức năng SCROLL hiển thị nội dung dài trên LCD2004.
- **Kiểm soát chi phí/tốc độ:** Giới hạn độ dài đầu ra, lựa chọn mức suy luận thấp; BTMR1 có điều kiện cảnh báo và khoảng giãn cách giữa các lần gọi tự động.
- **JSON mode:** BTMR2 yêu cầu JSON và kiểm tra hai trường `muc_do`, `loi_khuyen`; các mức hợp lệ là `binh_thuong`, `canh_bao`, `nguy_hiem`.
- **Đo hiệu năng:** BTMR3 trích `usageMetadata` từ Gemini để biết token đầu vào/đầu ra/tổng và đo độ trễ bằng `millis()`; chỉ số không được trả về hiển thị `-1`.

## Thử nghiệm trên Wokwi

### Bài chính – Trợ lý môi trường Gemini

**Thư mục:** `Lab52_gemini_sensor_advisor/`

**Mô tả:** ESP32 đọc nhiệt độ, độ ẩm DHT22, ánh sáng LDR và giá trị ADC MQ-2. Nhấn ASK để gửi prompt, nhận lời khuyên bằng tiếng Việt; LCD hiển thị phiên bản không dấu, Serial giữ nội dung đầy đủ.

**Kết quả thực tế:** Với nhiệt độ **28 °C**, độ ẩm **65%**, ánh sáng khoảng **905 lux** và khí gas **ADC 3628**, Gemini đã phản hồi thành công; lần gọi minh chứng mất khoảng **11.293 ms** (11,3 giây). Nút SCROLL đã được kiểm tra hoạt động. Lần thử khác tăng gas lên ADC 3865 (khoảng 1,1 lần nền) nhận lời khuyên thông gió.

![Kết quả bài chính: LCD hiện lời khuyên Gemini và Serial in phản hồi](img/KQ.png)

*Hình 1. Bài chính – ESP32 nhận phản hồi Gemini và hiển thị lời khuyên môi trường trên LCD2004.*

## Bài tập mở rộng

### 1. Tự động hỏi AI khi có bất thường và giới hạn tần suất

**Thư mục:** `Lab52_BaiTapMoRong1/`

**Mô tả:** Sau **3 mẫu cảnh báo liên tiếp**, chương trình chủ động gọi Gemini mà không cần nhấn ASK. Giới hạn tối thiểu **60 giây** giữa các lần gọi tự động để tránh gọi API liên tục. Ví dụ ngưỡng phát hiện nhiệt độ cao là **≥ 35 °C**.

**Kết quả thực tế:** Khi tăng nhiệt độ lên **36,6 °C**, Serial xuất hiện `[AUTO] Nhiet do phong cao (>=35 C); cooldown 60 s`; Gemini tự trả lời về nguy cơ nhiệt độ cao và đề xuất thông gió/kiểm tra nguồn nhiệt. Thời gian phản hồi quan sát khoảng **4.235 ms** (4,2 giây). Log xác nhận có cấu hình cooldown, nhưng chưa có chuỗi thử nghiệm riêng để định lượng hiệu quả giới hạn tần suất.

![Kết quả BTMR1: tự gọi Gemini khi nhiệt độ trên 35°C](img/KQ_BTMR1.png)

*Hình 2. BTMR1 – cảnh báo nhiệt độ tự động, LCD hiển thị lời khuyên và Serial có `[AUTO]`.*

### 2. Nhận phản hồi JSON có cấu trúc

**Thư mục:** `Lab52_BaiTapMoRong2/`

**Mô tả:** Yêu cầu Gemini trả JSON gồm **`muc_do`** (mức độ) và **`loi_khuyen`** (lời khuyên). ESP32 kiểm tra đúng tên trường, kiểu chuỗi, giá trị mức độ được phép; nếu dữ liệu sai, thông báo lỗi thay vì hiển thị nội dung không hợp lệ.

**Kết quả thực tế:** Ban đầu chương trình báo `[JSON ERROR]` do mã tìm tên khóa có dấu (`mức_độ`, `lời_khuyên`) trong khi Gemini trả khóa không dấu. Sau khi đồng bộ thành `muc_do`, `loi_khuyen`, Serial ghi `[JSON OK] muc_do=binh_thuong`, LCD hiện `Muc do: BINH THUONG` và lời khuyên. Độ trễ ghi nhận khoảng **7.105 ms** (7,1 giây).

![Kết quả BTMR2: JSON hợp lệ, LCD hiển thị mức độ](img/KQ_BTMR2.png)

*Hình 3. BTMR2 – JSON được phân tích thành công và hiển thị mức độ bình thường.*

### 3. Đo độ trễ và số token của Gemini

**Thư mục:** `Lab52_BaiTapMoRong3/`

**Mô tả:** Dùng `GeminiStats` lưu HTTP status, độ trễ và thống kê token từ `usageMetadata`. LCD hiển thị độ trễ/tổng token; Serial in `[USAGE]` và `[CSV]` để phân tích.

**Kết quả thực tế:** Gemini trả lời thành công (`HTTP=200`, `metadata=YES`). Dòng Serial ghi các số liệu thực tế:

| Chỉ số | Giá trị |
|---|---:|
| Độ trễ | **1.648 ms** (1,648 giây) |
| HTTP | `200` |
| Token đầu vào | `134` |
| Token đầu ra | `69` |
| Token suy luận | `-1` (không có số liệu) |
| Tổng token | **203** |
| Có `usageMetadata` | `YES` |

**CSV ghi nhận:** `1648,200,134,69,-1,203`. Giá trị `-1` nghĩa là trường `thoughtsTokenCount` không được phản hồi cung cấp, **không có nghĩa là AI không sử dụng suy luận**.

![Kết quả BTMR3: đo thời gian và token Gemini](img/KQ_BTMR3.png)

*Hình 4. BTMR3 – LCD hiển thị thời gian/tổng token, Serial xuất `[USAGE]` và `[CSV]`.*

## Kết quả thực hiện

| Phần | Kết quả | Ảnh minh chứng |
|---|---|---|
| Bài chính | Gemini trả lời, hiển thị LCD và Serial; SCROLL hoạt động | `img/KQ.png` |
| BTMR1 | Tự động gọi AI khi nhiệt độ vượt ngưỡng | `img/KQ_BTMR1.png` |
| BTMR2 | JSON hợp lệ, kiểm tra và hiển thị hai trường | `img/KQ_BTMR2.png` |
| BTMR3 | HTTP 200, ghi độ trễ và token từ `usageMetadata` | `img/KQ_BTMR3.png` |

**Kết luận:** Em đã thực hành bài chính và ba bài tập mở rộng của Lab52 trên VS Code, PlatformIO và Wokwi. Hệ thống đã nhận dữ liệu cảm biến, gọi Gemini thông qua Python Proxy trên Mac, hiển thị lời khuyên trên LCD2004 và Serial Monitor; đồng thời thực hiện gọi AI tự động, xử lý phản hồi JSON và thống kê độ trễ cùng số token. Các kết quả được minh chứng bằng bốn hình ảnh tương ứng.

**Tài liệu tham khảo:** [Gemini generateContent](https://ai.google.dev/api/generate-content) · [Structured outputs](https://ai.google.dev/gemini-api/docs/structured-output) · [Token usage](https://ai.google.dev/gemini-api/docs/generate-content/tokens).
