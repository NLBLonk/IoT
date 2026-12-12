
/*
 * LAB 27 - MQ-2: Bao ro ri khi gas
 * Ban dieu chinh de kiem thu tren Wokwi
 * AOUT: GPIO2, DOUT: GPIO15, buzzer: GPIO18
 * LED do: GPIO17, relay: GPIO39, LCD I2C: SDA41/SCL40
 * Luu y: nguong 1.03 va 1.08 chi phuc vu mo phong.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define GAS_AOUT   2
#define GAS_DOUT  15
#define BUZZER    18
#define LED_PIN   17
#define RELAY_PIN 39

#define BUZZER_CHANNEL 0
#define BUZZER_FREQ    2200

LiquidCrystal_I2C lcd(0x27, 16, 2);

float baseline = 1.0f;
const char* LEVEL_NAME[] = {"AN TOAN", "CHU Y", "NGUY HIEM"};

int readAvg() {
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(GAS_AOUT);
  }
  return sum / 10;
}

void setupBuzzer() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  if (!ledcAttach(BUZZER, BUZZER_FREQ, 8)) {
    Serial.println("Khong khoi tao duoc PWM buzzer");
  }
#else
  ledcSetup(BUZZER_CHANNEL, BUZZER_FREQ, 8);
  ledcAttachPin(BUZZER, BUZZER_CHANNEL);
#endif
}

void setBuzzer(bool on) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(BUZZER, on ? BUZZER_FREQ : 0);
#else
  ledcWriteTone(BUZZER_CHANNEL, on ? BUZZER_FREQ : 0);
#endif
}

void setup() {
  Serial.begin(115200);

  pinMode(GAS_DOUT, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);
  digitalWrite(RELAY_PIN, LOW);

  setupBuzzer();

  Wire.begin(41, 40);
  lcd.init();
  lcd.backlight();
  lcd.print("Hieu chuan...");

  // Hieu chuan trong 3 giay dau
  long sum = 0;
  for (int i = 0; i < 30; i++) {
    sum += readAvg();
    delay(100);
  }

  baseline = sum / 30.0f;
  if (baseline < 1.0f) baseline = 1.0f;

  Serial.printf("Baseline ADC = %.0f\n", baseline);
  lcd.clear();
}

void loop() {
  static unsigned long lastRead = 0;
  static int previousLevel = 0;

  if (millis() - lastRead < 300) return;
  lastRead = millis();

  const int raw = readAvg();
  const float ratio = raw / baseline;

  // Nguong kiem thu tren Wokwi
  const int level = (ratio < 1.03f) ? 0 :
                    (ratio < 1.08f) ? 1 : 2;

  const bool dout = digitalRead(GAS_DOUT);

  // Bat quat khi co canh bao
  digitalWrite(RELAY_PIN, level >= 1 ? HIGH : LOW);

  // LED sang khi CHU Y, nhap nhay khi NGUY HIEM
  digitalWrite(
    LED_PIN,
    level == 2 ? ((millis() / 200) % 2) : (level == 1)
  );

  // Buzzer chi bat khi NGUY HIEM
  if ((level == 2) != (previousLevel == 2)) {
    setBuzzer(level == 2);
  }
  previousLevel = level;

  lcd.setCursor(0, 0);
  lcd.printf("ADC:%4d x%.2f  ", raw, ratio);

  lcd.setCursor(0, 1);
  lcd.printf("%-9s Q:%-2s ",
             LEVEL_NAME[level],
             level ? "ON" : "--");

  Serial.printf(
    "adc:%d ratio:%.2f level:%d dout:%d\n",
    raw, ratio, level, dout
  );
}
