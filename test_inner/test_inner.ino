// test_inner.ino - 상자 안 부품 테스트: RGB LED, DFPlayer+스피커, 스텝모터 (+가변저항 볼륨, 버튼 3개)
// config.h, controls.*, audio.*, motor.* 는 본 스케치에서 복사한 것 (본 코드를 고치면 다시 복사)
// 조작: D5 재생/정지(모터도 같이), D3 이전 곡, D4 다음 곡, 가변저항 볼륨
// RGB LED는 2초마다 색을 바꾼다. 시리얼 모니터 9600
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "config.h"
#include "controls.h"
#include "audio.h"
#include "motor.h"

LiquidCrystal_I2C* lcd = nullptr;

bool i2cAlive(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

void printRow(uint8_t row, const char* text) {
  if (!lcd) return;
  char buf[17];
  snprintf(buf, sizeof(buf), "%-16s", text);
  lcd->setCursor(0, row);
  lcd->print(buf);
}

void showColor() {
  static uint8_t i = 0;
  static uint32_t lastMs = 0;
  static bool first = true;
  if (!first && millis() - lastMs < 2000) return;
  first = false;
  lastMs = millis();

  // 0~2: R, G, B 단색(배선 순서 확인), 3~6: 불쾌지수 1~4단계 색
  uint8_t c[3] = {0, 0, 0};
  if (i < 3) c[i] = 255;
  else memcpy(c, DI_COLORS[i - 3], 3);
  analogWrite(PIN_LED_R, c[0]);
  analogWrite(PIN_LED_G, c[1]);
  analogWrite(PIN_LED_B, c[2]);

  if (i < 3) {
    Serial.print(F("LED only "));
    Serial.println("RGB"[i]);
    char line[17];
    snprintf(line, sizeof(line), "LED only %c", "RGB"[i]);
    printRow(1, line);
  } else {
    Serial.print(F("LED stage "));
    Serial.println(i - 2);
    char line[17];
    snprintf(line, sizeof(line), "LED stage %u", i - 2);
    printRow(1, line);
  }
  i = (i + 1) % 7;
}

void setup() {
  Serial.begin(9600);
  Serial.println(F("== inner parts test =="));
  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_LED_B, OUTPUT);
  Wire.begin();
  Wire.setWireTimeout(25000, true);  // 배선 문제로 Wire가 무한 대기하는 것을 막는다
  uint8_t addr = i2cAlive(LCD_ADDR_PRIMARY) ? LCD_ADDR_PRIMARY
               : i2cAlive(LCD_ADDR_FALLBACK) ? LCD_ADDR_FALLBACK : 0;
  if (addr) {
    lcd = new LiquidCrystal_I2C(addr, 16, 2);
    lcd->init();
    lcd->backlight();
    printRow(0, "Inner test");
    printRow(1, "DFPlayer init...");
  } else {
    Serial.println(F("LCD FAIL"));
  }
  Controls::begin();
  Motor::begin();
  Serial.println(F("DFPlayer init..."));
  if (Audio::begin()) Serial.println(F("DFPlayer OK"));
  else Serial.println(F("DFPlayer FAIL: check TX->D6, RX<-D12, 5V, GND, SD card (motor/LED still testable)"));
  if (!Audio::isReady()) printRow(0, "DFPlayer ERROR");
}

void loop() {
  Controls::update();
  if (Controls::pressed(BTN_PREV)) Audio::prev();
  if (Controls::pressed(BTN_NEXT)) Audio::next();
  if (Controls::pressed(BTN_PLAY)) Audio::togglePlay();

  Audio::update();
  Motor::update(Audio::isPlaying());   // DFPlayer가 실패해도 D5로 모터를 돌려 볼 수 있다
  showColor();

  static uint8_t track = 0, vol = 255;
  static bool playing = false;
  if (Audio::track() != track || Audio::isPlaying() != playing || Audio::volume() != vol) {
    track = Audio::track();
    playing = Audio::isPlaying();
    vol = Audio::volume();
    Serial.print(playing ? F("PLAY") : F("STOP"));
    Serial.print(F(" track "));
    Serial.print(track);
    Serial.print(F(" vol "));
    Serial.println(vol);
    char line[17];
    snprintf(line, sizeof(line), "%c %u/%u vol %u", playing ? '>' : ' ', track, TRACK_COUNT, vol);
    printRow(0, Audio::isReady() ? line : "DFPlayer ERROR");
  }
}
