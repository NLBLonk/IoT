# Lab 27 – MQ-2: Báo rò rỉ khí gas

**Sinh viên:** Nguyễn Lê Bảo Long · **MSSV:** 2312678 · **Lớp:** CTK47MMT  
**Thiết bị:** ESP32-S3-DevKitC-1 · **Môi trường:** VS Code, PlatformIO và Wokwi

## 1. Mục tiêu

- Đọc giá trị analog (ADC) của cảm biến MQ-2, hiệu chuẩn mức nền và nhận biết ba mức **AN TOAN**, **CHU Y**, **NGUY HIEM**.
- Hiển thị dữ liệu và trạng thái trên LCD1602 I2C; điều khiển relay (mô phỏng quạt), LED đỏ và buzzer theo mức cảnh báo.
- Hoàn thành ba bài tập mở rộng: **ước lượng LPG (ppm) bằng công thức log-log**, **gửi cảnh báo MQTT**, **thêm nút tắt còi nhưng vẫn giữ quạt chạy**.

## 2. Linh kiện và sơ đồ nối chân

| Linh kiện | Chân linh kiện | Kết nối ESP32-S3 |
|---|---|---|
| MQ-2 | AOUT / DOUT | GPIO2 (ADC1) / GPIO15 |
| LCD1602 I2C (`0x27`) | SDA / SCL | GPIO41 / GPIO40 |
| LED đỏ | Anode qua điện trở 220 Ω / Cathode | GPIO17 / GND |
| Buzzer | (+) / (−) | GPIO18 / GND |
| Module relay (quạt mô phỏng bằng LED vàng) | IN | GPIO39 |
| Nút nhấn **TAT COI** (chỉ mở rộng 3) | Chân nút / chân còn lại | GPIO4 / GND (`INPUT_PULLUP`) |

Nguồn và dây kết nối của mô hình được thiết lập trong `diagram.json`. Relay/LED vàng chỉ dùng để **mô phỏng hoạt động của quạt**; không sử dụng mô hình này để vận hành thiết bị điện tại nơi có khí dễ cháy. Trên phần cứng thật, MQ-2 thường dùng bộ gia nhiệt 5 V và tín hiệu AOUT cần được giới hạn an toàn ở mức **không quá 3,3 V** trước khi đưa vào GPIO ESP32-S3.

## 3. Thư viện và môi trường

- Board PlatformIO: `esp32-s3-devkitc-1`; framework: Arduino; Serial Monitor: **115200 baud**.
- `marcoschwartz/LiquidCrystal_I2C@^1.1.4` – điều khiển màn hình LCD (cả bốn project).
- `knolleary/PubSubClient@^2.8` – giao tiếp MQTT (mở rộng 2).
- Wi-Fi mô phỏng: `Wokwi-GUEST` (mở rộng 2).

Các bài được thực hiện độc lập theo cấu trúc:

```text
2312678_NLBLong_Lab27/
├── README.md
├── img/
│   ├── KQ1.png, KQ2.png, KQ3.png
│   ├── KQ_BTMR1_1.png ... KQ_BTMR1_3.png
│   ├── KQ_BTMR2_1.png ... KQ_BTMR2_3.png
│   └── KQ_BTMR3_1.png ... KQ_BTMR3_4.png
├── Lab27_mq2_gas_alarm/
├── Lab27_BaiTapMoRong1/
├── Lab27_BaiTapMoRong2/
└── Lab27_BaiTapMoRong3/
```

## 4. Cách chạy mô phỏng

1. Mở **riêng từng project** trong VS Code, tại thư mục chứa `platformio.ini`.
2. Chạy **PlatformIO: Build**; sau đó nhấn `F1` → **Wokwi: Start Simulator**.
3. Giữ mức khí MQ-2 mặc định khoảng **400 ppm trong 3 giây mô phỏng đầu tiên** để chương trình hiệu chuẩn ADC nền.
4. Nhấn vào cảm biến MQ-2, tăng/giảm giá trị khí và quan sát LCD, Terminal, LED, buzzer, relay. Với mở rộng 3, thử thêm nút **TAT COI**.
5. Khi đổi sang project khác, dừng phiên Wokwi cũ rồi mở project cần kiểm tra.

## 5. Kiến thức chính

**Hiệu chuẩn và phân mức:** Chương trình lấy ADC nền khi khí ở mức ban đầu rồi tính:

\[
\text{ratio}=\frac{ADC_{\text{hiện tại}}}{ADC_{\text{nền}}}
\]

