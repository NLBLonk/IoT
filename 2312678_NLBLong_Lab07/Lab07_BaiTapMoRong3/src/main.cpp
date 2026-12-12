/*
 * LAB 07 - BAI TAP MO RONG 3: GHI NOT VA PHAT LAI
 * Board: ESP32-S3-DevKitC-1 (Wokwi + PlatformIO).
 * Buzzer: GPIO18. DO: GPIO4, MI: GPIO5, SOL: GPIO6 (INPUT_PULLUP).
 * Nhan tung phim: nghe not va ghi lai (toi da 32 not vao RAM).
 * Tha phim de luu do dai not; khoang nghi giua hai not cung duoc luu.
 * Nhan dong thoi DO + MI: phat lai chuoi da ghi (khong dung delay()).
 * Nhan dong thoi DO + SOL: phat Happy Birthday nhu bai goc.
 * Sau reset board du lieu trong RAM mat di; khong can them linh kien.
 * Loc doi phim 40 ms va dung millis(); Serial su dung \r\n.
 */
#include <Arduino.h>

#define BUZZER 18
const int BTN[3] = {4, 5, 6};
const int NOTE_FREQ[3] = {262, 330, 392};
const char* NOTE_NAME[3] = {"Do", "Mi", "Sol"};

const int MELODY[] = {262,262,294,262,349,330, 0, 262,262,294,262,392,349, 0,
                      262,262,523,440,349,330,294, 0, 466,466,440,349,392,349};
const int DUR[] = {300,150,450,450,450,900,200,300,150,450,450,900,200,
                   300,150,450,450,450,450,900,200,300,150,450,450,450,900};
const int MELODY_LEN = sizeof(MELODY) / sizeof(MELODY[0]);

const unsigned long DEBOUNCE_MS = 40;
const int MAX_NOTES = 32;
struct SavedNote {
  uint8_t key;
  unsigned long duration;
  unsigned long gapBefore;
};
SavedNote notes[MAX_NOTES];
int noteCount = 0;
int activeKey = -1;
unsigned long noteStart = 0;
unsigned long lastNoteEnd = 0;

// Theo doi trang thai nhan da chong doi.
int stable[3] = {HIGH, HIGH, HIGH};
int lastRaw[3] = {HIGH, HIGH, HIGH};
unsigned long lastChange[3] = {0, 0, 0};

void updateButtons(unsigned long now) {
  for (int i = 0; i < 3; i++) {
    int raw = digitalRead(BTN[i]);
    if (raw != lastRaw[i]) {
      lastRaw[i] = raw;
      lastChange[i] = now;
    }
    if (now - lastChange[i] >= DEBOUNCE_MS) stable[i] = raw;
  }
}

void discardCurrentNote() {
  if (activeKey >= 0) noTone(BUZZER);
  activeKey = -1;
}

void finishCurrentNote(unsigned long now) {
  if (activeKey < 0) return;
  noTone(BUZZER);
  if (noteCount < MAX_NOTES) {
    unsigned long duration = now - noteStart;
    if (duration < 60) duration = 60;
    if (duration > 5000) duration = 5000;
    unsigned long gap = (noteCount == 0) ? 0 : noteStart - lastNoteEnd;
    if (gap > 5000) gap = 5000;
    notes[noteCount].key = (uint8_t)activeKey;
    notes[noteCount].duration = duration;
    notes[noteCount].gapBefore = gap;
    noteCount++;
    Serial.printf("Da ghi %s (%lu ms), tong %d/%d not\r\n",
                  NOTE_NAME[activeKey], duration, noteCount, MAX_NOTES);
    lastNoteEnd = now;
  } else {
    Serial.print("Bo nho 32 not da day. Khoi dong lai de ghi tu dau.\r\n");
  }
  activeKey = -1;
}

enum PlaybackMode { IDLE, BIRTHDAY, REPLAY };
PlaybackMode mode = IDLE;
int playIndex = 0;
bool inGap = false;
unsigned long phaseStart = 0;
bool replayLatched = false;
bool birthdayLatched = false;

void startBirthday(unsigned long now) {
  mode = BIRTHDAY;
  playIndex = 0;
  inGap = false;
  phaseStart = now;
  if (MELODY[0]) tone(BUZZER, MELODY[0]);
  else noTone(BUZZER);
  Serial.print("Phat Happy Birthday...\r\n");
}

void startReplay(unsigned long now) {
  if (noteCount == 0) {
    Serial.print("Chua co not de phat lai\r\n");
    return;
  }
  mode = REPLAY;
  playIndex = 0;
  inGap = true;
  phaseStart = now;
  noTone(BUZZER);
  Serial.printf("Phat lai %d not da ghi...\r\n", noteCount);
}

void updatePlayback(unsigned long now) {
  if (mode == BIRTHDAY) {
    if (!inGap && now - phaseStart >= (unsigned long)DUR[playIndex]) {
      noTone(BUZZER);
      inGap = true;
      phaseStart = now;
    } else if (inGap && now - phaseStart >= 40UL) {
      playIndex++;
      if (playIndex >= MELODY_LEN) {
        mode = IDLE;
        Serial.print("Ket thuc Happy Birthday\r\n");
      } else {
        inGap = false;
        phaseStart = now;
        if (MELODY[playIndex]) tone(BUZZER, MELODY[playIndex]);
        else noTone(BUZZER);
      }
    }
  } else if (mode == REPLAY) {
    if (inGap && now - phaseStart >= notes[playIndex].gapBefore) {
      tone(BUZZER, NOTE_FREQ[notes[playIndex].key]);
      inGap = false;
      phaseStart = now;
    } else if (!inGap && now - phaseStart >= notes[playIndex].duration) {
      noTone(BUZZER);
      playIndex++;
      if (playIndex >= noteCount) {
        mode = IDLE;
        Serial.print("Ket thuc phat lai\r\n");
      } else {
        inGap = true;
        phaseStart = now;
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 3; i++) pinMode(BTN[i], INPUT_PULLUP);
  noTone(BUZZER);
  Serial.print("LAB 07 - MO RONG 3: GHI VA PHAT LAI NOT\r\n");
  Serial.print("DO + MI: phat lai | DO + SOL: Happy Birthday\r\n");
}

void loop() {
  unsigned long now = millis();
  updateButtons(now);
  bool p0 = stable[0] == LOW;
  bool p1 = stable[1] == LOW;
  bool p2 = stable[2] == LOW;
  bool replayCombo = p0 && p1 && !p2;
  bool birthdayCombo = p0 && p2 && !p1;

  if (!replayCombo) replayLatched = false;
  if (!birthdayCombo) birthdayLatched = false;

  if (mode != IDLE) {
    updatePlayback(now);
    return;
  }

  // Neu co nhieu phim nhan, khong ghi nham thanh not don.
  int pressedCount = (int)p0 + (int)p1 + (int)p2;
  if (pressedCount >= 2) {
    discardCurrentNote();
    if (replayCombo && !replayLatched) {
      replayLatched = true;
      startReplay(now);
    } else if (birthdayCombo && !birthdayLatched) {
      birthdayLatched = true;
      startBirthday(now);
    }
    return;
  }

  int selected = p0 ? 0 : (p1 ? 1 : (p2 ? 2 : -1));
  if (selected != activeKey) {
    finishCurrentNote(now);
    if (selected >= 0) {
      activeKey = selected;
      noteStart = now;
      tone(BUZZER, NOTE_FREQ[selected]);
      Serial.printf("Not %s (%d Hz)\r\n", NOTE_NAME[selected], NOTE_FREQ[selected]);
    }
  }
}
