// Lab 40 - BTMR3 - Nguyễn Lê Bảo Long - MSSV 2312678.
// Hàm xử lý dữ liệu và vòng đệm lịch sử dùng chung.
#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
// Một mẫu cảm biến: uptime giây, nhiệt độ °C, độ ẩm %, độ sáng lux và biến trở ADC.
struct Sample { uint32_t uptime_s; float temp, hum, lux; int pot; };
// Vòng đệm kích thước N: head chỉ vị trí ghi tiếp, count là số mẫu đang có.
template<size_t N> struct History {
 Sample data[N]{}; size_t head=0,count=0;
// Ghi mẫu mới rồi tăng chỉ số theo modulo N; khi đầy tự ghi đè mẫu cũ nhất.
 void push(const Sample& s){data[head]=s;head=(head+1)%N;if(count<N)++count;}
// Truy xuất theo thứ tự thời gian: i = 0 là mẫu cũ nhất còn được lưu.
 const Sample& at(size_t i)const{return data[(head+N-count+i)%N];}
};
// Đổi ADC LDR sang lux theo mô hình điện trở; ADC sát biên trả NaN tránh chia cho 0.
inline float luxFromAdc(int adc){
 if(adc<=0 || adc>=4095)return NAN;
 const float voltage=adc/4095.0f*3.3f;
 const float resistance=2000.0f*voltage/(1.0f-voltage/3.3f);
 return powf(50000.0f*powf(10.0f,0.7f)/resistance,1.0f/0.7f);
}
// DHT22: chỉ nhận nhiệt độ hữu hạn trong khoảng -40 đến 80°C.
inline float validTemp(float v){return std::isfinite(v)&&v>=-40&&v<=80?v:NAN;}
// Chỉ nhận độ ẩm hữu hạn trong khoảng 0 đến 100%.
inline float validHum(float v){return std::isfinite(v)&&v>=0&&v<=100?v:NAN;}
// Số hợp lệ ghi một chữ số thập phân; giá trị lỗi để ô CSV rỗng.
inline void csvNumber(char* dst,size_t n,float v){if(std::isfinite(v))snprintf(dst,n,"%.1f",double(v));else if(n)dst[0]=0;}
// Ghép đúng 5 trường CSV, kết thúc CRLF để tương thích phần mềm bảng tính.
inline void csvRow(char* dst,size_t n,const Sample& s){
 char t[32],h[32],l[40];csvNumber(t,sizeof t,s.temp);csvNumber(h,sizeof h,s.hum);csvNumber(l,sizeof l,s.lux);
 snprintf(dst,n,"%lu,%s,%s,%s,%d\r\n",(unsigned long)s.uptime_s,t,h,l,s.pot);
}
// Tải CPU = 100 × (1 - thời gian Idle / thời gian đo), giới hạn 0–100%; cửa sổ 0 trả NaN.
inline float cpuPercent(uint64_t idleDelta,uint64_t timeDelta){
 if(!timeDelta)return NAN;
 const double load=100.0*(1.0-double(idleDelta)/double(timeDelta));
 return float(load<0?0:load>100?100:load);
}