Trong bản mã nguồn **đã điều chỉnh để chạy Wokwi** của bài chính, mở rộng 2 và mở rộng 3, các mức được xác định như sau:

| Tỉ lệ `ratio` | Trạng thái | Hoạt động |
|---|---|---|
| `< 1.03` | `AN TOAN` | Quạt OFF, còi OFF, LED cảnh báo OFF |
| `1.03 ≤ ratio < 1.08` | `CHU Y` | Quạt ON, còi OFF |
| `≥ 1.08` | `NGUY HIEM` | Quạt ON, LED cảnh báo nhấp nháy, buzzer hoạt động |

Các ngưỡng này **chỉ phục vụ kiểm thử mô phỏng**, đã thay cho ngưỡng `1.3` và `2.0` của code ban đầu vì ADC nền trên Wokwi khoảng `3628`, làm hai ngưỡng cũ không đạt được. Phần buzzer cũng đã được điều chỉnh sang điều khiển LEDC phù hợp để tránh lỗi `LEDC is not initialized`.

## 6. Bài chính – Báo rò rỉ khí gas

**Project:** `Lab27_mq2_gas_alarm`.

Khởi động chương trình, LCD hiển thị trạng thái sau khi hiệu chuẩn. Khi tăng mức khí, hệ thống chuyển từ **AN TOAN** sang **CHU Y** và **NGUY HIEM**, đồng thời điều khiển relay, LED, buzzer tương ứng.

| Trường hợp | Dữ liệu trên Wokwi/Terminal | Kết quả |
|---|---|---|
| AN TOAN | ADC ≈ 3628; `ratio ≈ 1.00`; `level:0` | Không cảnh báo |
| CHU Y | ADC ≈ 3745; `ratio ≈ 1.03`; `level:1` | Bật quạt/relay |
| NGUY HIEM | ADC ≈ 3964; `ratio ≈ 1.09`; `level:2` | Quạt tiếp tục chạy, LED nhấp nháy, buzzer được kích hoạt |

**Ảnh minh chứng:**

![Bài chính – Trạng thái an toàn](img/KQ1.png)

*Hình 1. MQ-2 ở mức nền, LCD và Terminal hiển thị `AN TOAN`.*

![Bài chính – Trạng thái chú ý](img/KQ2.png)

*Hình 2. Giá trị ADC tăng, hệ thống chuyển sang `CHU Y`.*

![Bài chính – Trạng thái nguy hiểm](img/KQ3.png)

*Hình 3. Hệ thống ở mức `NGUY HIEM`, kích hoạt cảnh báo.*

## 7. Bài tập mở rộng

### 7.1. Mở rộng 1 – Ước lượng nồng độ LPG bằng đường cong log-log

**Project:** `Lab27_BaiTapMoRong1`.

Chương trình chuyển số đọc ADC thành giá trị điện trở cảm biến `Rs`, lấy hệ số `Rs/R0` và ước lượng nồng độ LPG bằng công thức:

\[
\mathrm{LPG\ (ppm)}\approx 574.25\left(\frac{R_s}{R_0}\right)^{-2.222}
\]

Trong bài thực hành, `R0` được **chuẩn hóa dựa trên mốc 400 ppm giả định trong Wokwi**, không phải hiệu chuẩn bằng khí chuẩn. Mức cảnh báo của bài này được đặt theo LPG ước lượng: **dưới 700 ppm (AN TOAN)**, **700 đến dưới 1200 ppm (CHU Y)**, **từ 1200 ppm (NGUY HIEM)**.

| Trạng thái | ADC | LPG ước tính | Kết quả quan sát |
|---|---:|---:|---|
| AN TOAN | 3628 | ≈ 400 ppm | Hiển thị bình thường |
| CHU Y | 3739 | ≈ 782 ppm | Chuyển sang mức chú ý |
| NGUY HIEM | 3853 | ≈ 1970 ppm | Bật cảnh báo nguy hiểm |

![Mở rộng 1 – LPG khoảng 400 ppm](img/KQ_BTMR1_1.png)

*Hình 4. Hiệu chuẩn tại mốc LPG khoảng 400 ppm – `AN TOAN`.*

![Mở rộng 1 – LPG khoảng 782 ppm](img/KQ_BTMR1_2.png)

*Hình 5. LPG tăng đến khoảng 782 ppm – `CHU Y`.*

![Mở rộng 1 – LPG khoảng 1970 ppm](img/KQ_BTMR1_3.png)

*Hình 6. LPG tăng đến khoảng 1970 ppm – `NGUY HIEM`.*

