# Lab 33 – Keypad 4x4 – khoá cửa mật khẩu

**Mục tiêu:** Quét ma trận phím, quản lý luồng nhập liệu nhiều chế độ, lưu mật khẩu vào NVS, khoá khi sai nhiều lần.

**Board sử dụng:** ESP32-S3-DevKitC-1.

## Linh kiện và sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| LCD1602 I2C (0x27) | SDA / SCL | GPIO41 / GPIO40 |
| Keypad 4x4 | R1..R4 / C1..C4 | GPIO4 GPIO5 GPIO6 GPIO7 / GPIO15 GPIO16 GPIO17 GPIO18 |
| Servo | PWM | GPIO38 (LEDC 50 Hz) |
| Buzzer | + / − | GPIO21 / GND |

*Nguồn: VCC → 3V3, GND → GND (đã nối sẵn trong diagram.json).*

## Thư viện

- `marcoschwartz/LiquidCrystal_I2C@^1.1.4`
- `chris--a/Keypad@^3.1.1`
- Bài mở rộng 2 bổ sung `adafruit/RTClib@^2.1.4`.

## Cách chạy

1. Mở thư mục lab bằng VS Code, chạy **PlatformIO: Build**.
2. **F1 › Wokwi: Start Simulator**.

Mở đúng thư mục của bài cần chạy:

| Bài | Thư mục |
|---|---|
| Bài gốc | `Lab33_keypad_door_lock` |
| Bài mở rộng 1 | `Lab33_BaiTapMoRong1` |
| Bài mở rộng 2 | `Lab33_BaiTapMoRong2` |
| Bài mở rộng 3 | `Lab33_BaiTapMoRong3` |

Nhấn các phím trực tiếp trên keypad trong mô phỏng; theo dõi LCD và Serial Monitor ở tốc độ **115200 baud**.

| Phím | Chức năng |
|---|---|
| `0`–`9` | Nhập mật khẩu |
| `#` | Xác nhận |
| `*` | Xoá phần đang nhập |
| `A` | Đổi mật khẩu: nhập mật khẩu cũ → `#` → mật khẩu mới → `#` |
| `D` | Khoá cửa ngay hoặc huỷ quá trình đổi mật khẩu |

Mật khẩu mặc định là **1234** khi chưa có dữ liệu đã lưu. Sau khi đổi mật khẩu, dùng mật khẩu mới để mở cửa.

## Kiến thức chính

Keypad quét từng hàng (output) và đọc cột (input pull-up). Thư viện Keypad lo phần quét và chống dội. Cơ chế lockout chống dò mật khẩu.

## Thử nghiệm trên Wokwi

Nhập `1234#` → servo mở 90°, tự khoá sau 10 s. Nhập sai 3 lần → khoá 30 s. `A` → đổi mật khẩu.

### Bài gốc – Khoá cửa bằng keypad

**Thư mục:** `Lab33_keypad_door_lock/`.

**Mô tả:** Chương trình nhận mật khẩu từ keypad, che ký tự nhập trên LCD và điều khiển servo đóng/mở cửa. Nhập đúng thì mở cửa trong 10 giây; nhập sai đủ 3 lần thì tạm khoá nhập trong 30 giây. Cấu hình servo đã được điều chỉnh sang LEDC 14 bit, kênh 2 để chạy trên ESP32-S3 và tách khỏi kênh âm báo mặc định.

**Kết quả:** Đã thử mở cửa bằng mật khẩu đúng và quan sát servo trở về vị trí khoá. Khi nhập sai, Serial tăng bộ đếm từ `1/3` đến `3/3`; LCD chuyển sang thông báo chờ khi đủ ba lần sai.

**Hình ảnh kết quả:**

![Bài gốc: cửa khoá và bộ đếm nhập sai](img/KQ2.png)

*Hình 1. LCD chờ nhập mật khẩu, servo ở vị trí khoá; Serial ghi nhận hai lần nhập sai.*

![Bài gốc: khoá nhập sau ba lần sai](img/KQ3.png)

*Hình 2. Nhập sai đủ ba lần, LCD báo chờ; tại thời điểm chụp còn 20 giây trong thời gian khoá nhập.*

## Bài tập mở rộng

### 1. Lưu băm SHA-256 của mật khẩu thay vì bản rõ (mbedtls)

**Thư mục:** `Lab33_BaiTapMoRong1/`.

**Mô tả:** Dùng `mbedtls_sha256_ret()` băm mật khẩu thành 32 byte, lưu vào Preferences với khoá `sha256`. Khi xác thực, chương trình băm mật khẩu vừa nhập rồi so sánh với giá trị đã lưu. Nếu có mật khẩu bản rõ từ phiên bản cũ, chương trình chuyển sang hash và xoá khoá `pass` sau khi lưu thành công. Khi đổi mật khẩu, giá trị mới cũng được băm trước khi lưu.

**Cách thử:** Nhấn `A`, nhập mật khẩu cũ và xác nhận bằng `#`; nhập mật khẩu mới gồm 4–8 chữ số rồi nhấn `#`. Sau đó thử mật khẩu cũ và mật khẩu mới.

**Kết quả:** LCD thông báo `Da doi mat khau`. Sau khi đổi, thử mật khẩu cũ bị từ chối; mật khẩu mới mở được cửa, LCD đếm ngược và Serial in `Mo cua: KEYPAD`. Chưa kiểm tra việc giữ mật khẩu sau khi khởi động lại trong lượt thử này.

