// controls.cpp - 버튼 디바운스. 눌린 "순간"만 인식한다 (INPUT_PULLUP, 눌리면 LOW)
#include "controls.h"
#include "config.h"

namespace {
  const uint8_t PINS[3] = { PIN_BTN_PREV, PIN_BTN_NEXT, PIN_BTN_PLAY };
  bool stable[3];        // 디바운스를 거친 상태 (true = 눌림)
  bool lastRaw[3];
  uint32_t changedMs[3];
  uint8_t pendingMask = 0;
}

namespace Controls {

void begin() {
  for (uint8_t i = 0; i < 3; i++) {
    pinMode(PINS[i], INPUT_PULLUP);
    stable[i] = false;
    lastRaw[i] = false;
    changedMs[i] = 0;
  }
}

void update() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < 3; i++) {
    bool raw = (digitalRead(PINS[i]) == LOW);
    if (raw != lastRaw[i]) {
      lastRaw[i] = raw;
      changedMs[i] = now;
    } else if (raw != stable[i] && now - changedMs[i] >= BUTTON_DEBOUNCE_MS) {
      stable[i] = raw;
      if (raw) pendingMask |= (1 << i);      // 눌린 순간
    }
  }
}

bool pressed(Button b) {
  uint8_t bit = 1 << b;
  bool hit = pendingMask & bit;
  pendingMask &= ~bit;
  return hit;
}

}  // namespace Controls
