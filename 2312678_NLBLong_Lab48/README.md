# LAB 48 – CAPSTONE: Nhà thông minh (Web + WebSocket + MQTT)

**Sinh viên:** Nguyễn Lê Bảo Long  
**MSSV:** 2312678  
**Lớp:** CTK47MMT – Trường Đại học Đà Lạt  
**Công cụ:** ESP32-S3, VS Code, PlatformIO, Wokwi  
**Ngày kiểm thử:** 03/11/2026

## 1. Mục tiêu

Xây dựng hệ thống nhà thông minh sử dụng ESP32-S3 để thu thập nhiệt độ, độ ẩm, ánh sáng, khí gas và chuyển động; điều khiển đèn, quạt và cửa ở hai chế độ **AUTO/MANUAL**. Hỗ trợ điều khiển cục bộ qua **WebSocket** và từ xa qua **MQTT** bằng lệnh JSON; lưu ngưỡng vào **NVS**. Khi phát hiện rò rỉ gas, hệ thống ưu tiên bật quạt, mở cửa và kích hoạt cảnh báo bất kể chế độ điều khiển.

## 2. Cấu trúc bài làm

```text
2312678_NLBLong_Lab48/
├── Lab48_smart_home_capstone/       # Bài chính: Web, WebSocket, MQTT, AUTO/MANUAL, NVS
├── Lab48_BaiTapMoRong1/            # Lịch bật/tắt đèn và quạt theo NTP UTC+7
├── Lab48_BaiTapMoRong2/            # Khóa cửa bằng keypad 4×4
├── Lab48_BaiTapMoRong3/            # Báo cáo BAO_CAO.md
├── img/                             # 23 ảnh minh chứng
└── README.md
```

## 3. Linh kiện và kết nối

| Linh kiện | Kết nối ESP32-S3 | Chức năng |
|---|---|---|
| LCD1602 I2C (0x27) | SDA GPIO41, SCL GPIO40 | Hiển thị thông tin hệ thống |
| DHT22 | DATA GPIO14 | Đo nhiệt độ, độ ẩm |
| LDR | AO GPIO2 | Đo ánh sáng |
| MQ-2 | AOUT GPIO9 | Phát hiện gas |
| PIR | OUT GPIO13 | Phát hiện chuyển động |
| LED trắng + điện trở 220 Ω | GPIO17 | Đèn điều khiển PWM |
| Relay (tải mô phỏng là LED vàng) | GPIO39 | Bật/tắt quạt |
| Servo | GPIO38 | Đóng/mở cửa |
| Buzzer | GPIO18 | Còi báo động |
| Nút MODE | GPIO4, INPUT_PULLUP | Chuyển chế độ |
| Keypad 4×4 (mở rộng 2) | Hàng GPIO5–8; cột GPIO10, 11, 12, 15 | Nhập PIN |

Nguồn và GND theo `diagram.json` của từng project. GPIO ESP32-S3 dùng mức logic 3,3 V; mạch này phục vụ mô phỏng trên Wokwi.

**Thư viện:** `LiquidCrystal_I2C`, `DHT sensor library`, `Adafruit Unified Sensor`, `ArduinoJson`, `WebSockets`, `PubSubClient` theo `platformio.ini`.

## 4. Hướng dẫn chạy

1. Mở từng thư mục project trong VS Code, chạy **PlatformIO: Build**.
2. Chọn **F1 → Wokwi: Start Simulator**, mở Terminal Wokwi ở baud **115200**.
3. Mở **http://localhost:8180** để giám sát và điều khiển bằng WebSocket; cổng **8181** dành cho kết nối WebSocket.
4. Để thử MQTT từ xa, mở `web/home_mqtt.html` trên trình duyệt và kết nối theo mã phiên đã cấu hình.
5. Với mở rộng 1, đợi NTP đồng bộ theo **UTC+7**, sau đó bật và lưu lịch ở trang Web.
6. Với mở rộng 2, thao tác trên keypad mô phỏng: nhập `1234#` để mở cửa trong 10 giây.

Broker công cộng `broker.hivemq.com` chỉ dùng để thực hành, không gửi dữ liệu nhạy cảm. Khi nhiều nhóm cùng dùng broker, nên thay mã định danh/topic riêng để tránh trùng lệnh.

## 5. Bài chính – Kết quả kiểm thử thực tế

### 5.1. Điều khiển bằng WebSocket ở chế độ MANUAL

Web nội bộ truy cập được tại `localhost:8180`, hiển thị trạng thái cảm biến và nhận lệnh chuyển chế độ. Terminal ghi nhận JSON điều khiển. Quạt qua relay, cửa qua servo và đèn PWM phản hồi theo lệnh. Thang độ sáng đèn là **0–255**.

![Điều khiển MANUAL, bật quạt](img/KQ1.png)

*Hình 1. WebSocket điều khiển quạt trong chế độ MANUAL.*

![Điều khiển cửa servo](img/KQ2.png)

*Hình 2. Điều khiển cửa bằng servo.*

![Điều chỉnh đèn mức trung gian](img/KQ3.png)

