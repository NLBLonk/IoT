/*
 * LAB 36 - BÀI MỞ RỘNG 2 - Nguyễn Lê Bảo Long - 2312678
 * Đặt tên file theo ngày RTC: /log_YYYYMMDD.csv; tự đổi file khi qua ngày.
 * File logic.h: các hàm kiểm tra và định dạng dùng chung.
 */
#pragma once
#include <stdio.h>
#include <string.h>
#include <math.h>
// Gói sáu thành phần ngày giờ địa phương; DS1307 không tự lưu thông tin múi giờ.
struct ClockStamp { int year, month, day, hour, minute, second; };
// Quy tắc năm nhuận Gregorian: chia hết cho 4, trừ năm tròn thế kỷ không chia hết cho 400.
inline bool leap(int y) { return y % 4 == 0 && (y % 100 != 0 || y % 400 == 0); }
// Kiểm tra ngày hợp lệ theo tháng/năm nhuận, giờ 0–23 và phút/giây 0–59; giới hạn năm 2000–2099.
inline bool validStamp(const ClockStamp& t) {
  static const int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
  if (t.year < 2000 || t.year > 2099 || t.month < 1 || t.month > 12) return false;
  int limit = days[t.month-1] + (t.month == 2 && leap(t.year));
  return t.day >= 1 && t.day <= limit && t.hour >= 0 && t.hour < 24 &&
         t.minute >= 0 && t.minute < 60 && t.second >= 0 && t.second < 60;
}
// Chỉ nhận đúng 19 ký tự YYYY-MM-DD HH:MM:SS; kiểm tra dấu phân cách và chữ số trước khi đổi số.
inline bool parseStamp(const char* s, ClockStamp& out) {
  if (strlen(s) != 19) return false;
  for (int i=0; i<19; ++i) {
    char expected = i==4 || i==7 ? '-' : i==10 ? ' ' : i==13 || i==16 ? ':' : 0;
    if (expected ? s[i] != expected : s[i] < '0' || s[i] > '9') return false;
  }
  ClockStamp t;
  if (sscanf(s,"%d-%d-%d %d:%d:%d", &t.year,&t.month,&t.day,&t.hour,&t.minute,&t.second)!=6 || !validStamp(t)) return false;
  out=t; return true;
}
// Tạo chuỗi ISO 8601 có +07:00; RTC được quy ước đã chứa giờ Việt Nam, không cộng thêm 7 giờ tại đây.
inline void timestamp(const ClockStamp& t, char* out, size_t size) {
  snprintf(out,size,"%04d-%02d-%02dT%02d:%02d:%02d+07:00",t.year,t.month,t.day,t.hour,t.minute,t.second);
}
// Tạo tên /log_YYYYMMDD.csv để mỗi ngày ghi vào một file riêng.
inline void dailyName(const ClockStamp& t, char* out, size_t size) {
  snprintf(out,size,"/log_%04d%02d%02d.csv",t.year,t.month,t.day);
}
// Chấp nhận cả hai giá trị hữu hạn, nhiệt độ -40..80°C và độ ẩm 0..100% của DHT22.
inline bool validMeasurement(float c, float h) {
  return isfinite(c) && isfinite(h) && c >= -40 && c <= 80 && h >= 0 && h <= 100;
}
