# Lab 16 – Ma trận LED MAX7219 – Chữ chạy và hiệu ứng

**Sinh viên:** Nguyễn Lê Bảo Long  
**MSSV:** 2312678  
**Thiết bị:** ESP32-S3 DevKitC-1  
**Môi trường:** Visual Studio Code, PlatformIO và Wokwi

## 1. Mục tiêu

- Điều khiển **4 module LED Matrix 8×8 sử dụng MAX7219** để hiển thị chữ chạy.
- Thay đổi hiệu ứng bằng nút nhấn **FX** và thay đổi nội dung qua Serial Monitor.
- Thực hiện ba bài tập mở rộng: hiển thị nhiệt độ **DHT22**, chia ma trận thành **hai vùng đồng hồ/chữ chạy**, và hiển thị hoạt ảnh **Pac-Man** bằng sprite tự tạo.
- Chạy mô phỏng, đối chiếu kết quả trên ma trận LED và Wokwi Terminal.

## 2. Linh kiện và sơ đồ nối chân

| Linh kiện | Chân | Kết nối ESP32-S3 | Ghi chú |
|---|---|---|---|
| MAX7219 – 4 ma trận 8×8 | DIN | GPIO11 | Dữ liệu nối tiếp |
| MAX7219 – 4 ma trận 8×8 | CS | GPIO10 | Chọn thiết bị |
| MAX7219 – 4 ma trận 8×8 | CLK | GPIO12 | Xung đồng hồ |
| MAX7219 | V+ / GND | 3V3 / GND | Theo sơ đồ Wokwi |
| Nút FX | Một chân / chân đối diện | GPIO4 / GND | `INPUT_PULLUP` |
| DHT22 *(chỉ mở rộng 1)* | DATA (SDA trong Wokwi) | **GPIO15** | Đã điều chỉnh từ GPIO14 để khắc phục lỗi đọc cảm biến |
| DHT22 *(chỉ mở rộng 1)* | VCC / GND | 3V3 / GND | Nguồn cảm biến |

**Cấu hình hướng ma trận:** Trong `diagram.json` của từng project, MAX7219 được chỉnh thành `"attrs": { "chain": "4", "layout": "fc16" }`, phù hợp với `MD_MAX72XX::FC16_HW` trong mã nguồn. Thay đổi này khắc phục hiện tượng chữ hiển thị ngược trên Wokwi.

## 3. Thư viện sử dụng

Các thư viện được quản lý qua `platformio.ini`:

- `majicdesigns/MD_Parola@^3.7.3` – điều khiển chữ chạy, hiệu ứng, vùng hiển thị và sprite.
- `majicdesigns/MD_MAX72XX@^3.5.1` – giao tiếp với ma trận MAX7219.
- `beegee-tokyo/DHT sensor library for ESPx@^1.19` – đọc DHT22, sử dụng riêng trong bài mở rộng 1.

## 4. Cách chạy chương trình

1. Mở riêng thư mục project cần thử trong **VS Code**:
   - `Lab16_max7219_matrix_scroll/` – bài chính.
   - `Lab16_BaiTapMoRong1/` – hiển thị nhiệt độ DHT22.
   - `Lab16_BaiTapMoRong2/` – đồng hồ và chữ chạy ở hai vùng.
   - `Lab16_BaiTapMoRong3/` – sprite Pac-Man.
2. Chọn **PlatformIO: Build** để biên dịch chương trình.
3. Nhấn **F1 → Wokwi: Start Simulator**.
4. Theo dõi ma trận LED, nhấn **FX** và thao tác với **Wokwi Terminal** (115200 baud) theo từng bài.

**Lưu ý về phiên bản project:** Những chỉnh sửa được kiểm thử trực tiếp gồm `layout: "fc16"` cho ma trận, DATA của DHT22 chuyển sang **GPIO15**, và chỉ làm mới chữ nhiệt độ khi nội dung đổi. Nếu mở lại ZIP project cũ, cần giữ các chỉnh sửa này trong `diagram.json` và `src/main.cpp` trước khi chạy.

## 5. Kiến thức chính

