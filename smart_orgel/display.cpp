// display.cpp - LCD 2행 고정 + RGB LED
//   1행: 온습도, 볼륨  예) "24C 45%  Vol 18"
//   2행: 선택한 곡 번호/제목, 재생 중이면 '>'   예) "> 1/5 Sirens"
#include "display.h"
#include "config.h"
#include "audio.h"
#include "sensors.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

namespace {
  LiquidCrystal_I2C* lcd = nullptr;     // 주소를 확인한 뒤 만든다
  const uint8_t TITLE_WIDTH = 10;       // 2행에서 "> 1/5 " 뒤에 남는 칸
  const uint8_t TITLE_GAP = 3;          // 흐를 때 끝과 처음 사이의 공백
  char want[2][17];                     // 보여야 할 내용
  char shown[2][17];                    // LCD에 실제로 쓴 내용
  uint32_t lastLcdMs = 0;

  bool i2cAlive(uint8_t addr) {
    Wire.beginTransmission(addr);
    return Wire.endTransmission() == 0;
  }

  // 16칸으로 맞춰 저장만 한다. 실제 쓰기는 flushOne()
  void writeRow(uint8_t row, const char* text) {
    uint8_t i = 0;
    for (; i < 16 && text[i]; i++) want[row][i] = text[i];
    for (; i < 16; i++) want[row][i] = ' ';
  }

  // 바뀐 칸을 한 번에 1개만 쓴다: 한 줄을 통째로 쓰면 그동안 모터가 멈칫한다
  bool flushOne() {
    if (!lcd) return false;
    for (uint8_t r = 0; r < 2; r++) {
      for (uint8_t c = 0; c < 16; c++) {
        if (want[r][c] == shown[r][c]) continue;
        shown[r][c] = want[r][c];
        lcd->setCursor(c, r);
        lcd->write(want[r][c]);
        return true;
      }
    }
    return false;
  }

  // 곡 제목 중 지금 보일 부분. 긴 제목은 흐르고, 곡이 바뀌면 처음부터
  void titleWindow(uint8_t track, uint32_t now, char* out) {
    static uint8_t lastTrack = 0, offset = 0;
    static uint32_t stepMs = 0;
    const char* title = TRACK_TITLES[track - 1];
    uint8_t len = strlen(title);
    if (track != lastTrack) {
      lastTrack = track;
      offset = 0;
      stepMs = now;
    } else if (len > TITLE_WIDTH &&
               now - stepMs >= (offset ? TITLE_SCROLL_MS : TITLE_HOLD_MS)) {
      offset = (offset + 1) % (len + TITLE_GAP);
      stepMs = now;
    }
    uint8_t period = len > TITLE_WIDTH ? len + TITLE_GAP : TITLE_WIDTH;
    for (uint8_t i = 0; i < TITLE_WIDTH; i++) {
      uint8_t j = (offset + i) % period;
      out[i] = j < len ? title[j] : ' ';
    }
    out[TITLE_WIDTH] = 0;
  }

  void setLed(uint8_t stage) {          // stage 1..4: 색은 단계, 밝기는 조도
    const uint8_t* c = DI_COLORS[stage - 1];
    uint8_t light = constrain(Sensors::lightPercent(), LED_LIGHT_LOW_PCT, LED_LIGHT_HIGH_PCT);
    uint16_t bright = map(light, LED_LIGHT_LOW_PCT, LED_LIGHT_HIGH_PCT, LED_MIN_BRIGHT_PCT, LED_MAX_BRIGHT_PCT);
    analogWrite(PIN_LED_R, c[0] * bright / 100);
    analogWrite(PIN_LED_G, c[1] * bright / 100);
    analogWrite(PIN_LED_B, c[2] * bright / 100);
  }
}

namespace Display {

void begin() {
  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_LED_B, OUTPUT);
  Wire.begin();
  uint8_t addr = 0;
  if (i2cAlive(LCD_ADDR_PRIMARY)) addr = LCD_ADDR_PRIMARY;
  else if (i2cAlive(LCD_ADDR_FALLBACK)) addr = LCD_ADDR_FALLBACK;
  if (addr) {                           // LCD가 없어도 나머지 기능은 계속 동작한다
    lcd = new LiquidCrystal_I2C(addr, 16, 2);
    lcd->init();
    lcd->backlight();
    lcd->clear();
    memset(shown, ' ', sizeof(shown));
  }
}

void showBoot() {
  writeRow(0, "Smart Orgel");
  writeRow(1, "Booting...");
  while (flushOne()) {}                 // setup()에서는 바로 다 쓴다
}

void setBacklight(bool on) {
  if (!lcd) return;
  if (on) lcd->backlight(); else lcd->noBacklight();
}

void update() {
  uint32_t now = millis();
  flushOne();
  if (now - lastLcdMs < LCD_INTERVAL_MS) return;
  lastLcdMs = now;
  if (Sensors::hasClimate()) setLed(Sensors::discomfortStage());

  char line[17];
  if (Sensors::hasClimate()) {
    snprintf(line, sizeof(line), "%2dC %2u%%  Vol %2u", (int)Sensors::tempC(),
             (unsigned)Sensors::humidity(), (unsigned)Audio::volume());
  } else {
    snprintf(line, sizeof(line), "--C --%%  Vol %2u", (unsigned)Audio::volume());
  }
  writeRow(0, line);

  if (!Audio::isReady()) {
    writeRow(1, "DFPlayer ERROR");
  } else {
    uint8_t t = Audio::track();
    char title[TITLE_WIDTH + 1];
    titleWindow(t, now, title);
    snprintf(line, sizeof(line), "%c %u/%u %s", Audio::isPlaying() ? '>' : ' ',
             (unsigned)t, (unsigned)TRACK_COUNT, title);
    writeRow(1, line);
  }
}

}  // namespace Display
