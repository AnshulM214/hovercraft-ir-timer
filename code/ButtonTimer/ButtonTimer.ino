// Uno R3 + parallel 1602A. Change STAGE and upload again for each test.
// 1 = LCD only, 2 = input check, 3 = complete timer.
#include <Arduino.h>
#include <LiquidCrystal.h>
#include <util/atomic.h>

constexpr byte STAGE = 3;
constexpr byte FINISH = 2, BUTTON = 3, RESET_BUTTON = 8;
constexpr byte BLOCKED = LOW; // Change to HIGH if stage 2 reads backwards.
LiquidCrystal lcd(12, 11, 7, 6, 5, 4); // RS, E, D4, D5, D6, D7

// 1. Display
void row(byte line, const char *text) {
  lcd.setCursor(0, line);
  byte n = 0;
  while (*text && n < 16) {
    lcd.write(*text++);
    ++n;
  }
  while (n++ < 16) lcd.write(' ');
}

void showTime(uint32_t us) {
  char buf[17];
  unsigned long ms = (us + 500UL) / 1000UL;
  snprintf(buf, sizeof buf, "%lu.%03lu s", ms / 1000, ms % 1000);
  row(1, buf);
}

// 2. Inputs. Interrupts capture the first button contact and finish edge
// even while the LCD is updating. Additional presses during a run do nothing.
enum State : byte { IDLE, TIMING, FINISHED };
volatile State state = IDLE;
volatile uint32_t startUs, resultUs;
volatile bool armed = false, started = false;
bool blocked() { return digitalRead(FINISH) == BLOCKED; }
bool pressed() { return digitalRead(BUTTON) == LOW; }

bool resetPressed() { return digitalRead(RESET_BUTTON) == LOW; }

void startRun() { // Call from interrupt or atomic block only.
  if (!armed || state != IDLE || blocked() || resetPressed()) return;
  startUs = micros();
  state = TIMING;
  started = true;
  armed = false;
}

void finishRun() {
  if (state != TIMING) return;
  resultUs = micros() - startUs;
  state = FINISHED;
}

void setup() {
  Serial.begin(115200);
  lcd.begin(16, 2);
  if (STAGE == 1) {
    row(0, "LCD test: 1602A");
    row(1, "0123456789ABCDEF");
    return;
  }
  pinMode(BUTTON, INPUT_PULLUP);
  pinMode(FINISH, INPUT_PULLUP);
  pinMode(RESET_BUTTON, INPUT_PULLUP);
  if (STAGE == 2) return;
  attachInterrupt(digitalPinToInterrupt(BUTTON), startRun, FALLING);
  attachInterrupt(digitalPinToInterrupt(FINISH), finishRun,
                  BLOCKED == LOW ? FALLING : RISING);
  row(0, "Clear gate");
  row(1, "Release button");
}

// 3. Timer and USB logger
void loop() {
  static uint32_t clearSince = 0, lastDisplay = 0, lastReport = 0;
  static bool hasResult = false;
  static int lastStatus = -1;
  if (STAGE == 1) return;
  if (STAGE == 2) {
    row(0, pressed() ? "Start: DOWN" : "Start: UP");
    row(1, resetPressed() ? (blocked() ? "Reset DN Blocked" : "Reset DN Clear")
                          : (blocked() ? "Reset UP Blocked" : "Reset UP Clear"));
    delay(50);
    return;
  }

  int c = Serial.read();
  // Act on first contact, then require 30 ms of stable release.
  static bool resetHeld = false;
  static uint32_t lastContact = 0;
  bool down = resetPressed();
  bool reset = (down && !resetHeld) || c == 'r' || c == 'R';
  if (down) {
    lastContact = micros();
    resetHeld = true;
  } else if (micros() - lastContact >= 30000UL) {
    resetHeld = false;
  }
  bool request = c == ' ' || c == 's' || c == 'S';
  bool beginRun, ready, timeout = false, rejected = false;
  State snapshot;
  uint32_t duration = 0;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    uint32_t now = micros();
    if (reset) {
      state = IDLE;
      armed = started = false;
      clearSince = now;
    }
    if (resetHeld || state != IDLE || pressed() || blocked()) {
      armed = false;
      clearSince = now;
    } else if (now - clearSince >= 100000UL) {
      armed = true;
    }
    if (request) {
      if (armed) startRun();
      else rejected = true;
    }
    beginRun = started;
    started = false;
    snapshot = state;
    if (state == TIMING) duration = micros() - startUs;
    if (state == FINISHED) duration = resultUs;
    timeout = duration >= 60000000UL;
    if (state == FINISHED || timeout) {
      state = IDLE;
      clearSince = now;
    }
    ready = armed;
  }

  if (reset) {
    Serial.println(F("RESET"));
    hasResult = false;
    lastStatus = -1;
    row(1, "");
  }
  if (rejected) Serial.println(F("ERR,Wait for READY"));
  if (c == 't' || c == 'T')
    Serial.println(blocked() ? F("MSG,Gate BLOCKED") : F("MSG,Gate CLEAR"));
  if (beginRun) {
    Serial.println(F("START"));
    lastDisplay = lastReport = 0;
    lastStatus = -1;
    row(0, "Running");
    showTime(0);
  }
  if (timeout) {
    Serial.println(F("ERR,Finish timeout"));
    row(1, "Timeout");
    hasResult = true;
  } else if (snapshot == FINISHED) {
    Serial.print(F("TIME,"));
    Serial.println(duration / 1000000.0, 3);
    showTime(duration);
    hasResult = true;
  } else if (snapshot == TIMING) {
    if (duration - lastDisplay >= 50000UL) {
      showTime(duration);
      lastDisplay = duration;
    }
    if (duration - lastReport >= 500000UL) {
      Serial.print(F("RUN,"));
      Serial.println(duration / 1000000.0, 1);
      lastReport = duration;
    }
    return;
  }
  int status = resetHeld ? 4 : ready ? 1 : (blocked() ? 2 : (pressed() ? 3 : 0));
  if (status != lastStatus) {
    lastStatus = status;
    if (ready) Serial.println(F("READY"));
    row(0, resetHeld ? "Release reset" : ready ? "READY" : status == 2 ? "Clear gate" :
           status == 3 ? "Release button" : "Wait");
    if (!hasResult) row(1, ready ? "Button or SPACE" : "");
  }
}
