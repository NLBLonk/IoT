# LAB 23 – PIR: Hệ thống báo trộm (ESP32-S3)

**Sinh viên:** Nguyễn Lê Bảo Long – **MSSV:** 2312678 – **Lớp:** CTK47MMT  
**Môi trường:** VS Code + PlatformIO + Wokwi Simulator.

> **Xem ảnh trực tiếp:** Mở file `README.md` bằng **Markdown Preview** trong VS Code (`Cmd + Shift + V`) sau khi giải nén ZIP. Giữ nguyên thư mục `img/` cùng cấp với README để ảnh hiển thị đúng.

## 1. Mục tiêu

Xây dựng bộ báo trộm theo máy trạng thái hữu hạn (FSM): **TẮT → CHUẨN BỊ → CANH GÁC → BÁO ĐỘNG**. Thời gian chuẩn bị 5 giây; khi PIR phát hiện chuyển động trong trạng thái canh gác, hệ thống kích hoạt LED đỏ và còi. Mỗi bài mở rộng là một bản sao độc lập của bài gốc.

## 2. Linh kiện, nối chân bài chính

| Linh kiện | Chân | ESP32-S3 |
|---|---|---|
| LCD1602 I2C, địa chỉ `0x27` | SDA / SCL | GPIO41 / GPIO40 |
| PIR | OUT | GPIO13 |
| LED đỏ (qua 220 Ω) | Anode | GPIO17 |
| Buzzer | + / − | GPIO18 / GND |
| Nút nhấn ARM, `INPUT_PULLUP` | Một đầu / đầu còn lại | GPIO4 / GND |

Nguồn VCC/GND của PIR và LCD đã nối sẵn trong `diagram.json`. Thư viện: `marcoschwartz/LiquidCrystal_I2C@^1.1.4`.

## 3. Cấu trúc thư mục

```text
2312678_NLBLong_Lab23/
├── Lab23_pir_security_alarm/    # Bài chính, chỉnh tên kiểu AlarmState / xử lý còi theo thử nghiệm
├── Lab23_BaiTapMoRong1/        # Keypad: nhập PIN để tắt báo động
├── Lab23_BaiTapMoRong2/        # MQTT: gửi cảnh báo
├── Lab23_BaiTapMoRong3/        # RTC: ghi thời điểm báo động
├── img/                        # Ảnh minh chứng tự chụp
└── README.md                   # File này (README gốc được chuyển ra ngoài)
```

## 4. Bài chính – FSM báo trộm

Mở `Lab23_pir_security_alarm` trong VS Code; chạy **PlatformIO: Build**, sau đó **F1 → Wokwi: Start Simulator**. Nhấn nút `ARM`, đợi **5 giây mô phỏng** để vào trạng thái canh gác. Nhấp cảm biến PIR và chọn **Simulate Motion**. LCD báo trộm, LED nháy và buzzer đổi hai tần số. Ở bài chính, có thể nhấn `ARM` để tắt báo động; chương trình cũng tự quay lại canh gác sau khi hết thời gian cảnh báo và PIR về LOW.

**Ảnh minh chứng đã chụp trên Wokwi:**

- `img/KQ1.png` — Sau nhấn ARM và chờ 5 giây: LCD hiện `DANG CANH GAC`, PIR OFF.

![Bài chính – Trạng thái canh gác](img/KQ1.png)
- `img/KQ2.png` — PIR HIGH: LCD hiện `!! CO TROM !!`, LED đỏ sáng tại thời điểm chụp; Terminal ghi nhận chuyển động. Ảnh này còn cảnh báo `LEDC is not initialized`, vì vậy **chưa xác nhận âm thanh buzzer** ở bài chính.

![Bài chính – Kích hoạt báo trộm](img/KQ2.png)

## 5. Bài tập mở rộng 1 – Keypad xác thực tắt báo động

**Thư mục:** `Lab23_BaiTapMoRong1`.

