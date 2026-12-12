/*
 * LAB 07 - BAI TAP MO RONG 1: PLAYMELODY KHONG CHAN
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 * Buzzer (+/-): GPIO18/GND. DO: GPIO4, MI: GPIO5, SOL: GPIO6.
 * Nut noi GND, su dung INPUT_PULLUP.
 * Nhan tung phim: phat C4/E4/G4. DO + SOL: Happy Birthday.
 * Phat giai dieu bang may trang thai va millis(), khong dung delay().
 * Moi not ket thuc co 40 ms nghi nhu bai goc; khong lap lai khi giu phim.
 * Trong khi phat giai dieu, khong phat not don (tranh tranh chap buzzer).
 * Serial su dung \r\n.
 */
#include <Arduino.h>

#define BUZZER 18
const int BTN[3] = {4, 5, 6};
const int NOTE_FREQ[3] = {262, 330, 392};
const char* NOTE_NAME[3] = {"Do", "Mi", "Sol"};

const int MELODY[] = {262,262,294,262,349,330, 0, 262,262,294,262,392,349, 0,
                      262,262,523,440,349,330,294, 0, 466,466,440,349,392,349};
const int DUR[]    = {300,150,450,450,450,900,200,300,150,450,450,450,900,200,
                      300,150,450,450,450,450,900,200,300,150,450,450,450,900};
const int MELODY_LEN = sizeof(MELODY) / sizeof(MELODY[0]);

bool melodyPlaying = false;
bool gapPhase = false;
bool comboLatched = false;
int melodyIndex = 0;
int playing = -1;
unsigned long phaseStart = 0;

void playCurrentNote(unsigned long now) {
  phaseStart = now;
  gapPhase = false;
  if (MELODY[melodyIndex] > 0) tone(BUZZER, MELODY[melodyIndex]);
  else noTone(BUZZER);
}

// Bat dau giai dieu, khong cho doi bang delay().
void playMelody(unsigned long now) {
  melodyPlaying = true;
  melodyIndex = 0;
  playing = -1;
  Serial.print("Phat Happy Birthday...\r\n");
  playCurrentNote(now);
}

void updateMelody(unsigned long now) {
  if (!melodyPlaying) return;

  if (!gapPhase) {
    if (now - phaseStart >= (unsigned long)DUR[melodyIndex]) {
      noTone(BUZZER);
      gapPhase = true;
      phaseStart = now;
    }
  } else if (now - phaseStart >= 40UL) {
    melodyIndex++;
    if (melodyIndex >= MELODY_LEN) {
      melodyPlaying = false;
      noTone(BUZZER);
      Serial.print("Ket thuc Happy Birthday\r\n");
    } else {
      playCurrentNote(now);
    }
  }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 3; i++) pinMode(BTN[i], INPUT_PULLUP);
  noTone(BUZZER);
  Serial.print("LAB 07 - MO RONG 1: MELODY KHONG CHAN\r\n");
}

void loop() {
  unsigned long now = millis();
  bool p[3];
  for (int i = 0; i < 3; i++) p[i] = digitalRead(BTN[i]) == LOW;

  // Chi bat dau mot lan cho moi lan nhan dong thoi DO + SOL.
  bool combo = p[0] && p[2];
  if (!combo) comboLatched = false;
  if (combo && !comboLatched && !melodyPlaying) {
    comboLatched = true;
    playMelody(now);
  }

  if (melodyPlaying) {
    updateMelody(now);
    return;
  }
  if (combo) {
    if (playing >= 0) noTone(BUZZER);
    playing = -1;
    return;
  }

  int selected = -1;
  for (int i = 0; i < 3; i++) if (p[i]) { selected = i; break; }
  if (selected != playing) {
    playing = selected;
    if (selected >= 0) {
      tone(BUZZER, NOTE_FREQ[selected]);
      Serial.printf("Not %s (%d Hz)\r\n", NOTE_NAME[selected], NOTE_FREQ[selected]);
    } else noTone(BUZZER);
  }
}
