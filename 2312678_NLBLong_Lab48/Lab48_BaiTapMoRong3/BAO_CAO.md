# BÁO CÁO BÀI TẬP MỞ RỘNG 3 – LAB 48

**Đề tài:** CAPSTONE – Nhà thông minh (Web + WebSocket + MQTT)  
**Sinh viên:** Nguyễn Lê Bảo Long — **MSSV:** 2312678  
**Lớp:** CTK47MMT — **Trường:** Đại học Đà Lạt  
**Nền tảng:** ESP32-S3, PlatformIO, Wokwi, Arduino Framework  
**Thời điểm kiểm thử:** 03/11/2026

## 1. Mục tiêu và phạm vi

Hệ thống nhà thông minh thu thập dữ liệu từ DHT22, LDR, MQ-2 và PIR; quản lý đèn, quạt, cửa servo và còi; hỗ trợ điều khiển cục bộ bằng WebSocket, điều khiển từ xa bằng MQTT và hai chế độ AUTO/MANUAL. Ngưỡng nhiệt độ, ánh sáng được lưu vào bộ nhớ NVS. Khi phát hiện khí gas vượt ngưỡng, chức năng an toàn được ưu tiên hơn các lệnh điều khiển thông thường.

Bài mở rộng 1 bổ sung lịch bật đèn/quạt theo NTP (UTC+7); bài mở rộng 2 bổ sung khóa cửa Keypad 4×4. Báo cáo này tổng hợp kiến trúc, trạng thái hoạt động, topic MQTT và kết quả kiểm thử của bài chính cùng hai phần mở rộng.

## 2. Sơ đồ khối hệ thống

```mermaid
flowchart LR
    S["DHT22 · LDR · MQ-2 · PIR"] --> ESP["ESP32-S3"]
    BTN["Nút MODE · Keypad 4×4 (MR2)"] --> ESP
    BROWSER["Trình duyệt nội bộ"] <-->|"HTTP :80 / WebSocket :81"| ESP
    REMOTE["Web điều khiển MQTT"] <-->|"MQTT over WebSocket"| BROKER["Broker MQTT công cộng"]
    BROKER <-->|"MQTT TCP :1883"| ESP
    NTP["Máy chủ NTP (MR1)"] -->|"UTC+7 qua Wi-Fi"| ESP
    ESP <--> NVS["NVS / Preferences"]
    ESP --> LOGIC["Luật AUTO/MANUAL + lịch NTP"]
    LOGIC --> SAFE["Ưu tiên an toàn khí gas"]
    SAFE --> OUTPUT["LED trắng · Relay/quạt · Servo cửa · Buzzer"]
    ESP --> LCD["LCD1602 I2C"]
```

**Nguyên tắc xử lý:** Cảm biến → cập nhật trạng thái → áp dụng luật AUTO/MANUAL → kiểm tra ưu tiên an toàn → điều khiển ngõ ra → cập nhật WebSocket và MQTT. Lịch NTP chỉ áp dụng khi AUTO và đồng hồ đã đồng bộ; cảnh báo gas luôn có quyền ưu tiên.

**Chân kết nối chính:** LCD1602 SDA/SCL = GPIO41/40; DHT22 = GPIO14; LDR = GPIO2; MQ-2 = GPIO9; PIR = GPIO13; LED = GPIO17; relay = GPIO39; servo = GPIO38; buzzer = GPIO18; MODE = GPIO4. Keypad MR2 dùng hàng GPIO5/6/7/8, cột GPIO10/11/12/15.

## 3. Sơ đồ trạng thái điều khiển

```mermaid
stateDiagram-v2
    [*] --> AUTO
    AUTO --> MANUAL: MODE / lệnh mode=manual
    MANUAL --> AUTO: MODE / lệnh mode=auto
    AUTO --> GAS_ALERT: Gas ≥ gasTrip
    MANUAL --> GAS_ALERT: Gas ≥ gasTrip
    GAS_ALERT --> AUTO: Gas < gasReset và đang chọn AUTO
    GAS_ALERT --> MANUAL: Gas < gasReset và đang chọn MANUAL
    note right of GAS_ALERT
        Cưỡng bức bật quạt, mở cửa,
        kích hoạt còi; không cho lệnh
        thường vô hiệu hóa an toàn.
    end note
```

