// sensors.h - 온습도(DHT11) + 불쾌지수 + 조도센서(절전 판정)
#pragma once
#include <Arduino.h>

namespace Sensors {
  void begin();
  void update();                  // loop()마다 호출 (내부 주기로 읽는다)

  bool hasClimate();              // DHT11 값을 한 번이라도 읽었는가
  int16_t tempC();                // 섭씨, 반올림
  uint8_t humidity();             // %, 반올림
  float discomfortIndex();        // 불쾌지수 DI
  uint8_t discomfortStage();      // 1..4 (표시/LED 단계)

  uint8_t lightPercent();         // 밝기 0..100 (이동평균)
  bool isDark();                  // 절전 상태 (15% 미만 진입, 25% 초과 복귀)
}
