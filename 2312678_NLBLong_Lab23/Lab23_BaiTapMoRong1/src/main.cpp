/*
 * LAB23 - Bai tap mo rong 1 - PIR / FSM / ESP32-S3
 * Ke thua FSM: TAT -> CHUAN BI (5 s) -> CANH GAC -> BAO DONG.
 * GPIO: PIR13, LED17, buzzer18, ARM4, LCD SDA41/SCL40.
 * Khong delay() trong loop: nut ARM, PIR va canh bao hoat dong dong thoi.
 */
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#if 1 == 1
  #include <Keypad.h>
#elif 1 == 2
  #include <WiFi.h>
  #include <PubSubClient.h>
#elif 1 == 3
  #include <RTClib.h>
  #include <Preferences.h>
#endif

static constexpr uint8_t PIR_PIN = 13;
static constexpr uint8_t LED_PIN = 17;
static constexpr uint8_t BUZZER_PIN = 18;
static constexpr uint8_t BUZZER_CHANNEL = 4; // LEDC rieng cho buzzer
static constexpr uint8_t ARM_PIN = 4;
static constexpr uint32_t ARM_DELAY_MS = 5000;
#if 1 != 1
static constexpr uint32_t ALARM_HOLD_MS = 10000;
#endif
LiquidCrystal_I2C lcd(0x27,16,2);

enum class AlarmState : uint8_t { DISARMED, ARMING, ARMED, ALARM };
static AlarmState alarmState = AlarmState::DISARMED;
static uint32_t enteredMs = 0;
static uint32_t alarmCount = 0;
static uint32_t lastDisplayMs = 0;
static uint32_t lastSirenMs = 0;
static bool sirenPhase = false;
static bool displayDirty = true;
static bool buttonLastRaw = HIGH;
static bool buttonStable = HIGH;
static uint32_t buttonChangeMs = 0;

#if 1 == 1
  // GPIO5..12 doc lap voi PIR, ARM, buzzer, LED va I2C.
  static const byte KEYPAD_ROWS=4, KEYPAD_COLS=4;
  char keyMap[KEYPAD_ROWS][KEYPAD_COLS] = {
    {'1','2','3','A'}, {'4','5','6','B'}, {'7','8','9','C'}, {'*','0','#','D'}
  };
  byte keypadRowPins[KEYPAD_ROWS] = {5,6,7,8};
  byte keypadColPins[KEYPAD_COLS] = {9,10,11,12};
  Keypad keypad(makeKeymap(keyMap),keypadRowPins,keypadColPins,KEYPAD_ROWS,KEYPAD_COLS);
  const char DEMO_PIN[] = "1234"; // CHI DE MO PHONG, khong dung ma co dinh tren thiet bi that.
  char typedPin[5] = {0};
  uint8_t typedLen = 0, failedAttempts = 0;
  uint32_t lockedUntil = 0, noticeUntil = 0;
  char notice[17] = "";
  static constexpr uint32_t LOCK_MS = 20000;
#elif 1 == 2
  static const char WIFI_SSID[] = "Wokwi-GUEST";
  static const char MQTT_HOST[] = "broker.hivemq.com"; // broker CONG KHAI, demo QoS0
  static const char MQTT_TOPIC[] = "dlu/iot/2312678/lab23/alert";
  WiFiClient netClient;
  PubSubClient mqtt(netClient);
  uint32_t lastWifiTryMs = 0, lastMqttTryMs = 0;
  uint32_t pendingAlertId = 0, pendingAlertMs = 0;
#elif 1 == 3
  RTC_DS1307 rtc;
  Preferences preferences;
  bool rtcOk = false;
  char lastTimestamp[24] = "CHUA CO";
  char lastHms[9] = "--:--:--";
#endif

static const char *stateName(AlarmState s) {
  switch(s) {
    case AlarmState::DISARMED: return "TAT BAO DONG";
    case AlarmState::ARMING:   return "CHUAN BI 5 GIAY";
    case AlarmState::ARMED:    return "DANG CANH GAC";
    case AlarmState::ALARM:    return "!! CO TROM !!";
  }
  return "LOI TRANG THAI";
}

static void onAlarmEvent();

static void enterState(AlarmState next) {
  if (next == alarmState) return;
  alarmState = next;
  enteredMs = millis();
  displayDirty = true;
  Serial.printf("[FSM] %s\n", stateName(next));
  if (next != AlarmState::ALARM) {
    ledcWrite(BUZZER_CHANNEL, 0);
    digitalWrite(LED_PIN, LOW);
  } else {
    ++alarmCount;
    lastSirenMs = millis() - 250;
    sirenPhase = false;
    Serial.printf("[ALARM] PIR HIGH, lan=%lu, uptime=%lu ms\n",
                  (unsigned long)alarmCount, (unsigned long)millis());
    onAlarmEvent();
  }
}

static void onArmPressed() {
  if (alarmState == AlarmState::DISARMED) {
    enterState(AlarmState::ARMING);
  } else {
#if 1 == 1
    // Khong the tat he thong chi bang nut ARM; phai nhap ma dung tren keypad.
    Serial.println("[ARM] Vui long nhap PIN + # de tat bao dong.");
    snprintf(notice,sizeof(notice),"NHAP PIN + #");
    noticeUntil = millis() + 1500;
    displayDirty = true;
#else
    enterState(AlarmState::DISARMED);
#endif
  }
}

