/*
 * LAB 52 - Gọi mô hình ngôn ngữ lớn (Gemini API) từ ESP32: "trợ lý môi trường" dựa trên dữ liệu cảm biến
 * DHT22 GPIO14 | LDR GPIO2 | MQ-2 AOUT GPIO9 | LCD2004 | BTN1 GPIO4: hỏi AI | BTN2 GPIO5: cuộn câu trả lời
 * Cấu hình: copy include/secrets_example.h -> include/secrets.h, điền GEMINI_API_KEY.
 * Câu trả lời đầy đủ (có dấu) in ra Serial; LCD hiển thị bản bỏ dấu, cuộn được.
 */
#include <WiFi.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <math.h>
#include "gemini.h"

#define DHT_PIN 14
#define LDR_PIN 2
#define GAS_PIN 9
#define BTN_ASK 4
#define BTN_SCROLL 5
LiquidCrystal_I2C lcd(0x27, 20, 4);
DHT dht(DHT_PIN, DHT22);
String answer; int scrollLine = 0;
int gasBaseline = 0;
// Chi hoi tu dong khi bat thuong lien tiep va toi thieu 60 giay moi lan.
constexpr unsigned long AUTO_CHECK_MS = 1000UL;
constexpr unsigned long AUTO_COOLDOWN_MS = 60000UL;
constexpr uint8_t AUTO_CONSECUTIVE = 3;
unsigned long lastAutoCheck = 0, lastAutoAsk = 0;
bool hasAutoAsked = false;
uint8_t abnormalStreak = 0;

// Khong goi API neu so do vo ly, tranh ket luan tu du lieu sensor bi loi.
String detectEnvironmentAlert(float t, float h, int gas, float lux) {
  if (!isfinite(t) || !isfinite(h) || !isfinite(lux)) return "";
  if (gasBaseline > 0 && gas > gasBaseline + 400 && gas > gasBaseline * 1.8f)
    return "Khi gas tang cao so voi muc nen";
  if (t >= 35.0f) return "Nhiet do phong cao (>=35 C)";
  if (h >= 85.0f) return "Do am qua cao (>=85%)";
  if (h <= 25.0f) return "Do am qua thap (<=25%)";
  if (lux < 10.0f) return "Phong thieu anh sang (<10 lux)";
  return "";
}

const char* SYSTEM_PROMPT =
  "Bạn là trợ lý môi trường trong phòng học tại Đà Lạt. Dựa trên số liệu cảm biến, hãy đánh giá ngắn gọn "
  "mức độ thoải mái và an toàn, rồi đưa ra tối đa 2 lời khuyên cụ thể. Trả lời tiếng Việt, tối đa 60 từ, "
  "không dùng markdown. Nếu số liệu bất thường (cảm biến lỗi), hãy nói rõ.";

float readLux() {
  float v = analogRead(LDR_PIN) / 4095.0 * 3.3; if (v > 3.29) v = 3.29;
  float r = 2000 * v / (1 - v / 3.3);
  return pow(50e3 * pow(10, 0.7) / r, 1 / 0.7);
}

// Chia chuỗi ASCII thành các dòng 20 ký tự, ngắt tại dấu cách
int wrapLines(const String& s, String lines[], int maxLines) {
  int n = 0, i = 0;
  while (i < (int)s.length() && n < maxLines) {
    int end = min(i + 20, (int)s.length());
    if (end < (int)s.length()) { int sp = s.lastIndexOf(' ', end); if (sp > i) end = sp; }
    lines[n++] = s.substring(i, end); i = end; while (i < (int)s.length() && s[i] == ' ') i++;
  }
  return n;
}

void showAnswer() {
  String lines[30]; int n = wrapLines(viToAscii(answer), lines, 30);
  if (scrollLine > max(0, n - 3)) scrollLine = 0;
  lcd.clear(); lcd.setCursor(0, 0); lcd.print("AI tra loi:");
  for (int r = 0; r < 3; r++) if (scrollLine + r < n) { lcd.setCursor(0, r + 1); lcd.print(lines[scrollLine + r]); }
}

