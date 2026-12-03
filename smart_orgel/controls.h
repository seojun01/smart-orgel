// controls.h - 버튼 3개 (이전 곡 / 다음 곡 / 재생·정지)
#pragma once
#include <Arduino.h>

enum Button : uint8_t { BTN_PREV = 0, BTN_NEXT = 1, BTN_PLAY = 2 };

namespace Controls {
  void begin();
  void update();                 // loop()마다 호출 (디바운스 30ms)
  bool pressed(Button b);        // 눌린 순간 1번만 true. 읽으면 지워진다
}