*Hình 3. Điều chỉnh độ sáng LED bằng thanh trượt.*

![Điều chỉnh đèn tối đa](img/KQ4.png)

*Hình 4. Độ sáng đèn ở mức tối đa 255/255.*

### 5.2. Chế độ AUTO – Nhiệt độ, ánh sáng và chuyển động

Khi tăng nhiệt độ từ khoảng **28°C** lên **35,4°C** (ngưỡng quạt 30°C), quạt tự bật; giảm còn khoảng **25,2°C** thì quạt tự tắt. Khi ánh sáng đo được **181** thấp hơn ngưỡng thử nghiệm **200** và PIR phát hiện chuyển động, đèn tự bật mức **255**. Đèn tắt sau khoảng thời gian giữ sáng **30 giây** khi hết chuyển động.

![AUTO bật quạt khi nhiệt độ cao](img/KQ5.png)

*Hình 5. Quạt tự bật khi nhiệt độ vượt ngưỡng.*

![AUTO bật đèn bằng PIR LDR](img/KQ6.png)

*Hình 6. Đèn tự sáng khi môi trường tối và PIR phát hiện chuyển động.*

![AUTO tắt đèn sau thời gian giữ sáng](img/KQ7.png)

*Hình 7. Đèn trở về mức 0 sau thời gian giữ sáng.*

### 5.3. Cảnh báo gas và ưu tiên an toàn

Hệ thống tự hiệu chuẩn MQ-2; phiên kiểm thử có ngưỡng cảnh báo **3809 ADC** và ngưỡng nhả **3718 ADC**. Khi gas tăng qua ngưỡng (đã quan sát **3816–3835 ADC**), LCD/Web báo động, quạt bật và servo mở cửa. Lệnh MANUAL tắt quạt hay đóng cửa không vô hiệu hóa cơ chế ưu tiên an toàn. Khi gas giảm về khoảng **3643 ADC**, hệ thống hết cảnh báo và trở lại trạng thái điều khiển bình thường.

![Thử nghiệm mức gas trước cảnh báo](img/KQ8.png)

*Hình 8. Màn hình trong giai đoạn thử tăng mức gas.*

![Cảnh báo khí gas](img/KQ9.png)

*Hình 9. Cảnh báo gas hiển thị trên Web và LCD.*

![Kiểm tra ưu tiên an toàn](img/KQ10.png)

*Hình 10. Hệ thống giữ trạng thái bảo vệ khi gas cao.*

![Khôi phục khi gas an toàn](img/KQ11.png)

*Hình 11. Hệ thống trở về trạng thái an toàn sau khi giảm gas.*

### 5.4. MQTT – Nhận trạng thái và điều khiển từ xa

Trang `web/home_mqtt.html` kết nối broker và nhận JSON trạng thái của ESP32. Kiểm thử lệnh `fan`, `door`, `light` qua MQTT đã có phản hồi trên Terminal, Web và ngõ ra mô phỏng. Các lệnh WebSocket và MQTT cùng sử dụng dữ liệu JSON tương ứng.

| Topic | Chức năng |
|---|---|
| `dlu/iot/2312678/home/cmd` | Nhận lệnh JSON từ Web MQTT |
| `dlu/iot/2312678/home/state` | Gửi JSON cảm biến và trạng thái thiết bị |
| `dlu/iot/2312678/home/status` | Thông báo `online` / `offline` |

Ví dụ lệnh:

```json
{"mode":"manual"}
{"fan":1}
{"door":1}
{"light":255}
```

![Kết nối và nhận dữ liệu MQTT](img/KQ12.png)

*Hình 12. Trang MQTT nhận trạng thái thiết bị.*

![MQTT điều khiển quạt](img/KQ13.png)

*Hình 13. Nhận và thực thi lệnh điều khiển quạt từ MQTT.*

![MQTT điều khiển nhiều thiết bị](img/KQ14.png)

*Hình 14. Kết quả gửi lệnh MQTT cho quạt, cửa và đèn.*

### 5.5. Lưu và đọc ngưỡng bằng NVS

Đã sửa lỗi khởi tạo/đọc lại ngưỡng trong `Preferences`: lưu `tmax=30.0`, `lmin=200.0`. Terminal ghi **`[NVS] SAVE ... bytes=4/4`**. Khởi động lại bằng `ESP.restart()`, Terminal ghi **`[NVS] LOAD: tmax=30.0 lmin=200.0`**; sau tải lại Web, ngưỡng đèn vẫn là **200**. Như vậy chức năng lưu/đọc qua lần khởi động lại bằng phần mềm đã được xác nhận.

![NVS lưu ngưỡng](img/KQ15_1.png)

*Hình 15. Ghi ngưỡng điều khiển vào NVS.*

![NVS đọc lại sau reboot](img/KQ15_2.png)

*Hình 16. Đọc dữ liệu NVS sau `ESP.restart()`.*

![Web giữ ngưỡng sau reboot](img/KQ15_3.png)

*Hình 17. Trang Web hiển thị ngưỡng đèn 200 sau khi khởi động lại.*

