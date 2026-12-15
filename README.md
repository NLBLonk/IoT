# Internet of Things (IoT)

![ESP32-S3](https://img.shields.io/badge/ESP32--S3-E7352C?logo=espressif&logoColor=white)
![PlatformIO](https://img.shields.io/badge/PlatformIO-F5822A?logo=platformio&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-00599C?logo=cplusplus&logoColor=white)
![Python](https://img.shields.io/badge/Python-3776AB?logo=python&logoColor=white)
![MQTT](https://img.shields.io/badge/MQTT-660066?logo=mqtt&logoColor=white)
![AIoT](https://img.shields.io/badge/AIoT-4285F4)

Kho lưu trữ bài tập thực hành và báo cáo cuối kỳ môn **Internet of Things (IoT)**, từ lập trình vi điều khiển, giao tiếp ngoại vi và cảm biến đến truyền thông mạng, xử lý dữ liệu và tích hợp trí tuệ nhân tạo.

- **Chủ sở hữu kho lưu trữ và tác giả các bài Lab cá nhân:** [NLBL (NLBLonk)](https://github.com/NLBLonk)
- **Trường:** Đại học Đà Lạt (DLU)
- **Chuyên ngành:** Công nghệ thông tin – Mạng máy tính
- **Nội dung:** 40 bài Lab cá nhân và 01 báo cáo bài tập nhóm cuối kỳ.

## Mục lục

- [Công nghệ sử dụng](#công-nghệ-sử-dụng)
- [Danh mục bài thực hành](#danh-mục-bài-thực-hành)
- [Báo cáo bài tập nhóm](#báo-cáo-bài-tập-nhóm)
- [Ghi công và lời cảm ơn](#ghi-công-và-lời-cảm-ơn)
- [Hướng dẫn sử dụng](#hướng-dẫn-sử-dụng)
- [Lưu ý bảo mật](#lưu-ý-bảo-mật)

## Công nghệ sử dụng

| Nhóm | Công nghệ |
| --- | --- |
| Vi điều khiển | ESP32-S3, Arduino framework |
| Môi trường phát triển | VS Code, PlatformIO, Wokwi |
| Ngôn ngữ lập trình | C/C++, Python |
| Giao tiếp ngoại vi | GPIO, ADC, PWM, I2C, SPI |
| Kết nối và truyền thông | Wi-Fi, HTTP, MQTT |
| Dữ liệu và giám sát | InfluxDB, Grafana, Docker |
| AIoT | Gemini API, k-NN, Isolation Forest, Federated Learning |

## Danh mục bài thực hành

Danh mục giữ nguyên số hiệu Lab theo bài tập môn học; các số không liên tục là do kho chỉ chứa những bài thực hành hiện có. Mỗi liên kết mở thư mục tương ứng, bao gồm bài chính, bài tập mở rộng và tài liệu minh họa nếu có.

### Lập trình GPIO và điều khiển cơ bản

| Lab | Nội dung |
| --- | --- |
| [Lab 01](./2312678_NLBLong_Lab01/) | Blink LED với millis() |
| [Lab 02](./2312678_NLBLong_Lab02/) | Điều khiển đèn giao thông |
| [Lab 03](./2312678_NLBLong_Lab03/) | Nút nhấn và chống dội (Debounce) |
| [Lab 04](./2312678_NLBLong_Lab04/) | Ngắt và bộ đếm (Interrupt Counter) |
| [Lab 05](./2312678_NLBLong_Lab05/) | Điều khiển PWM bằng biến trở (ADC) |
| [Lab 06](./2312678_NLBLong_Lab06/) | Điều khiển LED RGB |
| [Lab 07](./2312678_NLBLong_Lab07/) | Buzzer – Piano |
| [Lab 08](./2312678_NLBLong_Lab08/) | Thanh ghi dịch 74HC595 |
| [Lab 09](./2312678_NLBLong_Lab09/) | DIP Switch – Biểu diễn nhị phân |

### Màn hình và giao diện hiển thị

| Lab | Nội dung |
| --- | --- |
| [Lab 10](./2312678_NLBLong_Lab10/) | LCD1602 cơ bản |
| [Lab 11](./2312678_NLBLong_Lab11/) | Menu LCD và Preferences |
| [Lab 12](./2312678_NLBLong_Lab12/) | LCD2004 Dashboard |
| [Lab 13](./2312678_NLBLong_Lab13/) | OLED SSD1306 cơ bản |
| [Lab 14](./2312678_NLBLong_Lab14/) | Biểu đồ thời gian thực trên OLED |
| [Lab 15](./2312678_NLBLong_Lab15/) | Đồng hồ bấm giờ TM1637 |
| [Lab 16](./2312678_NLBLong_Lab16/) | Ma trận LED MAX7219 – Chữ chạy |
| [Lab 17](./2312678_NLBLong_Lab17/) | Vòng LED NeoPixel |
| [Lab 18](./2312678_NLBLong_Lab18/) | TFT ILI9341 Dashboard |

### Cảm biến, thiết bị nhập và lưu trữ

| Lab | Nội dung |
| --- | --- |
| [Lab 19](./2312678_NLBLong_Lab19/) | DHT22 và LCD |
| [Lab 20](./2312678_NLBLong_Lab20/) | Cảm biến nhiệt NTC và OLED |
| [Lab 21](./2312678_NLBLong_Lab21/) | Cảm biến ánh sáng LDR – Đèn tự động |
| [Lab 22](./2312678_NLBLong_Lab22/) | HC-SR04 – Hỗ trợ đỗ xe |
| [Lab 23](./2312678_NLBLong_Lab23/) | PIR – Cảnh báo an ninh |
| [Lab 24](./2312678_NLBLong_Lab24/) | MPU6050 – Đo độ nghiêng |
| [Lab 25](./2312678_NLBLong_Lab25/) | DS1307 RTC – Báo thức |
| [Lab 26](./2312678_NLBLong_Lab26/) | DS18B20 – Điều khiển nhiệt độ |
| [Lab 27](./2312678_NLBLong_Lab27/) | MQ-2 – Cảnh báo khí gas |
| [Lab 30](./2312678_NLBLong_Lab30/) | Joystick – Trò chơi OLED |
| [Lab 31](./2312678_NLBLong_Lab31/) | Rotary Encoder – Menu |
| [Lab 33](./2312678_NLBLong_Lab33/) | Keypad – Khóa cửa |
| [Lab 36](./2312678_NLBLong_Lab36/) | Ghi dữ liệu lên thẻ SD |

### Kết nối mạng và hệ thống IoT

| Lab | Nội dung |
| --- | --- |
| [Lab 40](./2312678_NLBLong_Lab40/) | Web Sensor Dashboard |
| [Lab 47](./2312678_NLBLong_Lab47/) | MQTT và Python Server Rules |
| [Lab 48](./2312678_NLBLong_Lab48/) | Smart Home Capstone |

### AIoT và Machine Learning

| Lab | Nội dung |
| --- | --- |
| [Lab 50](./2312678_NLBLong_Lab50/) | On-device Learning – k-NN với IMU |
| [Lab 51](./2312678_NLBLong_Lab51/) | Edge Anomaly Detection |
| [Lab 52](./2312678_NLBLong_Lab52/) | Gemini Sensor Advisor |
| [Lab 53](./2312678_NLBLong_Lab53/) | Gemini – Điều khiển nhà thông minh bằng ngôn ngữ tự nhiên |
| [Lab 54](./2312678_NLBLong_Lab54/) | MQTT AI Server – Isolation Forest |
| [Lab 55](./2312678_NLBLong_Lab55/) | Federated Learning qua MQTT |

## Báo cáo bài tập nhóm

### BEMS-AIoT-Hybrid – AIoT quản lý năng lượng tòa nhà

**Nhóm 5 – CTK47MMT | Khoa Công nghệ thông tin, Trường Đại học Đà Lạt**

Đề tài xây dựng hệ thống quản lý năng lượng tòa nhà kết hợp IoT và AI, hướng đến giám sát điện năng, hỗ trợ cảnh báo lãng phí và dự báo mức tiêu thụ điện.

Phạm vi hệ thống gồm 20 phòng (01 phòng đo thực tế và 19 phòng mô phỏng), sử dụng ESP32-S3, PZEM-004T, Python, InfluxDB và Grafana, kết hợp Demand Response (DR) và mô hình dự báo LSTM.

**Đóng góp cá nhân:** xây dựng bộ giả lập dữ liệu 19 phòng, cấu hình InfluxDB và triển khai luồng tiếp nhận, lưu trữ dữ liệu. Trong phiên bản tích hợp cuối cùng, firmware ESP32-S3 sinh dữ liệu mô phỏng và Python đảm nhiệm tiếp nhận, kiểm tra và ghi dữ liệu.

- [Báo cáo cuối kỳ (Word)](./BaoCao_BaiTapNhom_Final/)
- [Repository gốc của nhóm BEMS-AIoT-Hybrid](https://github.com/ThuHime/BEMS-AIoT-Hybrid)

Kho này chỉ lưu báo cáo nhóm và các bài thực hành cá nhân, không sao chép toàn bộ mã nguồn dự án nhóm.

## Ghi công và lời cảm ơn

### Thành viên thực hiện đề tài BEMS-AIoT-Hybrid

| Tên viết tắt | Vai trò |
| --- | --- |
| [BTAT](https://github.com/ThuHime) | Nhóm trưởng |
| NTT | Thành viên Nhóm 5 |
| [NLBL](https://github.com/NLBLonk) | Thành viên Nhóm 5 |
| PTND | Thành viên Nhóm 5 |

**Giảng viên hướng dẫn (GVHD): ThS. TVP**  
Khoa Công nghệ thông tin – Trường Đại học Đà Lạt.

Xin chân thành cảm ơn thầy TVP đã tận tình giảng dạy, định hướng và góp ý trong suốt quá trình thực hiện học phần Internet vạn vật và đề tài cuối kỳ. Đồng thời, xin cảm ơn các thành viên Nhóm 5 đã cùng phối hợp, hỗ trợ và đóng góp để hoàn thiện hệ thống BEMS-AIoT-Hybrid và báo cáo.

**Ghi nhận quyền tác giả:** Các bài Lab trong kho là bài thực hành cá nhân của NLBL. Đề tài BEMS-AIoT-Hybrid và báo cáo cuối kỳ là sản phẩm chung của bốn thành viên Nhóm 5, được thực hiện dưới sự hướng dẫn của ThS. TVP. Việc lưu báo cáo tại kho cá nhân không đồng nghĩa với việc nhận quyền tác giả riêng đối với sản phẩm nhóm.

## Hướng dẫn sử dụng

### Tải mã nguồn

```bash
git clone https://github.com/NLBLonk/IoT.git
cd IoT
```

### Bài thực hành ESP32-S3

1. Cài đặt Visual Studio Code và extension PlatformIO IDE.
2. Mở thư mục bài thực hành có file `platformio.ini`.
3. Kiểm tra sơ đồ đấu nối và cấu hình chân GPIO theo từng bài.
4. Build, sau đó Upload lên thiết bị phù hợp hoặc chạy mô phỏng Wokwi nếu bài có cấu hình hỗ trợ.
5. Xem kết quả qua Serial Monitor hoặc giao diện tương ứng.

### Bài thực hành Python

Trong thư mục Python của bài có `requirements.txt`, tạo môi trường ảo và cài đặt thư viện:

```bash
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
```

Tham khảo README riêng của từng Lab để biết lệnh chạy, cấu hình broker MQTT, cơ sở dữ liệu và dịch vụ liên quan. Các thư mục `.venv` và `.pio` không được lưu trong kho vì có thể tạo lại khi cài đặt hoặc build.

## Lưu ý bảo mật

- Không đưa mật khẩu, API key, token thật hoặc file `.env` cá nhân lên GitHub.
- Sử dụng `.env.example`, `secrets_example.h` hoặc biến môi trường theo hướng dẫn của từng bài (nếu có).
- Broker MQTT công cộng và cấu hình mô phỏng chỉ phục vụ mục đích học tập; không gửi dữ liệu nhạy cảm qua các dịch vụ này.
- Mã nguồn và tài liệu phục vụ học tập, thực hành và tham khảo; báo cáo nhóm được ghi nhận là sản phẩm chung của các thành viên.
