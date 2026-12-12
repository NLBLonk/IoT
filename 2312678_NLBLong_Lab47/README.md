# LAB 47 – MQTT + Server Python (SQLite, luật tự động)

*Phần 4 – Web, WebSocket, MQTT* · **ESP32-S3-DevKitC-1** · **PlatformIO + Wokwi + Python**

## Mục tiêu

- Xây dựng hệ thống IoT theo mô hình **ESP32-S3 → MQTT Broker → Python Server → cơ sở dữ liệu**, có khả năng gửi lệnh điều khiển ngược từ server về ESP32.
- Thu thập nhiệt độ, độ ẩm từ DHT22 và giá trị ADC cảm biến khí MQ-2; gửi dữ liệu định kỳ bằng MQTT.
- Lưu lịch sử đo với **SQLite**, xử lý luật cảnh báo ở phía server và điều khiển LCD, LED đỏ, buzzer.
- Thực hiện ba bài tập mở rộng: **InfluxDB + Grafana**, **nhiều ESP32 cùng gửi MQTT** và **gửi cảnh báo qua Telegram Bot API**.

## Linh kiện & sơ đồ nối chân

| Linh kiện | Chân linh kiện | Nối tới ESP32-S3 |
|---|---|---|
| LCD1602 I2C (`0x27`) | SDA / SCL | GPIO41 / GPIO40 |
| Cảm biến DHT22 | DATA | GPIO14 |
| Cảm biến khí MQ-2 | AOUT | GPIO2 (ADC1) |
| LED đỏ (`led1`) | Anode qua điện trở 220 Ω | GPIO17 |
| Buzzer | `+` / `-` | GPIO18 / GND |

**Nguồn:** Các linh kiện sử dụng VCC → 3V3 và GND → GND theo `diagram.json`. Bài mở rộng 2 chạy hai project ESP32 độc lập, mỗi project có sơ đồ kết nối tương tự.

## Thư viện

**Thư viện ESP32** được khai báo trong `platformio.ini`:

- `marcoschwartz/LiquidCrystal_I2C@^1.1.4`: hiển thị thông tin lên LCD1602.
- `adafruit/DHT sensor library@^1.4.6`: đọc cảm biến DHT22.
- `adafruit/Adafruit Unified Sensor@^1.1.15`: thư viện phụ trợ cho cảm biến.
- `bblanchon/ArduinoJson@^7.2.1`: đóng gói và giải mã dữ liệu JSON.
- `knolleary/PubSubClient@^2.8`: kết nối, gửi và nhận MQTT.

**Phía máy tính:** Python 3, `paho-mqtt`, `matplotlib` và `sqlite3` (có sẵn trong Python). Bài mở rộng 1 bổ sung `influxdb-client`, Docker Desktop, InfluxDB 2 và Grafana. Bài mở rộng 3 sử dụng thư viện chuẩn `urllib` để gửi Telegram và `certifi` để xử lý chứng chỉ HTTPS trên máy thử nghiệm.

## Cách chạy

### 1. Cấu trúc bài nộp

```text
2312678_NLBLong_Lab47/
├── Lab47_mqtt_python_server_rules/   # Bài chính: MQTT + SQLite
├── Lab47_BaiTapMoRong1/              # InfluxDB + Grafana
├── Lab47_BaiTapMoRong2/              # 2 ESP32; có device_2/
├── Lab47_BaiTapMoRong3/              # Telegram Bot API
├── img/                               # 14 ảnh minh chứng
└── README.md
```

Mỗi project có `src/main.cpp`, `platformio.ini`, `diagram.json`, `wokwi.toml` và thư mục `python/` chứa chương trình server. Khi mở VS Code, phải mở đúng **thư mục project có `platformio.ini`**, không chỉ mở file `main.cpp`.

### 2. Chạy bài chính

1. Mở thư mục `Lab47_mqtt_python_server_rules` bằng VS Code. Trong `src/main.cpp`, đặt `STUDENT_ID` thành `2312678` (hoặc một ID riêng không trùng trên broker công cộng).
2. Mở Terminal tại thư mục project, cài môi trường Python và chạy server:

   ```bash
   python3 -m venv .venv
   source .venv/bin/activate
   python -m pip install -r python/requirements.txt
   python python/server_rules.py --id 2312678
   ```

3. Giữ Terminal server chạy. Trong VS Code, chọn **PlatformIO: Build**, sau đó nhấn **F1 → Wokwi: Start Simulator**.
4. Quan sát LCD, LED và Terminal; thử thay đổi nhiệt độ DHT22 hoặc thanh **GAS (PPM)** trên MQ-2. Sau khi có dữ liệu, có thể chạy `python python/plot.py` trong một Terminal khác để xem đồ thị lịch sử.

