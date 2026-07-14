# UI 에셋 (폰트 · 경고등 아이콘)

계기판 UI에서 쓰는 **한글 폰트(Pretendard)** 와 **경고등 아이콘**을 어떻게 만들고 갱신하는지 정리한다.

## 폴더 구조

```
assets/
  fonts/
    Pretendard-Regular.otf     # 원본 (OFL 라이선스)
    Pretendard-Bold.otf
    OFL.txt                    # SIL Open Font License
  icons/
    telltale_*.png             # 경고등 원본 (44×44 RGBA, 방향지시등만 43×47)
src/ui/generated/              # ← 변환 결과 (C). 커밋됨. 빌드는 이것만 씀.
    pretendard_26.c / _31.c / _36.c / _47.c / _81.c
    pretendard_bold_38.c / _48.c / _61.c / _62.c / _137.c
    telltale_*.c               # 경고등 58×58, 방향지시등 43×47
tools/
    gen_assets.py              # 폰트+아이콘 변환 파이프라인
```

> `src/ui/generated/*.c`는 **커밋한다.** (CAN 코드젠과 달리 빌드마다 재생성하지 않음 →
> 일반 빌드에 Node/pip 불필요.) 에셋이 바뀔 때만 `tools/gen_assets.py`를 수동 실행.

## 폰트 (Pretendard)

- 방식: **오프라인 서브셋 변환** (`lv_font_conv`). 실제 쓰는 글자만 넣어 플래시 최소화.

> **2026-07 재확대**: 실물 패널의 체감 크기가 시뮬보다 훨씬 작아 **모든 글자를 1.3배** 키웠다.
> **메인 속도만 1.2배**가 예외다 — 1.3배(148px)로 키우면 3자리 고정폭 그룹이 293px로 불어나
> AP 블록과 제한속도 표지가 중앙 영역에서 밀려난다(볼드 숫자 폭 = 0.660 em).

- 크기/굵기:
  | C 심볼 | 원본 | 크기 | 용도 | 배율 |
  |--------|------|------|------|------|
  | `pretendard_bold_137` | Bold | 137 | **메인 속도 숫자** | 114 × **1.2** |
  | `pretendard_bold_62` | Bold | 62 | 기어 (현재 선택, 굵게) | 48 × 1.3 |
  | `pretendard_bold_61` | Bold | 61 | 제한속도(2자리) / AP 설정속도 숫자 | 47 × 1.3 |
  | `pretendard_bold_48` | Bold | 48 | 제한속도(3자리: 100/110/120) — 표지판 안에 맞도록 축소 | 37 × 1.3 |
  | `pretendard_bold_38` | Bold | 38 | "최대" 라벨 | 29 × 1.3 |
  | `pretendard_81` | Regular | 81 | 주행가능거리 숫자 | 62 × 1.3 |
  | `pretendard_47` | Regular | 47 | SOC(%) 숫자, 모터 kW 숫자 | 36 × 1.3 |
  | `pretendard_36` | Regular | 36 | 기어 (비선택, 흐리게) | 28 × 1.3 |
  | `pretendard_31` | Regular | 31 | 속도 단위 KM/H·MPH | 24 × 1.3 |
  | `pretendard_26` | Regular | 26 | 거리/SOC/kW 단위, E/F 등 작은 텍스트 | 20 × 1.3 |
- 글리프: 라틴 `0x20-0x7F` + 한글 서브셋(현재 81자). Bold(숫자 전용)와 순수 라틴 폰트는 한글 미포함.
- **폰트 크기를 바꿀 때는 낡은 `.c`가 남지 않게 하라.** `gen_assets.py`가 `FONTS` 목록에 없는
  `pretendard_*.c`를 자동 삭제한다 — 남겨두면 조용히 컴파일되어 ESP32 플래시를 잡아먹는다.
- **방향지시등 아이콘**은 여백을 제거한 **43×47 네이티브**로 1:1 그린다. (예전에는 66px 정사각
  에셋을 런타임 transform으로 1.5배 확대했으나, 지금은 확대하지 않는다 — 선명도 우선.)
