// audio.cpp - 곡 재생/정지/이전/다음/자동 다음 곡 + 볼륨(가변저항·리모컨, 마지막에 조작한 쪽)
// 설계: "원하는 상태(want*)"와 "DFPlayer가 실제로 가진 상태(loaded/devPlaying)"를 따로 두고,
//       명령 간격(100ms)이 지날 때마다 차이를 하나씩 맞춘다. 버튼을 빠르게 눌러도 명령이 무시되지 않는다.
#include "audio.h"
#include "config.h"
#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

namespace {
  SoftwareSerial serial(PIN_DFP_RX, PIN_DFP_TX);
  DFRobotDFPlayerMini player;

  bool ready = false;

  // 원하는 상태
  uint8_t wantTrack = 1;
  bool wantPlaying = false;
  uint8_t wantVol = 0;
  bool volDirty = false;

  // DFPlayer 상태
  uint8_t loaded = 0;        // DFPlayer에 올려 둔 곡 (0 = 없음)
  bool devPlaying = false;
  uint8_t potVol = 0;        // 마지막으로 반영한 가변저항 위치

  uint32_t lastCmdMs = 0;
  uint32_t lastFinishMs = 0;
  uint32_t lastVolReadMs = 0;

  uint8_t nextOf(uint8_t t) { return (t >= TRACK_COUNT) ? 1 : t + 1; }
  uint8_t prevOf(uint8_t t) { return (t <= 1) ? TRACK_COUNT : t - 1; }

  uint8_t readPot() {
    uint16_t sum = 0;
    for (uint8_t i = 0; i < 4; i++) sum += analogRead(PIN_VOLUME);
    return (uint8_t)(((uint32_t)(sum / 4) * VOLUME_MAX) / 1023);
  }

  // 볼륨: 값이 바뀔 때만 보낸다. +-1은 흔들림으로 보고 무시 (0과 최대값 도달은 예외)
  void pollVolume(uint32_t now) {
    if (now - lastVolReadMs < 100) return;
    lastVolReadMs = now;
    uint8_t v = readPot();
    int diff = (int)v - (int)potVol;
    if (diff < 0) diff = -diff;
    bool edge = (v != potVol) && (v == 0 || v == VOLUME_MAX);
    if (diff >= 2 || edge) {
      potVol = v;
      wantVol = v;
      volDirty = true;
    }
  }

  // 곡이 끝나면 다음 곡 (마지막 곡 다음은 첫 곡)
  void pollEvents(uint32_t now) {
    while (player.available()) {
      uint8_t type = player.readType();
      if (type == DFPlayerPlayFinished && devPlaying &&
          now - lastFinishMs > DFP_FINISH_GUARD_MS && now - lastCmdMs > DFP_FINISH_GUARD_MS) {
        lastFinishMs = now;
        wantTrack = nextOf(wantTrack);
      }
    }
  }
}

namespace Audio {

bool begin() {
  serial.begin(DFP_BAUD);
  ready = player.begin(serial, true, true);   // ACK 사용, 시작 시 리셋
  if (!ready) return false;
  player.setTimeOut(500);
  player.outputDevice(DFPLAYER_DEVICE_SD);
  player.EQ(DFPLAYER_EQ_NORMAL);
  delay(DFP_CMD_GAP_MS);
  potVol = readPot();
  wantVol = potVol;
  player.volume(wantVol);
  lastCmdMs = millis();
  return true;
}

void update() {
  if (!ready) return;
  uint32_t now = millis();
  pollEvents(now);
  pollVolume(now);
  if (now - lastCmdMs < DFP_CMD_GAP_MS) return;

  if (wantPlaying) {
    if (loaded != wantTrack) {                 // 곡이 바뀌었거나 처음 재생
      player.playMp3Folder(wantTrack);         // /mp3/000N.mp3
      loaded = wantTrack;
      devPlaying = true;
      lastCmdMs = now;
      return;
    }
    if (!devPlaying) {                         // 같은 곡 이어서 재생
      player.start();
      devPlaying = true;
      lastCmdMs = now;
      return;
    }
  } else if (devPlaying) {
    player.pause();
    devPlaying = false;
    lastCmdMs = now;
    return;
  }

  if (volDirty) {
    player.volume(wantVol);
    volDirty = false;
    lastCmdMs = now;
  }
}

void togglePlay()        { wantPlaying = !wantPlaying; }
void setPlaying(bool on) { wantPlaying = on; }
void changeVolume(int8_t delta) {
  wantVol = constrain((int)wantVol + delta, 0, VOLUME_MAX);
  volDirty = true;
}
void next()              { wantTrack = nextOf(wantTrack); }
void prev()              { wantTrack = prevOf(wantTrack); }
bool isPlaying()         { return wantPlaying; }
bool isReady()           { return ready; }
uint8_t track()          { return wantTrack; }
uint8_t volume()         { return wantVol; }

}  // namespace Audio
