# LAB 22 - Mo rong 2 - bu nhiet DHT22

Mở thư mục này trong VS Code, Build bằng PlatformIO rồi khởi chạy Wokwi.

**Thử nghiệm:** Giu Distance 60cm, doi DHT22 20C -> 35C; cho >=2.2s moi lan.

Mã nguồn: `src/main.cpp`, phần đo chung và buzzer: `src/lab22_common.h`.

Lưu ý: chỉ mô phỏng; không dùng để cảnh báo an toàn thực tế.

> Lưu ý bản cập nhật: DHT22 DATA nối GPIO15. Thư viện DHTesp (beegee-tokyo/DHT sensor library for ESPx@^1.19). Nếu Terminal lặp lỗi đọc DHT22, không dùng nhiệt độ mặc định 25°C để kết luận.