- **제한속도 표지판 원**(`limitRing_`/`limitInner_`)은 폰트가 아니라 LVGL 도형이며, 글자와 **같은
  배율(1.3배)** 로 커졌다: 지름 **125**(외곽) / **90**(흰 안쪽)px. 숫자만 키우고 원을 그대로 두면
  비율이 깨져 보이므로 항상 함께 스케일할 것.
- **제한속도 숫자**(`limitLabel_`)는 자릿수에 따라 폰트를 바꾼다: 2자리는 `pretendard_bold_61`,
  3자리(100/110/120)는 `pretendard_bold_48`로 축소해 안쪽 원에 여유 있게 들어가도록 했다.
  AP 설정속도(`apSpeedNum_`)는 항상 2자리 폰트를 쓴다.
- **숫자-단위/바 정렬은 박스가 아니라 ink 기준**: LVGL 라벨의 박스 높이는 `line_height`라
  위(악센트)·아래(디센더)로 넉넉히 패딩된다. 박스를 그대로 바에 맞추면 폰트 크기를 바꿀 때마다
  간격이 달라진다. `cluster_screen.cpp`의 `DigitCenterOffset()` / `DigitInkTop()` /
  `DigitInkBottom()`이 `'0'` 글리프의 실제 잉크 상자를 폰트 메트릭에서 계산하므로, 바 위/아래
  라벨은 **바 가장자리 + 고정 시각 간격**(`kGapAboveBar` / `kGapBelowBar`)으로 배치한다.
  → 다음 번에 크기를 또 바꿔도 y 좌표를 손댈 필요가 없다.

### 한글 글자 추가하기

1. `tools/gen_assets.py`의 `KOREAN` 문자열에 필요한 글자를 추가(중복은 자동 제거).
2. 재생성: `python tools/gen_assets.py --fonts`
3. 커밋.

> ⚠️ Windows에서 한글은 **코드포인트(`--range 0xXXXX`)로** 넘긴다. `--symbols`에 raw UTF-8을
> 주면 `npx.cmd`/cmd.exe가 인코딩을 깨뜨린다(글리프 0개). 스크립트가 이미 코드포인트로 변환한다.

## 경고등 아이콘 (단색 A8 + LVGL recolor)

- 방식: **단색 알파 실루엣** PNG → LVGL C 배열(`lv_image_dsc_t`, **A8**), `LVGLImage.py` 사용.
  런타임에 `lv_obj_set_style_image_recolor()`로 상황별 색을 입힌다(색은 코드가 결정).
- **`assets/icons/`의 PNG가 원천(source of truth)** — 직접 그려서 넣는다(자동 생성 스크립트 없음).
  단색 실루엣·투명 배경으로 만들고, 교체 후 `python tools/gen_assets.py --icons`로 C만 재생성한다.
- **아이콘은 화면 크기 그대로 생성한다** (런타임 확대 없음 → 선명). 목표 크기는 `gen_assets.py`의
  `ICON_SIZE = 58`.
- ⚠️ **현재 원본은 44×44라 파이프라인이 58×58로 Lanczos 업스케일한다** — 임시방편이다.
  벡터 원본이 없어 엣지가 다소 물러진다. **58×58 실제 아트가 준비되면** 같은 파일명으로
  `assets/icons/`에 덮어쓰기만 하면 된다. 스크립트가 이미 목표 크기 이상인 원본은 업스케일을
  **자동 생략**하므로 코드 수정이 필요 없다.
- 방향지시등(`telltale_turn_*`)은 정사각이 아니고 네이티브(43×47)로 쓰므로 `ICON_NO_SCALE`에
  들어 있어 업스케일 대상에서 제외된다.
- 업스케일은 `assets/icons/` **원본을 건드리지 않는다** — 임시 디렉토리에 리샘플한 뒤 변환한다.
- **색 = 코드에서 틴트**: 같은 아이콘을 상태별로 재사용(brake red/amber, park on/fault,
  esc 정상/고장, TPMS soft/hard 등). **모양이 다르면**(하향빔≠상향빔) 아이콘은 별도.
