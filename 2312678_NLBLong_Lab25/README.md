# 2312678 – Lab 25: RTC DS1307 – Đồng hồ báo thức

**Phần 3 – Cảm biến trên Wokwi**  
**Board:** ESP32-S3-DevKitC-1 · **Môi trường:** PlatformIO và Wokwi

## 1. Mục tiêu

Đọc/ghi thời gian thực từ RTC DS1307, hiển thị thứ, ngày và giờ lên LCD1602; cài đặt báo thức bằng nút nhấn, phát âm thanh qua buzzer và lưu giờ báo thức vào bộ nhớ NVS của ESP32-S3. Bài thực hành gồm ba phần mở rộng: báo lại (Snooze) sau 5 phút, đồng bộ giờ RTC bằng NTP qua Wi-Fi và điều khiển relay theo lịch trong tuần.

## 2. Linh kiện và sơ đồ kết nối

| Linh kiện | Chân linh kiện | Kết nối ESP32-S3 |
|---|---|---|
| LCD1602 I2C (`0x27`) | SDA / SCL | GPIO41 / GPIO40 |
| RTC DS1307 (`0x68`) | SDA / SCL | GPIO41 / GPIO40 |
| Buzzer | + / − | GPIO18 / GND |
| Nút SET | 1 / 2 | GPIO4 / GND |
| Nút +H | 1 / 2 | GPIO5 / GND |
| Nút +M | 1 / 2 | GPIO6 / GND |
| Relay (BTMR3) | IN | GPIO39 |
| LED trạng thái (BTMR3) | Anode qua điện trở / Cathode | GPIO17 / GND |

LCD và RTC dùng chung bus I2C; nguồn và GND được đấu theo `diagram.json`. Các nút nhấn sử dụng `INPUT_PULLUP`. DS1307 dùng địa chỉ I2C `0x68`, có thể trùng địa chỉ mặc định của MPU6050 nên không sử dụng hai thiết bị cùng địa chỉ trên một bus khi chưa xử lý xung đột.

**Thư viện trong `platformio.ini`:**

```ini
lib_deps =
    marcoschwartz/LiquidCrystal_I2C@^1.1.4
    adafruit/RTClib@^2.1.4
```

## 3. Cấu trúc thư mục nộp bài

```text
2312678_NLBLong_Lab25/
├── README.md
├── Lab25_ds1307_rtc_alarm/   # Bài chính – giữ nguyên mã giảng viên
├── Lab25_BaiTapMoRong1/      # Snooze 5 phút
├── Lab25_BaiTapMoRong2/      # Đồng bộ NTP
├── Lab25_BaiTapMoRong3/      # Relay theo lịch tuần
└── img/                     # 5 ảnh minh chứng
    ├── KQ.png
    ├── KQ_BTMR1.png
    ├── KQ_BTMR2.png
    ├── KQ_BTMR3_1.png
    └── KQ_BTMR3_2.png
```

## 4. Cách chạy và kiến thức thực hành

Mở riêng thư mục của bài cần thử nghiệm bằng VS Code, thực hiện **PlatformIO: Build** (hoặc `pio run`), sau đó mở **F1 → Wokwi: Start Simulator**. Wokwi sử dụng `wokwi.toml` và `diagram.json` để chạy mô phỏng. Có thể thay `initTime` của DS1307 trong `diagram.json` để kiểm tra các mốc thời gian mà không phải chờ lâu.

DS1307 là đồng hồ thời gian thực, hỗ trợ duy trì thời gian bằng pin dự phòng. Thư viện RTClib cung cấp lớp `DateTime` để đọc ngày, thứ, giờ, phút và giây. Chương trình dùng `Preferences` để lưu giờ báo thức vào NVS. Các bản BTMR sử dụng PWM LEDC được khởi tạo cho buzzer, không dùng `tone()`/`noTone()`.

## 5. Bài chính – RTC và đồng hồ báo thức

