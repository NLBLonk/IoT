# Lab 21 – Cảm biến ánh sáng – đèn đường tự động

**Mục tiêu:** Quy đổi ADC sang lux, điều khiển PWM theo thang logarit cho đèn tự động.

### Linh kiện và sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
| --- | --- | --- |
| LCD1602 I2C (0x27) | SDA / SCL | GPIO41 / GPIO40 |
| Cảm biến ánh sáng (LDR) | AO | GPIO2 (ADC1) |
| LED white (led1) | Anode (qua R 220Ω) | GPIO17 |
| Nút nhấn MODE | 1 / 2 | GPIO4 / GND (INPUT_PULLUP) |

*Nguồn: VCC → 3V3, GND → GND (đã nối sẵn trong diagram.json).*

### Thư viện

- `marcoschwartz/LiquidCrystal_I2C@^1.1.4`

### Cách chạy

1. Mở thư mục lab bằng VS Code, chạy **PlatformIO: Build**.
2. **F1 › Wokwi: Start Simulator**.

Mở riêng từng thư mục dự án để Build và chạy:

| Nội dung | Thư mục |
| --- | --- |
| Bài gốc | `Lab21_ldr_auto_light` |
| Bài mở rộng 1 | `Lab21_BaiTapMoRong1` |
| Bài mở rộng 2 | `Lab21_BaiTapMoRong2` |
| Bài mở rộng 3 | `Lab21_BaiTapMoRong3` |

### Kiến thức chính

Mắt người cảm nhận ánh sáng theo thang log, nên ánh xạ log(lux) → độ sáng cho cảm giác tự nhiên. Module LDR Wokwi có thông số GAMMA 0.7, RL10 50 kΩ.

### Thử nghiệm trên Wokwi

Kéo thanh lux của cảm biến: tối → đèn sáng mạnh, sáng → đèn tắt. Nhấn MODE chuyển AUTO/ON/OFF.

#### Mô tả bài gốc

Chương trình đọc LDR tại GPIO2, tính lux và điều khiển độ sáng LED bằng PWM tại GPIO17. LCD hiển thị lux, chế độ và phần trăm độ sáng; Serial in thêm giá trị duty.

- **AUTO:** tự điều chỉnh độ sáng theo ánh sáng môi trường.
- **ON:** bật đèn ở mức 100%.
- **OFF:** tắt đèn.

#### Kết quả bài gốc

Khi thay đổi ánh sáng và nhấn MODE, LCD, Serial và LED thể hiện các trạng thái sau:

![Bài gốc ở chế độ OFF](img/KQ1.png)

**Hình 1.** Chế độ OFF: LCD hiển thị 415,0 lux và độ sáng 0%; Serial ghi duty = 0, LED tắt.

![Bài gốc AUTO khi trời tối](img/KQ2.png)

**Hình 2.** Chế độ AUTO khi ánh sáng thấp: giá trị hiển thị là 1,3 lux, duty = 255 và độ sáng 100%; LED sáng mạnh.

![Bài gốc AUTO khi trời sáng](img/KQ3.png)

**Hình 3.** Chế độ AUTO khi ánh sáng cao: LCD và Serial hiển thị 20681,5 lux, độ sáng 0% và duty = 0; LED tắt.

![Bài gốc ở chế độ ON](img/KQ4.png)

**Hình 4.** Chuyển sang ON tại cùng giá trị hiển thị 20681,5 lux: LED sáng 100%, duty = 255. Chế độ bật thủ công không phụ thuộc ánh sáng môi trường.

### Bài tập mở rộng

1. Thêm hysteresis để đèn không nhấp nháy ở ngưỡng.
2. Bật đèn theo khung giờ (kết hợp RTC Lab 25).
3. Gửi lux lên web dashboard (Lab 40).

#### Bài tập mở rộng 1 – Thêm hysteresis

**Yêu cầu:** Thêm hysteresis để đèn không nhấp nháy ở ngưỡng.

**Cách thực hiện:** Trong chế độ AUTO, dùng hai ngưỡng: bật khi lux ≤ 400, tắt khi lux ≥ 500. Trong khoảng 400–500 lux, chương trình giữ trạng thái trước đó. Khi đang bật, duty tối thiểu là 13/255, tương đương khoảng 5%, để đèn vẫn sáng gần ngưỡng tắt. LCD hiển thị thêm H:ON hoặc H:OFF.