- 빔 공유 슬롯: `beam_low/high/auto/auto_standby` 중 하나를 src 스왑 + recolor.
- 실제 아트로 교체: `assets/icons/`의 PNG를 **같은 파일명·단색·투명배경**으로 덮어쓰고
  `python tools/gen_assets.py --icons` 재실행. 파일명(=C 심볼명)이 바뀌면
  `cluster_screen.cpp`의 extern 선언도 고쳐야 한다.

### 아이콘별 설명

각 아이콘의 의미·조건·색을 정리한다. 색은 이미지에 없고 `SetTell(obj, on, color)`가 런타임에 recolor로 입힌다 — 아래 "색"은 코드가 넣는 값.

**하이빔 슬롯 (`telltale_beam_high`/`telltale_beam_auto` — 2개 중 1개만 표시, `Update()`에서 src 스왑)**

로우빔은 전용 슬롯(`telltale_beam_low`, 좌측 col1-1)으로 분리되어 있어 하이빔과 동시에 표시될 수 있다.

| 아이콘 | 의미 (켜지는 조건) | 색 |
|---|---|---|
| `telltale_beam_low` | 로우빔(하향등) 켜짐 (전용 슬롯, col1-1) | 초록 |
| `telltale_beam_high` | 하이빔(상향등) **수동** 켜짐 (오토하이빔 꺼짐) | 파랑 |
| `telltale_beam_auto` | 오토하이빔 **활성 — 하이빔 켜짐** | 파랑 |
| `telltale_beam_auto` | 오토하이빔 **대기 — 하이빔 보류** (같은 이미지, 색만 다름) | `#9B9B9B` (회색) |

> `telltale_beam_auto_standby`는 제거됨. 대기 상태는 `telltale_beam_auto` 이미지에 회색(`#9B9B9B`) recolor로 구분.

**좌측 그리드 col1 — 조명**

| 아이콘 | 플레이스홀더 | 의미 | 색 |
|---|---|---|---|
| `telltale_beam_low` | — | 로우빔(하향등) 켜짐 | 초록 |
| `telltale_beam_high`/`telltale_beam_auto` | — | 하이빔(상향등) — 위 "하이빔 슬롯" 참고 | 파랑 · 회색(대기) |
| `telltale_position_lamp` | `PRK` | 주차등/차폭등 — 라이트 스위치=On/Parking **또는** 로우빔 켜짐 | 초록 |
| `telltale_fog_front` | `FOGF` | 전면 안개등 켜짐 (좌/우 중 하나라도 ON) | 초록 (ISO 관례) |

> 후면 안개등(`telltale_fog_rear`)은 2×4 재편 때 **col2 맨 아래**로 옮겼다.

**좌측 그리드 col2 — 경고 / 파워트레인**

| 아이콘 | 플레이스홀더 | 의미 | 색 |
|---|---|---|---|
| `telltale_regen_limited` | `REGN` | 회생제동 제한 중(배터리 온도/충전 상태 등) — 중앙에서 이쪽으로 이동 | 초록 |
| `telltale_abs` | `ABS` | ABS — **고장(상시, 우선)** / **작동 중(점멸)** | 주황 상시(고장) · 초록 점멸(작동) |
| **안정성 통합 슬롯** | `ESC`/`TC` | ESC + 트랙션 오프 — 아래 참고 | 주황 |
| `telltale_fog_rear` | `FOGR` | 후면 안개등 켜짐 | 주황 (ISO 관례) |

**안정성 통합 슬롯 (`ttStability_` — ESC와 트랙션 오프가 한 칸을 공유, src 스왑)**

| 우선순위 | 조건 | 아이콘 | 색 / 표현 |
|---|---|---|---|
| 1 | `escFault` | `telltale_esc` | 주황 **상시** |
| 2 | `escActive` | `telltale_esc` | 주황 **점멸** |
| 3 | `tractionControlOff` | `telltale_traction_off` | 주황 상시 |

