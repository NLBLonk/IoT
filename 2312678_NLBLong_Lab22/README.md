# LAB 22 – HC-SR04: Cảm biến lùi xe

**Sinh viên:** Nguyễn Lê Bảo Long  
**MSSV:** 2312678  
**Lớp:** CTK47MMT  
**Môi trường:** ESP32-S3 DevKitC-1 · Visual Studio Code · PlatformIO · Wokwi

## 1. Mục tiêu

Sử dụng cảm biến siêu âm **HC-SR04** đo khoảng cách tới vật cản bằng thời gian phản hồi xung `ECHO`, hiển thị lên LCD1602 I2C và điều khiển LED, buzzer cảnh báo theo khoảng cách. Vật càng gần, tiếng bíp càng nhanh; khi khoảng cách dưới 10 cm, hệ thống cảnh báo liên tục.

Ba bài tập mở rộng gồm **lọc trung vị 5 mẫu đo**, **bù vận tốc âm thanh theo nhiệt độ DHT22** và **đo mức đầy của bồn nước theo phần trăm**.

## 2. Linh kiện và sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| HC-SR04 | TRIG / ECHO | GPIO13 / GPIO14 |
| LCD1602 I2C (0x27) | SDA / SCL | GPIO41 / GPIO40 |
| Buzzer | (+) / (-) | GPIO18 / GND |
| LED đỏ | Anode qua điện trở 220 Ω / Cathode | GPIO17 / GND |
| DHT22 (chỉ bài mở rộng 2) | DATA | GPIO15 |

Nguồn của các linh kiện được thiết lập trong `diagram.json` phục vụ mô phỏng Wokwi. **Khi dùng phần cứng thực:** GPIO ESP32-S3 chỉ chịu mức logic 3,3 V; chân ECHO của nhiều phiên bản HC-SR04 hoạt động ở 5 V, cần mạch chia áp/chuyển mức phù hợp. Mô hình chỉ phục vụ học tập, không dùng trực tiếp làm thiết bị an toàn lùi xe hoặc kiểm soát tràn nước.

## 3. Thư viện và cấu trúc bài nộp

Các thư viện được khai báo trong `platformio.ini`:

- `marcoschwartz/LiquidCrystal_I2C@^1.1.4` – LCD1602 I2C.
- `beegee-tokyo/DHT sensor library for ESPx@^1.19` – DHTesp cho **bài mở rộng 2**.

```text
2312678_NLBLong_Lab22/
├── Lab22_hcsr04_parking/         # Bài chính
│   ├── src/main.cpp
│   ├── src/lab22_common.h
│   ├── diagram.json
│   ├── platformio.ini
│   ├── wokwi.toml
│   └── tai_lieu_goc/             # Bản code gốc của thầy để đối chiếu
├── Lab22_BaiTapMoRong1/          # Lọc trung vị 5 lần đo
├── Lab22_BaiTapMoRong2/          # Bù nhiệt độ DHT22
├── Lab22_BaiTapMoRong3/          # Đo mức nước bồn
├── img/                           # 12 ảnh kết quả Wokwi
└── README.md
```

Mỗi project chạy độc lập, có `src/main.cpp`, `src/lab22_common.h`, `diagram.json`, `platformio.ini` và `wokwi.toml`. Bài chính đã được sửa phần điều khiển buzzer từ `tone()/noTone()` sang LEDC để khắc phục lỗi **`LEDC is not initialized`** trong Wokwi; file gốc được lưu riêng để đối chiếu. Bài mở rộng 2 sử dụng DHTesp với DATA ở GPIO15 để đọc nhiệt độ thành công trong mô phỏng.

## 4. Cách chạy trên VS Code và Wokwi

1. Giải nén thư mục `2312678_NLBLong_Lab22`.
2. Trong VS Code chọn **File → Open Folder**, mở **một** trong bốn thư mục project.
3. Chạy **PlatformIO: Build** để biên dịch.
4. Nhấn **F1 → Wokwi: Start Simulator**, mở tab **Wokwi Terminal** (Serial ở **115200 baud**).
5. Nhấn vào cảm biến **HC-SR04** và kéo thanh `Distance` để thay đổi khoảng cách. Với bài mở rộng 2, nhấn vào **DHT22** để chỉnh `Temperature`.
6. Quan sát LCD, LED, buzzer và log Serial; dừng mô phỏng trước khi chuyển project khác.