MAX7219 điều khiển ma trận LED 8×8, có thể mắc nối tầng để tạo vùng hiển thị **32×8 pixel**. Thư viện `MD_Parola` hỗ trợ chữ chạy và các hiệu ứng như `SCROLL_LEFT`, `SCROLL_UP`, `WIPE`, `FADE` và `PA_SPRITE`. Chương trình gọi `displayAnimate()` liên tục để cập nhật khung hình mà không phải vẽ lại toàn màn hình bằng các lệnh chặn.

Khi chia vùng, `begin(2)` và `setZone()` giúp điều khiển hai cụm ma trận theo chức năng riêng. Hoạt ảnh Pac-Man sử dụng **4 khung hình 8×8**, mỗi khung gồm 8 byte dữ liệu cột. Đối với DHT22, cần đọc cảm biến theo chu kỳ phù hợp và tránh khởi động lại hoạt ảnh khi chuỗi hiển thị không thay đổi, vì màn hình 32 cột cần thời gian để cuộn hết nội dung.

## 6. Thực nghiệm bài chính – Chữ chạy MAX7219

**Thư mục:** `Lab16_max7219_matrix_scroll/`

Chương trình hiển thị chuỗi mặc định `DLU - IoT Lab ESP32-S3`; nút **FX** đổi hiệu ứng, còn Serial Monitor cho phép nhập chữ mới. Sau khi thống nhất kiểu bố trí `FC16`, chữ hiển thị đúng chiều và các hiệu ứng đã chạy trên Wokwi. Terminal ghi nhận các hiệu ứng như `SCROLL_UP`, `OPENING_CURSOR`, `WIPE`, `FADE` và `GROW_UP`.

- **Ảnh 1:** Ma trận LED hoạt động và hiển thị chữ chạy.

  ![Bài chính – chữ chạy trên bốn module MAX7219](img/KQ1.png)

- **Ảnh 2:** Chương trình chuyển hiệu ứng, tên hiệu ứng được ghi trên Terminal.

  ![Bài chính – hiệu ứng LED Matrix](img/KQ2.png)

- **Ảnh 3:** Nhập `Hello` qua Terminal, chương trình xác nhận `Noi dung moi: Hello` và ma trận hiển thị nội dung mới.

  ![Bài chính – thay đổi chữ Hello qua Serial](img/KQ3.png)

## 7. Bài tập mở rộng

### 7.1. Mở rộng 1 – Hiển thị nhiệt độ DHT22

**Thư mục:** `Lab16_BaiTapMoRong1/`

Cảm biến DHT22 được đọc định kỳ khoảng **2,5 giây/lần**. Nhiệt độ được đưa vào chuỗi `Nhiet do: x.x C` để cuộn trên LED Matrix; nút FX thay đổi hiệu ứng.

**Điều chỉnh trong quá trình thực hiện:** Ban đầu Wokwi báo `DHT22 loi: TIMEOUT`. Sau khi chỉnh chân DATA từ GPIO14 sang **GPIO15** ở cả `main.cpp` và `diagram.json`, cảm biến đọc được dữ liệu. Tiếp theo, chương trình chỉ khởi động lại hoạt ảnh khi chuỗi nhiệt độ thay đổi, tránh chữ bị ngắt liên tục trước khi chạy hết.

Khi kiểm thử, Terminal hiển thị **24,0°C** ở trạng thái ban đầu và cập nhật thành **35,0°C** sau khi thay đổi nhiệt độ DHT22 trên Wokwi.

- **Ảnh 1:** DHT22 trả về nhiệt độ 24,0°C, ma trận hiển thị nội dung nhiệt độ.

  ![Mở rộng 1 – nhiệt độ DHT22 24 độ C](img/KQ_BTMR1_1.png)

- **Ảnh 2:** Nhiệt độ được thay đổi lên 35,0°C; Terminal xác nhận cập nhật giá trị mới.

  ![Mở rộng 1 – cập nhật nhiệt độ DHT22 lên 35 độ C](img/KQ_BTMR1_2.png)

### 7.2. Mở rộng 2 – Hai vùng đồng hồ và chữ chạy

**Thư mục:** `Lab16_BaiTapMoRong2/`

Chương trình cấu hình **hai vùng**, mỗi vùng hai module MAX7219: vùng bên trái dành cho đồng hồ `HH:MM` (font số 3×5), vùng bên phải dành cho chữ chạy `DLU - IoT Lab`. Có thể gửi `TIME HH:MM` qua Serial để đặt giờ, hoặc dùng nút **FX** đổi tốc độ cuộn chữ giữa **60 ms, 40 ms và 25 ms**.