**Hình ảnh kết quả:**

![Bài mở rộng 1: đổi mật khẩu](img/KQ_BTMR1_1.png)

*Hình 3. LCD xác nhận đã đổi mật khẩu; servo vẫn ở vị trí khoá.*

![Bài mở rộng 1: mở cửa bằng mật khẩu mới](img/KQ_BTMR1_2.png)

*Hình 4. Sau một lần nhập sai, mật khẩu đúng mở được cửa; LCD báo còn 8 giây, servo chuyển sang vị trí mở.*

### 2. Ghi nhật ký mở cửa có thời gian (RTC + SD)

**Thư mục:** `Lab33_BaiTapMoRong2/`.

**Mô tả:** Bổ sung RTC DS1307 và thẻ microSD. Khi mở cửa bằng mật khẩu đúng, chương trình lấy thời gian từ RTC, ghi thêm một dòng vào `sdcard/door.csv` và in bản ghi ra Serial. Mỗi dòng gồm thời gian, sự kiện `OPEN` và nguồn `KEYPAD`; không ghi mật khẩu vào nhật ký.

| Linh kiện bổ sung | Chân | Nối tới ESP32-S3 |
|---|---|---|
| RTC DS1307 (0x68) | SDA / SCL | GPIO41 / GPIO40, chung bus với LCD |
| RTC DS1307 | 5V / GND | 5V / GND |
| microSD | CS / SCK / DO (MISO) / DI (MOSI) | GPIO10 / GPIO12 / GPIO13 / GPIO11 |
| microSD | VCC / GND | 3V3 / GND |

**Cách thử:** Chạy mô phỏng, nhập đúng mật khẩu để mở cửa vài lần và xem các dòng `LOG:` trên Serial. Dự án đã cấu hình SD với `writeback = true`; dừng mô phỏng rồi mở lại `sdcard/door.csv` để xem dữ liệu được ghi về máy.

**Kết quả:** Serial hiển thị các lần mở cửa kèm thời gian RTC. File `door.csv` có tiêu đề `rtc_time,event,source` và bốn bản ghi mở cửa từ các lượt chạy trước, cho thấy dữ liệu nhật ký đã được lưu ra file.

**Hình ảnh kết quả:**

![Bài mở rộng 2: nhật ký mở cửa trên Serial](img/KQ_BTMR2_1.png)

*Hình 5. Serial ghi nhận hai lần mở cửa lúc 21:31:46 và 21:32:04; sau đó LCD trở về màn hình nhập mật khẩu và servo ở vị trí khoá.*

![Bài mở rộng 2: nội dung file door.csv](img/KQ_BTMR2_2.png)

*Hình 6. File `door.csv` lưu các lần mở cửa trước đó lúc 21:26:22, 21:26:45, 21:28:10 và 21:28:28. Terminal bên dưới hiển thị lượt chạy mới lúc 21:31:46 và 21:32:04, chưa xuất hiện trong file đang mở tại thời điểm chụp. Vì vậy, thời gian trong file và Terminal khác nhau; ảnh này chưa xác nhận hai bản ghi mới đã được cập nhật về máy.*

### 3. Mở cửa từ xa qua web (Lab 39) hoặc MQTT (Lab 46)

**Thư mục:** `Lab33_BaiTapMoRong3/`.

**Mô tả:** Chọn phương án web. ESP32 kết nối `Wokwi-GUEST`, khởi động WebServer sau khi WiFi đã kết nối. Người dùng nhập mật khẩu trên trình duyệt; ESP32 kiểm tra rồi điều khiển servo mở cửa. Trang web cập nhật trạng thái và thời gian còn lại. Cửa tự khoá sau 10 giây; web và keypad dùng chung bộ đếm nhập sai.

**Cách thử:**

1. Build và chạy Wokwi, đợi Serial báo `Web server da khoi dong` và địa chỉ WiFi.
2. Mở [http://localhost:8180/](http://localhost:8180/) trên Chrome. Cổng này đã được cấu hình chuyển tiếp tới cổng 80 của ESP32 trong `wokwi.toml`.
3. Nhập mật khẩu hiện tại, nhấn **Mở cửa** và quan sát đồng thời web, LCD, servo.
4. Đợi cửa tự khoá. Đặt Chrome và cửa sổ Wokwi cạnh nhau, giữ mô phỏng chạy khi thử.

**Kết quả:** Mở cửa qua web thành công, Serial in `Mo cua: WEB`. Web và LCD cùng hiển thị còn 8 giây, servo ở vị trí mở. Sau đó servo trở về vị trí khoá, LCD chờ nhập mật khẩu, web báo `Cửa đang khóa` và bật lại nút mở cửa. Lượt thử qua web này chưa kiểm tra trường hợp nhập sai đủ ba lần.

**Hình ảnh kết quả:**

![Bài mở rộng 3: mở cửa qua web](img/KQ_BTMR3_1.png)

*Hình 7. Web và LCD cùng báo cửa đang mở, còn 8 giây; servo ở vị trí mở và Serial ghi nhận nguồn `WEB`.*

![Bài mở rộng 3: cửa tự khoá lại](img/KQ_BTMR3_2.png)

*Hình 8. Cửa đã tự khoá, LCD chờ nhập mật khẩu và web cập nhật đúng trạng thái. Dòng “Đã mở cửa trong 10 giây” bên dưới nút là phản hồi của yêu cầu mở cửa trước đó; trạng thái hiện tại nằm phía trên ô nhập mật khẩu.*
