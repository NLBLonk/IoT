#pragma once
// Bộ phát hiện đa biến 3 chiều, tính toán thuần C++ (không phụ thuộc Arduino).
// x: [nhiệt độ °C, khí ADC, rung ADC]. Chuẩn hóa các dải đo trước khi ước lượng.
#include <cmath>
#include <algorithm>

class Mahalanobis3 {
public:
  float distance=0;
  bool anomaly=false;
  int n=0;
  void reset() {
    distance=0; anomaly=false; n=streak_=0;
    for (int i=0;i<3;i++) {
      mean_[i]=0;
      for (int j=0;j<3;j++) moment_[i][j]=0;
    }
  }
  void update(const float raw[3]) {
    float x[3];
    for(int i=0;i<3;i++) x[i]=raw[i]/scale_[i];
    if(n<30) {
      ++n;
      float d[3];
      for(int i=0;i<3;i++) d[i]=x[i]-mean_[i];
      for(int i=0;i<3;i++) mean_[i]+=d[i]/n;
      // Welford hiệp phương sai: C_n = C_{n-1} + delta_old * delta_new.
      for(int i=0;i<3;i++)
        for(int j=0;j<3;j++) moment_[i][j]+=d[i]*(x[j]-mean_[j]);
      distance=0; anomaly=false; streak_=0;
      return;
    }
    float d[3],A[3][6]={};
    for(int i=0;i<3;i++) d[i]=x[i]-mean_[i];
    for(int i=0;i<3;i++) {
      for(int j=0;j<3;j++) {
        A[i][j]=moment_[i][j];
        if(i!=j) A[i][j]*=0.85f; // shrink hiệp phương sai
      }
      A[i][i]+=floor_[i]*floor_[i]; // sàn phương sai, đảm bảo khả nghịch
      A[i][i+3]=1;
    }
    if(!invert3(A)) { distance=0; anomaly=false; return; }
    float squared=0;
    for(int i=0;i<3;i++)
      for(int j=0;j<3;j++) squared+=d[i]*A[i][j+3]*d[j];
    distance=std::sqrt(std::max(0.0f,squared));
    streak_=distance>4.0f?streak_+1:0;
    anomaly=(streak_>=3);
    if(distance<4.0f) { // không cập nhật bằng mẫu bị nghi ngờ
      float old[3];
      for(int i=0;i<3;i++) old[i]=x[i]-mean_[i];
      for(int i=0;i<3;i++) mean_[i]+=alpha_*old[i];
      for(int i=0;i<3;i++)
        for(int j=0;j<3;j++)
          moment_[i][j]=(1-alpha_)*(moment_[i][j]+alpha_*old[i]*old[j]);
    }
  }
private:
  const float scale_[3]={1.0f,150.0f,200.0f};
  const float floor_[3]={0.20f,20.0f/150.0f,30.0f/200.0f};
  const float alpha_=0.02f;
  float mean_[3]={0};
  float moment_[3][3]={};
  int streak_=0;
  static bool invert3(float a[3][6]) {
    for(int c=0;c<3;c++) {
      int p=c;
      for(int r=c+1;r<3;r++) if(std::fabs(a[r][c])>std::fabs(a[p][c])) p=r;
      if(std::fabs(a[p][c])<1e-9f) return false;
      if(p!=c) for(int j=0;j<6;j++) std::swap(a[p][j],a[c][j]);
      float pivot=a[c][c];
      for(int j=0;j<6;j++) a[c][j]/=pivot;
      for(int r=0;r<3;r++) if(r!=c) {
        float factor=a[r][c];
        for(int j=0;j<6;j++) a[r][j]-=factor*a[c][j];
      }
    }
    return true;
  }
};