Bổ sung keypad 4×4 `wokwi-membrane-keypad` với **R1–R4 → GPIO5–8, C1–C4 → GPIO9–12**; dùng thư viện Keypad. Sau khi kích hoạt ARM và PIR gây báo động, **nút ARM không thể bỏ qua bước xác thực**. Nhập mã thử nghiệm `1234#` trên keypad để tắt báo động; `*` xóa chuỗi đang nhập. LCD chỉ hiển thị dấu `*`, không hiện mã gốc. Nhập sai ba lần sẽ khóa keypad **20 giây**. Vì mục tiêu học tập, mã PIN được lưu cố định trong chương trình; **không phù hợp triển khai thực tế** (cần lưu trữ bí mật an toàn).

**Thử nghiệm:** Nhấn ARM → chờ 5 giây → Simulate Motion → còi hú → nhấn ARM thử (còi vẫn hoạt động) → nhập sai `1111#` → nhập đúng `1234#` → LCD chuyển `TAT BAO DONG`, LED và còi tắt.

**Ảnh minh chứng đã chụp:** `img/KQ_BTMR1.png` — Terminal lưu các lần nhập sai PIN, kích hoạt báo động khi PIR HIGH, và xác nhận `[PIN] DUNG: huy canh bao va tat FSM.` sau nhập `1234#`; LCD trở về `TAT BAO DONG`. Trong lần thử, ba lần PIN sai gây khóa bàn phím 20 giây.

![BTMR1 – Nhập mã PIN đúng và tắt báo động](img/KQ_BTMR1.png)

## 6. Bài tập mở rộng 2 – Gửi cảnh báo MQTT

**Thư mục:** `Lab23_BaiTapMoRong2`.

Dùng Wi-Fi `Wokwi-GUEST` và `PubSubClient` để gửi cảnh báo vào broker thử nghiệm công khai. Khi chuyển vào trạng thái `ALARM`, chương trình lưu sự kiện và thử gửi khi MQTT kết nối được. Nếu mất mạng, FSM, LED và buzzer vẫn chạy, không chặn báo trộm.

- **Broker:** `broker.hivemq.com:1883` (MQTT thường, **không mã hóa/TLS**).
- **Topic:** `dlu/iot/2312678/lab23/alert`.
- **Payload mẫu:** `{"event":"intrusion","state":"ALARM","count":1,"uptime_ms":12345,"pir":1}`.
- **Serial:** `[MQTT] publish queued ...` chỉ cho biết thư viện chấp nhận lệnh gửi QoS 0, **chưa xác nhận đã nhận ở broker**.

**Kiểm chứng nhận được ở subscriber** bằng script đi kèm (chạy trên máy tính có mạng, trong thư mục BTMR2):

```bash
python3 -m pip install -r python/requirements.txt
python3 python/monitor_mqtt.py
```

Mở script theo dõi **trước khi** kích hoạt PIR để nhìn thấy `[ALARM RECEIVED]`. Không gửi dữ liệu riêng tư hoặc mã PIN qua broker công khai; đây là bài học truyền cảnh báo, **không phải hệ thống an ninh sản xuất**.

**Ảnh minh chứng đã chụp:** `img/KQ_BTMR2.png` — Wokwi LCD báo `!! CO TROM !!`, `MQTT OK`, `Lan:1`; Terminal Python có `[ALARM RECEIVED]` trên topic đúng với payload chứa `event=intrusion`, `state=ALARM`, `count=1`, `uptime_ms=29531`, `pir=1`. Đây là bằng chứng nhận dữ liệu thực tế từ subscriber trong lần mô phỏng.

![BTMR2 – Python nhận cảnh báo MQTT](img/KQ_BTMR2.png)

## 7. Bài tập mở rộng 3 – Ghi thời điểm báo động bằng RTC

**Thư mục:** `Lab23_BaiTapMoRong3`.