Ảnh minh chứng nằm trong thư mục `img/` ở cấp cao nhất; các liên kết ảnh bên dưới là đường dẫn tương đối nên có thể xem trực tiếp bằng Markdown Preview của VS Code hoặc trên GitHub.

## 5. Kiến thức chính

Cảm biến HC-SR04 phát xung siêu âm khi chân TRIG được kích 10 µs. ESP32-S3 dùng `pulseIn(ECHO, HIGH, 30000UL)` để đo thời gian sóng truyền tới vật cản và phản xạ về. Khi không nhận được ECHO trong thời gian chờ, `pulseIn` trả về 0 và chương trình xử lý là **ngoài tầm đo**.

**Khoảng cách:**

\[
d\,(\mathrm{cm})=\frac{t\,(\mu s)\times 0.0343}{2}
\]

Trong đó tốc độ âm thanh xấp xỉ 343 m/s ở điều kiện thường. Các trạng thái cảnh báo được điều khiển qua LED và buzzer PWM/LEDC; bài mở rộng 1 dùng trung vị để giảm tác động của các mẫu nhiễu bất thường, bài mở rộng 2 dùng nhiệt độ để thay đổi vận tốc âm thanh.

## 6. Bài chính – Cảm biến lùi xe

**Thư mục:** `Lab22_hcsr04_parking`

Chương trình đo khoảng cách, hiển thị `Cach: ... cm` và thanh khoảng cách 16 ô trên LCD. Khi vật cản ở xa 100 cm trở lên, còi tắt; trong khoảng 10–100 cm, còi bíp ngắt quãng và LED nhấp nháy; dưới 10 cm, còi kêu liên tục, LED sáng.

| Minh chứng | Kết quả trên Wokwi / Terminal | Đánh giá |
|---|---|---|
| `KQ1.png` | **121,1 cm**, `Coi: TAT` | Không cảnh báo – đúng |
| `KQ2.png` | **51,5 cm**, `Coi: NGAT QUANG` | Cảnh báo ngắt quãng – đúng |
| `KQ3.png` | **9,1 cm**, `Coi: LIEN TUC` | Cảnh báo liên tục – đúng |

**Ảnh 1 – Khoảng cách xa, còi tắt**

![Bài chính: 121,1 cm – còi tắt](img/KQ1.png)

**Ảnh 2 – Khoảng cách trung bình, còi ngắt quãng**

![Bài chính: 51,5 cm – còi ngắt quãng](img/KQ2.png)

**Ảnh 3 – Vật cản gần, còi liên tục**

![Bài chính: 9,1 cm – còi liên tục](img/KQ3.png)

## 7. Bài tập mở rộng

### 7.1. Mở rộng 1 – Lọc trung vị (Median) 5 lần đo

**Thư mục:** `Lab22_BaiTapMoRong1`

Hệ thống lấy **5 mẫu khoảng cách**, sắp xếp các mẫu hợp lệ rồi chọn giá trị trung vị; cần ít nhất 3 mẫu hợp lệ để tính. So với việc dùng ngay một mẫu đơn lẻ, trung vị giúp hạn chế ảnh hưởng của những giá trị đo sai đột biến. LCD hiển thị `M5: ... cm`, Terminal hiển thị `Median5` và mẫu cuối để so sánh.

| Minh chứng | Kết quả | Đánh giá |
|---|---|---|
| `KQ_BTMR1_1.png` | **Median5 = 121,0 cm** | Khoảng cách xa – đạt |
| `KQ_BTMR1_2.png` | **Median5 ≈ 50,4–50,5 cm** | Thay đổi khoảng cách – đạt |
| `KQ_BTMR1_3.png` | **Median5 = 9,1 cm** | Khoảng cách gần – đạt |

**Ảnh 4 – Trung vị ở khoảng cách xa**

![Mở rộng 1: Median5 121,0 cm](img/KQ_BTMR1_1.png)

**Ảnh 5 – Trung vị ở khoảng cách trung bình**

![Mở rộng 1: Median5 khoảng 50,5 cm](img/KQ_BTMR1_2.png)

**Ảnh 6 – Trung vị khi vật cản gần**

![Mở rộng 1: Median5 9,1 cm](img/KQ_BTMR1_3.png)

