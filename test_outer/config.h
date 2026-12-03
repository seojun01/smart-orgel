// config.h - 핀 배치, 상수, 곡 제목 (한 곳에서만 수정)
// 기준: 회로도 2026-11-24 (Arduino UNO, RGB LED, DFPlayer Mini = D6/D12)
#pragma once
#include <Arduino.h>

// ---------- 핀 ----------
// D0, D1: 비워 둔다 (USB 시리얼). D13: 비워 둔다 (적외선 수신기 예정).
const uint8_t PIN_DHT       = 2;    // DHT11 DATA
const uint8_t PIN_BTN_PREV  = 3;    // 버튼1 이전 곡 (INPUT_PULLUP, 반대쪽 다리 -> GND)
const uint8_t PIN_BTN_NEXT  = 4;    // 버튼2 다음 곡
const uint8_t PIN_BTN_PLAY  = 5;    // 버튼3 재생/정지
const uint8_t PIN_DFP_RX    = 6;    // UNO가 받는 쪽  <- DFPlayer TX (SoftwareSerial RX)
const uint8_t PIN_DFP_TX    = 12;   // UNO가 보내는 쪽 -> 1kΩ -> DFPlayer RX (SoftwareSerial TX)
const uint8_t PIN_MOTOR_IN1 = 7;    // ULN2003 IN1
const uint8_t PIN_MOTOR_IN2 = 8;    // ULN2003 IN2
const uint8_t PIN_MOTOR_IN3 = A2;   // ULN2003 IN3
const uint8_t PIN_MOTOR_IN4 = A3;   // ULN2003 IN4
const uint8_t PIN_LED_R     = 9;    // RGB LED R (PWM, 220Ω)
const uint8_t PIN_LED_G     = 10;   // RGB LED G (PWM, 220Ω)
const uint8_t PIN_LED_B     = 11;   // RGB LED B (PWM, 220Ω)
const uint8_t PIN_LIGHT     = A0;   // 조도센서: 5V - CDS - A0 - 10kΩ - GND (밝을수록 값 증가)
const uint8_t PIN_VOLUME    = A1;   // 가변저항 가운데 단자 (양 끝 5V, GND)
// A4(SDA), A5(SCL): LCD 1602 I2C

// ---------- 곡 (SD 카드 /mp3/0001.mp3 ~ ) ----------
const uint8_t TRACK_COUNT = 5;
// LCD는 한글 불가: 영문·숫자만, 최대 10글자. 실제 곡 이름으로 바꿔 쓰세요.
static const char* const TRACK_TITLES[TRACK_COUNT] = {
  "Song 1", "Song 2", "Song 3", "Song 4", "Song 5"
};
const uint16_t DFP_BAUD       = 9600;
const uint16_t DFP_CMD_GAP_MS = 100;   // DFPlayer 명령 사이 최소 간격
const uint16_t DFP_FINISH_GUARD_MS = 1000; // 곡 종료 이벤트 중복/오인 방지
const uint8_t  VOLUME_MAX     = 30;

// ---------- 버튼 ----------
const uint8_t BUTTON_DEBOUNCE_MS = 30;

// ---------- 센서 ----------
const uint16_t DHT_INTERVAL_MS  = 2000;   // DHT11은 2초에 1번 이하로 읽는다
const uint16_t LIGHT_INTERVAL_MS = 100;
const uint8_t  LIGHT_SLEEP_BELOW_PCT = 15; // 이 값 미만 -> 절전
const uint8_t  LIGHT_WAKE_ABOVE_PCT  = 25; // 이 값 초과 -> 복귀

// 불쾌지수(DI) 단계 경계: <68 -> 1, <75 -> 2, <80 -> 3, 그 이상 -> 4
const float DI_STAGE2_FROM = 68.0f;
const float DI_STAGE3_FROM = 75.0f;
const float DI_STAGE4_FROM = 80.0f;

// RGB LED 색 (공통 캐소드: 값이 클수록 밝음). 단계 1~4 -> R,G,B (0~255)
// 팀 회의에서 색 지정이 없어 임시값(파랑 -> 초록 -> 노랑 -> 빨강). 바꾸려면 여기만 수정.
const uint8_t DI_COLORS[4][3] = {
  {  0,   0, 255},  // 1단계 쾌적
  {  0, 255,   0},  // 2단계
  {255, 160,   0},  // 3단계
  {255,   0,   0}   // 4단계 매우 높음
};

// ---------- LCD ----------
const uint8_t  LCD_ADDR_PRIMARY  = 0x27;
const uint8_t  LCD_ADDR_FALLBACK = 0x3F;  // 0x27에서 응답이 없으면 시도
const uint16_t LCD_INTERVAL_MS   = 200;

// ---------- 모터 (28BYJ-48 + ULN2003, 위에 올라간 피규어 1개) ----------
const uint16_t MOTOR_STEPS_PER_REV = 2048;
const uint8_t  MOTOR_RPM           = 10;
