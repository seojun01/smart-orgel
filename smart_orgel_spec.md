# 스마트 오르골 기능명세서 (Arduino UNO)

> 이 문서만 읽고 `smart_orgel/` 스케치를 이해·수정·재작성할 수 있도록 쓴 명세. 대상 보드는 **Arduino UNO R3 한 대**(SRAM 2KB, 플래시 32KB).
> 기준 자료: `smart_orgel_plan.pdf`(2026-11-20, 팀 회의 11-23 반영)와 회로도 **2026-11-24**. 둘이 다르면 **회로도를 우선**한다(아래 "계획서와 다른 점").

## 1. 한 줄 요약
음악을 재생하면 위에 올라간 피규어가 돈다. 온습도로 불쾌지수를 계산해 RGB LED 색으로 보여 주고, LCD에 온습도·볼륨·곡 정보를 표시한다. 어두워지면 절전한다.

## 2. 하드웨어와 핀 (모든 값은 `config.h`)
| 부품 | 핀 | 비고 |
|---|---|---|
| DHT11 | D13 | DATA. 2초에 1번만 읽는다 |
| 적외선 수신기 | D2 | OUT. NEC 리모컨. D13에 두면 SoftwareSerial과 인터럽트가 충돌한다 |
| 버튼 ×3 | D3 이전 곡 / D4 다음 곡 / D5 재생·정지 | `INPUT_PULLUP`, 반대쪽 다리 GND, 눌리면 LOW |
| DFPlayer Mini | D6 ← DFPlayer TX, D12 → DFPlayer RX | SoftwareSerial 9600. **D12는 1kΩ을 거쳐 연결**. SD(FAT32) `/mp3/0001.mp3`… |
| ULN2003 + 28BYJ-48 | IN1 D7, IN2 D8, IN3 A2, IN4 A3 | 보드 +/− 는 5V/GND |
| RGB LED (공통 캐소드) | R D9, G D10, B D11 | PWM, 색마다 220Ω, 공통 다리 GND, 값이 클수록 밝음 |
| 조도센서(CDS) | A0 | 5V–CDS–A0–10kΩ–GND, 밝을수록 값이 커진다 |
| 가변저항 10kΩ | A1 | 가운데 단자, 양 끝 5V·GND. 볼륨 |
| LCD 1602 I2C | A4 SDA, A5 SCL | 주소 0x27, 응답이 없으면 0x3F |
| 스피커 3W 4Ω ×2 | DFPlayer SPK_1/SPK_2 | **직렬(8Ω)**, GND에 연결하지 않음 |
| 비움 | D0, D1 | USB 시리얼 |

전원: 9V 어댑터를 UNO 배럴잭에(USB 500mA로는 모터+DFPlayer가 모자랄 수 있음). 모든 부품은 5V·GND 공통.
배치: LCD·DHT11·조도센서·버튼은 상자 **밖** 브레드보드, 나머지는 상자 안. 밖 부품과 UNO 사이 선은 30cm 이하(I2C 안정성).

## 3. 파일 구조 (Arduino 스케치 폴더 `smart_orgel/`)
| 파일 | 책임 | 공개 함수(네임스페이스) |
|---|---|---|
| `smart_orgel.ino` | `setup`/`loop`, 모듈 연결, 절전 판정 적용 | — |
| `config.h` | 핀, 상수, 곡 제목, 불쾌지수 경계, LED 색표 | — |
| `audio.h/.cpp` | DFPlayer 재생·정지·이전·다음·자동 다음 곡, 가변저항 볼륨 | `Audio::begin/update/togglePlay/setPlaying/next/prev/isPlaying/isReady/track/volume` |
| `controls.h/.cpp` | 버튼 3개 디바운스, 눌린 순간 이벤트 | `Controls::begin/update/pressed(Button)` |
| `sensors.h/.cpp` | DHT11, 불쾌지수, 조도(이동평균+히스테리시스) | `Sensors::begin/update/hasClimate/tempC/humidity/discomfortIndex/discomfortStage/lightPercent/isDark` |
| `display.h/.cpp` | LCD 2행 표시, RGB LED 색, 백라이트 | `Display::begin/showBoot/update/setBacklight` |
| `ir.h/.cpp` | 적외선 리모컨 수신(TinyIRReceiver) | `Remote::begin/read` |
| `motor.h/.cpp` | 스텝모터 6rpm 논블로킹 회전 | `Motor::begin/update(bool run)` |

원칙: 모든 모듈은 `update()`를 `loop()`에서 반복 호출하는 **논블로킹** 구조다. `delay()`는 `setup()` 안에서만 쓴다. `String` 클래스는 쓰지 않는다(SRAM 부족 방지).