- **AUTO:** Quạt bật khi nhiệt độ vượt `tempMax` (mặc định 30°C). Đèn bật ở mức 255 khi `lux < luxMin` và có chuyển động PIR gần đây; tự tắt khi hết khoảng giữ sáng 30 giây. Với MR1, lịch NTP có thể bổ sung yêu cầu bật đèn/quạt trong khung giờ.
- **MANUAL:** WebSocket và MQTT nhận cùng định dạng lệnh JSON để điều khiển đèn, quạt và cửa.
- **GAS_ALERT:** Khi ADC gas đạt `gasTrip`, quạt và cửa bị cưỡng bức BẬT/MỞ, LCD/Web hiển thị cảnh báo; chỉ trở về bình thường khi gas giảm dưới `gasReset` (có độ trễ ngưỡng, tránh dao động liên tục).
- **Khóa cửa MR2:** Khi khóa, PIN `1234#` hợp lệ sẽ mở cửa trong 10 giây; PIN sai không mở. Cảnh báo gas được quyền mở cửa ngay cả khi keypad vẫn khóa. Trạng thái keypad hoạt động song song với AUTO/MANUAL, không phải chế độ thay thế.

## 4. Bảng topic MQTT và định dạng bản tin

Broker sử dụng trong mô phỏng: `broker.hivemq.com:1883`. Tiền tố topic: `dlu/iot/2312678/home`.

| Topic | Hướng | Payload / chức năng | Retained |
|---|---|---|---|
| `dlu/iot/2312678/home/cmd` | Web MQTT → broker → ESP32 | Lệnh JSON, ví dụ `{"fan":1}` hoặc `{"door":1,"light":255}` | Không yêu cầu |
| `dlu/iot/2312678/home/state` | ESP32 → broker → Web MQTT | JSON tổng hợp nhiệt độ, độ ẩm, ánh sáng, gas, PIR, chế độ, đèn, quạt, cửa và ngưỡng | Có |
| `dlu/iot/2312678/home/status` | ESP32 → broker → Web MQTT | `online` khi kết nối; `offline` qua Last Will khi mất kết nối bất thường | Có |

**Ví dụ lệnh dùng chung cho WebSocket và MQTT:**

```json
{"mode":"manual"}
{"fan":1}
{"door":1}
{"light":255}
{"tempMax":30,"luxMin":200}
```

**Ví dụ cấu trúc trạng thái (giá trị minh họa từ lần kiểm thử):**

```json
{
  "temp":25.2,
  "hum":65,
  "lux":181,
  "gas":3643,
  "motion":false,
  "gasAlarm":false,
  "autoMode":false,
  "light":255,
  "fan":false,
  "door":true,
  "tempMax":30,
  "luxMin":200,
  "gasTrip":3809
}
```

Đối với MQTT, trình duyệt mở `web/home_mqtt.html` để nhận trạng thái và gửi lệnh qua broker. Web nội bộ `http://localhost:8180` giao tiếp trực tiếp với ESP32 bằng WebSocket (cổng 81). Hai giao diện dùng chung logic điều khiển ở ESP32.

## 5. Bảng kịch bản và kết quả kiểm thử

| Mã | Nội dung kiểm thử | Dữ liệu/Thao tác | Kết quả quan sát | Đánh giá | Minh chứng |
|---|---|---|---|---|---|
| TC01 | Khởi động và Web nội bộ | Wokwi + `localhost:8180` | Wi-Fi OK, Web `online`, cảm biến hiển thị | **ĐẠT** | KQ1 |
| TC02 | Chuyển AUTO/MANUAL | Nhấn đổi chế độ trên Web | Terminal nhận JSON, LCD/Web đổi chế độ | **ĐẠT** | KQ1 |
| TC03 | Quạt MANUAL | Gửi `{"fan":1}` qua WebSocket | Relay/LED tải bật, Web báo quạt BẬT | **ĐẠT** | KQ1 |
| TC04 | Cửa và đèn MANUAL | `{"door":1}`; đèn 53 rồi 255 | Servo mở, đèn thay đổi độ sáng | **ĐẠT** | KQ2–KQ4 |
| TC05 | AUTO theo nhiệt độ | 28°C → 35,4°C → 25,2°C | Quạt tự bật và tự tắt | **ĐẠT** | KQ5 và ảnh kiểm thử trong cuộc trao đổi |
| TC06 | AUTO theo PIR và LDR | Lux 181, ngưỡng 200, kích PIR | Đèn tự bật 255 và về 0 sau khi hết thời gian giữ sáng | **ĐẠT** | KQ6–KQ7 |
| TC07 | Cảnh báo gas | Gas 3816/3835; ngưỡng kích 3809 | LCD/Web cảnh báo, ép bật quạt và mở cửa | **ĐẠT** | KQ8 |
| TC08 | Chống lệnh MANUAL khi gas | Gửi `{"fan":0}`, `{"door":0}` trong cảnh báo | Vẫn giữ quạt BẬT, cửa MỞ | **ĐẠT** | KQ9 |
| TC09 | Khôi phục sau cảnh báo | Hạ gas xuống 3643 (< 3718) | Hết cảnh báo, thiết bị quay lại điều khiển thường | **ĐẠT** | KQ10 |
| TC10 | MQTT hai chiều | Kết nối MQTT, gửi fan/door/light | `online`, JSON state, Terminal nhận lệnh MQTT | **ĐẠT** | KQ11–KQ14 |
| TC11 | NVS ghi/đọc ngưỡng | Lưu `luxMin=200`, `ESP.restart()` | Terminal `SAVE` rồi `LOAD lmin=200.0`, Web vẫn 200 | **ĐẠT với bản sửa NVS** | KQ15_1–KQ15_3 (cần đưa vào img) |
| TC12 | MR1 – đồng bộ NTP | Kết nối Wokwi-GUEST | Terminal có giờ UTC+7, Web `NTP OK` | **ĐẠT** | KQ_BTMR1_1 |
| TC13 | MR1 – lịch bật/tắt | Trong lịch 18:00–23:00/12:00–20:00 và ngoài lịch 20:00–21:00 | Đèn, quạt BẬT trong khung giờ; TẮT ngoài khung giờ khi không có luật AUTO khác | **ĐẠT** | KQ_BTMR1_1–2 |
| TC14 | MR2 – PIN đúng/sai | `1234#`, chờ 10 s; nhập `9999#` | Mở rồi tự khóa; PIN sai không mở | **ĐẠT** | KQ_BTMR2_1–3 |
| TC15 | MR2 – gas ưu tiên keypad | Gas 3830 khi keypad đang khóa | Cửa mở, quạt bật, Web hiện cảnh báo | **ĐẠT** | KQ_BTMR2_4 |