### 7.2. Mở rộng 2 – Gửi cảnh báo qua MQTT

**Project:** `Lab27_BaiTapMoRong2`.

ESP32-S3 kết nối Wi-Fi `Wokwi-GUEST`, sau đó kết nối broker MQTT thử nghiệm và gửi bản tin JSON khi trạng thái thay đổi (đồng thời gửi định kỳ khoảng 10 giây khi kết nối ổn định).

| Cấu hình | Giá trị |
|---|---|
| Broker MQTT | `broker.hivemq.com` |
| Port | `1883` |
| Topic | `dlu/iot/lab27/2312678/gas/alert` |
| Thư viện | `PubSubClient` |
| Dữ liệu JSON | `level`, `adc`, `ratio`, `fan` |

Ví dụ payload khi chuyển sang mức chú ý:

```json
{"level":"CHU Y","adc":3745,"ratio":1.03,"fan":true}
```

**Kết quả thực nghiệm:** Terminal hiển thị `WiFi=OK MQTT=OK`, có dòng `MQTT publish` cho cả ba trạng thái. Bài đã kiểm chứng **phía ESP32 kết nối và gọi publish thành công**; chưa có ảnh xác nhận subscriber bên ngoài nhận bản tin. Broker công khai chỉ dùng cho học tập, không gửi thông tin bí mật.

| Trạng thái gửi | ADC | Giá trị trường `level` |
|---|---:|---|
| AN TOAN | 3628 | `"AN TOAN"` |
| CHU Y | 3745 | `"CHU Y"` |
| NGUY HIEM | 3926 | `"NGUY HIEM"` |

![Mở rộng 2 – Publish MQTT an toàn](img/KQ_BTMR2_1.png)

*Hình 7. ESP32 kết nối Wi-Fi/MQTT và gửi trạng thái `AN TOAN`.*

![Mở rộng 2 – Publish MQTT chú ý](img/KQ_BTMR2_2.png)

*Hình 8. Dòng `DOI MUC` và MQTT publish với `level: CHU Y`, `fan: true`.*

![Mở rộng 2 – Publish MQTT nguy hiểm](img/KQ_BTMR2_3.png)

*Hình 9. MQTT publish với `level: NGUY HIEM`; LED và buzzer cảnh báo.*

### 7.3. Mở rộng 3 – Nút tắt còi, giữ quạt tiếp tục hoạt động

**Project:** `Lab27_BaiTapMoRong3`.

Thêm nút nhấn `TAT COI` tại GPIO4, sử dụng `INPUT_PULLUP` và chống dội khoảng **50 ms**. Khi nồng độ khí đạt mức `NGUY HIEM`, nút cho phép **tắt còi nhưng vẫn giữ relay/quạt ON và duy trì cảnh báo trên LCD/LED**. Sau khi trạng thái khí giảm khỏi mức nguy hiểm, chức năng tắt còi được đặt lại để đợt cảnh báo nguy hiểm sau có thể kêu trở lại.

| Tình huống | LCD/Terminal | Quạt | Còi |
|---|---|---|---|
| AN TOAN | `AN TOAN` | OFF | OFF |
| CHU Y | `CHU Y` | ON | OFF |
| NGUY HIEM, chưa nhấn nút | `NGUY HIEM` | ON | ON |
| NGUY HIEM, đã nhấn `TAT COI` | `QUAT:ON COI:OFF` | **ON** | **OFF** |

Ở tình huống cuối, Terminal ghi nhận `DA TAT COI - QUAT VAN CHAY`, sau đó tiếp tục hiển thị mức nguy hiểm với `QUAT=ON | COI=OFF`. Đây là kết quả trọng tâm của bài tập mở rộng 3.

![Mở rộng 3 – An toàn](img/KQ_BTMR3_1.png)

*Hình 10. Trạng thái `AN TOAN`, quạt và còi đều tắt.*

![Mở rộng 3 – Chú ý](img/KQ_BTMR3_2.png)

*Hình 11. Trạng thái `CHU Y`, quạt bật còn còi tắt.*

![Mở rộng 3 – Nguy hiểm](img/KQ_BTMR3_3.png)

*Hình 12. Trạng thái `NGUY HIEM` trước khi nhấn nút, quạt và còi đều hoạt động.*

![Mở rộng 3 – Đã tắt còi, quạt vẫn chạy](img/KQ_BTMR3_4.png)

*Hình 13. Sau khi nhấn `TAT COI`, Terminal xác nhận còi tắt nhưng quạt vẫn hoạt động.*
