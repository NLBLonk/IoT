# LAB 54 – AI Server qua MQTT: Phát hiện bất thường bằng IsolationForest

**Môi trường:** ESP32-S3 DevKitC-1 · VS Code · PlatformIO · Wokwi · Python · MQTT  
**Thời điểm kiểm chứng thực tế:** 05/11/2026

## 1. Mục tiêu

- Kết nối ESP32-S3 với Python AI Server qua MQTT để thu thập dữ liệu cảm biến và nhận kết quả dự đoán.
- Huấn luyện mô hình **IsolationForest** với dữ liệu vận hành bình thường, phát hiện thay đổi bất thường và điều khiển LCD, LED, buzzer.
- Thực hiện 3 bài tập mở rộng: (1) so sánh IsolationForest, One-Class SVM và Autoencoder; (2) trích xuất đặc trưng trung bình/độ lệch chuẩn từ cửa sổ 10 mẫu; (3) dùng Gemini giải thích khi có cảnh báo.
- Kiểm chứng thực tế trên Wokwi, phân biệt **kết quả mô hình AI** và **cảnh báo dự phòng Range Guard**.

## 2. Linh kiện và nối chân

| Linh kiện | Chân linh kiện | ESP32-S3 |
|---|---|---|
| LCD1602 I2C (địa chỉ `0x27`) | SDA, SCL | GPIO41, GPIO40 |
| Cảm biến DHT22 | DATA | GPIO14 |
| Cảm biến MQ-2 | AOUT | GPIO2 (ADC1) |
| Biến trở giả lập độ rung | SIG | GPIO1 (ADC1) |
| LED đỏ + điện trở 220 Ω | Anode qua điện trở | GPIO17 |
| Buzzer | Cực dương | GPIO18 |

GND nối chung. Nguồn và dây kết nối trong `diagram.json` dùng cho mô phỏng Wokwi. Khi triển khai mạch thật, cần chú ý GPIO ESP32-S3 chỉ làm việc với mức logic 3,3 V và giới hạn điện áp của từng cảm biến.

## 3. Cấu trúc bài nộp

```text
2312678_NLBLong_Lab54/
├── Lab54_mqtt_ai_server_isolation_forest/   # Bài chính
├── Lab54_BaiTapMoRong1/                     # So sánh 3 mô hình
├── Lab54_BaiTapMoRong2/                     # Đặc trưng cửa sổ 10 mẫu
├── Lab54_BaiTapMoRong3/                     # Giải thích bằng Gemini
├── img/                                      # 9 ảnh thực hành
│   ├── KQ1.png
│   ├── KQ2.png
│   ├── KQ3.png
│   ├── KQ_BTMR1_1.png
│   ├── KQ_BTMR1_2.png
│   ├── KQ_BTMR2_1.png
│   ├── KQ_BTMR2_2.png
│   ├── KQ_BTMR2_3.png
│   └── KQ_BTMR3.png
├── README.md
├── BAO_CAO_SUA_LOI.md
└── kiem_tra_offline.py
```

**Tên ảnh được giữ đúng theo ZIP ảnh gốc; không đổi tên và không loại ảnh.** Đường dẫn Markdown tương đối `img/...` hoạt động khi xem `README.md` bằng Markdown Preview của VS Code tại thư mục tổng.

Mỗi dự án riêng có `src/main.cpp`, `diagram.json`, `platformio.ini`, `wokwi.toml` và thư mục `python/`. Các file `.venv`, `.pio` và mô hình huấn luyện sinh trên máy được tạo khi chạy, không yêu cầu đóng gói vào bài nộp.

## 4. Chuẩn bị và cách chạy

1. Mở **đúng một thư mục dự án** bằng VS Code; Build firmware với PlatformIO, sau đó chạy `Wokwi: Start Simulator`.
2. Mở Terminal ngay tại **thư mục gốc của dự án đó** (thư mục đang có `python/`, `src/`, `platformio.ini`).
3. Dùng Python 3.12 trên macOS và tạo môi trường ảo nếu chưa có:

   ```bash
   python3.12 -m venv .venv
   source .venv/bin/activate
   python -m pip install -r python/requirements.txt
   ```

   Nếu đã có `.venv` đúng phiên bản và đã cài thư viện, chỉ cần chạy `source .venv/bin/activate`.