static void pollButton(uint32_t now) {
  bool raw = digitalRead(ARM_PIN);
  if (raw != buttonLastRaw) {
    buttonLastRaw = raw;
    buttonChangeMs = now;
  }
  if ((uint32_t)(now - buttonChangeMs) >= 45 && raw != buttonStable) {
    buttonStable = raw;
    if (raw == LOW) onArmPressed();
  }
}

#if 1 == 1
static void processKeypad() {
  char k = keypad.getKey();
  if (k == NO_KEY) return;
  uint32_t now = millis();
  if ((int32_t)(now - lockedUntil) < 0) {
    Serial.println("[PIN] Dang khoa tam thoi");
    return;
  }
  if (k == '*') {
    typedLen = 0; typedPin[0] = '\0'; displayDirty = true; return;
  }
  if (k == '#') {
    if (typedLen == 4 && strcmp(typedPin, DEMO_PIN) == 0) {
      failedAttempts = 0;
      typedLen = 0; typedPin[0] = '\0';
      notice[0] = '\0';
      Serial.println("[PIN] DUNG: huy canh bao va tat FSM.");
      enterState(AlarmState::DISARMED);
    } else {
      ++failedAttempts;
      Serial.printf("[PIN] SAI, lan thu %u\n", failedAttempts);
      snprintf(notice,sizeof(notice),"PIN SAI: %u/3",failedAttempts);
      noticeUntil = now + 1500;
      typedLen = 0; typedPin[0] = '\0';
      if (failedAttempts >= 3) {
        failedAttempts = 0;
        lockedUntil = now + LOCK_MS;
        Serial.println("[PIN] Khoa ban phim 20 giay");
      }
      displayDirty = true;
    }
    return;
  }
  if (k >= '0' && k <= '9' && typedLen < 4) {
    typedPin[typedLen++] = k;
    typedPin[typedLen] = '\0';
    displayDirty = true;
  }
}
#elif 1 == 2
static void pollNetwork(uint32_t now) {
  if (WiFi.status() != WL_CONNECTED) {
    if ((uint32_t)(now - lastWifiTryMs) >= 7000) {
      lastWifiTryMs = now;
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, "");
      Serial.println("[WiFi] Ket noi lai Wokwi-GUEST...");
    }
    return;
  }
  if (!mqtt.connected()) {
    if ((uint32_t)(now - lastMqttTryMs) >= 3000) {
      lastMqttTryMs = now;
      String id = "lab23-" + String((uint32_t)(ESP.getEfuseMac() & 0xffffffff), HEX);
      bool connected = mqtt.connect(id.c_str());
      Serial.printf("[MQTT] Ket noi: %s\n", connected ? "OK" : "LOI");
    }
    return;
  }
  mqtt.loop();
  if (pendingAlertId) {
    char json[220];
    snprintf(json,sizeof(json),
      "{\"event\":\"intrusion\",\"state\":\"ALARM\",\"count\":%lu,\"uptime_ms\":%lu,\"pir\":1}",
      (unsigned long)pendingAlertId,(unsigned long)pendingAlertMs);
    if (mqtt.publish(MQTT_TOPIC,json,false)) {
      Serial.printf("[MQTT] publish queued topic=%s payload=%s\n",MQTT_TOPIC,json);
      pendingAlertId = 0; // QoS0: phai kiem tra tai thiet bi subscriber de xac nhan da den broker.
    } else {
      Serial.println("[MQTT] publish that bai, se thu lai");
    }
  }
}
#elif 1 == 3
static void startRTC() {
  rtcOk = rtc.begin();
  if (!rtcOk) {
    Serial.println("[RTC] KHONG TIM THAY DS1307 TAI I2C 0x68");
  } else {
    if (!rtc.isrunning()) {
      Serial.println("[RTC] Clock halted: khoi tao bang ngay gio bien dich (mau)");
      rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
    Serial.println("[RTC] DS1307 da san sang");
  }
  preferences.begin("lab23-rtc", false);
  String saved = preferences.getString("last", "CHUA CO");
  saved.toCharArray(lastTimestamp,sizeof(lastTimestamp));
  if (saved.length() >= 19) {
    memcpy(lastHms,lastTimestamp+11,8);
    lastHms[8]='\0';
  }
  alarmCount = preferences.getULong("count",0);
  Serial.printf("[RTC] Ban ghi cu: %s | tong lan=%lu\n",lastTimestamp,(unsigned long)alarmCount);
}
#endif

static void onAlarmEvent() {
#if 1 == 1
  Serial.println("[PIN] Muon tat coi: 1234# (demo). * de xoa.");
#elif 1 == 2
  pendingAlertId = alarmCount;
  pendingAlertMs = millis();
  Serial.println("[MQTT] Da luu canh bao, se gui khi ket noi thanh cong.");
#elif 1 == 3
  if (!rtcOk) {
    Serial.println("[RTC] Khong ghi duoc moc thoi gian: chua co DS1307");
    return;
  }
  DateTime dt = rtc.now();
  snprintf(lastTimestamp,sizeof(lastTimestamp),"%04u-%02u-%02u %02u:%02u:%02u",
    dt.year(),dt.month(),dt.day(),dt.hour(),dt.minute(),dt.second());
  snprintf(lastHms,sizeof(lastHms),"%02u:%02u:%02u",dt.hour(),dt.minute(),dt.second());
  preferences.putString("last",lastTimestamp);
  preferences.putULong("count",alarmCount);
  Serial.printf("[RTC ALARM] #%lu TIME=%s (luu NVS)\n",
                (unsigned long)alarmCount,lastTimestamp);
#endif
}

static void drawDisplay(uint32_t now, bool motion) {
#if 1 == 2
  (void)motion;
#endif
  if (!displayDirty && (uint32_t)(now - lastDisplayMs) < 300) return;
  lastDisplayMs = now;
  displayDirty = false;
  char line[17];
  snprintf(line,sizeof(line),"%-16.16s",stateName(alarmState));
  lcd.setCursor(0,0);lcd.print(line);
#if 1 == 1
  if ((int32_t)(now - lockedUntil) < 0) {
    snprintf(line,sizeof(line),"KHOA: %2lus",(unsigned long)((lockedUntil-now+999)/1000));
  } else if ((int32_t)(now - noticeUntil) < 0) {
    snprintf(line,sizeof(line),"%-16.16s",notice);
  } else if (typedLen) {
    char stars[5]="****";
    stars[typedLen]='\0';
    snprintf(line,sizeof(line),"PIN: %s  (# OK)",stars);
  } else {
    snprintf(line,sizeof(line),"Lan:%-3lu PIR:%s",(unsigned long)alarmCount,motion?"ON":"OFF");
  }
#elif 1 == 2
  if (alarmState == AlarmState::ALARM && pendingAlertId) {
    snprintf(line,sizeof(line),"DANG CHO MQTT");
  } else if (WiFi.status() == WL_CONNECTED && mqtt.connected()) {
    snprintf(line,sizeof(line),"MQTT OK Lan:%-3lu",(unsigned long)alarmCount);
  } else {
    snprintf(line,sizeof(line),"MQTT MAT KET NOI");
  }
#elif 1 == 3
  if (!rtcOk) {
    snprintf(line,sizeof(line),"RTC CHUA KET");
  } else if (alarmCount > 0 && (alarmState == AlarmState::ALARM || (now/3000)%2==0)) {
    snprintf(line,sizeof(line),"GHI %s",lastHms);
  } else {
    snprintf(line,sizeof(line),"Lan:%-3lu PIR:%s",(unsigned long)alarmCount,motion?"ON":"OFF");
  }
#endif
  char padded[17];
  snprintf(padded,sizeof(padded),"%-16.16s",line);
  lcd.setCursor(0,1);lcd.print(padded);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN,INPUT);
  pinMode(LED_PIN,OUTPUT);
  pinMode(BUZZER_PIN,OUTPUT);
  pinMode(ARM_PIN,INPUT_PULLUP);
  digitalWrite(LED_PIN,LOW);
  ledcSetup(BUZZER_CHANNEL, 2000, 8);
  ledcAttachPin(BUZZER_PIN, BUZZER_CHANNEL);
  ledcWrite(BUZZER_CHANNEL, 0);
  Wire.begin(41,40);
  lcd.init();lcd.backlight();
#if 1 == 2
  mqtt.setServer(MQTT_HOST,1883);
  mqtt.setSocketTimeout(2);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID,"");
  lastWifiTryMs=millis();
  Serial.printf("[MQTT] Topic canh bao: %s\n",MQTT_TOPIC);