> `--id` của Python Server phải trùng với `STUDENT_ID` trong firmware. Không chạy hai server cùng điều khiển một ID, vì có thể gửi lệnh trùng nhau.

### 3. Thử nghiệm luật cảnh báo

- **Bình thường:** nhiệt độ không vượt 32°C **và** gas ADC không vượt 2500 → server gửi `buzzer = 0`, `led = 0`, LCD hiện `Binh thuong`.
- **Cảnh báo:** nhiệt độ **lớn hơn 32°C** hoặc gas ADC **lớn hơn 2500** → server gửi `buzzer = 1`, `led = 1`, LCD hiện `CANH BAO NONG`, `CANH BAO GAS` hoặc kết hợp cả hai.
- **Kết thúc cảnh báo:** đưa hai thông số về ngưỡng bình thường để server gửi lệnh tắt cảnh báo.

ESP32 gửi bản tin cảm biến khoảng **3 giây một lần theo thời gian mô phỏng**. Khi trạng thái cảnh báo không đổi, Python Server không gửi lặp lại lệnh điều khiển.

## Kiến thức chính

**MQTT** là giao thức giao tiếp theo mô hình *publish/subscribe*. ESP32 kết nối Wi-Fi `Wokwi-GUEST` và gửi dữ liệu qua broker thực hành `broker.hivemq.com:1883`. Trong chương trình:

- `dlu/iot/2312678/sensors`: ESP32 gửi JSON có `seq`, `temp`, `hum`, `gas`.
- `dlu/iot/2312678/status`: thông báo thiết bị `online` hoặc `offline`.
- `dlu/iot/2312678/cmd`: Python Server gửi lệnh JSON gồm `buzzer`, `led`, `msg` cho ESP32.

Ví dụ dữ liệu và lệnh:

```json
{"seq": 1, "temp": 28, "hum": 65, "gas": 3628}
```

```json
{"buzzer": 1, "led": 1, "msg": "CANH BAO GAS"}
```

Server dùng **SQLite** để ghi dữ liệu nhiệt độ, độ ẩm, gas và thời điểm đo. Luật cảnh báo được xử lý tại server, giúp tách phần thu thập dữ liệu và phần ra quyết định. Với bài mở rộng 2, ký tự `+` trong `dlu/iot/+/sensors` đại diện cho một cấp topic, cho phép nhận dữ liệu nhiều ID trong cùng một server.

**Lưu ý:** `gas` trong bài là **giá trị ADC mô phỏng**, không phải nồng độ khí thực tế tính theo ppm. Broker MQTT sử dụng công cộng và không mã hóa, chỉ dùng với dữ liệu thực hành, không gửi mật khẩu/token và không dùng mô hình này làm hệ thống bảo vệ an toàn thực tế.

## Thử nghiệm trên Wokwi

### Bài chính – `Lab47_mqtt_python_server_rules`

Chương trình đọc DHT22, MQ-2 và gửi bản tin MQTT định kỳ. Python Server ghi dữ liệu vào `sensors.db`, so sánh với các ngưỡng cảnh báo rồi gửi lệnh ngược về ESP32. LCD hiển thị trạng thái và số đo, LED đỏ thể hiện cảnh báo.

**Hình 1 – Trạng thái cảnh báo khí gas.** Gas đạt `3628 ADC`, server nhận dữ liệu, phát lệnh `CANH BAO GAS`; LCD thông báo và LED đỏ sáng.

![Bài chính: ESP32 và Python Server cảnh báo khí gas](img/KQ1.png)

**Hình 2 – Trở về bình thường.** Khi gas giảm xuống khoảng `2211 ADC`, Terminal ghi nhận lệnh `buzzer: 0`, `led: 0`; LCD chuyển sang `Binh thuong`.

![Bài chính: server tắt cảnh báo khi khí gas giảm](img/KQ2.png)

**Hình 3 – Kiểm thử thay đổi trạng thái.** Tiếp tục điều chỉnh cảm biến để quan sát khả năng cập nhật dữ liệu và cảnh báo trên Wokwi cùng Python Server.

![Bài chính: thử nghiệm các trạng thái trên Wokwi](img/KQ3.png)

**Hình 4 – Đồ thị lịch sử.** Chạy chương trình `plot.py` để xem đồ thị nhiệt độ, độ ẩm và gas từ dữ liệu đã lưu.

![Bài chính: đồ thị lịch sử nhiệt độ, độ ẩm và gas](img/KQ4.png)

## Bài tập mở rộng

### 1. Thay SQLite bằng InfluxDB + Grafana – `Lab47_BaiTapMoRong1`

