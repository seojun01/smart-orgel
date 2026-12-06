// config.h - 핀 배치, 상수, 곡 제목 (한 곳에서만 수정)
// 기준: 회로도 2026-11-24 (Arduino UNO, RGB LED, DFPlayer Mini = D6/D12)
#pragma once
#include <Arduino.h>

// ---------- 핀 ----------
// D0, D1: 비워 둔다 (USB 시리얼).
const uint8_t PIN_DHT       = 13;   // DHT11 DATA
const uint8_t PIN_IR        = 2;    // 적외선 수신기 OUT (INT0. D13에 두면 SoftwareSerial과 충돌)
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
// LCD는 한글 불가: 영문·숫자만. 10글자를 넘으면 흘러가며 표시한다.
static const char* const TRACK_TITLES[TRACK_COUNT] = {
  "Sirens",
  "Another Name",
  "Calypso / Agamemnon",
  "Zeus's Law",
  "The Trial of the Bow / Vengeance"
};
const uint16_t DFP_BAUD       = 9600;
const uint16_t DFP_CMD_GAP_MS = 100;   // DFPlayer 명령 사이 최소 간격
const uint16_t DFP_FINISH_GUARD_MS = 1000; // 곡 종료 이벤트 중복/오인 방지
const uint8_t  VOLUME_MAX     = 30;

// ---------- 버튼 ----------
const uint8_t BUTTON_DEBOUNCE_MS = 30;

// ---------- 적외선 리모컨 (키트 21버튼 리모컨의 NEC 명령 코드, 실측) ----------
const uint8_t IR_PLAY     = 0x43;   // >||
const uint8_t IR_PREV     = 0x44;   // |<<
const uint8_t IR_NEXT     = 0x40;   // >>|
const uint8_t IR_VOL_DOWN = 0x07;   // VOL-
const uint8_t IR_VOL_UP   = 0x15;   // VOL+
const uint8_t IR_VOL_STEP = 2;
const uint8_t IR_REPEAT_SKIP = 4;   // 이만큼의 반복 신호(약 0.1초 간격)는 무시: 짧게 누르면 한 번만 동작

// ---------- 센서 ----------
const uint16_t DHT_INTERVAL_MS  = 2000;   // DHT11은 2초에 1번 이하로 읽는다
const uint16_t LIGHT_INTERVAL_MS = 100;
const uint8_t  LIGHT_SLEEP_BELOW_PCT = 15; // 이 값 미만 -> 절전
const uint8_t  LIGHT_WAKE_ABOVE_PCT  = 18; // 이 값 초과 -> 복귀 (실측: 평소 방 20~27%)

// 불쾌지수(DI) 단계 경계: <70 -> 1, <73 -> 2, <76 -> 3, 그 이상 -> 4
// 시연에서 빨강까지 보이도록 낮춘 값 (일반 기준은 68 / 75 / 80)
const float DI_STAGE2_FROM = 73.0f;
const float DI_STAGE3_FROM = 74.5f;
const float DI_STAGE4_FROM = 75.5f;

// RGB LED 색 (공통 캐소드: 값이 클수록 밝음). 단계 1~4 -> R,G,B (0~255)
// 초록(좋음: 1단계) -> 파랑(중간: 2·3단계) -> 빨강(나쁨: 4단계). 바꾸려면 여기만 수정.
const uint8_t DI_COLORS[4][3] = {
  {  0, 255,   0},  // 1단계 좋음
  {  0,   0, 255},  // 2단계 중간
  {  0,   0, 255},  // 3단계 중간
  {255,   0,   0}   // 4단계 나쁨
};

// RGB LED 밝기: 조도 LOW% 이하면 MIN% 밝기, HIGH% 이상이면 MAX%, 그 사이는 비례. 방에 맞춰 조정
const uint8_t LED_LIGHT_LOW_PCT  = 56;
const uint8_t LED_LIGHT_HIGH_PCT = 80;
const uint8_t LED_MIN_BRIGHT_PCT = 5;
const uint8_t LED_MAX_BRIGHT_PCT = 100;  // 전체 밝기를 바꾸려면 여기

// ---------- LCD ----------
const uint8_t  LCD_ADDR_PRIMARY  = 0x27;
const uint8_t  LCD_ADDR_FALLBACK = 0x3F;  // 0x27에서 응답이 없으면 시도
const uint16_t LCD_INTERVAL_MS   = 200;
const uint16_t TITLE_SCROLL_MS   = 400;   // 긴 제목이 한 칸 흐르는 간격
const uint16_t TITLE_HOLD_MS     = 1500;  // 처음 위치에서 멈춰 있는 시간

// ---------- 모터 (28BYJ-48 + ULN2003, 위에 올라간 피규어 1개) ----------
const uint16_t MOTOR_STEPS_PER_REV = 2048;
const uint8_t  MOTOR_RPM           = 6;
