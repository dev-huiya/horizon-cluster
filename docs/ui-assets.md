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
    telltale_*.png             # 경고등 원본 이미지 (48×48 RGBA)
src/ui/generated/              # ← 변환 결과 (C). 커밋됨. 빌드는 이것만 씀.
    pretendard_20.c / _24.c / _28.c / _36.c / _62.c
    pretendard_bold_29.c / _30.c / _47.c / _48.c / _114.c
    telltale_*.c
tools/
    gen_assets.py              # 폰트+아이콘 변환 파이프라인
    gen_placeholder_icons.py   # 임시 아이콘 PNG 생성기 (PIL)
```

> `src/ui/generated/*.c`는 **커밋한다.** (CAN 코드젠과 달리 빌드마다 재생성하지 않음 →
> 일반 빌드에 Node/pip 불필요.) 에셋이 바뀔 때만 `tools/gen_assets.py`를 수동 실행.

## 폰트 (Pretendard)

- 방식: **오프라인 서브셋 변환** (`lv_font_conv`). 실제 쓰는 글자만 넣어 플래시 최소화.
- 크기/굵기:
  | C 심볼 | 원본 | 크기 | 용도 |
  |--------|------|------|------|
  | `pretendard_bold_114` | Bold | 114 | **메인 속도 숫자** (56 × 1.35 × 1.5) |
  | `pretendard_bold_48` | Bold | 48 | 기어 (현재 선택, 굵게) |
  | `pretendard_bold_47` | Bold | 47 | 제한속도(2자리) / AP 설정속도 숫자 (36 × 1.3) |
  | `pretendard_bold_30` | Bold | 30 | 제한속도(3자리: 100/110/120) — 표지판 안에 맞도록 축소 |
  | `pretendard_bold_29` | Bold | 29 | "최대" 라벨 (24 × 1.2) |
  | `pretendard_62` | Regular | 62 | 주행가능거리 숫자 (48 × 1.3) |
  | `pretendard_36` | Regular | 36 | SOC(%) 숫자 (28 × 1.3) |
  | `pretendard_28` | Regular | 28 | 기어 (비선택, 흐리게) |
  | `pretendard_24` | Regular | 24 | 속도 단위 KM/H·MPH (20 × 1.2) |
  | `pretendard_20` | Regular | 20 | 거리/SOC 단위, E/F 등 작은 텍스트 |
- 글리프: 라틴 `0x20-0x7F` + 한글 서브셋(현재 81자). Bold(숫자 전용)와 순수 라틴 폰트는 한글 미포함.
- **점멸등 아이콘**은 별도 에셋을 만들지 않고, `lv_obj_set_style_transform_scale_x/y`로 런타임에
  1.5배(256 → 384) 확대한다. 픽셀 아트를 다시 생성하지 않는 대신 벡터처럼 확대되어 약간 흐려질 수
  있음(허용 범위). 피벗은 중앙(`LV_PCT(50)`)으로 맞춰 원래 위치에서 대칭 확대되게 한다.
- **제한속도 표지판 원**(`limitRing_`/`limitInner_`)은 폰트가 아니라 LVGL 도형이며, 지름은
  96(외곽) / 69(흰 안쪽)px — 처음 1.3배 확대(92→120/66→86) 후 "너무 크다"는 피드백으로 0.8배
  축소한 결과다.
- **제한속도 숫자**(`limitLabel_`)는 자릿수에 따라 폰트를 바꾼다: 2자리는 `pretendard_bold_47`
  (기존 크기 유지), 3자리(100/110/120)는 `pretendard_bold_30`으로 축소해 69px 안쪽 원 안에
  여유 있게 들어가도록 했다. AP 설정속도(`apSpeedNum_`)는 항상 2자리 폰트를 쓴다(자릿수 무관, 값
  변경 대상 아님).
- **숫자-단위 수직 정렬**: `lv_obj_align_to(..., LV_ALIGN_OUT_RIGHT_BOTTOM, ...)`로 단위 라벨을
  숫자 옆에 붙일 때, 라벨의 "박스 하단"이 아니라 **폰트 베이스라인**을 기준으로 맞춘다. LVGL
  폰트는 디센더(하강부) 공간을 박스 안에 항상 확보하므로, 박스 하단을 그대로 맞추면 숫자(디센더가
  없음)보다 단위 텍스트가 아래로 처져 보인다. 각 폰트의 `.base_line`(생성된 `.c` 파일에 있는
  값, "바닥에서 베이스라인까지 거리")을 이용해 `yofs = unitFont.base_line - numberFont.base_line`
  로 오프셋을 계산했다 (거리 62pt/단위 20pt → -10, SOC 36pt/단위 20pt → -3).
  같은 이유로 제한속도 숫자 자체도 원 중앙에 `lv_obj_center` 대신
  `lv_obj_align(..., LV_ALIGN_CENTER, 0, -base_line/2)`로 살짝 위로 올려, 디센더 여백 때문에
  아래로 치우쳐 보이지 않게 했다 (47pt: -5px, 30pt: -3px).

### 한글 글자 추가하기

1. `tools/gen_assets.py`의 `KOREAN` 문자열에 필요한 글자를 추가(중복은 자동 제거).
2. 재생성: `python tools/gen_assets.py --fonts`
3. 커밋.

> ⚠️ Windows에서 한글은 **코드포인트(`--range 0xXXXX`)로** 넘긴다. `--symbols`에 raw UTF-8을
> 주면 `npx.cmd`/cmd.exe가 인코딩을 깨뜨린다(글리프 0개). 스크립트가 이미 코드포인트로 변환한다.

## 경고등 아이콘 (단색 A8 + LVGL recolor)

- 방식: **단색 알파 실루엣** PNG → LVGL C 배열(`lv_image_dsc_t`, **A8**), `LVGLImage.py` 사용.
  런타임에 `lv_obj_set_style_image_recolor()`로 상황별 색을 입힌다(색은 코드가 결정).
- 일부는 **플레이스홀더**(흰 실루엣, 라벨은 투명하게 뚫음, `tools/gen_placeholder_icons.py`가 생성)이고
  일부는 실제 아트로 교체됨(현재: brake/park/park_fault/seatbelt/tpms/fog_front/beam_high/beam_auto/
  turn_left/turn_right). PNG를 덮어쓴 뒤 `python tools/gen_assets.py --icons`만 다시 실행하면 됨
  (자동 생성은 하지 않음 — placeholder 스크립트는 임시 아이콘이 필요할 때만 수동 실행).
- **색 = 코드에서 틴트**: 같은 아이콘을 상태별로 재사용(brake red/amber, park on/fault,
  esc 정상/고장, TPMS soft/hard 등). **모양이 다르면**(하향빔≠상향빔) 아이콘은 별도.
- 빔 공유 슬롯: `beam_low/high/auto/auto_standby` 중 하나를 src 스왑 + recolor.
- 실제 아트로 교체: `assets/icons/`의 PNG를 **같은 파일명·단색·투명배경**으로 덮어쓰고
  `python tools/gen_assets.py --icons` 재실행. 파일명(=C 심볼명)이 바뀌면
  `cluster_screen.cpp`의 extern 선언도 고쳐야 한다.

### 아이콘별 설명

현재는 전부 **플레이스홀더**(흰 사각형 실루엣 + 이니셜 라벨 펀치아웃, 방향지시등만 삼각형)다.
실제 아트로 교체할 때 참고할 수 있도록 각 아이콘의 의미·조건·색을 정리한다. 색은 이미지에
없고 `SetTell(obj, on, color)`가 런타임에 recolor로 입힌다 — 아래 "색"은 코드가 넣는 값.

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
| `telltale_position_lamp` | `PRK` | 주차등/차폭등 — 라이트 스위치=PARKING **또는** 로우/하이빔 켜짐 | 초록 |
| `telltale_fog_front` | `FOGF` | 전면 안개등 켜짐 (좌/우 중 하나라도 ON) | 초록 (ISO 관례) |
| `telltale_fog_rear` | `FOGR` | 후면 안개등 켜짐 | 주황 (ISO 관례) |

**좌측 그리드 col2 — 경고**

| 아이콘 | 플레이스홀더 | 의미 | 색 |
|---|---|---|---|
| `telltale_brake` | `BRK` | 브레이크 경고 (EBD 고장 또는 브레이크액 부족) | 빨강 |
| `telltale_abs` | `ABS` | ABS — **고장(상시, 우선)** / **작동 중(점멸)** | 주황 상시(고장) · 초록 점멸(작동) |
| `telltale_esc` | `ESC` | 차체자세제어 — **능동 제어 중(점멸)** / 고장(상시) | 주황 점멸(능동) · 주황 상시(고장) |
| `telltale_traction_off` | `TC` | 트랙션 컨트롤 꺼짐 / 슬립스타트 모드 | 주황 |
| `telltale_park_fault` | `PEF` | 주차 브레이크 **전기 계통 고장** (좌측 그리드 전용 슬롯) | 주황 상시 |

> 주차 브레이크 **작동 중**(`telltale_park`)은 더 이상 이 슬롯을 공유하지 않고, 중앙 하단으로
> 이동했다(아래 "중앙 하단" 표 참고). 고장(`ttPark_`)과 작동(`sfParkOn_`)은 서로 다른 위젯이라
> 두 상태가 동시에 발생해도 각자 독립적으로 표시된다.

**중앙 하단 — 6종**

| 아이콘 | 플레이스홀더 | 의미 | 색 |
|---|---|---|---|
| `telltale_park` | `P!` | 주차 브레이크 **작동 중** (맨 왼쪽, 좌측 그리드의 고장 슬롯과 분리) | 빨강 상시 |
| `telltale_seatbelt` | `BELT` | 안전벨트 미착용 (운전석 또는 동승석) | 빨강 |
| `telltale_door_open` | `DOOR` | 도어/트렁크/프렁크 중 하나 이상 열림 | 빨강 |
| `telltale_vehicle_hold` | `HOLD` | 차량 홀드(정차 중 브레이크 자동 유지) | `#88898B` |
| `telltale_regen_limited` | `REGN` | 회생제동 제한 중(배터리 온도/충전 상태 등) | 초록 |
| `telltale_tpms` | `TPMS` | 타이어 공기압 경고 — 낮음/심각(상시), **시스템 고장(점멸)** | 주황 상시(낮음) · 빨강 상시(심각) · 빨강 점멸(시스템 고장) |

**방향지시등 (화면 상단, 중앙 좌우)**

| 아이콘 | 모양 | 의미 | 색 |
|---|---|---|---|
| `telltale_turn_left` | 왼쪽 향 삼각형 화살표 | 좌측 방향지시등 (또는 비상등 동시 점멸) | 초록 |
| `telltale_turn_right` | 오른쪽 향 삼각형 화살표 | 우측 방향지시등 (또는 비상등 동시 점멸) | 초록 |

500ms 주기로 `blinkPhase_`와 함께 show/hide. `hazard`=true면 좌우 동시 점멸(방향지시등 상태 무관).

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

3단 절대좌표 배치(474/476/474). 아이콘은 **고정 위치 + show/hide + recolor**(collapse 없음).
`Update()`의 `SetTell(obj, on, color)` / `SetTellBlink(obj, on, color, blink, phase)`.

**좌측 5×2 그리드**(x=10/62, y=10/62/114/166/218)
| 위치 | 아이콘 | 조건 / 색 |
|---|---|---|
| col1-1 | beam_low | lowBeam / green |
| col1-2 | beam_high/beam_auto (공유 슬롯) | highBeam/autoHighBeam 조합, blue·grey |
| col1-3 | position_lamp | lightSwitch=PARKING \|\| lowBeam \|\| highBeam / green |
| col1-4 | fog_front | frontFogOn / green |
| col1-5 | fog_rear | rearFogOn / amber |
| col2-1 | brake | brakeFault / red |
| col2-2 | abs | absFault→amber(우선) · absActive→green 점멸 |
| col2-3 | esc | escFault→amber 상시 · escActive→amber 점멸 |
| col2-4 | traction_off | tractionControlOff / amber |
| col2-5 | park_fault | parkBrakeFault / amber |

**중앙 하단 6** (맨 왼쪽부터): park(red, parkBrakeOn) · seatbelt(red) · door_open(red) ·
vehicle_hold(`#88898B`) · regen_limited(green) · tpms(hard→red · soft→amber · fault→red 점멸)

(신호 매핑 근거: [can-telltales.md](./can-telltales.md))

## 재생성 명령

```bash
# 사전 준비 (1회)
npm i -g lv_font_conv          # 또는 npx 자동 사용
pip install pypng lz4 pillow

python tools/gen_placeholder_icons.py   # (임시 아이콘 다시 그릴 때만)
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

## 빌드 검증 메모

이 저장소는 `/WX`·`-Werror`(경고=에러)로 빌드한다. LVGL v9.6에서 `lv_obj_add_flag/remove_flag`는
**deprecated**이므로 UI 코드는 `lv_obj_set_hidden()` / `lv_obj_set_scrollable()` 같은 per-flag
setter를 써야 한다.