**Yêu cầu:** Sử dụng InfluxDB để lưu dữ liệu theo chuỗi thời gian thay cho SQLite, đồng thời tạo dashboard Grafana hiển thị nhiệt độ, độ ẩm và gas. Cơ chế MQTT và luật cảnh báo gửi lệnh ngược về ESP32 vẫn được giữ lại.

**Thực hiện:**

1. Mở `Lab47_BaiTapMoRong1` trong VS Code, đặt `STUDENT_ID` phù hợp. Tạo `.env` từ `.env.example`, tự đặt mật khẩu/token riêng và **không đưa `.env` vào bài nộp**.
2. Mở Docker Desktop và chạy tại thư mục bài mở rộng 1:

   ```bash
   cp .env.example .env
   # Chỉnh mật khẩu/token trong .env trước khi chạy
   docker compose up -d
   ```

3. Mở InfluxDB tại `http://localhost:8086` và Grafana tại `http://localhost:3000`. Nạp biến môi trường và chạy Python Server:

   ```bash
   set -a; source .env; set +a
   python3 -m venv .venv
   source .venv/bin/activate
   python -m pip install -r python/requirements.txt
   python python/server_rules.py --id 2312678
   ```

4. Build và chạy Wokwi, thay đổi nhiệt độ, độ ẩm hoặc gas; kiểm tra dòng `InfluxDB <- ...` trong Terminal Python và ba biểu đồ trong Grafana.

**Kết quả:** Python Server nhận dữ liệu MQTT và ghi vào InfluxDB, dashboard hiển thị ba thông số theo thời gian. Khi cảm biến vượt ngưỡng, server vẫn phát lệnh điều khiển ESP32.

**Hình 5 – Lưu dữ liệu vào InfluxDB.** Terminal ghi nhận dữ liệu được gửi đến InfluxDB. Ở thời điểm chụp, LCD còn hiện `Cho server...`; ảnh này dùng để minh chứng **chiều gửi/lưu dữ liệu**, không phải chiều điều khiển ngược.

![Mở rộng 1: Python ghi dữ liệu vào InfluxDB](img/KQ_BTMR1_1.png)

**Hình 6 – Dashboard Grafana.** Biểu đồ nhiệt độ, độ ẩm và gas thay đổi theo dữ liệu cảm biến trên Wokwi.

![Mở rộng 1: Grafana hiển thị nhiệt độ, độ ẩm và gas](img/KQ_BTMR1_2.png)

**Hình 7 – Điều khiển ngược.** Python Server gửi lệnh cảnh báo và Wokwi cập nhật LCD, LED khi dữ liệu vượt ngưỡng.

![Mở rộng 1: Wokwi nhận lệnh cảnh báo từ server](img/KQ_BTMR1_3.png)

### 2. Nhiều ESP32 cùng gửi MQTT – `Lab47_BaiTapMoRong2`

**Yêu cầu:** Dùng hai ESP32-S3 có ID riêng cùng gửi dữ liệu đến một Python Server. Server subscribe `dlu/iot/+/sensors`, lưu dữ liệu với `device_id` và điều khiển độc lập theo từng ID.

**Thực hiện:**

1. Cấu hình ESP32 số 1 trong `Lab47_BaiTapMoRong2/src/main.cpp`: `STUDENT_ID = "2312678_01"`.
2. Cấu hình ESP32 số 2 trong `Lab47_BaiTapMoRong2/device_2/src/main.cpp`: `STUDENT_ID = "2312678_02"`.
3. Mở hai cửa sổ VS Code, mỗi cửa sổ mở đúng một thư mục project. Build và chạy hai Wokwi độc lập.
4. Chỉ chạy **một** Python Server ở thư mục `Lab47_BaiTapMoRong2`:

   ```bash
   python3 -m venv .venv
   source .venv/bin/activate
   python -m pip install -r python/requirements.txt
   python python/server_rules.py
   ```

5. Giữ gas của ESP32 số 1 ở mức cao, giảm gas của ESP32 số 2 về dưới `2500 ADC` và quan sát lệnh riêng trên Terminal. Bài này ghi dữ liệu vào SQLite `sensors_multi.db` với cột `device_id`.

**Kết quả:** Server nhận được hai ID cùng lúc; ESP32 số 1 vẫn hiển thị `CANH BAO GAS`, còn ESP32 số 2 nhận lệnh tắt cảnh báo và hiển thị `Binh thuong`.

**Hình 8 – Server nhận hai ID.** Terminal thể hiện luồng dữ liệu từ `2312678_01` và `2312678_02`, xác nhận wildcard MQTT hoạt động.

