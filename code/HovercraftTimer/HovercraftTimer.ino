// Two-gate hovercraft timer for Arduino Uno R3.
// Receiver signals: finish D2 (original gate), start D3. Common ground.
// Set each broken level to match the receiver. Send T to check alignment.
#include <Arduino.h>
#include <util/atomic.h>

constexpr uint8_t FINISH_PIN = 2, START_PIN = 3;
constexpr uint8_t FINISH_BROKEN = LOW, START_BROKEN = LOW;
constexpr uint32_t CLEAR_US = 500000UL;
constexpr uint32_t TIMEOUT_US = 60000000UL;

enum Phase : uint8_t { CLEARING, READY, RUNNING, DONE, INVALID };
volatile Phase phase = CLEARING;
volatile uint32_t lastBreak, started, elapsed;
volatile bool announceStart = false;

bool startBlocked() { return digitalRead(START_PIN) == START_BROKEN; }
bool finishBlocked() { return digitalRead(FINISH_PIN) == FINISH_BROKEN; }

// Capture both timestamps on beam breaks, independently of serial output.
void onStart() {
  lastBreak = micros();
  if (phase != READY || finishBlocked()) return;
  started = lastBreak;
  announceStart = true;
  phase = RUNNING;
}

void onFinish() {
  lastBreak = micros();
  if (phase == READY) {
    phase = CLEARING;  // Wrong direction or a hand across the finish.
  } else if (phase == RUNNING) {
    elapsed = lastBreak - started;  // Unsigned subtraction handles micros() wrap.
    phase = elapsed < TIMEOUT_US ? DONE : INVALID;
  }
}

void setup() {
  pinMode(START_PIN, INPUT_PULLUP);
  pinMode(FINISH_PIN, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  lastBreak = micros();
  attachInterrupt(digitalPinToInterrupt(START_PIN), onStart,
                  START_BROKEN == LOW ? FALLING : RISING);
  attachInterrupt(digitalPinToInterrupt(FINISH_PIN), onFinish,
                  FINISH_BROKEN == LOW ? FALLING : RISING);
  Serial.println(F("MSG,Clear both gates and wait for READY"));
}

void loop() {
  static uint32_t lastTick = 0;
  int command = Serial.read();
  bool cancel = command == 'R' || command == 'r';
  bool beginRun, armed = false;
  Phase snapshot;
  uint32_t duration = 0;

  // Snapshot shared 32-bit values together on the 8-bit Uno.
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    uint32_t now = micros();
    if (cancel) {
      phase = CLEARING;
      lastBreak = now;
      announceStart = false;
    }
    if (phase == CLEARING) {
      if (startBlocked() || finishBlocked()) lastBreak = now;
      else if (now - lastBreak >= CLEAR_US) {
        phase = READY;
        armed = true;
      }
    }
    if (phase == RUNNING) {
      duration = now - started;
      if (duration >= TIMEOUT_US) phase = INVALID;
    }
    beginRun = announceStart;
    announceStart = false;
    snapshot = phase;
    if (phase == DONE || phase == INVALID) {
      duration = elapsed;
      phase = CLEARING;
      lastBreak = now;
    }
  }

  digitalWrite(LED_BUILTIN, snapshot == RUNNING ? HIGH : LOW);
  if (cancel) Serial.println(F("RESET"));
  if (armed) Serial.println(F("READY"));
  if (beginRun) {
    lastTick = 0;
    Serial.println(F("START"));
  }
  if (snapshot == DONE) {
    Serial.print(F("TIME,"));
    Serial.println(duration / 1000000.0, 3);
  } else if (snapshot == INVALID) {
    Serial.println(F("ERR,No finish within 60 seconds"));
  } else if (snapshot == RUNNING && duration - lastTick >= 500000UL) {
    lastTick = duration;
    Serial.print(F("RUN,"));
    Serial.println(duration / 1000000.0, 1);
  }
  if (command == 'T' || command == 't') {
    Serial.print(F("MSG,Start "));
    Serial.print(startBlocked() ? F("BLOCKED") : F("CLEAR"));
    Serial.print(F(" / Finish "));
    Serial.println(finishBlocked() ? F("BLOCKED") : F("CLEAR"));
  }
}
