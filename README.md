# 스마트 오르골 (Arduino UNO)
## 2026년 2학기 오픈소스하드웨어응용 프로젝트 작품

### 1조 팀원
- 김태정, 박서준, 송현민, 최선우

---

음악을 재생하면 위의 피규어가 돌고, 온습도(불쾌지수)를 RGB LED 색으로 보여 주며, LCD에 온습도·볼륨·곡 제목을 표시한다. 어두우면 절전한다. 버튼, 가변저항, 적외선 리모컨으로 조작한다.

| 경로 | 내용 |
|---|---|
| `smart_orgel/` | 본 스케치 |
| `smart_orgel_spec.md` | 기능명세서 (핀 배치, 동작 규칙) |
| `circuit.svg` | 회로도 |
| `test_outer/`, `test_inner/` | 부품 단위 테스트 스케치 (개발 당시 설정) |
| `model/` | 케이스 3D 모델 생성 스크립트와 STL (피규어 메시는 미포함, 환경변수 `FIGURE_STL`로 지정) |

## 빌드
라이브러리: LiquidCrystal I2C, DHT sensor library, Adafruit Unified Sensor, DFRobotDFPlayerMini, IRremote, Stepper

```sh
arduino-cli compile --fqbn arduino:avr:uno -u -p <포트> smart_orgel
```

SD 카드에는 곡을 `/mp3/0001.mp3` ~ `0005.mp3`로 넣는다. 음원은 저장소에 포함하지 않는다.