Đồng hồ sử dụng `millis()` để tăng thời gian kể từ mốc đặt, **không sử dụng RTC hoặc thời gian thực**.

Trong thử nghiệm, Wokwi chạy được ma trận; Terminal ghi nhận `Gio da cai: 08:30` sau khi nhập `TIME 08:30`, và `Toc do chu chay: 40 ms` sau thao tác FX. Ảnh tĩnh chưa thể hiện đủ rõ cả hai vùng hoạt động đồng thời, do đó phần này được ghi nhận là **đã xác nhận lệnh đặt giờ và điều chỉnh tốc độ**, chưa có minh chứng hình ảnh kết luận trọn vẹn việc hai vùng luôn độc lập.

- **Ảnh 1:** Khởi chạy chức năng chia hai vùng, Terminal giới thiệu lệnh `TIME HH:MM` và nguyên lý đồng hồ mô phỏng.

  ![Mở rộng 2 – khởi chạy chế độ hai vùng](img/KQ_BTMR2_1.png)

- **Ảnh 2:** Nhập `TIME 08:30` và nhấn FX; Terminal báo đã đặt giờ và đổi tốc độ chữ chạy thành 40 ms.

  ![Mở rộng 2 – kiểm tra lệnh đặt giờ và đổi tốc độ FX](img/KQ_BTMR2_2.png)

### 7.3. Mở rộng 3 – Hiệu ứng Pac-Man

**Thư mục:** `Lab16_BaiTapMoRong3/`

Tự tạo sprite Pac-Man gồm **4 khung hình 8×8**, mô phỏng miệng đóng/mở bằng `PA_SPRITE`. Bài này còn có các hiệu ứng `SCROLL LEFT` và `WIPE`, chuyển đổi bằng nút **FX**; Serial có thể nhận nội dung chữ mới.

Thử nghiệm Wokwi cho thấy hình Pac-Man xuất hiện trên ma trận; Terminal ghi nhận lần lượt `Hieu ung: SCROLL LEFT`, `Hieu ung: WIPE`, `Hieu ung: PAC-MAN SPRITE`. Nhập `HELLO` cũng được xác nhận bằng `Chu moi: HELLO`, nhưng ảnh tại thời điểm này vẫn đang ở chế độ Pac-Man nên không dùng làm bằng chứng rằng chữ HELLO đã hiện trên LED. **Chức năng trọng tâm đã kiểm thử là sprite Pac-Man và chuyển hiệu ứng bằng FX.**

- **Ảnh 1:** Sprite Pac-Man hiển thị trên LED Matrix.

  ![Mở rộng 3 – hiển thị Pac-Man](img/KQ_BTMR3_1.png)

- **Ảnh 2:** Chuyển các hiệu ứng bằng nút FX và trở về `PAC-MAN SPRITE`.

  ![Mở rộng 3 – đổi hiệu ứng bằng FX](img/KQ_BTMR3_2.png)

- **Ảnh 3 (bổ sung):** Terminal xác nhận đã nhận chuỗi `HELLO` từ Serial trong khi đang hiển thị Pac-Man.

  ![Mở rộng 3 – nhận HELLO qua Serial](img/KQ_BTMR3_3.png)

## 8. Tổng kết

LAB 16 đã chạy và kiểm tra trên Wokwi với **bài chính cùng ba bài tập mở rộng**. Các chức năng được xác nhận bằng kết quả thực nghiệm gồm chữ chạy và đổi nội dung, thay đổi hiệu ứng bằng FX, đọc/cập nhật nhiệt độ DHT22, nhận lệnh đặt giờ và điều chỉnh tốc độ, cùng hiển thị sprite Pac-Man. Riêng tính độc lập của hai vùng đồng hồ/chữ chạy cần thêm minh chứng động hoặc ảnh rõ hơn nếu yêu cầu đánh giá chi tiết.

Các hình minh chứng được đặt trong thư mục `img/` với **10 file PNG** tương ứng các mục trên. File README tham chiếu trực tiếp đến các tên ảnh đã cung cấp, không đổi tên ảnh hoặc thêm hình minh chứng giả.