#elif 1 == 3
  startRTC();
#endif
  Serial.printf("[FSM] Khoi dong: %s\n",stateName(alarmState));
  drawDisplay(millis(),false);
}

void loop() {
  uint32_t now = millis();
  pollButton(now);
#if 1 == 1
  processKeypad();
#elif 1 == 2
  pollNetwork(now);
#endif
  bool motion = (digitalRead(PIR_PIN)==HIGH);
  if (alarmState == AlarmState::ARMING && (uint32_t)(now-enteredMs)>=ARM_DELAY_MS) {
    enterState(AlarmState::ARMED);
  }
  if (alarmState == AlarmState::ARMED && motion) {
    enterState(AlarmState::ALARM);
  }
  if (alarmState == AlarmState::ALARM) {
    if ((uint32_t)(now-lastSirenMs)>=250) {
      lastSirenMs=now;
      sirenPhase=!sirenPhase;
      ledcWriteTone(BUZZER_CHANNEL, sirenPhase ? 1800 : 1200);
      digitalWrite(LED_PIN,sirenPhase?HIGH:LOW);
    }
#if 1 != 1
    if ((uint32_t)(now-enteredMs)>=ALARM_HOLD_MS && !motion) {
      enterState(AlarmState::ARMED); // giong bai goc, neu da het chuyen dong
    }
#endif
  }
  drawDisplay(now,motion);
}
