// motor.h - 피규어 회전 (28BYJ-48 + ULN2003)
#pragma once
#include <Arduino.h>

namespace Motor {
  void begin();
  void update(bool run);    // run=true면 MOTOR_RPM(6rpm)으로 회전. false가 되면 코일 전원을 끊는다
}
