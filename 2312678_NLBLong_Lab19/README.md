# Lab 19 – DHT22 – nhiệt độ, độ ẩm, heat index

**Mục tiêu:** Đọc cảm biến số 1 dây DHT22, xử lý lỗi đọc (NaN), tính chỉ số nóng bức.

**Board:** ESP32-S3-DevKitC-1, lập trình bằng PlatformIO và mô phỏng trên Wokwi.

## Linh kiện và sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| LCD1602 I2C (0x27) | SDA / SCL | GPIO41 / GPIO40 |
| DHT22 | SDA (DATA) | GPIO14 |
| LED red (led1) | Anode qua điện trở 220 Ω | GPIO17 |

*Nguồn: VCC → 3V3, GND → GND (đã nối sẵn trong diagram.json).*

## Thư viện

- `marcoschwartz/LiquidCrystal_I2C@^1.1.4`
- `adafruit/DHT sensor library@^1.4.6`
- `adafruit/Adafruit Unified Sensor@^1.1.15`

## Cách chạy

1. Mở thư mục dự án cần chạy bằng VS Code, chạy **PlatformIO: Build**.
2. Nhấn **F1 → Wokwi: Start Simulator**.
3. Bấm vào DHT22 để chỉnh nhiệt độ và độ ẩm; chờ ít nhất 2 giây để cập nhật số đo. Quan sát LCD và Serial ở 115200 baud.

| Bài | Thư mục mở trong VS Code |
|---|---|
| Bài gốc | `Lab19_dht22_lcd` |
| Mở rộng 1 | `Lab19_BaiTapMoRong1` |
| Mở rộng 2 | `Lab19_BaiTapMoRong2` |
| Mở rộng 3 | `Lab19_BaiTapMoRong3` |

## Kiến thức chính

DHT22 trả về 40 bit (độ ẩm, nhiệt độ, checksum) qua giao thức định thời; tối thiểu 2 s giữa hai lần đọc. Heat Index kết hợp nhiệt độ và độ ẩm theo công thức Rothfusz.

## Thử nghiệm trên Wokwi

Bấm vào DHT22 trên Wokwi, kéo thanh trượt nhiệt độ/độ ẩm; vượt 32 °C thì LED đỏ sáng. Trong code, điều kiện bật LED là **T ≥ 32°C**.

### Bài gốc

**Mô tả:** Đọc nhiệt độ, độ ẩm mỗi 2 giây, tính Heat Index và hiển thị trên LCD1602, đồng thời in ra Serial. Khi đọc được NaN, chương trình báo lỗi cảm biến. Mã nguồn bài gốc được giữ nguyên.

**Kết quả:** Ở 28°C và 65%, HI bằng 30°C, LED tắt. Khi tăng lên 37°C, HI bằng 54,7°C, LED sáng và LCD hiện `NONG!`. Hạ xuống 30,4°C, HI bằng 34,8°C nhưng LED tắt và LCD hiện `OK`, vì cảnh báo xét nhiệt độ đo được, không xét HI.

![Bài gốc: 28°C, 65%, LED tắt](img/KQ1.png)

**Hình 1.** Bài gốc ở 28°C, độ ẩm 65%: LCD và Serial hiển thị HI = 30°C; LED đỏ tắt vì nhiệt độ dưới 32°C.

![Bài gốc: 37°C, LED sáng và cảnh báo NONG](img/KQ2.png)

**Hình 2.** Bài gốc ở 37°C, độ ẩm 65%: HI = 54,7°C, LED đỏ sáng và LCD hiện NONG! do nhiệt độ vượt ngưỡng cảnh báo.

![Bài gốc: hạ về 30,4°C, LED tắt trở lại](img/KQ3.png)

**Hình 3.** Hạ nhiệt độ về 30,4°C: LED tắt và LCD hiện OK dù HI = 34,8°C, vì điều kiện cảnh báo xét T ≥ 32°C, không xét Heat Index.

## Bài tập mở rộng

### 1. Tính điểm sương (dew point)