![Mở rộng 2: một server nhận dữ liệu từ hai ESP32](img/KQ_BTMR2_1.png)

**Hình 9 – ESP32 số 2 trở về bình thường.** Wokwi của `device_2` nhận `CMD` với `buzzer: 0`, `led: 0`, `msg: Binh thuong`.

![Mở rộng 2: ESP32 số 2 nhận lệnh tắt cảnh báo](img/KQ_BTMR2_2.png)

**Hình 10 – Cảnh báo độc lập.** ESP32 số 1 vẫn có gas khoảng `3628 ADC` và hiển thị `CANH BAO GAS`, dù cảm biến của ESP32 số 2 đã giảm về mức an toàn.

![Mở rộng 2: ESP32 số 1 tiếp tục cảnh báo độc lập](img/KQ_BTMR2_3.png)

### 3. Gửi cảnh báo qua Telegram Bot API – `Lab47_BaiTapMoRong3`

**Yêu cầu:** Bổ sung thông báo Telegram từ Python Server khi xuất hiện cảnh báo và khi các thông số trở lại bình thường. Telegram được xử lý phía server, không gửi token cho ESP32 hay đưa token lên MQTT công cộng.

**Thực hiện:**

1. Tạo bot bằng `@BotFather` trên Telegram, nhấn **Start** với bot và xác định Chat ID. Giữ **Bot Token** và **Chat ID** riêng tư.
2. Mở `Lab47_BaiTapMoRong3` trong VS Code; `STUDENT_ID` dùng trong lần thử là `2312678`. Trong Terminal của project, tạo môi trường Python, cài thư viện rồi nhập token dạng ẩn:

   ```bash
   python3 -m venv .venv
   source .venv/bin/activate
   python -m pip install -r python/requirements.txt
   read -rs TELEGRAM_BOT_TOKEN; echo
   export TELEGRAM_BOT_TOKEN
   read -r TELEGRAM_CHAT_ID
   export TELEGRAM_CHAT_ID
   ```

3. Với môi trường macOS đã thử nghiệm, HTTPS ban đầu gặp lỗi `CERTIFICATE_VERIFY_FAILED`. Khắc phục bằng chứng chỉ CA hợp lệ, **không tắt xác thực SSL**:

   ```bash
   python -m pip install --upgrade certifi
   export SSL_CERT_FILE="$(python -m certifi)"
   ```

4. Khởi động server, giữ Terminal đang chứa các biến môi trường và chạy Wokwi:

   ```bash
   python python/server_rules.py --id 2312678
   ```

5. Tăng gas ADC trên `2500` (hoặc nhiệt độ trên `32°C`) để thử thông báo cảnh báo; sau đó giảm gas xuống mức an toàn và giữ nhiệt độ dưới ngưỡng để kiểm tra thông báo kết thúc cảnh báo.

**Kết quả:** Python Server vẫn lưu SQLite và phát lệnh MQTT về ESP32, đồng thời gửi tin nhắn bằng Telegram Bot API. Trong lần thử, bot `DLU IoT Lab47 Alert` đã gửi đủ thông báo **cảnh báo khí gas** và **đã trở về bình thường**. Chương trình sử dụng hàng đợi gửi thông báo để tránh chặn xử lý MQTT và chỉ thông báo khi đổi trạng thái.

**Hình 11 – Phát hiện khí gas vượt ngưỡng.** Gas đạt `3628 ADC`, Wokwi hiển thị `CANH BAO GAS`; Terminal Python xác nhận việc gửi lệnh và gửi thông báo Telegram.

![Mở rộng 3: Wokwi và Python Server phát cảnh báo khí gas](img/KQ_BTMR3_1.png)

**Hình 12 – Telegram nhận cảnh báo.** Bot gửi tin nhắn `[LAB47 2312678] CANH BAO: GAS | T=28 C, GAS=3628 ADC`.

![Mở rộng 3: Telegram nhận cảnh báo khí gas](img/KQ_BTMR3_2.png)

**Hình 13 – Trạng thái trở về bình thường.** Khi gas giảm còn khoảng `1438 ADC`, LCD hiển thị `Binh thuong`, Terminal Python gửi lệnh `buzzer: 0`, `led: 0` và báo đã gửi thông báo.

![Mở rộng 3: server tắt cảnh báo và Wokwi trở về bình thường](img/KQ_BTMR3_3.png)

**Hình 14 – Telegram xác nhận kết thúc cảnh báo.** Bot gửi tin nhắn `[LAB47 2312678] Da tro ve binh thuong`.

![Mở rộng 3: Telegram nhận thông báo đã trở về bình thường](img/KQ_BTMR3_4.png)