void askAI(bool automatic = false, const String& reason = "") {
  float t = dht.readTemperature(), h = dht.readHumidity(), lux = readLux();
  int gas = analogRead(GAS_PIN);
  char user[256];
  snprintf(user, sizeof(user),
           "Số liệu hiện tại: nhiệt độ %.1f °C, độ ẩm %.0f %%, ánh sáng %.0f lux, khí gas ADC %d (mức nền %d, gấp %.1f lần).",
           t, h, lux, gas, gasBaseline, gas / (float)max(gasBaseline, 1));
  String prompt = String(user);
  if (automatic) prompt += String(" Canh bao tu dong: ") + reason + ". Hay uu tien huong dan xu ly an toan.";
  Serial.printf("\n>> [%s] %s\n", automatic ? "AUTO" : "ASK", prompt.c_str());
  lcd.clear(); lcd.print("Dang hoi Gemini..."); lcd.setCursor(0, 1); lcd.printf("%.1fC %.0f%% %.0flx", t, h, lux);
  unsigned long t0 = millis();
  String err;
  answer = geminiGenerate(SYSTEM_PROMPT, prompt, false, err, 300);
  if (answer.isEmpty()) { answer = "Loi: " + err; Serial.println(answer); }
  else Serial.printf("<< (%lu ms) %s\n", millis() - t0, answer.c_str());
  scrollLine = 0; showAnswer();
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_ASK, INPUT_PULLUP); pinMode(BTN_SCROLL, INPUT_PULLUP);
  dht.begin();
  Wire.begin(41, 40); lcd.init(); lcd.backlight();
  long s = 0; for (int i = 0; i < 10; i++) { s += analogRead(GAS_PIN); delay(30); } gasBaseline = s / 10;
  lcd.print("Ket noi WiFi...");
  WiFi.begin("Wokwi-GUEST", "");
  while (WiFi.status() != WL_CONNECTED) delay(300);
  lcd.clear(); lcd.print("San sang!"); lcd.setCursor(0, 1); lcd.print("BTN1: hoi AI");
  lcd.setCursor(0, 2); lcd.print("BTN2: cuon chu");
  if (String(GEMINI_API_KEY).startsWith("DIEN_")) { lcd.setCursor(0, 3); lcd.print("CHUA CO API KEY!"); }
}

void loop() {
  static int l1 = HIGH, l2 = HIGH; static unsigned long t1 = 0, t2 = 0;
  int b1 = digitalRead(BTN_ASK), b2 = digitalRead(BTN_SCROLL);
  if (b1 != l1 && millis() - t1 > 50) { t1 = millis(); l1 = b1; if (b1 == LOW) askAI(); }
  // Kiem tra 1 lan/giay, phai co 3 mau bat thuong lien tiep moi duoc hoi.
  if (millis() - lastAutoCheck >= AUTO_CHECK_MS) {
    lastAutoCheck = millis();
    String reason = detectEnvironmentAlert(dht.readTemperature(), dht.readHumidity(),
                                            analogRead(GAS_PIN), readLux());
    if (reason.length()) {
      if (abnormalStreak < AUTO_CONSECUTIVE) abnormalStreak++;
    } else abnormalStreak = 0;
    if (abnormalStreak >= AUTO_CONSECUTIVE &&
        (!hasAutoAsked || millis() - lastAutoAsk >= AUTO_COOLDOWN_MS)) {
      if (WiFi.status() == WL_CONNECTED &&
          !String(GEMINI_API_KEY).startsWith("DIEN_")) {
        lastAutoAsk = millis();  // dat truoc khi goi HTTP, khong lap request khi loi
        hasAutoAsked = true;
        Serial.printf("[AUTO] %s; cooldown 60 s\n", reason.c_str());
        askAI(true, reason);
      } else {
        Serial.println("[AUTO] Chua co WiFi/API key, tam khong goi Gemini");
      }
    }
  }
  if (b2 != l2 && millis() - t2 > 50) { t2 = millis(); l2 = b2; if (b2 == LOW && answer.length()) { scrollLine++; showAnswer(); } }
}