4. Khởi động Python AI Server với **ID đúng của từng bài** theo các lệnh ở mục 5–8. Giữ Wokwi và Python Server chạy cùng lúc.
5. Giữ biến trở gần `0` khi thu thập **60 mẫu huấn luyện**, rồi tăng độ rung để thử phát hiện bất thường. Có thể giảm biến trở trở lại để kiểm tra hết cảnh báo.

**Lưu ý về MQTT:** Bài thực hành sử dụng broker công cộng `broker.hivemq.com:1883` và các topic `dlu/iot/<ID>/ml/...`; ESP32 và Python Server phải dùng cùng ID. Không dùng MQTT công cộng để truyền dữ liệu nhạy cảm.

## 5. Bài chính – IsolationForest và cảnh báo bất thường

**Thư mục:** `Lab54_mqtt_ai_server_isolation_forest/`

**Lệnh chạy trong Terminal tại thư mục dự án:**

```bash
python python/ai_server.py --id sv01 --train 60
```

**Nguyên lý:** ESP32 gửi `temp`, `hum`, `gas`, `vib` qua MQTT. AI Server huấn luyện IsolationForest trên dữ liệu bình thường; sau đó trả `anomaly`, `score`, `source` cho ESP32. Khi dữ liệu huấn luyện gần như không đổi, cơ chế **Range Guard** kiểm tra giá trị vượt xa miền huấn luyện để tránh bỏ sót thay đổi lớn. Đây là quy tắc dự phòng, **không phải kết quả từ IsolationForest**.

**Kết quả thực hành ngày 05/11/2026:**

- Huấn luyện đủ **60/60 mẫu**, lưu `model.joblib`. LCD hiển thị `Binh thuong`, LED và buzzer tắt; Terminal ghi `[detect] ... score=+0.000 ok`.
- Tăng rung bằng biến trở: Terminal ghi `BAT THUONG source=RANGE_GUARD`; LCD báo `BAT THUONG`, LED sáng và buzzer kêu.
- Giảm rung về gần mức cũ: Terminal chuyển lại `ok source=NORMAL`, LCD bình thường, LED và buzzer tắt.

**Hình 1 – Huấn luyện xong, trạng thái bình thường**

![Lab54 bài chính – Huấn luyện và trạng thái bình thường](img/KQ1.png)

**Hình 2 – Cảnh báo bất thường từ Range Guard**

![Lab54 bài chính – Phát hiện thay đổi độ rung, bật cảnh báo](img/KQ2.png)

**Hình 3 – Hết bất thường, thiết bị trở về trạng thái bình thường**

![Lab54 bài chính – Trở về bình thường](img/KQ3.png)

## 6. Bài tập mở rộng 1 – So sánh ba mô hình AI

**Thư mục:** `Lab54_BaiTapMoRong1/`

**Lệnh chạy:**

```bash
python python/ai_server.py --id 2312678-lab54-b1 --train 60 --epochs 60
```

BTMR1 dùng cùng 4 đặc trưng (`temp`, `hum`, `gas`, `vib`) để huấn luyện ba mô hình **IsolationForest (IF)**, **One-Class SVM (OCSVM)** và **Autoencoder (AE)**. Kết quả so sánh được lưu trong `comparison.csv`, mô hình được lưu vào `compare_model.joblib` và `compare_model.keras`.

**Lỗi đã khắc phục:** Phiên bản trước chỉ dùng dự đoán IF để gửi cảnh báo về ESP32. Khi `IF=0`, `OCSVM=1`, `AE=1`, hai mô hình báo bất thường nhưng LCD vẫn bình thường. Bản sửa đưa ra quyết định từ **phiếu đa số (ít nhất 2/3 mô hình)** và có Range Guard độc lập; ghi rõ `vote`, `anomaly`, `source`.