## 4. 기능 명세
| ID | 기능 | 동작 규칙 (이 규칙이 곧 수락 기준) | 구현 |
|---|---|---|---|
| F1 | 곡 재생 | SD `/mp3/000N.mp3`를 `playMp3Folder(N)`로 재생. 곡은 1~`TRACK_COUNT`(5). 곡이 끝나면 다음 곡, 마지막 곡 다음은 1번. 부팅 직후는 **정지** 상태, 선택 곡은 1번 | audio |
| F2 | 버튼 | D3 이전 곡(1번 이전은 마지막 곡), D4 다음 곡, D5 재생↔정지. 눌린 **순간만** 인식(디바운스 30ms). 정지 중 곡을 바꾸면 선택만 바뀌고, 재생을 누르면 선택한 곡부터 재생. 재생 중 곡을 바꾸면 즉시 그 곡 재생 | controls, audio |
| F3 | 볼륨 | A1을 0~30으로 변환해 `volume()` 전송. 값이 **바뀔 때만** 보내고 ±1 변화는 무시(0과 30 도달은 예외). 가변저항을 스피커 회선에 넣지 않는다 | audio |
| F10 | 리모컨 | ▶❚❚ 재생↔정지, ⏮/⏭ 이전·다음 곡, VOL−/+ 볼륨 2씩(약 0.5초 넘게 길게 누르면 연속). 볼륨은 가변저항과 리모컨 중 **마지막에 조작한 쪽**. 절전 중 입력은 버린다. 코드는 `config.h`의 `IR_*` | ir, audio |
| F4 | 피규어 회전 | **재생 중일 때만** 28BYJ-48을 6rpm(2048스텝/회전)으로 회전. 정지하면 멈추고 코일 4핀을 LOW로 내려 발열을 막는다. 재생 상태는 스케치 안의 변수(`wantPlaying`)로 판단(BUSY 핀 없음) | motor |
| F5 | 불쾌지수 LED | 2초마다 DHT11을 읽어 DI = 0.81T + 0.01H(0.99T − 14.3) + 46.3. 단계: DI<70 → 1, <73 → 2, <76 → 3, 그 이상 → 4 (시연용으로 낮춘 값, 일반 기준 68/75/80). 단계마다 RGB 색표(`DI_COLORS`)로 표시, 200ms마다 PWM 갱신. **밝기는 조도를 따름**: 15% 이하 3% 밝기, 45% 이상 30%, 사이는 비례(`LED_*` 상수) | sensors, display |
| F6 | LCD | 화면 전환 없이 **2행 고정**. 1행 온도 `TTC`, 습도 `HH%`, 볼륨 `Vol 0~30` 순서(예: `24C 45%  Vol 18`, 센서값이 없으면 `--C --%`). 2행 `> 1/5 Sirens` 형식(재생 중이면 `>`, 정지면 공백). 영문·숫자만(한글 불가), 제목이 10자를 넘으면 10칸 안에서 흐른다(처음 1.5초 정지, 0.4초에 한 칸, 곡이 바뀌면 처음부터). **바뀐 칸만**, `update()` 한 번에 1칸씩 쓴다(모터 끊김 방지). 시간·시계는 표시하지 않는다 | display |
| F7 | 절전 | 밝기 **15% 미만**이면 절전: 재생 정지 + LCD 백라이트 끔(모터는 정지 상태가 되어 멈춤). **18% 초과**면 백라이트 복귀. 복귀해도 재생은 **버튼으로 다시 시작**. 15~18%는 현재 상태 유지(히스테리시스). 조도값은 이동평균으로 흔들림을 막는다 | sensors, .ino |
| F8 | 장애 허용 | DFPlayer 초기화 실패 → LCD 2행에 `DFPlayer ERROR`, 모터는 멈춤, 나머지 기능은 계속. LCD 응답 없음 → LCD 출력만 생략. DHT11 읽기 실패 → 이전 값 유지 | audio, display, sensors |

### DFPlayer 명령 규칙 (F1~F3 공통)
- 명령 사이에 **100ms 이상** 간격을 둔다(응답이 느려서 연속 명령이 무시됨).
- `audio.cpp`는 "원하는 상태"와 "DFPlayer 실제 상태"를 따로 들고, 100ms마다 차이를 **하나씩** 맞춘다. 우선순위는 재생/곡 변경 → 정지 → 볼륨.
- 곡 종료 이벤트(`DFPlayerPlayFinished`)는 마지막 명령 후 1초 이내거나 직전 종료 이벤트 후 1초 이내이면 무시(중복·오인 방지).
- 부팅 시 `begin(serial, true, true)`로 ACK·리셋, 출력 장치 SD, EQ Normal, 초기 볼륨은 가변저항 값.

