// display.h - 표시: LCD 1602(I2C) + RGB LED(불쾌지수 색)
#pragma once
#include <Arduino.h>

namespace Display {
  void begin();                         // LCD 주소 자동 탐색(0x27 -> 0x3F), RGB 핀 설정
  void showBoot();                      // 부팅 문구
  void update();                        // loop()마다 호출. Sensors/Audio 값을 읽어 표시
  void setBacklight(bool on);           // 절전 시 false
}