**Mô tả:** Bổ sung phép tính điểm sương theo công thức Magnus, với `gamma = ln(RH/100) + 17.62*T/(243.12+T)` và `DP = 243.12*gamma/(17.62-gamma)`. LCD luân phiên hiển thị HI và DP sau mỗi lần đọc; Serial in cả hai giá trị. Với RH = 0%, DP báo `N/A` để tránh tính logarit của 0.

**Cách thử:** Giữ nhiệt độ, thay đổi độ ẩm từ 65% lên 100%, quan sát trang DP.

**Kết quả:** Ở T = 27,1°C và H = 65%, Serial in DP = 19,95°C, LCD làm tròn thành 20,0°C. Khi H tăng lên 100%, DP = 27,1°C, bằng nhiệt độ hiện tại.

![Mở rộng 1: độ ẩm 65%, điểm sương khoảng 20°C](img/KQ_BTMR1_1.png)

**Hình 4.** Bài mở rộng 1 ở 27,1°C và độ ẩm 65%: Serial ghi điểm sương 19,95°C; LCD làm tròn thành DP = 20,0°C.

![Mở rộng 1: độ ẩm 100%, điểm sương bằng nhiệt độ](img/KQ_BTMR1_2.png)

**Hình 5.** Giữ nhiệt độ 27,1°C và tăng độ ẩm lên 100%: điểm sương bằng nhiệt độ hiện tại, DP = 27,1°C trên LCD và Serial.

### 2. Lưu min/max trong ngày

**Mô tả:** Kết nối WiFi `Wokwi-GUEST` để đồng bộ ngày qua NTP theo giờ Việt Nam (UTC+7). Lưu nhiệt độ và độ ẩm nhỏ nhất/lớn nhất trong RAM, tự bắt đầu thống kê lại khi sang ngày mới lúc 00:00. LCD tự chuyển ba trang mỗi 3 giây: số đo hiện tại, Tmin/Tmax và Hmin/Hmax. Chưa có ngày hợp lệ thì chưa cập nhật thống kê theo ngày; khởi động lại sẽ mất các giá trị đã lưu.

**Cách thử:** Chờ đồng bộ NTP, giữ mô phỏng chạy và thay đổi DHT22 qua các mức thấp/cao. Mỗi mức giữ ít nhất 2 giây, sau đó đối chiếu LCD với Serial.

**Kết quả:** Serial nhận ngày 22/10/2026 theo UTC+7. Ban đầu Tmin = Tmax = 28°C, Hmin = Hmax = 65%. Sau khi tăng số đo, Tmax = 36,8°C và Hmax = 80,5%; các giá trị này vẫn được giữ khi số đo trở về 35°C/80%. Sau khi hạ số đo, Tmin = 17,4°C và Hmin = 44%, trong khi hai giá trị max không đổi. Cuối cùng số đo hiện tại là 24°C/45%, nhưng các cực trị vẫn được lưu.

Các cực trị khác mức đặt cuối vì cảm biến đã ghi nhận giá trị lúc kéo thanh trượt; Serial có thể hiện các mẫu trung gian. Đây là thống kê những mẫu đã đọc trong ngày, không chỉ các mức dừng lại để chụp ảnh.

![Mở rộng 2: nhiệt độ min/max ban đầu cùng bằng 28°C](img/KQ_BTMR2_1.png)

**Hình 6.** Bài mở rộng 2 sau khi đồng bộ NTP ngày 22/10/2026 (UTC+7): Tmin và Tmax ban đầu cùng bằng 28°C vì chưa ghi nhận mức nhiệt độ khác.

![Mở rộng 2: độ ẩm min/max ban đầu cùng bằng 65%](img/KQ_BTMR2_2.png)

**Hình 7.** Trang thống kê độ ẩm ban đầu: Hmin = Hmax = 65%, tương ứng với các mẫu đo đầu tiên sau khi có ngày hợp lệ.

![Mở rộng 2: Tmax cập nhật lên 36,8°C](img/KQ_BTMR2_3.png)