**Chưa xác nhận bằng thử nghiệm riêng:** âm thanh thực tế của buzzer; thời gian lưu lịch MR1 sau khi khởi động lại; thử MQTT mất kết nối/Last Will. Vì vậy, các nội dung này không được tính là đã kiểm thử đạt.

## 6. Các lỗi và biện pháp khắc phục

| Vấn đề | Nguyên nhân đã xác định hoặc nghi ngờ | Cách xử lý / kết quả |
|---|---|---|
| Servo/PWM báo lỗi LEDC | Servo khởi tạo 16 bit vượt giới hạn 14 bit của ESP32-S3 | Đổi servo sang 50 Hz, 14 bit; LED kênh 0, servo kênh 2, buzzer kênh 4. Bản sửa chạy không còn thông báo lỗi LEDC. |
| Ngưỡng đèn về 50 sau Restart | Bản mã cũ có lệnh đọc `getFloat` bị ghi chú cùng dòng, không được thực thi; Restart Wokwi cũng không tương đương với reboot có giữ flash | Bổ sung đọc/ghi `Preferences`, kiểm thử bằng `ESP.restart()`: lưu và đọc lại `luxMin=200` thành công. |
| Mô phỏng chậm | Tốc độ Wokwi tùy cấu hình và số linh kiện | Đối chiếu theo **thời gian mô phỏng** và log Terminal khi kiểm thử PIR, lịch NTP và keypad. |

## 7. Lưu ý khi nộp và giới hạn hệ thống

1. Bài mở rộng 3 là **bài báo cáo**, không cần chạy thêm một mô phỏng độc lập. Bản mã trong thư mục `Lab48_BaiTapMoRong3` của ZIP cũ có thể chưa mang phần **sửa đọc NVS**; khi đóng gói nộp, cần dùng mã đã hiệu chỉnh và đã kiểm thử.
2. **Không giữ đường dẫn `/test-restart`** trong bản sản phẩm cuối: đường dẫn chỉ phục vụ thử NVS và cho phép khởi động lại thiết bị khi truy cập.
3. MQTT công cộng sử dụng TCP không mã hóa ở cổng 1883; không gửi dữ liệu nhạy cảm. PIN `1234` được đặt cứng chỉ phục vụ mô phỏng, không đủ an toàn cho khóa thật.
4. Ngưỡng khí gas tính theo ADC của mô phỏng, không phải ngưỡng nồng độ khí được hiệu chuẩn theo tiêu chuẩn an toàn. Việc điều khiển hệ thống điện/cửa thật cần thiết kế phần cứng và xử lý sự cố độc lập.
5. Các tên minh chứng nêu trong bảng là tên dự kiến trong `img/`; các ảnh NVS và ảnh mở rộng chỉ được nhúng/đưa vào báo cáo nộp khi bạn đã lưu chúng đúng tên.

## 8. Kết luận

Qua mô phỏng và kiểm thử, LAB 48 đã thể hiện được điều khiển cục bộ bằng WebSocket, điều khiển từ xa hai chiều bằng MQTT, tự động hóa bằng DHT22/PIR/LDR, ưu tiên an toàn khí gas, lưu ngưỡng bằng NVS, hẹn giờ theo NTP và mở khóa bằng keypad. Các kết quả đã quan sát được liệt kê rõ ở bảng kịch bản; các nội dung chưa kiểm chứng được giữ riêng để tránh kết luận vượt quá minh chứng.