Nhấn **SET** để vào chế độ cài đặt, **+H** để tăng giờ, **+M** để tăng phút, sau đó nhấn **SET** để lưu. Khi đến thời điểm đã đặt, buzzer phát âm thanh; nhấn **+M** để tắt. Đã kiểm chứng RTC hoạt động, LCD hiển thị thời gian, buzzer kích hoạt và Terminal ghi nhận báo thức.

![KQ – Báo thức của bài chính](img/KQ.png)

**Ghi chú:** Mã bài chính được giữ nguyên theo yêu cầu. Trong mô phỏng có xuất hiện cảnh báo `LEDC is not initialized` và thông báo NVS ban đầu; chưa kiểm chứng khả năng giữ dữ liệu NVS sau khi khởi động lại.

## 6. Bài tập mở rộng 1 – Snooze 5 phút

Khi chuông reo, nhấn **+H (GPIO5)** để tạm dừng buzzer và hẹn báo lại sau **300 giây theo RTC**; nhấn **+M** hoặc **SET** để tắt/hủy chuông. Khi chỉnh báo thức, +H và +M vẫn dùng để tăng giờ và phút. Mã BTMR1 đã tách riêng, không sử dụng `LAB25_VARIANT`.

Kết quả: LCD hiển thị `SNOOZE 5 PHUT`; Terminal ghi `[SNOOZE] Hen bao lai luc 17:20:06` và sau đó ghi `[ALARM] SNOOZE 5 PHUT`, chứng minh báo thức được kích hoạt lại. Tuy nhiên, log lần thử ghi lúc **17:22:19**, muộn hơn mốc hẹn **17:20:06**; chưa xác nhận độ chính xác của thời điểm báo lại trong lần mô phỏng này.

![KQ_BTMR1 – Đặt báo lại sau 5 phút](img/KQ_BTMR1.png)

## 7. Bài tập mở rộng 2 – Đồng bộ RTC qua NTP

ESP32-S3 kết nối Wi-Fi **`Wokwi-GUEST`**, lấy thời gian từ máy chủ NTP theo múi giờ Việt Nam **UTC+7** rồi cập nhật DS1307 bằng `rtc.adjust()`. Khi mạng hoặc NTP chưa sẵn sàng, chương trình tiếp tục đọc RTC; sau khi đồng bộ, LCD hiển thị ký tự `N` ở cuối dòng giờ thông thường.

Kết quả kiểm chứng: Terminal ghi `[WiFi] OK IP=10.13.37.2` và `[NTP] Dong bo DS1307 OK: 2026-11-09 17:32:25 (UTC+7)`. Báo thức vẫn kích hoạt tại **17:33:00**.

![KQ_BTMR2 – Đồng bộ NTP thành công](img/KQ_BTMR2.png)

## 8. Bài tập mở rộng 3 – Relay theo lịch tuần

Chương trình đọc thứ và giờ từ DS1307 để điều khiển relay tại **GPIO39**, đồng thời cập nhật LED trạng thái tại **GPIO17**. Lịch hoạt động: **thứ Hai đến thứ Sáu bật từ 08:00 đến trước 17:00**; ngoài khung giờ đó và vào thứ Bảy, Chủ nhật thì tắt. Khi không có màn hình báo thức che, ký tự cuối dòng giờ là `1` (ON) hoặc `0` (OFF).

Kiểm chứng với RTC mô phỏng **thứ Hai, ngày 09/11/2026**:

- **Relay OFF:** Lúc **17:48:50**, Terminal hiện `[RELAY] OFF`, LED xanh tắt.
- **Relay ON:** Từ **07:59:51** ở trạng thái OFF, đến **08:00:00** Terminal chuyển sang `[RELAY] ON` và LED xanh sáng. Khi chụp trạng thái ON, LCD đang hiển thị báo thức nên không thấy ký tự `1`; Terminal và LED là minh chứng chính.

**Relay OFF:**

![KQ_BTMR3_1 – Relay tắt ngoài giờ](img/KQ_BTMR3_1.png)

**Relay ON:**

![KQ_BTMR3_2 – Relay bật lúc 08:00](img/KQ_BTMR3_2.png)
