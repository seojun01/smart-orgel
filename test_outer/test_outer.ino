// test_outer.ino - 상자 밖 부품만 테스트: LCD, DHT11, 조도센서, 버튼 3개, 가변저항
// 배선: DHT11 D2 / 버튼 D3(이전) D4(다음) D5(재생), 반대쪽 GND
//       조도센서 5V-CDS-A0-10k-GND / 가변저항 가운데 A1, 양 끝 5V·GND / LCD SDA A4, SCL A5
// config.h, controls.*, sensors.* 는 본 스케치에서 복사한 것 (본 코드를 고치면 다시 복사)
// 시리얼 모니터 9600
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "config.h"
#include "controls.h"
#include "sensors.h"

LiquidCrystal_I2C* lcd = nullptr;
uint16_t count[3] = {0, 0, 0};     // 한 번 눌렀을 때 1만 늘어야 정상
bool wasDark = false;
uint32_t lastPrintMs = 0;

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

void setup() {
  Serial.begin(9600);
  Serial.println(F("== outer parts test =="));

  Wire.begin();
  Wire.setWireTimeout(25000, true);  // SDA/SCL 배선이 잘못되면 Wire가 무한 대기하는 것을 막는다
  pinMode(SDA, INPUT_PULLUP);
  pinMode(SCL, INPUT_PULLUP);
  delay(5);
  Serial.print(F("I2C idle SDA="));
  Serial.print(digitalRead(SDA));
  Serial.print(F(" SCL="));
  Serial.println(digitalRead(SCL));   // 둘 다 1이어야 정상
  uint8_t addr = i2cAlive(LCD_ADDR_PRIMARY) ? LCD_ADDR_PRIMARY
               : i2cAlive(LCD_ADDR_FALLBACK) ? LCD_ADDR_FALLBACK : 0;
  if (addr) {
    Serial.print(F("LCD OK at 0x"));
    Serial.println(addr, HEX);
    lcd = new LiquidCrystal_I2C(addr, 16, 2);
    lcd->init();
    lcd->backlight();
    printRow(0, "LCD OK");
  } else {
    Serial.println(F("LCD FAIL: no answer at 0x27/0x3F (check SDA=A4, SCL=A5, 5V, GND)"));
  }

  Controls::begin();
  Sensors::begin();
  wasDark = !Sensors::isDark();    // 첫 loop에서 백라이트 상태를 맞춘다
}

void loop() {
  Sensors::update();
  Controls::update();

  static const char* const NAMES[3] = {"PREV(D3)", "NEXT(D4)", "PLAY(D5)"};
  for (uint8_t i = 0; i < 3; i++) {
    if (!Controls::pressed((Button)i)) continue;
    count[i]++;
    Serial.print(F("button "));
    Serial.print(NAMES[i]);
    Serial.print(F(" #"));
    Serial.println(count[i]);
    lastPrintMs = millis() - 500;   // LCD 바로 갱신
  }

  bool dark = Sensors::isDark();
  if (dark != wasDark) {
    wasDark = dark;
    if (lcd) { if (dark) lcd->noBacklight(); else lcd->backlight(); }
    Serial.println(dark ? F("DARK -> backlight off") : F("BRIGHT -> backlight on"));
  }

  if (millis() - lastPrintMs < 500) return;
  lastPrintMs = millis();

  // 본 스케치 audio.cpp와 같은 변환 (0~30)
  int pot = analogRead(PIN_VOLUME);
  unsigned vol = (unsigned)((uint32_t)pot * VOLUME_MAX / 1023);

  char line[32];
  if (Sensors::hasClimate()) {
    snprintf(line, sizeof(line), "%dC %u%% S%u V%u", Sensors::tempC(), Sensors::humidity(),
             Sensors::discomfortStage(), vol);
  } else {
    snprintf(line, sizeof(line), "DHT FAIL V%u", vol);
  }
  printRow(0, line);
  Serial.print(line);

  snprintf(line, sizeof(line), "L%u%% <%u >%u P%u", Sensors::lightPercent(),
           count[BTN_PREV], count[BTN_NEXT], count[BTN_PLAY]);
  printRow(1, line);
  Serial.print(F(" | "));
  Serial.print(line);
  Serial.print(F(" | A0="));
  Serial.print(analogRead(PIN_LIGHT));
  Serial.print(F(" | A1="));
  Serial.print(pot);
  Serial.print(F(" V="));
  Serial.print(vol);
  Serial.print(F(" DI="));
  Serial.println(Sensors::discomfortIndex(), 1);
}