Bổ sung `wokwi-ds1307`, dùng chung bus I2C với LCD tại **SDA41/SCL40**, DS1307 có địa chỉ `0x68`, LCD `0x27`. Chân **5V** của RTC nối `5V` trên ESP32-S3 trong mô phỏng, `GND` nối GND. Dùng `adafruit/RTClib` và `Preferences` (NVS) để lưu **mốc thời gian của lần báo động gần nhất** và tổng số lần báo động. Khi PIR kích hoạt, Serial có dòng `[RTC ALARM] #... TIME=YYYY-MM-DD HH:MM:SS`; LCD hiển thị `GHI HH:MM:SS`. Nếu không nhận ra RTC, hệ thống vẫn hú còi nhưng **không tạo dấu thời gian giả**.

*Ghi chú thực tế:* DS1307 chạy nguồn 5 V, nên không nối trực tiếp I2C 5 V vào GPIO 3,3 V của ESP32 nếu module không có chuyển mức phù hợp. Ở Wokwi, RTC khởi tạo từ thời gian mô phỏng (`initTime="now"`); kiểm tra múi giờ khi cần ghi giờ địa phương. NVS trên Wokwi có thể phụ thuộc cách khởi động lại mô phỏng, nên chưa cam kết bền qua mọi phiên mô phỏng.

**Ảnh minh chứng đã chụp:** `img/KQ_BTMR3.png` — LCD hiện `GHI 01:10:59`, Terminal báo `[RTC ALARM] #1 TIME=2026-11-07 01:10:59 (luu NVS)`. Tuy nhiên sau khi Restart Wokwi, Terminal hiện `Ban ghi cu: CHUA CO | tong lan=0`, nên **chưa xác nhận bản ghi NVS giữ được qua lần khởi động mô phỏng mới**.

![BTMR3 – Ghi thời điểm báo động bằng RTC](img/KQ_BTMR3.png)

## 8. Kết quả thực hành và giới hạn

| Phần | Kết quả kiểm chứng từ ảnh người thực hiện |
|---|---|
| Bài chính | FSM chuyển TẮT → CHUẨN BỊ (5 giây) → CANH GÁC → BÁO ĐỘNG khi PIR HIGH; LED đỏ sáng. Có cảnh báo LEDC khi báo động, **âm thanh buzzer chưa xác nhận**. |
| BTMR1 – Keypad | Đã thấy khóa bàn phím sau ba lần PIN sai; nhập đúng `1234#` có log xác nhận tắt FSM và LCD về `TAT BAO DONG`. |
| BTMR2 – MQTT | Kết nối MQTT thành công; subscriber Python thực sự nhận payload cảnh báo `intrusion` qua topic `dlu/iot/2312678/lab23/alert`. |
| BTMR3 – RTC | Ghi đúng giờ báo động qua RTC (`2026-11-07 01:10:59`) và có log gọi lưu NVS; sau Restart **không khôi phục được bản ghi**, nên chỉ kết luận đạt phần yêu cầu ghi thời điểm bằng RTC. |


## 9. Tài liệu tham khảo

- Wokwi. [PIR Motion Sensor](https://docs.wokwi.com/parts/wokwi-pir-motion-sensor) — thao tác **Simulate Motion**, mặc định OUT HIGH 5 giây.
- Wokwi. [Membrane Keypad](https://docs.wokwi.com/parts/wokwi-membrane-keypad) — ma trận 4×4, các chân R1–R4/C1–C4.
- Wokwi. [DS1307 RTC](https://docs.wokwi.com/parts/wokwi-ds1307) — I2C `0x68`, cấu hình thời gian `initTime`.
- Wokwi. [ESP32 Wi-Fi](https://docs.wokwi.com/guides/esp32-wifi) — `Wokwi-GUEST`.
- Nick O'Leary. [PubSubClient 2.8](https://pubsubclient.knolleary.net/api.html) — MQTT publish, subscribe.
- Adafruit. [RTClib RTC_DS1307](https://adafruit.github.io/RTClib/html/class_r_t_c___d_s1307.html).
