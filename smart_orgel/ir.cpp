// ir.cpp - 리모컨 수신. 일반 IRremote는 Timer2를 써서 D11(RGB 파랑) PWM과 겹치므로 TinyIRReceiver를 쓴다
#include "ir.h"
#include "config.h"
// 라이브러리가 #if로 핀을 판별하므로 상수 이름이 아니라 숫자여야 한다 (이름이면 핀 변경 인터럽트로 빠져 링크 실패)
#define IR_RECEIVE_PIN 2
static_assert(PIN_IR == IR_RECEIVE_PIN, "config.h의 PIN_IR과 맞추세요");
#define NO_LED_FEEDBACK_CODE               // 기본 피드백 LED(D13)에는 DHT11이 연결돼 있다
#define USE_CALLBACK_FOR_TINY_RECEIVER
#include "TinyIRReceiver.hpp"

namespace {
  volatile bool got = false;
  volatile uint8_t lastCmd = 0;
  volatile uint8_t lastFlags = 0;
}

void handleReceivedTinyIRData() {          // 인터럽트에서 호출된다
  if (TinyIRReceiverData.Flags & IRDATA_FLAGS_PARITY_FAILED) return;
  static uint8_t repeats = 0;
  if (!(TinyIRReceiverData.Flags & IRDATA_FLAGS_IS_REPEAT)) repeats = 0;
  else if (repeats < IR_REPEAT_SKIP) { repeats++; return; }
  lastCmd = TinyIRReceiverData.Command;
  lastFlags = TinyIRReceiverData.Flags;
  got = true;
}

namespace Remote {

void begin() { initPCIInterruptForTinyReceiver(); }

bool read(uint8_t& cmd, bool& repeat) {
  noInterrupts();
  bool hit = got;
  got = false;
  cmd = lastCmd;
  repeat = lastFlags & IRDATA_FLAGS_IS_REPEAT;
  interrupts();
  return hit;
}

}  // namespace Remote
