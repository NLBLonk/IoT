/*
 * LAB 07 - Buzzer: phát nốt nhạc, mini piano 3 phím, phát giai điệu
 * Buzzer GPIO18. BTN1 GPIO4 = Do, BTN2 GPIO5 = Mi, BTN3 GPIO6 = Sol.
 * Nhấn đồng thời BTN1 + BTN3 để phát bài "Happy Birthday".
 */
#include <Arduino.h>

#define BUZZER 18
const int BTN[3] = {4, 5, 6};
const int NOTE_FREQ[3] = {262, 330, 392};      // C4, E4, G4
const char* NOTE_NAME[3] = {"Do", "Mi", "Sol"};

// Giai điệu Happy Birthday (tần số Hz, 0 = nghỉ) và độ dài (ms)
const int MELODY[] = {262,262,294,262,349,330, 0, 262,262,294,262,392,349, 0,
                      262,262,523,440,349,330,294, 0, 466,466,440,349,392,349};
const int DUR[]    = {300,150,450,450,450,900,200,300,150,450,450,450,900,200,
                      300,150,450,450,450,450,900,200,300,150,450,450,450,900};
const int MELODY_LEN = sizeof(MELODY) / sizeof(MELODY[0]);

void playMelody() {
  Serial.println("Phat Happy Birthday...");
  for (int i = 0; i < MELODY_LEN; i++) {
    if (MELODY[i]) tone(BUZZER, MELODY[i]); else noTone(BUZZER);
    delay(DUR[i]);            // dùng delay ở đây chấp nhận được: đang "biểu diễn"
    noTone(BUZZER);
    delay(40);
  }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 3; i++) pinMode(BTN[i], INPUT_PULLUP);
  Serial.println("LAB 07 - Mini piano. BTN1+BTN3 = giai dieu");
}

void loop() {
  bool p[3];
  for (int i = 0; i < 3; i++) p[i] = digitalRead(BTN[i]) == LOW;

  if (p[0] && p[2]) { playMelody(); while (digitalRead(BTN[0]) == LOW || digitalRead(BTN[2]) == LOW) delay(10); return; }

  static int playing = -1;
  int now = -1;
  for (int i = 0; i < 3; i++) if (p[i]) { now = i; break; }
  if (now != playing) {
    playing = now;
    if (now >= 0) { tone(BUZZER, NOTE_FREQ[now]); Serial.printf("Not %s (%d Hz)\n", NOTE_NAME[now], NOTE_FREQ[now]); }
    else noTone(BUZZER);
  }
}
