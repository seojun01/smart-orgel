// motor.cpp - 스텝모터를 논블로킹으로 돌린다 (step(1)을 시간이 됐을 때만 호출)
//   Stepper 핀 순서는 ULN2003 + 28BYJ-48 표준: IN1, IN3, IN2, IN4
#include "motor.h"
#include "config.h"
#include <Stepper.h>

namespace {
  Stepper stepper(MOTOR_STEPS_PER_REV, PIN_MOTOR_IN1, PIN_MOTOR_IN3, PIN_MOTOR_IN2, PIN_MOTOR_IN4);
  const uint32_t STEP_INTERVAL_US = 60000000UL / ((uint32_t)MOTOR_STEPS_PER_REV * MOTOR_RPM);  // 약 2929us
  uint32_t lastStepUs = 0;
  bool running = false;

  void releaseCoils() {                 // 멈춰 있을 때 전류가 계속 흐르며 뜨거워지는 것을 막는다
    digitalWrite(PIN_MOTOR_IN1, LOW);
    digitalWrite(PIN_MOTOR_IN2, LOW);
    digitalWrite(PIN_MOTOR_IN3, LOW);
    digitalWrite(PIN_MOTOR_IN4, LOW);
  }
}

namespace Motor {

void begin() {
  stepper.setSpeed(MOTOR_RPM);
  releaseCoils();
}

void update(bool run) {
  if (!run) {
    if (running) { releaseCoils(); running = false; }
    return;
  }
  running = true;
  uint32_t now = micros();
  if (now - lastStepUs >= STEP_INTERVAL_US) {
    lastStepUs = now;
    stepper.step(1);                    // 간격이 지난 뒤에 부르므로 기다리지 않는다
  }
}

}  // namespace Motor
