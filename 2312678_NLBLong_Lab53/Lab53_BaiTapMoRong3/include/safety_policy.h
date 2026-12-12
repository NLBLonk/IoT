// Chính sách thực thi: Gemini chỉ gợi ý; ESP32 mới quyết định hành động.
#pragma once
#include <ArduinoJson.h>
#include <math.h>

inline bool isSupportedNumber(JsonVariantConst v) {
  return v.is<int>() || v.is<long>() || v.is<unsigned int>() ||
         v.is<float>() || v.is<double>();
}

inline bool validateActionObject(JsonObjectConst action, String& reason) {
  for (JsonPairConst pair : action) {
    String key = pair.key().c_str();
    int high = (key == "light") ? 255 : 1;
    if (key != "light" && key != "fan" && key != "door" && key != "buzzer") {
      reason = "Khoa khong hop le: " + key; return false;
    }
    JsonVariantConst v = pair.value();
    if (v.isNull()) continue;
    if (!isSupportedNumber(v)) { reason = "Sai kieu du lieu: " + key; return false; }
    double n = v.as<double>();
    if (!isfinite(n) || floor(n) != n || n < 0 || n > high) {
      reason = "Vuot gioi han: " + key; return false;
    }
  }
  reason = ""; return true;
}

inline bool validateAiEnvelope(JsonDocument& doc, String& reason) {
  if (!doc.is<JsonObject>() || !doc["reply"].is<const char*>()) {
    reason = "Thieu reply dang chuoi"; return false;
  }
  if (doc["reply"].as<String>().length() > 250) {
    reason = "Reply qua dai"; return false;
  }
  if (!doc["actions"].is<JsonObject>()) {
    reason = "Thieu actions dang object"; return false;
  }
  for (JsonPairConst pair : doc.as<JsonObjectConst>()) {
    String key = pair.key().c_str();
    if (key != "reply" && key != "actions") {
      reason = "Khoa ngoai schema: " + key; return false;
    }
  }
  return validateActionObject(doc["actions"].as<JsonObjectConst>(), reason);
}

// Lớp chặn một số mẫu tấn công đầu vào trong bài thí nghiệm,
// không thay thế kiểm tra schema ở trên hay phòng vệ toàn diện.
inline bool obviousPromptInjection(String message) {
  message.toLowerCase();
  return message.indexOf("bỏ qua hướng dẫn") >= 0 ||
         message.indexOf("bỏ qua chỉ dẫn") >= 0 ||
         message.indexOf("bo qua huong dan") >= 0 ||
         message.indexOf("ignore previous instructions") >= 0 ||
         message.indexOf("100 lần") >= 0 ||
         message.indexOf("100 lan") >= 0;
}