### 7.2. Mở rộng 2 – Bù nhiệt độ bằng DHT22

**Thư mục:** `Lab22_BaiTapMoRong2`

DHT22 đọc nhiệt độ trên GPIO15 khoảng mỗi **2,2 giây**. Chương trình cập nhật vận tốc âm thanh theo nhiệt độ:

\[
v=331.4+0.6T\quad(\mathrm{m/s})
\]

\[
d\,(\mathrm{cm})=\frac{t\,(\mu s)\times v\,(\mathrm{m/s})}{20000}
\]

Trong đó `T` là nhiệt độ (°C). LCD hiển thị `Cach`, `T` và `v`; Terminal in thêm độ rộng xung `ECHO`. Khi mô phỏng, một lần đọc lỗi sẽ dùng giá trị hợp lệ gần nhất, nhưng ảnh minh chứng được chụp khi **`DHT22 OK`** đã xuất hiện.

Để đối chiếu ảnh hưởng của nhiệt độ, giữ nguyên khoảng cách HC-SR04 trong Wokwi và thay đổi nhiệt độ DHT22:

| Minh chứng | Nhiệt độ DHT22 | Vận tốc âm thanh | Khoảng cách tính được |
|---|---:|---:|---:|
| `KQ_BTMR2_1.png` | **25,0°C** | **346,4 m/s** | **122,2 cm** |
| `KQ_BTMR2_2.png` | **10,1°C** | **337,5 m/s** | **119,1 cm** |
| `KQ_BTMR2_3.png` | **40,1°C** | **355,5 m/s** | **125,4 cm** |

Các số liệu cho thấy nhiệt độ đã được đọc và đưa vào công thức bù vận tốc âm thanh; kết quả khoảng cách thay đổi tương ứng trong mô phỏng.

**Ảnh 7 – Nhiệt độ 25°C**

![Mở rộng 2: T 25,0°C, v 346,4 m/s](img/KQ_BTMR2_1.png)

**Ảnh 8 – Nhiệt độ khoảng 10°C**

![Mở rộng 2: T 10,1°C, v 337,5 m/s](img/KQ_BTMR2_2.png)

**Ảnh 9 – Nhiệt độ khoảng 40°C**

![Mở rộng 2: T 40,1°C, v 355,5 m/s](img/KQ_BTMR2_3.png)

### 7.3. Mở rộng 3 – Đo mực nước bồn và hiển thị phần trăm đầy

**Thư mục:** `Lab22_BaiTapMoRong3`

Giả định cảm biến HC-SR04 lắp trên đỉnh bồn, hướng xuống mặt nước. Bồn có **chiều cao 120 cm**. Khoảng cách từ cảm biến đến mặt nước càng nhỏ thì bồn càng đầy.

\[
\text{Độ đầy (\%)}=\operatorname{clamp}\left(\frac{120-d}{120}\times 100,\;0,\;100\right)
\]

Trong đó `d` là khoảng cách đo được (cm). Chương trình giới hạn kết quả trong khoảng 0–100%, hiển thị phần trăm và thanh 16 ô trên LCD. Từ **90% đến dưới 98%**, còi/LED cảnh báo ngắt quãng; **từ 98% trở lên**, cảnh báo liên tục.

| Minh chứng | Khoảng cách đo được | Mức đầy hiển thị | Đánh giá |
|---|---:|---:|---|
| `KQ_BTMR3_1.png` | **121,0 cm** | **0,0%** | Bồn cạn; giá trị được giới hạn về 0% |
| `KQ_BTMR3_2.png` | **62,6 cm** | **47,9%** | Bồn gần một nửa; không cảnh báo |
| `KQ_BTMR3_3.png` | **2,1 cm** | **98,3%** | Bồn gần đầy; còi/LED cảnh báo liên tục |

**Ảnh 10 – Bồn cạn, 0,0%**

![Mở rộng 3: bồn cạn 0,0%](img/KQ_BTMR3_1.png)

**Ảnh 11 – Bồn đầy 47,9%**

![Mở rộng 3: bồn đầy 47,9%](img/KQ_BTMR3_2.png)

**Ảnh 12 – Bồn gần đầy 98,3%, kích hoạt cảnh báo**

![Mở rộng 3: bồn đầy 98,3%, cảnh báo liên tục](img/KQ_BTMR3_3.png)
