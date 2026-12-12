/*
 * LAB 27 - BAI TAP MO RONG 3: NUT TAT COI, QUAT VAN CHAY
 * ESP32-S3 | MQ-2: AOUT GPIO2, DOUT GPIO15
 * LCD I2C: SDA41, SCL40 | Buzzer GPIO18 | LED GPIO17
 * Relay PNP GPIO39 | Nut tat coi GPIO4 (INPUT_PULLUP)
 *
 * Nguong 1.03 / 1.08 chi dung cho mo phong Wokwi.
 * KHONG dung mo hinh nay lam thiet bi bao khi gas ngoai doi thuc.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define MQ2_AOUT      2
#define MQ2_DOUT     15
#define LED_RED      17
#define BUZZER_PIN   18
#define RELAY_PIN    39
#define MUTE_BUTTON   4
#define I2C_SDA      41
#define I2C_SCL      40

LiquidCrystal_I2C lcd(0x27, 16, 2);

enum GasLevel { SAFE = 0, WARNING = 1, DANGER = 2 };
GasLevel gasLevel = SAFE;

const uint32_t CALIBRATION_MS = 3000, SAMPLE_MS = 100,DISPLAY_MS = 300, LOG_MS = 1000;
const uint8_t BUZZER_CH = 0;

uint32_t calibrationStart = 0, lastSample = 0, lastDisplay = 0, lastLog = 0, calibrationSum = 0;
uint16_t calibrationCount = 0;
float baselineADC = 1.0f, ratio = 1.0f;
int rawADC = 0;
bool calibrated = false;
bool buzzerMuted = false;

bool lastButtonRead = HIGH, buttonStable = HIGH;
uint32_t buttonChangedAt = 0;
bool buzzerWasOn = false;
bool buzzerReady = false;

const char* levelName(GasLevel level) {
  switch (level) {
    case WARNING: return "CHU Y";
    case DANGER:  return "NGUY HIEM";
    default:      return "AN TOAN";
  }
}

void displayLine(uint8_t row, const char* text) {
  char line[17];
  snprintf(line, sizeof(line), "%-16.16s", text);
  lcd.setCursor(0, row);
  lcd.print(line);
}

void setupBuzzer() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  buzzerReady = ledcAttach(BUZZER_PIN, 1900, 8);
#else
  ledcSetup(BUZZER_CH, 1900, 8);
  ledcAttachPin(BUZZER_PIN, BUZZER_CH);
  buzzerReady = true;
#endif
  if (!buzzerReady) {
    Serial.print("LOI: khong khoi tao duoc buzzer LEDC\r\n");
  }
}

void setBuzzer(bool enabled) {
  if (!buzzerReady) return;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(BUZZER_PIN, enabled ? 1900 : 0);
#else
  ledcWriteTone(BUZZER_CH, enabled ? 1900 : 0);
#endif
}

void sampleGas() {
  rawADC = analogRead(MQ2_AOUT);

  if (!calibrated) {
    calibrationSum += (uint32_t)rawADC;
    calibrationCount++;
    if (millis() - calibrationStart >= CALIBRATION_MS) {
      baselineADC = calibrationCount ? (float)calibrationSum / calibrationCount : 1.0f;
      if (baselineADC < 1.0f) baselineADC = 1.0f;
      calibrated = true;
      Serial.printf("Hieu chuan: ADC nen=%.1f (%u mau)\r\n", baselineADC, calibrationCount);
    }
    return;
  }

  ratio = (float)rawADC / baselineADC;
  GasLevel oldLevel = gasLevel;
  gasLevel = ratio >= 1.08f ? DANGER : (ratio >= 1.03f ? WARNING : SAFE);

  if (gasLevel != oldLevel) {
    // Roi muc nguy hiem -> huy mute; lan nguy hiem sau se keu lai.
    if (gasLevel != DANGER) buzzerMuted = false;
    Serial.printf("DOI MUC: %s -> %s | ADC=%d | ratio=%.2f\r\n",
                  levelName(oldLevel), levelName(gasLevel), rawADC, ratio);
  }
}

void checkMuteButton() {
  bool pressed = digitalRead(MUTE_BUTTON);
  if (pressed != lastButtonRead) {
    lastButtonRead = pressed;
    buttonChangedAt = millis();
  }
  if (millis() - buttonChangedAt >= 50 && pressed != buttonStable) {
    buttonStable = pressed;
    if (pressed == LOW && calibrated && gasLevel == DANGER && !buzzerMuted) {
      buzzerMuted = true;
      Serial.print("DA TAT COI - QUAT VAN CHAY\r\n");
    }
  }
}

void updateAlarmOutputs() {
  bool fanOn = calibrated && gasLevel >= WARNING;
  bool danger = calibrated && gasLevel == DANGER;

  // Relay trong diagram.json co transistor="pnp": HIGH dong COM-NO.
  digitalWrite(RELAY_PIN, fanOn ? HIGH : LOW);
  // LED bao nguy hiem van nhap nhay khi da tat coi.
  digitalWrite(LED_RED, danger && ((millis() / 250) % 2));

  // Chi im lang am thanh, KHONG tat quat/LED khi nhan nut.
  bool buzzerOn = danger && !buzzerMuted && (millis() % 700 < 280);
  if (buzzerOn != buzzerWasOn) {
    setBuzzer(buzzerOn);
    buzzerWasOn = buzzerOn;
  }
}

void displayStatus() {
  char line[32];
  if (!calibrated) {
    displayLine(0, "MQ-2 HIEU CHUAN");
    uint32_t elapsed = millis() - calibrationStart;
    unsigned remain = elapsed >= CALIBRATION_MS ? 0 :
                      (CALIBRATION_MS - elapsed + 999) / 1000;
    snprintf(line, sizeof(line), "Con %u giay", remain);
    displayLine(1, line);
    return;
  }

  snprintf(line, sizeof(line), "MQ2 %s", levelName(gasLevel));
  displayLine(0, line);
  snprintf(line, sizeof(line), "QUAT:%s COI:%s", gasLevel >= WARNING ? "ON" : "OFF", 
           gasLevel == DANGER && !buzzerMuted ? "ON" : "OFF");
  displayLine(1, line);
}

void setup() {
  Serial.begin(115200);
  pinMode(MQ2_DOUT, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(MUTE_BUTTON, INPUT_PULLUP);
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(LED_RED, LOW);
  analogReadResolution(12);
  analogSetPinAttenuation(MQ2_AOUT, ADC_11db);
  setupBuzzer();

  Wire.begin(I2C_SDA, I2C_SCL);
  lcd.init();
  lcd.backlight();
  calibrationStart = millis();
  Serial.print("LAB 27 - MO RONG 3 - NUT TAT COI\r\n");
  Serial.print("Hieu chuan 3 giay: giu MQ-2 o 400 ppm.\r\n");
  displayStatus();
}

void loop() {
  uint32_t now = millis();
  if (now - lastSample >= SAMPLE_MS) {
    lastSample = now;
    sampleGas();
  }
  checkMuteButton();
  updateAlarmOutputs();
  if (now - lastDisplay >= DISPLAY_MS) {
    lastDisplay = now;
    displayStatus();
  }
  if (calibrated && now - lastLog >= LOG_MS) {
    lastLog = now;
    Serial.printf("ADC=%d x%.2f | %s | QUAT=%s | COI=%s\r\n", rawADC, ratio, levelName(gasLevel),
                  gasLevel >= WARNING ? "ON" : "OFF", gasLevel == DANGER && !buzzerMuted ? "ON" : "OFF");
  }
}
