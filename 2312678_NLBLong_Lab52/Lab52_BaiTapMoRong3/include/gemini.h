
 // Hàm gọi Gemini API (REST generateContent) dùng chung cho Lab 52/53
#pragma once
#include <WiFiClient.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets_example.h"
#endif

// Thong ke tu usageMetadata; -1 la truong khong duoc API cung cap.
struct GeminiStats {
  unsigned long latencyMs = 0;
  int promptTokens = -1;
  int outputTokens = -1;
  int thinkingTokens = -1;
  int totalTokens = -1;
  int httpCode = 0;
  bool hasUsage = false;
};

// Gửi prompt, trả về text của ứng viên đầu tiên. jsonMode = true: yêu cầu model trả JSON thuần.
// Trả chuỗi rỗng nếu lỗi; err chứa mô tả lỗi.
inline String geminiGenerate(const String& systemText, const String& userText, bool jsonMode, String& err, int maxTokens = 400, GeminiStats* stats = nullptr) {
  if (stats) *stats = GeminiStats{};
  unsigned long startedAt = millis();
  JsonDocument req;
  req["system_instruction"]["parts"][0]["text"] = systemText;
  JsonObject c = req["contents"].add<JsonObject>();
  c["role"] = "user";
  c["parts"][0]["text"] = userText;
  JsonObject gc = req["generationConfig"].to<JsonObject>();
  gc["temperature"] = 0.4;
  gc["maxOutputTokens"] = maxTokens;
  gc["thinkingConfig"]["thinkingLevel"] = "low"; // dùng mức suy luận thấp để phản hồi nhanh, tiết kiệm token
  if (jsonMode) gc["responseMimeType"] = "application/json";
  String body; serializeJson(req, body);

  // Cách thử trên Wokwi Private Gateway khi TLS tới Google bị EOF (-29312):
  // ESP32 -> HTTP nội bộ trên Mac -> HTTPS từ Mac tới Gemini. Không gửi API key từ ESP32.
  // Lưu ý: Đây là đường vòng để kiểm thử, KHÔNG phải HTTPS trực tiếp từ vi điều khiển.
  WiFiClient client;
  HTTPClient http;
  http.setConnectTimeout(10000);
  http.setTimeout(45000);
  String url = "http://host.wokwi.internal:8787/generate";
  if (!http.begin(client, url)) {
    if (stats) stats->latencyMs = millis() - startedAt;
    err = "http.begin loi"; return "";
  }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Gemini-Model", GEMINI_MODEL);
  int code = http.POST(body);
  String resp = http.getString();
  http.end();
  if (stats) { stats->httpCode = code; stats->latencyMs = millis() - startedAt; }
  if (code != 200) { err = "HTTP " + String(code) + ": " + resp.substring(0, 200); return ""; }

  JsonDocument filter;                               // chỉ giữ phần cần thiết -> tiết kiệm RAM
  filter["candidates"][0]["content"]["parts"][0]["text"] = true;
  filter["usageMetadata"]["promptTokenCount"] = true;
  filter["usageMetadata"]["candidatesTokenCount"] = true;
  filter["usageMetadata"]["thoughtsTokenCount"] = true;
  filter["usageMetadata"]["totalTokenCount"] = true;
  JsonDocument doc;
  if (deserializeJson(doc, resp, DeserializationOption::Filter(filter))) { err = "JSON phan hoi loi"; return ""; }
  if (stats) {
    JsonVariantConst usage = doc["usageMetadata"];
    stats->hasUsage = !usage.isNull();
    if (stats->hasUsage) {
      stats->promptTokens = usage["promptTokenCount"] | -1;
      stats->outputTokens = usage["candidatesTokenCount"] | -1;
      stats->thinkingTokens = usage["thoughtsTokenCount"] | -1;
      stats->totalTokens = usage["totalTokenCount"] | -1;
    }
  }
  const char* text = doc["candidates"][0]["content"]["parts"][0]["text"];
  if (!text) { err = "Khong co noi dung (co the bi chan an toan)"; return ""; }
  err = "";
  return String(text);
}

// Bỏ dấu tiếng Việt (UTF-8) -> ASCII để hiển thị trên LCD HD44780
inline String viToAscii(const String& in) {
  static const char* GROUPS[] = {
    "aàáạảãâầấậẩẫăằắặẳẵ", "AÀÁẠẢÃÂẦẤẬẨẪĂẰẮẶẲẴ", "eèéẹẻẽêềếệểễ", "EÈÉẸẺẼÊỀẾỆỂỄ",
    "iìíịỉĩ", "IÌÍỊỈĨ", "oòóọỏõôồốộổỗơờớợởỡ", "OÒÓỌỎÕÔỒỐỘỔỖƠỜỚỢỞỠ",
    "uùúụủũưừứựửữ", "UÙÚỤỦŨƯỪỨỰỬỮ", "yỳýỵỷỹ", "YỲÝỴỶỸ", "dđ", "DĐ" };
  auto decode = [](const char* s, int& i) -> uint32_t {   // giải mã 1 ký tự UTF-8
    uint8_t c = s[i];
    if (c < 0x80) { i += 1; return c; }
    if ((c & 0xE0) == 0xC0) { uint32_t v = ((c & 0x1F) << 6) | (s[i + 1] & 0x3F); i += 2; return v; }
    if ((c & 0xF0) == 0xE0) { uint32_t v = ((c & 0x0F) << 12) | ((s[i + 1] & 0x3F) << 6) | (s[i + 2] & 0x3F); i += 3; return v; }
    i += 4; return '?';
  };
  String out; const char* s = in.c_str(); int i = 0, n = in.length();
  while (i < n) {
    uint32_t cp = decode(s, i);
    if (cp < 0x80) { out += (cp == '\n' || cp == '\r') ? ' ' : (char)cp; continue; }
    char rep = '?';
    for (const char* g : GROUPS) {
      int j = 0, gl = strlen(g);
      while (j < gl) { if (decode(g, j) == cp) { rep = g[0]; break; } }
      if (rep != '?') break;
    }
    out += rep;
  }
  return out;
}