> 두 신호는 **다른 ECU에서 온다** (`ESP_espLampFlash` ↔ `DI_tractionControlMode`/`UI_a018_SlipStartOn`).
> 구조적으로 동시 발생이 막혀 있지 않으므로 우선순위를 정의한다. 고장이 최우선이고,
> **일시적인 ESC 개입이 정적인 트랙션-오프 상태보다 위**다 — 개입이 끝나면 트랙션-오프 아이콘이
> 저절로 돌아오지만, 반대 순서면 개입 사실이 아예 안 보인다.

**중앙 상단 — 주행 중 시선 집중 구역** (방향지시등 사이)

| 아이콘 | 의미 | 색 |
|---|---|---|
| `telltale_tpms` | 타이어 공기압 경고 — 낮음/심각(상시), **시스템 고장(점멸)** | 주황 상시(낮음) · 빨강 상시(심각) · 빨강 점멸(고장) |
| `telltale_seatbelt` | 안전벨트 미착용 (운전석 또는 동승석) | 빨강 |
| `telltale_vehicle_hold` | 차량 홀드(정차 중 브레이크 자동 유지) | `#88898B` |

**중앙 하단 — 정차 시 확인 구역** (속도 단위 텍스트 좌우로 분산 배치)

| 아이콘 | 의미 | 색 |
|---|---|---|
| **park/brake 통합 슬롯** | 브레이크 고장 + 주차브레이크 고장/작동 — 아래 참고 | 빨강 · 주황 |
| `telltale_door_open` | 도어/트렁크/프렁크 중 하나 이상 열림 | 빨강 |

**park/brake 통합 슬롯 (`cbParkBrake_` — 3개 상태가 한 칸을 공유, src 스왑)**

| 우선순위 | 조건 | 아이콘 | 색 |
|---|---|---|---|
| 1 | `brakeFault` | `telltale_brake` | 빨강 |
| 2 | `parkBrakeFault` | `telltale_park_fault` | 주황 |
| 3 | `parkBrakeOn` | `telltale_park` | 빨강 |

> 좌측 그리드가 2×5 → 2×4로 줄면서 브레이크 고장등이 갈 곳을 잃었다. 세 상태는 실제로 함께
> 뜨는 일이 사실상 없으므로 한 칸을 공유하고, **고장 우선**(그중 빨강인 브레이크 고장이 최우선)으로
> 해소한다.

**방향지시등 (화면 상단, 중앙 좌우)**

| 아이콘 | 모양 | 의미 | 색 |
|---|---|---|---|
| `telltale_turn_left` | 왼쪽 향 삼각형 화살표 | 좌측 방향지시등 (또는 비상등 동시 점멸) | 초록 |
| `telltale_turn_right` | 오른쪽 향 삼각형 화살표 | 우측 방향지시등 (또는 비상등 동시 점멸) | 초록 |

500ms 주기로 show/hide. `hazard`=true면 좌우 동시 점멸(방향지시등 상태 무관).

> **좌우 x는 반드시 화면 중심에서 유도하라.** `kBlinkRightX = kScreenW - kBlinkW - kBlinkLeftX`.
> 예전에는 두 x를 각각 하드코딩했고, 아이콘 여백이 좌우로 달라 중심에서 좌 204px / 우 218px로
> **13px 어긋나** 있었다("우측 화살표가 바깥으로 치우쳐 보인다"의 정체).

**화면에서 제거됨 (아이콘 삭제, `VehicleState` 필드/디코드/빌더 매핑은 보존 — 추후 텔테일이 아닌 별도 기능으로 재구현 예정)**

| 필드 | 과거 아이콘 | 비고 |
|---|---|---|
| `forwardCollisionWarn` | `telltale_fcw` (삭제됨) | FCW — 아이콘/에셋 삭제, 로직 보존 |
| `laneDeparture` | `telltale_lane_departure` (삭제됨) | LDW — 아이콘/에셋 삭제, 로직 보존 |
| `blindSpotLeft`/`blindSpotRight` | `telltale_blind_spot_l/r` (삭제됨) | 후측방 경고 — 아이콘/에셋 삭제, 로직 보존 |
| `handsOn` | `telltale_hands_on` (삭제됨) | hands-on nag — 아이콘/에셋 삭제, 로직 보존 |