**Cách thử:** Giảm lux xuống dưới 400 rồi đưa lên khoảng 450; sau đó tăng trên 500 rồi đưa về khoảng 450. So sánh trạng thái đèn ở hai lần.

**Kết quả:**

![Hysteresis giữ trạng thái bật trong vùng trễ](img/KQ_BTMR1_1.png)

**Hình 5.** Sau khi đèn đã bật, đưa ánh sáng vào vùng trễ: Serial ghi 456,97 lux, latch = ON và duty = 13; LCD hiển thị độ sáng 5%, H:ON.

![Hysteresis giữ trạng thái tắt trong vùng trễ](img/KQ_BTMR1_2.png)

**Hình 6.** Sau khi đèn đã tắt, đưa ánh sáng trở lại 456,97 lux: latch = OFF, duty = 0 và LCD hiển thị H:OFF. Cùng giá trị lux nhưng hai trạng thái khác nhau cho thấy chương trình giữ trạng thái theo lịch sử trong vùng trễ.

#### Bài tập mở rộng 2 – Bật đèn theo khung giờ

**Yêu cầu:** Bật đèn theo khung giờ (kết hợp RTC Lab 25).

**Cách thực hiện:** Thêm RTC DS1307 tại địa chỉ I2C 0x68, dùng chung SDA GPIO41 và SCL GPIO40 với LCD; nguồn RTC nối 5V và GND. Chương trình quy đổi giờ RTC sang UTC+7. Trong AUTO, đèn được phép hoạt động từ 18:00 đến trước 06:00 hôm sau; độ sáng trong khung giờ này vẫn phụ thuộc lux. Ngoài khung giờ, đèn tắt. Hai chế độ ON/OFF vẫn cho phép điều khiển thủ công.

**Cách thử:** Quan sát giờ trên LCD hoặc Serial. Có thể nhập lệnh `TIME 2026-10-23 12:00:00` trong Serial để đặt giờ địa phương; chương trình xác nhận thời gian sau khi ghi RTC. Nhãn IN/OUT cho biết đang trong hay ngoài khung giờ bật đèn.

**Kết quả:**

![Đèn hoạt động trong khung giờ ban đêm](img/KQ_BTMR2_1.png)

**Hình 7.** RTC mô phỏng hiển thị 01:00 (UTC+7), thuộc khung giờ bật đèn: trạng thái IN, lux = 10,47 và duty = 252. LCD hiển thị độ sáng 98%, LED sáng. Đây là giờ RTC trong mô phỏng.

![Đèn tắt ngoài khung giờ sau khi đặt RTC](img/KQ_BTMR2_2.png)

**Hình 8.** Sau lệnh đặt RTC về 12:00 ngày 23/10/2026, trạng thái chuyển sang OUT. Dù ánh sáng vẫn là 10,47 lux, chế độ AUTO cho duty = 0 và LED tắt vì ngoài khung giờ hoạt động.

#### Bài tập mở rộng 3 – Web dashboard

**Yêu cầu:** Gửi lux lên web dashboard (Lab 40).

**Cách thực hiện:** ESP32 kết nối WiFi `Wokwi-GUEST` và chạy web server tại cổng 80. Dashboard hiển thị lux, độ sáng, chế độ và đồ thị các giá trị lux gần nhất; dữ liệu được cập nhật mỗi giây. Nút MODE trên mô hình dùng để đổi AUTO/ON/OFF.

**Cách thử:** Build và chạy mô phỏng, chờ LCD báo WiFi:OK rồi mở `http://localhost:8180` trên trình duyệt. Cấu hình chuyển tiếp trong `wokwi.toml` đưa cổng 8180 của máy tới cổng 80 của ESP32. Thay đổi lux trên LDR và đối chiếu dashboard với LCD, Serial.

**Kết quả:**

![Dashboard hiển thị ánh sáng cao và đèn tắt](img/KQ_BTMR3_1.png)

**Hình 9.** Dashboard báo đã kết nối, hiển thị 499,6 lux, độ sáng 0% và chế độ AUTO; LCD báo WiFi:OK. Serial ghi lux = 499,63, duty = 0, phù hợp với trạng thái LED tắt.

![Dashboard cập nhật khi giảm ánh sáng](img/KQ_BTMR3_2.png)

**Hình 10.** Khi giảm ánh sáng, dashboard cập nhật còn 33,1 lux và độ sáng 69%; Serial ghi lux = 33,12, duty = 177. LCD cũng hiển thị 69%, LED sáng hơn và đồ thị ghi lại sự thay đổi lux trong quá trình điều chỉnh.

