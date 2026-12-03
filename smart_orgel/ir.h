// ir.h - 적외선 리모컨 (NEC, TinyIRReceiver)
#pragma once
#include <Arduino.h>

namespace Remote {
  void begin();
  bool read(uint8_t& cmd, bool& repeat);   // 새로 받은 버튼 코드가 있으면 true. repeat=길게 누름
}