**완전히 제거됨 (아이콘 + 기능 모두 삭제)**: 출력 제한(`telltale_power_limited`, `powerLimited` 필드, `BMS_powerLimitsState` 신호) — mock 컨트롤러 컨트롤까지 전부 삭제됨.

(신호 상세는 [can-telltales.md](./can-telltales.md) 참고.)

### 레이아웃 & 아이콘 ↔ VehicleState 매핑

절대좌표 배치. 아이콘은 **고정 위치 + show/hide + recolor**(collapse 없음), 58×58 1:1.
`Update()`의 `SetTell(obj, on, color)` / `SetTellBlink(obj, on, color, blink, phase)`.

**좌측 2×4 그리드** (x=10/76, y=12/78/144/210 — 아이콘이 58px로 커져 5행 → 4행)

| 위치 | 아이콘 | 조건 / 색 |
|---|---|---|
| col1-1 | beam_low | lowBeam / green |
| col1-2 | beam_high/beam_auto (공유 슬롯) | highBeam/autoHighBeam 조합, blue·grey |
| col1-3 | position_lamp | lightSwitch=On\|Parking \|\| lowBeam / green |
| col1-4 | fog_front | frontFogOn / green |
| col2-1 | regen_limited | regenLimited / green |
| col2-2 | abs | absFault→amber(우선) · absActive→green 점멸 |
| col2-3 | **안정성 통합** | escFault→amber 상시 · escActive→amber 점멸 · tractionControlOff→amber |
| col2-4 | fog_rear | rearFogOn / amber |

**중앙 상단** (y=10, x=611/683/755 — 방향지시등 사이): tpms · seatbelt · vehicle_hold

**중앙 하단** (y=206 — 속도 단위 좌우로 분산): **park/brake 통합**(x=595) · km/h · door_open(x=771)

> 하단 경고등을 단위 텍스트 양옆에 두는 이유: 속도가 137px가 되면서 세로 280px에 별도의
> 아이콘 행을 넣을 공간이 사라졌다. 한 줄을 공유해 세로 여백을 벌었다.
> km/h 텍스트만 아이콘 중심선보다 **15px 위**로 올렸다(눈대중 조정).

**주요 좌표** (`cluster_screen.cpp` 상단 상수 블록)

| 요소 | 좌표 |
|---|---|
| 속도 (중심) | x=712, 3자리 고정폭 (`MaxDigitAdvance` × 3 ≈ 271px) |
| 방향지시등 | y=10, 좌 x=480 / 우 x=901 (**유도값**, 중심 ±210.5) |
| 제한속도 표지 | x=872, y=72, 지름 125 |
| AP 최대속도 블록 | x=425, 폭 130 |
| 배터리 바 | **우측 정렬** — 우측 끝 x=1384 고정, 334×18 → x=1050 |
| 기어 갤러리 | x=146, 250×125 (**항시 표시**) |
| ~~모터 게이지~~ | **비활성** — 아래 참고 |

> **AP 블록과 제한속도 표지는 화면 중심(712) 기준 좌우 대칭**이다. `kMirrorDx`(=227)가 기본
> 거리이고, `kMirrorNudge`(=5)가 **양쪽을 똑같이 중심 쪽으로** 당긴다(표지는 왼쪽, AP는 오른쪽).
> 눈대중으로 위치를 조정할 때 **한쪽에만 적용하면 대칭이 깨진다** — 반드시 `kMirrorNudge`를 쓸 것.

> **배터리 바는 우측 끝(1384)이 앵커**다. 폭을 줄이면 왼쪽에서 깎여 F/우측 여백이 그대로 유지된다.
> 주행가능거리 숫자는 `kGapAboveBar`(=17)로 바 위에 띄운다 — 값을 키우면 숫자가 위로 올라간다.

**모터 파워 게이지 (비활성)**

기어가 D/R 변경 후 ~2초 뒤 페이드아웃하면 같은 상자에서 모터 게이지로 크로스페이드되는 구조였다.
**기어를 항시 표시로 바꾸면서 게이지가 있을 자리가 없어져 주석 처리**했다. 멤버·`kMBar*` 상수·
`MotorBarValue()`는 남겨두어 되살릴 때 다시 유도할 필요가 없게 했다. 비활성 상태에서 `motor*`
위젯은 `nullptr`이므로 `Update()`/`ApplyTheme()`의 모든 접근은 가드되거나 주석 처리돼 있다.