**Hình 8.** Sau khi tăng nhiệt độ, Tmax được giữ ở 36,8°C dù nhiệt độ hiện tại đã về 35°C; Tmin vẫn là 28°C.

![Mở rộng 2: Hmax cập nhật lên 80,5%](img/KQ_BTMR2_4.png)

**Hình 9.** Sau khi tăng độ ẩm, Hmax được giữ ở 80,5% dù độ ẩm hiện tại là 80%; Hmin vẫn là 65%. Các mức max phản ánh cả mẫu đã đọc lúc kéo thanh trượt.

![Mở rộng 2: Tmin giảm còn 17,4°C, Tmax vẫn 36,8°C](img/KQ_BTMR2_5.png)

**Hình 10.** Sau khi hạ nhiệt độ, Tmin cập nhật thành 17,4°C và Tmax vẫn giữ 36,8°C. Serial có mẫu 17,4°C trong lúc chỉnh, nên Tmin không phải mức đặt cuối 24°C.

![Mở rộng 2: Hmin giảm còn 44%, Hmax vẫn 80,5%](img/KQ_BTMR2_6.png)

**Hình 11.** Sau khi hạ độ ẩm, Hmin cập nhật thành 44% và Hmax vẫn giữ 80,5%. Hiện tại là 24°C/45%, nhưng thống kê giữ các cực trị đã ghi nhận trước đó.

### 3. Cảnh báo bằng buzzer có trễ (hysteresis) để không bật/tắt liên tục

**Mô tả:** Thêm buzzer nối chân (+) vào GPIO18, chân (−) vào GND, phát âm bằng PWM 2 kHz. Buzzer bật khi T ≥ 32°C, tắt khi T ≤ 30°C và giữ trạng thái trước đó trong khoảng 30°C < T < 32°C. LED giữ điều kiện gốc T ≥ 32°C. LCD hiển thị `BZ:ON/OFF`, Serial in trạng thái LED và buzzer. Không dùng `delay()`; nếu đọc cảm biến lỗi, giữ trạng thái cảnh báo trước đó và báo lỗi.

**Cách thử:** Tăng nhiệt độ vượt 32°C rồi hạ về 31°C; tiếp theo hạ xuống dưới 30°C, sau đó tăng lại 31°C. Giữ mỗi mức ít nhất 2 giây.

**Kết quả:** Sau khi nhiệt độ từng lên 39,7°C, hạ về 31°C thì LED tắt nhưng buzzer vẫn ON. Khi hạ xuống 25,3°C, Serial ghi nhận cảnh báo tắt; ở 29,2°C buzzer vẫn OFF. Tăng trở lại 31°C, buzzer tiếp tục OFF. Hai trạng thái khác nhau tại cùng 31°C thể hiện đúng hysteresis.

![Mở rộng 3: 31°C sau khi hạ từ mức cao, buzzer ON](img/KQ_BTMR3_1.png)

**Hình 12.** Bài mở rộng 3: sau khi từng lên 39,7°C rồi hạ về 31°C, LED đã tắt nhưng buzzer vẫn ON. Nhiệt độ còn nằm giữa 30°C và 32°C nên buzzer giữ trạng thái bật trước đó.

![Mở rộng 3: 29,2°C sau khi đã xuống 25,3°C, buzzer OFF](img/KQ_BTMR3_2.png)

**Hình 13.** Hạ nhiệt độ xuống 25,3°C làm buzzer tắt, được ghi trong Serial. Ở thời điểm chụp, nhiệt độ là 29,2°C và LCD hiện BZ:OFF; ảnh này chưa phải bước tăng lại 31°C.

![Mở rộng 3: tăng lại 31°C, buzzer vẫn OFF](img/KQ_BTMR3_3.png)

**Hình 14.** Tăng trở lại 31°C sau khi buzzer đã tắt: LCD và Serial vẫn báo buzzer OFF. So với Hình 12 cùng 31°C nhưng buzzer ON, kết quả cho thấy trạng thái phụ thuộc quá trình tăng/giảm nhiệt độ theo hysteresis.