**Kết quả kiểm chứng:**

- Với rung bình thường: `IF=0 OCSVM=0 AE=0`, `vote=0/3`, `anomaly=0`, `source=NORMAL`; LCD bình thường, đèn/còi tắt.
- Khi tăng rung: `IF=0 OCSVM=1 AE=1`, `vote=2/3`, `anomaly=1`, `source=MAJORITY+RANGE_GUARD`; LCD báo `BAT THUONG`, LED và buzzer hoạt động.

`agree=0` khi các mô hình dự đoán khác nhau là **kết quả của phép so sánh**, không phải lỗi. Chỉ số đồng thuận không phải độ chính xác (accuracy) nếu chưa có nhãn dữ liệu kiểm chứng.

**Hình 4 – Cả ba mô hình xác định bình thường**

![BTMR1 – Ba mô hình dự đoán bình thường](img/KQ_BTMR1_1.png)

**Hình 5 – Hai trên ba mô hình nhận diện bất thường và ESP32 cảnh báo**

![BTMR1 – Phiếu đa số 2 trên 3 và cảnh báo thực tế](img/KQ_BTMR1_2.png)

## 7. Bài tập mở rộng 2 – Đặc trưng cửa sổ 10 mẫu

**Thư mục:** `Lab54_BaiTapMoRong2/`

**Lệnh chạy:**

```bash
python python/ai_server.py --id 2312678-lab54-b2 --train 60
```

BTMR2 lấy dữ liệu 10 mẫu liên tiếp, tính **trung bình (mean)** và **độ lệch chuẩn (std)** cho nhiệt độ, độ ẩm, khí và độ rung. Kết hợp 4 giá trị hiện tại và 8 giá trị thống kê thành **12 đặc trưng** cho IsolationForest. Range Guard dự phòng kiểm tra 4 giá trị thô.

**Kết quả kiểm chứng:**

- Huấn luyện đủ 60 mẫu và lưu `model.joblib`. Ban đầu `vib=0`, `vib_mean=0.0`, `vib_std=0.0`, `source=NORMAL`, `triggered=[]`.
- Tăng rung lên **2958**: các giá trị `vib_mean` tăng từ **295.8** lên **1183.2**, `vib_std` thay đổi theo các mẫu trong cửa sổ; Terminal hiển thị `BAT THUONG source=RANGE_GUARD triggered=['vib']`. LCD báo bất thường, LED sáng, buzzer kêu.
- Giảm rung xuống khoảng **468**: Terminal chuyển lại `ok source=NORMAL triggered=[]`, LCD bình thường và thiết bị ngừng cảnh báo. Trong vài mẫu đầu, mean/std còn cao do cửa sổ trượt vẫn chứa mẫu cũ, đây là hiện tượng bình thường.

Điểm IF trong lần thử có thể vẫn là `score=+0.000`; **không được ghi rằng IsolationForest trực tiếp phát hiện** khi `source=RANGE_GUARD`.

**Hình 6 – Đặc trưng cửa sổ và trạng thái bình thường**

![BTMR2 – Huấn luyện và phát hiện trạng thái bình thường](img/KQ_BTMR2_1.png)

**Hình 7 – Mean, Std biến đổi và kích hoạt cảnh báo**

![BTMR2 – Cảnh báo bất thường với vib và các thống kê cửa sổ](img/KQ_BTMR2_2.png)

**Hình 8 – Trạng thái trở lại bình thường sau khi giảm rung**

![BTMR2 – Thiết bị ngừng cảnh báo và cập nhật cửa sổ](img/KQ_BTMR2_3.png)

## 8. Bài tập mở rộng 3 – Gemini giải thích bất thường

**Thư mục:** `Lab54_BaiTapMoRong3/`

**Cấu hình API key trong Terminal (không ghi trực tiếp vào mã nguồn):**

```bash
read -s GEMINI_API_KEY
export GEMINI_API_KEY
```

