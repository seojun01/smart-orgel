// smart_orgel.ino - 스마트 오르골 (Arduino UNO)
// 모듈:  audio(음악+볼륨) / controls(버튼) / sensors(온습도·조도) / display(LCD+RGB LED) / motor(피규어)
// 핀·상수는 config.h, 동작 규칙은 smart_orgel_spec.md 참고.
#include "config.h"
#include "audio.h"
#include "controls.h"
#include "sensors.h"
#include "display.h"
#include "motor.h"
#include "ir.h"

static bool wasSleeping = false;

void setup() {
  Display::begin();
  Display::showBoot();      // DFPlayer 초기화에 1~2초 걸리므로 먼저 문구를 띄운다
  Controls::begin();
  Sensors::begin();
  Motor::begin();
  Remote::begin();
  Audio::begin();           // 실패해도 계속 진행 (LCD 2행에 DFPlayer ERROR 표시)
}

void loop() {
  Sensors::update();
  Controls::update();

  // 절전: 어두우면 재생 정지 + LCD 백라이트 끔. 밝아지면 백라이트만 복귀 (재생은 버튼으로 다시 시작)
  bool sleeping = Sensors::isDark();
  if (sleeping != wasSleeping) {
    wasSleeping = sleeping;
    if (sleeping) Audio::setPlaying(false);
    Display::setBacklight(!sleeping);
  }

  uint8_t ir;
  bool held;
  bool gotIr = Remote::read(ir, held);      // 절전 중에도 읽어서 버린다
  if (gotIr && !sleeping) {
    if (ir == IR_VOL_UP) Audio::changeVolume(IR_VOL_STEP);          // 길게 누르면 계속
    else if (ir == IR_VOL_DOWN) Audio::changeVolume(-IR_VOL_STEP);
    else if (!held) {
      if (ir == IR_PLAY) Audio::togglePlay();
      else if (ir == IR_PREV) Audio::prev();
      else if (ir == IR_NEXT) Audio::next();
    }
  }

  if (!sleeping) {
    if (Controls::pressed(BTN_PREV)) Audio::prev();
    if (Controls::pressed(BTN_NEXT)) Audio::next();
    if (Controls::pressed(BTN_PLAY)) Audio::togglePlay();
  } else {                  // 절전 중에는 버튼을 무시하고 쌓인 입력도 버린다
    Controls::pressed(BTN_PREV);
    Controls::pressed(BTN_NEXT);
    Controls::pressed(BTN_PLAY);
  }

  Audio::update();
  Motor::update(Audio::isReady() && Audio::isPlaying());   // 재생 중일 때만 회전
  Display::update();
}
