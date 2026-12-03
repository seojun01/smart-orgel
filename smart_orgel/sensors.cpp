// sensors.cpp - DHT11 읽기 + 불쾌지수 계산 + 조도센서 히스테리시스
//   DI = 0.81*T + 0.01*H*(0.99*T - 14.3) + 46.3
#include "sensors.h"
#include "config.h"
#include <DHT.h>

namespace {
  DHT dht(PIN_DHT, DHT11);

  bool climateValid = false;
  float temp = 0, hum = 0, di = 0;
  uint32_t lastDhtMs = 0;

  uint16_t lightSmooth = 0;       // 0..1023 이동평균
  uint8_t lightPct = 100;
  bool dark = false;
  uint32_t lastLightMs = 0;

  void readLight() {
    uint16_t raw = analogRead(PIN_LIGHT);
    lightSmooth = (uint16_t)(((uint32_t)lightSmooth * 7 + raw) / 8);
    lightPct = (uint8_t)(((uint32_t)lightSmooth * 100) / 1023);
    if (!dark && lightPct < LIGHT_SLEEP_BELOW_PCT) dark = true;
    else if (dark && lightPct > LIGHT_WAKE_ABOVE_PCT) dark = false;
  }
}

namespace Sensors {

void begin() {
  dht.begin();
  lightSmooth = analogRead(PIN_LIGHT);   // 부팅 직후 오판 방지: 첫 값으로 시작
  lightPct = (uint8_t)(((uint32_t)lightSmooth * 100) / 1023);
  dark = lightPct < LIGHT_SLEEP_BELOW_PCT;
  lastDhtMs = millis() - DHT_INTERVAL_MS;  // 첫 loop에서 바로 읽기
}

void update() {
  uint32_t now = millis();

  if (now - lastLightMs >= LIGHT_INTERVAL_MS) {
    lastLightMs = now;
    readLight();
  }

  if (now - lastDhtMs >= DHT_INTERVAL_MS) {
    lastDhtMs = now;
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (!isnan(h) && !isnan(t)) {          // 읽기 실패면 이전 값을 유지
      hum = h;
      temp = t;
      di = 0.81f * t + 0.01f * h * (0.99f * t - 14.3f) + 46.3f;
      climateValid = true;
    }
  }
}

bool hasClimate()       { return climateValid; }
int16_t tempC()         { return (int16_t)(temp + (temp >= 0 ? 0.5f : -0.5f)); }
uint8_t humidity()      { return (uint8_t)(hum + 0.5f); }
float discomfortIndex() { return di; }

uint8_t discomfortStage() {
  if (di < DI_STAGE2_FROM) return 1;
  if (di < DI_STAGE3_FROM) return 2;
  if (di < DI_STAGE4_FROM) return 3;
  return 4;
}

uint8_t lightPercent()  { return lightPct; }
bool isDark()           { return dark; }

}  // namespace Sensors