**측후방 접근 경고 (화면 가장자리 빨강 그라디언트)**

| 레벨 | 모양 | 위치 |
|---|---|---|
| L1 | 얇은 15px 띠, 폭 300 | **상단** 가장자리 |
| L2 | 전체 높이, 폭이 **40–60px 사이를 0.6초 주기로 호흡** | 좌/우 가장자리 |

L2의 호흡 상수: `kL2MinW` / `kL2MaxW` / `kL2BreathMs`.
진입/이탈은 양쪽 다 화면 가장자리에서 밀려나오는 슬라이드(220ms smoothstep).

(신호 매핑 근거: [can-telltales.md](./can-telltales.md))

## 재생성 명령

```bash
# 사전 준비 (1회)
npm i -g lv_font_conv          # 또는 npx 자동 사용
pip install pypng lz4 pillow

python tools/gen_assets.py              # 폰트 + 아이콘 → src/ui/generated/
python tools/gen_assets.py --fonts      # 폰트만
python tools/gen_assets.py --icons      # 아이콘만
```

## LVGL 설정

- 아이콘은 **절대좌표 고정 배치**(collapse 없음) → flex 불필요. `lv_conf.h`의 `LV_USE_FLEX 1`은
  남겨두었으나 현재 미사용. 오프라인 C 폰트·컴파일 인라인 A8 이미지는 별도 conf 플래그 불필요.
- recolor: `lv_obj_set_style_image_recolor()` + `_recolor_opa(LV_OPA_COVER)` — A8이라 알파가 곧 모양.
- 생성된 `.c`는 **C로 컴파일**되고, `cluster_screen.cpp`(C++)에서 `extern "C"`로 선언해 링크한다
  (MSVC 심볼 데코레이션 회피). 심볼명 = 파일명.

## 레이아웃 검증

경고등이 하나도 안 켜진 화면으로는 좌표 충돌을 찾을 수 없다. 시뮬레이터의 Mock Controller
**Debug** 섹션에 전체 점등 버튼이 있다:

- **Layout check: faults** — 통합 슬롯이 고장 분기를 타는 상태 (ESC / BRAKE)
- **Layout check: no faults** — 통합 슬롯이 하위 분기를 타는 상태 (TRACTION OFF / PARK)

두 변형이 필요한 이유: 통합 슬롯은 고장 우선이라 한 번에 최상위 분기만 보인다.

자동화(스크린샷 캡처 등)에서는 환경변수로 같은 상태를 만들 수 있다:

```bash
TESLA_LAYOUT_CHECK=1 ./tesla_cluster_sim    # 고장 변형
TESLA_LAYOUT_CHECK=2 ./tesla_cluster_sim    # 무고장 변형

# 함께 쓸 수 있는 보조 플래그
TESLA_LAYOUT_DAY=1   # 화이트(주간) 테마 — README 히어로 이미지가 이 조합으로 생성됨
TESLA_LAYOUT_BS=1    # 측후방 경고 L1 좌우 동시 (상단 얇은 띠)
TESLA_LAYOUT_BS=2    # 측후방 경고 L2 좌우 동시 (전체 높이 50px)
```

점등 상태는 각 슬롯의 **상시(solid) 변형**을 고른다 — 점멸 상태로 캡처하면 500ms 위상에 걸려
아이콘이 빠진 채로 찍힐 수 있기 때문이다. (방향지시등만은 본질적으로 점멸이라 비상등을 켜고
여러 장 찍어 ON 위상을 잡는다.)

## 빌드 검증 메모

이 저장소는 `/WX`·`-Werror`(경고=에러)로 빌드한다. LVGL v9.6에서 `lv_obj_add_flag/remove_flag`는
**deprecated**이므로 UI 코드는 `lv_obj_set_hidden()` / `lv_obj_set_scrollable()` 같은 per-flag
setter를 써야 한다.
