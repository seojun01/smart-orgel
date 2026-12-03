// audio.h - 음악 재생(DFPlayer Mini) + 볼륨(가변저항)
#pragma once
#include <Arduino.h>

namespace Audio {
  bool begin();              // DFPlayer 초기화. 응답이 없으면 false (다른 기능은 계속 동작)
  void update();             // loop()마다 호출. DFPlayer 명령은 100ms 간격으로 1개씩만 보낸다
  void togglePlay();         // 재생 <-> 정지
  void setPlaying(bool on);
  void changeVolume(int8_t delta); // 리모컨. 가변저항을 다시 돌리면 그 값이 우선
  void next();               // 다음 곡 (마지막 -> 첫 곡)
  void prev();               // 이전 곡 (첫 곡 -> 마지막)
  bool isPlaying();          // 원하는 재생 상태 (모터·LCD가 이 값을 쓴다)
  bool isReady();            // DFPlayer 초기화 성공 여부
  uint8_t track();           // 선택된 곡 번호 1..TRACK_COUNT
  uint8_t volume();          // 현재 볼륨 0..VOLUME_MAX
}
