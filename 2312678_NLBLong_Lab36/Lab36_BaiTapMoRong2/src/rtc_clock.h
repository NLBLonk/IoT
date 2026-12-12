/*
 * LAB 36 - BÀI MỞ RỘNG 2 - Nguyễn Lê Bảo Long - 2312678
 * Đặt tên file theo ngày RTC: /log_YYYYMMDD.csv; tự đổi file khi qua ngày.
 * File rtc_clock.h: đọc/ghi trực tiếp RTC DS1307 qua Wire, giờ địa phương UTC+07:00.
 */
#pragma once
#include <Wire.h>
#include "logic.h"
// DS1307 stores local wall time (UTC+07:00), not UTC. No WiFi/NTP required.
// DS1307 lưu số dạng BCD: mỗi nibble biểu diễn một chữ số thập phân.
inline uint8_t toBCD(int v) { return (v/10)*16 + v%10; }
// Giải mã BCD; trả -1 nếu một chữ số vượt 9 để loại dữ liệu thanh ghi không hợp lệ.
inline int fromBCD(uint8_t v) { return (v & 15) > 9 || (v >> 4) > 9 ? -1 : (v>>4)*10+(v&15); }
// Thăm dò ACK ở địa chỉ I2C 0x68; ACK chỉ xác nhận có thiết bị, chưa xác nhận ngày giờ hợp lệ.
inline bool rtcPresent() {
  Wire.beginTransmission(0x68); return Wire.endTransmission()==0;
}
// Đặt con trỏ về thanh ghi giây, đọc liền 7 byte rồi kiểm tra bit dừng, chế độ giờ và ngày tháng.
inline bool readClock(ClockStamp& t) {
  Wire.beginTransmission(0x68); Wire.write(uint8_t(0));
  if (Wire.endTransmission()!=0 || Wire.requestFrom(uint8_t(0x68),uint8_t(7))!=7) return false;
  uint8_t r[7]; for(int i=0;i<7;++i) r[i]=Wire.read();
  // Bit CH=1 nghĩa là RTC đang dừng: từ chối timestamp thay vì tự tạo thời gian giả.
  if (r[0]&0x80) return false; // Clock halted: do not log a fictitious timestamp.
  t.second=fromBCD(r[0]); t.minute=fromBCD(r[1]);
  // Bit chế độ 12 giờ: chuyển 12 AM thành 0 giờ và cộng 12 cho buổi PM; nhánh else xử lý 24 giờ.
  if (r[2]&0x40) {
    int h=fromBCD(r[2]&0x1f);
    if(h<1 || h>12) return false;
    t.hour=h%12 + ((r[2]&0x20)?12:0);
  } else t.hour=fromBCD(r[2]);
  t.day=fromBCD(r[4]); t.month=fromBCD(r[5]);
  int y=fromBCD(r[6]); if(y<0)return false;
  t.year=2000+y; return validStamp(t);
}
// Chỉ ghi ngày giờ đã kiểm tra; tính thứ, mã hóa BCD và ghi các thanh ghi trong một giao dịch I2C.
inline bool setClock(const ClockStamp& t) {
  if(!validStamp(t))return false;
  // Bảng hệ số tính thứ trong tuần; kết quả cho DS1307 nằm trong miền 1–7.
  static const int offsets[]={0,3,2,5,0,3,5,1,4,6,2,4};
  int y=t.year-(t.month<3);
  int weekday=(y+y/4-y/100+y/400+offsets[t.month-1]+t.day)%7+1;
  Wire.beginTransmission(0x68); Wire.write(uint8_t(0));
  // Ghi giây không đặt bit CH nên bộ dao động được chạy; ghi giờ ở chế độ 24 giờ.
  Wire.write(toBCD(t.second)); Wire.write(toBCD(t.minute)); Wire.write(toBCD(t.hour));
  Wire.write(toBCD(weekday)); Wire.write(toBCD(t.day)); Wire.write(toBCD(t.month)); Wire.write(toBCD(t.year-2000));
  return Wire.endTransmission()==0;
}
