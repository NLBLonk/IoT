/*
 * LAB 07 - BAI TAP MO RONG 2: BIEN TRO CHUYEN QUANG TAM
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 * Buzzer GPIO18. DO GPIO4, MI GPIO5, SOL GPIO6 (INPUT_PULLUP).
 * Bien tro: SIG GPIO1 (ADC1), VCC 3V3, GND GND.
 * ADC 0..1364: octave 3; 1365..2729: octave 4; 2730..4095: octave 5.
 * Nhac phim va Happy Birthday cung dich quang tam theo bien tro.
 * Giu cach phat melody cua bai goc; thay doi octave truoc khi phat.
 * Serial su dung \r\n.
 */
#include <Arduino.h>

#define BUZZER 18
#define POT_PIN 1
const int BTN[3] = {4, 5, 6};
const char* NOTE_NAME[3] = {"Do", "Mi", "Sol"};
const int NOTES[3][3] = {
  {131, 165, 196},  // C3, E3, G3
  {262, 330, 392},  // C4, E4, G4
  {523, 659, 784}   // C5, E5, G5
};

const int MELODY[] = {262,262,294,262,349,330, 0, 262,262,294,262,392,349, 0,
                      262,262,523,440,349,330,294, 0, 466,466,440,349,392,349};
const int DUR[] = {300,150,450,450,450,900,200,300,150,450,450,450,900,200,
                   300,150,450,450,450,450,900,200,300,150,450,450,450,900};
const int MELODY_LEN = sizeof(MELODY) / sizeof(MELODY[0]);

int octave = 4;
int playing = -1;
bool comboLatched = false;

int readOctave() {
  int raw = analogRead(POT_PIN);
  if (raw < 1365) return 3;
  if (raw < 2730) return 4;
  return 5;
}

// Dich tan so melody 1 octave xuong/len; 0 la not nghi.
int shiftMelodyFreq(int hz, int selectedOctave) {
  if (hz == 0) return 0;
  if (selectedOctave == 3) return (hz + 1) / 2;
  if (selectedOctave == 5) return hz * 2;
  return hz;
}

void playMelody(int selectedOctave) {
  Serial.printf("Phat Happy Birthday - octave %d\r\n", selectedOctave);
  for (int i = 0; i < MELODY_LEN; i++) {
    int hz = shiftMelodyFreq(MELODY[i], selectedOctave);
    if (hz > 0) tone(BUZZER, hz);
    else noTone(BUZZER);
    delay(DUR[i]);             // Giu co che giai dieu cua bai goc (bai 2 khong yeu cau non-blocking).
    noTone(BUZZER);
    delay(40);
  }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 3; i++) pinMode(BTN[i], INPUT_PULLUP);
  analogReadResolution(12);
  octave = readOctave();
  Serial.print("LAB 07 - MO RONG 2: CHUYEN QUANG TAM\r\n");
  Serial.printf("Quang tam ban dau: %d\r\n", octave);
}

void loop() {
  int nextOctave = readOctave();
  if (nextOctave != octave) {
    octave = nextOctave;
    Serial.printf("Chon quang tam %d\r\n", octave);
    playing = -1;  // Cho phep cap nhat nốt khi van dang giu phim.
  }

  bool p[3];
  for (int i = 0; i < 3; i++) p[i] = digitalRead(BTN[i]) == LOW;
  bool combo = p[0] && p[2];
  if (!combo) comboLatched = false;
  if (combo && !comboLatched) {
    comboLatched = true;
    playing = -1;
    playMelody(octave);
    return;
  }
  if (combo) {
    noTone(BUZZER);
    playing = -1;
    return;
  }

  int selected = -1;
  for (int i = 0; i < 3; i++) if (p[i]) { selected = i; break; }
  if (selected != playing) {
    playing = selected;
    if (selected >= 0) {
      int hz = NOTES[octave - 3][selected];
      tone(BUZZER, hz);
      Serial.printf("Not %s%d (%d Hz)\r\n", NOTE_NAME[selected], octave, hz);
    } else noTone(BUZZER);
  }
}