## 5. 부팅과 루프 순서
- `setup()`: `Display::begin` → `Display::showBoot`(`Smart Orgel / Booting...`) → `Controls::begin` → `Sensors::begin` → `Motor::begin` → `Audio::begin`(1~2초 걸림).
- `loop()`: `Sensors::update` → `Controls::update` → 절전 상태 변화 처리 → (절전이 아니면) 버튼 처리, 절전 중이면 버튼 입력을 **버린다** → `Audio::update` → `Motor::update(재생 중)` → `Display::update`.

## 6. 라이브러리 (Arduino 라이브러리 관리자)
`LiquidCrystal I2C`(Frank de Brabander), `DHT sensor library` + `Adafruit Unified Sensor`(Adafruit), `DFRobotDFPlayerMini`(DFRobot), `IRremote`(TinyIRReceiver만 사용). 내장: `Stepper`, `SoftwareSerial`, `Wire`.
`Stepper`는 ULN2003+28BYJ-48 표준 순서 `(2048, IN1, IN3, IN2, IN4)`로 만든다.

## 7. 계획서와 다른 점 (회로도 11-24를 따른 부분)
| 항목 | 계획서 PDF | 이 스케치(회로도 기준) |
|---|---|---|
| 상태 LED | 단색 LED 4개 D10~D13 (1~4개 점등) | **RGB LED 1개** D9~D11 (4단계를 색으로) |
| DFPlayer RX | D9 | **D12** (D6은 같음) |
| D13 | LED 4 | 비움(적외선 수신기 예정) |
| 구 스케치 | tone() 멜로디, 버튼 4개, 화면 전환 | 모두 폐기, 새 설계로 재작성 |

## 8. 가정과 미결정 사항 (팀 확인 필요)
1. **RGB 색표**: 색 1단계 초록(좋음), 2·3단계 파랑(중간), 4단계 빨강(나쁨). `config.h`의 `DI_COLORS`에서 바꾼다.
2. **곡 제목**: 1 Sirens, 2 Another Name, 3 Calypso / Agamemnon, 4 Zeus's Law, 5 The Trial of the Bow / Vengeance. `TRACK_TITLES`에 전체 제목을 넣는다.
3. **시계**: 넣지 않기로 결정(2026-12-03). 가동 시간 표시도 뺐다.
4. **절전 중 버튼**: 계획서에 없는 결정. 화면이 꺼져 있으므로 무시하도록 구현했다(재생이 의도치 않게 시작되는 것을 방지).
5. **절전 중 RGB LED**: 계획서에 지정이 없어 끄지 않고 현재 색을 최소 밝기로 유지한다.
6. 적외선 리모컨은 추가함(F10, D2).
7. 아직 실물 보드에서 검증하지 않았다. 문법 검사와 재생 상태 로직 시뮬레이션만 했다. 실제 mp3·스피커·모터로 3주차 단위 테스트에서 확인해야 한다.

## 9. 알려진 한계
- DHT11 읽기(약 20ms)와 DFPlayer 수신 중에는 인터럽트가 꺼져 모터 속도가 순간적으로 흔들릴 수 있다(재생 상태나 버튼 인식에는 영향 없음).
- DFPlayer 곡 종료 이벤트가 모듈에 따라 두 번 오거나 오지 않을 수 있다. 1초 보호 시간으로 완화했지만 실기에서 확인한다.
- LCD는 한글을 표시하지 못한다(HD44780 글자 ROM 한계).

## 10. 확인 체크리스트
- [ ] 부팅 시 LCD에 `Smart Orgel / Booting...` 후 두 줄 표시로 전환, 곡은 정지 상태
- [ ] D5 → 1번 곡 재생, 피규어 회전, `>` 표시 / 다시 누르면 정지
- [ ] D3/D4 → 곡 번호 순환(5→1, 1→5), 재생 중이면 곡이 바로 바뀜
- [ ] 곡이 끝나면 자동으로 다음 곡, 5번 다음은 1번
- [ ] 가변저항 → 볼륨 0~30
- [ ] 손으로 DHT11을 데우면 RGB 색이 단계별로 바뀜
- [ ] 조도센서를 가리면(15% 미만) 재생 정지 + 백라이트 꺼짐, 밝히면 백라이트만 복귀
- [ ] DFPlayer를 뽑고 켜면 `DFPlayer ERROR`, 나머지 기능은 동작