**Lưu ý bản nộp:** Giữ phần sửa NVS và PWM/LEDC đã kiểm thử, **loại bỏ endpoint `/test-restart`** dùng riêng trong quá trình thử nghiệm vì chưa có cơ chế xác thực.

## 6. Bài mở rộng 1 – Lịch NTP bật/tắt đèn và quạt

ESP32 đồng bộ NTP theo **UTC+7**; Terminal ghi thời gian dạng `NTP 19:30:17 (+07)` và Web hiển thị `NTP OK`. Kiểm thử hai trường hợp:

- **Trong khung giờ:** đèn `18:00–23:00`, quạt `12:00–20:00` tại thời điểm khoảng 19:31 → cả đèn và quạt **BẬT**.
- **Ngoài khung giờ:** đổi lịch cả hai thành `20:00–21:00` khi đồng hồ khoảng 19:32 → đèn `0` và quạt **TẮT**.

Terminal xác nhận `Da luu lich NTP vao NVS`. **Chưa kiểm thử riêng việc đọc lại lịch NTP sau reboot.**

![Lịch NTP trong khung giờ bật](img/KQ_BTMR1_1.png)

*Hình 18. Đèn và quạt tự bật khi thời gian thuộc lịch NTP.*

![Lịch NTP ngoài khung giờ](img/KQ_BTMR1_2.png)

*Hình 19. Đèn và quạt tắt khi thời gian nằm ngoài khung lịch.*

## 7. Bài mở rộng 2 – Khóa cửa Keypad 4×4

Khóa sử dụng mã PIN mô phỏng `1234#` (mã thử nghiệm, không dùng làm mã bảo mật thực tế):

- Nhập **đúng** `1234#`: Terminal báo `KEYPAD: PIN OK, mo cua 10s`; servo mở cửa và Web báo `ĐÃ MỞ`.
- Sau khoảng **10 giây**: Terminal báo `KEYPAD: khoa lai`; cửa đóng và Web báo `ĐANG KHÓA`.
- Nhập **sai** `9999#`: Terminal báo `KEYPAD: sai PIN`; cửa vẫn đóng.
- Khi gas đạt khoảng **3830 ADC** (vượt ngưỡng): dù keypad còn `ĐANG KHÓA`, hệ thống **mở cửa, bật quạt và cảnh báo** để ưu tiên an toàn.

![Keypad PIN đúng](img/KQ_BTMR2_1.png)

*Hình 20. PIN đúng mở cửa trong 10 giây.*

![Keypad khóa lại](img/KQ_BTMR2_2.png)

*Hình 21. Khóa tự đóng sau thời gian mở.*

![Keypad PIN sai](img/KQ_BTMR2_3.png)

*Hình 22. Hệ thống từ chối PIN sai.*

![Keypad ưu tiên gas](img/KQ_BTMR2_4.png)

*Hình 23. Cảnh báo gas mở cửa dù keypad đang khóa.*

## 8. Bài mở rộng 3 – Báo cáo kỹ thuật

Đã soạn **`Lab48_BaiTapMoRong3/BAO_CAO.md`**, bao gồm sơ đồ khối hệ thống, sơ đồ trạng thái AUTO/MANUAL/cảnh báo gas, bảng topic MQTT, kịch bản kiểm thử và phân tích các lỗi gặp trong quá trình mô phỏng. Đây là phần báo cáo, không yêu cầu ảnh Wokwi riêng.

## 9. Những lỗi đã khắc phục và giới hạn kiểm thử

| Vấn đề | Cách xử lý / kết quả |
|---|---|
| ESP32-S3 báo lỗi `ledcSetup` với PWM 16 bit | Chuyển servo sang PWM 50 Hz, độ phân giải 14 bit và điều chỉnh các kênh phù hợp; chạy lại không còn thông báo lỗi |
| Ngưỡng đèn trở về 50 sau khởi động | Sửa phần đọc lại `Preferences`, xác nhận SAVE/LOAD và ngưỡng 200 giữ nguyên qua `ESP.restart()` |
| Không nhấn được nút RESET trên board Wokwi | Dùng endpoint thử nghiệm gọi `ESP.restart()`; chỉ phục vụ kiểm thử |
| MQTT qua broker công cộng | Đã kiểm thử giao tiếp hai chiều; chưa đánh giá khả năng bảo mật hoặc độ tin cậy khi mất Internet |
| Lịch NTP | Đã kiểm thử trong/ngoài khung giờ; chưa xác minh riêng khả năng khôi phục lịch sau reboot |

## 10. Kết luận

**LAB 48 đã hoàn thành bài chính và ba bài mở rộng** theo phạm vi thực hành, với **23 ảnh minh chứng** được chụp trong Wokwi và Chrome. Hệ thống thực hiện được giám sát cảm biến, điều khiển cục bộ qua WebSocket, điều khiển từ xa qua MQTT, luật AUTO/MANUAL, ưu tiên an toàn khi rò rỉ gas, lưu ngưỡng NVS, lịch NTP và khóa cửa keypad. Những giới hạn chưa kiểm thử riêng được ghi rõ ở trên.
