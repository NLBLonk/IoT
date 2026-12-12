// Gemini REST function calling: khai báo công cụ, nhận functionCall, trả functionResponse.
#pragma once
#include <WiFiClient.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "gemini.h" // thông tin model, key và viToAscii()

inline bool geminiPostTool(const JsonDocument& request, JsonDocument& response, String& err) {
  // Function calling cung di qua Proxy Mac nhu loi goi Gemini co ban.
  WiFiClient client;
  HTTPClient http;
  http.setConnectTimeout(10000);
  http.setTimeout(45000);
  String url = "http://host.wokwi.internal:8787/generate";
  if (!http.begin(client, url)) { err = "HTTP begin loi"; return false; }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Gemini-Model", GEMINI_MODEL);
  String payload; serializeJson(request, payload);
  int code = http.POST(payload);
  String body = http.getString();
  http.end();
  if (code != 200) { err = "HTTP " + String(code) + ": " + body.substring(0, 180); return false; }
  if (deserializeJson(response, body)) { err = "JSON Gemini bi loi"; return false; }
  err = "";
  return true;
}

inline void addToolContents(JsonDocument& req, const String& text) {
  JsonObject part = req["contents"].to<JsonArray>().add<JsonObject>();
  part["role"] = "user";
  part["parts"].to<JsonArray>().add<JsonObject>()["text"] = text;
}

inline void configureTool(JsonDocument& req, const String& sys) {
  req["system_instruction"]["parts"][0]["text"] = sys;
  JsonObject conf = req["generationConfig"].to<JsonObject>();
  conf["temperature"] = 0.25;
  conf["maxOutputTokens"] = 280;
  conf["thinkingConfig"]["thinkingLevel"] = "low";
  JsonObject tool = req["tools"].to<JsonArray>().add<JsonObject>();
  JsonObject fn = tool["functionDeclarations"].to<JsonArray>().add<JsonObject>();
  fn["name"] = "control_home";
  fn["description"] = "Thay doi trang thai cua den, quat, cua va coi khi nguoi dung yeu cau.";
  JsonObject params = fn["parameters"].to<JsonObject>();
  params["type"] = "OBJECT";
  JsonObject props = params["properties"].to<JsonObject>();
  for (const char* key : {"light", "fan", "door", "buzzer"}) {
    JsonObject p = props[key].to<JsonObject>();
    p["type"] = "INTEGER";
    p["minimum"] = 0;
    p["maximum"] = String(key) == "light" ? 255 : 1;
    p["description"] = String(key) == "light" ?
       "Do sang 0-255" : "Trang thai 0=tắt, 1=bật (cua: 0=dong, 1=mo)";
  }
  req["toolConfig"]["functionCallingConfig"]["mode"] = "AUTO";
}

inline String extractToolText(JsonDocument& response) {
  String text;
  JsonArrayConst parts = response["candidates"][0]["content"]["parts"].as<JsonArrayConst>();
  for (JsonVariantConst p : parts) if (p["text"].is<const char*>()) text += p["text"].as<String>();
  return text;
}

inline bool geminiToolFirst(const String& sys, const String& prompt, JsonDocument& response, String& err) {
  JsonDocument req;
  configureTool(req, sys);
  addToolContents(req, prompt);
  return geminiPostTool(req, response, err);
}

inline bool geminiToolFinish(const String& sys, const String& prompt,
                             JsonVariantConst modelContent, const String& callId,
                             const String& applied, JsonDocument& response, String& err) {
  JsonDocument req;
  req["system_instruction"]["parts"][0]["text"] = sys;
  req["generationConfig"]["temperature"] = 0.25;
  req["generationConfig"]["maxOutputTokens"] = 180;
  req["generationConfig"]["thinkingConfig"]["thinkingLevel"] = "low";
  addToolContents(req, prompt);
  // Giữ nguyên candidate content, kể cả thoughtSignature nếu API trả về.
  JsonObject model = req["contents"].as<JsonArray>().add<JsonObject>();
  model.set(modelContent);
  JsonObject functionResult = req["contents"].as<JsonArray>().add<JsonObject>();
  functionResult["role"] = "user";
  JsonObject responsePart = functionResult["parts"].to<JsonArray>().add<JsonObject>()["functionResponse"].to<JsonObject>();
  responsePart["name"] = "control_home";
  if (callId.length()) responsePart["id"] = callId;
  responsePart["response"]["applied"] = applied;
  return geminiPostTool(req, response, err);
}