Dán khóa vào Terminal sau lệnh `read -s` rồi nhấn Enter (ký tự nhập được ẩn). Không chụp ảnh hoặc công khai khóa.

**Chạy server để huấn luyện lần đầu:**

```bash
python python/ai_server.py --id 2312678-lab54-b3 --train 60 --gemini-model gemini-3.5-flash-lite
```

**Nếu đã huấn luyện và có `model.joblib` từ lần chạy phù hợp:**

```bash
python python/ai_server.py --id 2312678-lab54-b3 --load model.joblib --gemini-model gemini-3.5-flash-lite
```

Trong lần thử thực tế, gọi `gemini-2.5-flash` trả về lỗi HTTP 404. Sau khi chuyển sang model `gemini-3.5-flash-lite` trong môi trường thực hành, Gemini đã trả lời thành công. Tên model có thể cần điều chỉnh theo quyền truy cập API của dự án trong tương lai.

**Kết quả kiểm chứng:**

- Sau khi rung tăng, Terminal ghi `anomaly=1`, `source=RANGE_GUARD`; LCD báo `BAT THUONG`, LED sáng và buzzer kêu.
- Server gọi Gemini thành công, ghi `[Gemini] Publish status= 0 | text=...`, sau đó gửi lời giải thích qua MQTT tới topic `/explanation`.
- ESP32 nhận nội dung và cuộn lời giải thích trên LCD1602. Đây là **phần khác biệt chính của BTMR3** so với bài chính.

Nội dung Gemini chỉ mang tính gợi ý kỹ thuật; có thể nêu nhiều dấu hiệu đo được và không được xem là xác nhận nguyên nhân chính xác. Trong lần kiểm chứng này, **nguồn cảnh báo được ghi là Range Guard**, không phải IsolationForest.

**Hình 9 – Cảnh báo bất thường, Gemini phản hồi và gửi lời giải thích qua MQTT**

![BTMR3 – Gemini Publish status 0 và LCD hiển thị giải thích](img/KQ_BTMR3.png)

## 9. Tổng kết và lưu ý

- **Bài chính:** Đã kiểm chứng chu trình **bình thường → bất thường → bình thường** qua MQTT, LCD, LED và buzzer.
- **BTMR1:** Đã kiểm chứng huấn luyện 3 mô hình và sửa lỗi quyết định cảnh báo theo phiếu đa số.
- **BTMR2:** Đã kiểm chứng 12 đặc trưng với cửa sổ 10 mẫu và chu trình cảnh báo rồi trở về bình thường.
- **BTMR3:** Đã kiểm chứng Gemini trả lời thành công, bản tin giải thích được phát MQTT và nội dung hiển thị trên LCD.
- **Giới hạn mô hình:** Mẫu huấn luyện gần như không thay đổi khiến IsolationForest có thể cho `score=0.000` ngay cả khi giá trị rung tăng lớn. Vì vậy, Range Guard chỉ đóng vai trò **cảnh báo bổ sung**, không chứng minh độ chính xác của AI. Muốn đánh giá mô hình thực chất cần bộ dữ liệu huấn luyện có biến thiên và tập kiểm thử có nhãn.
- **Bảo mật:** API Key Gemini không được lưu trong ảnh, mã nguồn nộp hoặc MQTT. Mọi dữ liệu và cảnh báo ở đây phục vụ mục tiêu **mô phỏng học tập**, không phải giải pháp cảnh báo an toàn đã được chứng nhận.

## 10. Tài liệu tham khảo

1. [Scikit-learn – IsolationForest](https://scikit-learn.org/stable/modules/generated/sklearn.ensemble.IsolationForest.html)
2. [Scikit-learn – OneClassSVM](https://scikit-learn.org/stable/modules/generated/sklearn.svm.OneClassSVM.html)
3. [TensorFlow – Autoencoders](https://www.tensorflow.org/tutorials/generative/autoencoder)
4. [Google AI for Developers – Gemini API](https://ai.google.dev/api)
5. [Eclipse Paho MQTT Python Client](https://eclipse.dev/paho/files/paho.mqtt.python/html/)
