# 클러스터 UI 전면 확대 · 재배치 계획

**작성일**: 2026-07-14
**배경**: 실물 디스플레이(1424×280)의 체감 크기가 예상보다 작아, 모든 UI 요소를 키우고 재배치한다.
**핵심 파일**: `src/ui/cluster_screen.cpp` (774줄), `src/ui/cluster_screen.h`, `tools/gen_assets.py`, `assets/icons/`

---

## 확정된 결정 사항

| # | 항목 | 결정 |
|---|---|---|
| 1 | 폰트 배율 | **1.3배** (속도만 예외) |
| 2 | 속도 숫자 | **1.2배** (114 → 137px) — 1.3배는 가로가 안 맞아 하향 |
| 3 | progress 높이 | **1.2배** (15 → 18px), 배터리 바 · 모터 게이지 둘 다 |
| 4 | 아이콘 크기 | **58×58 통일** (좌측 · 중앙 모두). 현 44×44를 업스케일, 추후 실제 58×58 원본으로 교체 |
| 5 | 좌우 영역 | **재배치 허용** — 속도 확대를 위해 기어/AP/제한속도/배터리 바 모두 이동 |
| 6 | 제한속도 표지 | 글자와 **같은 배율(1.3배)** 로 원도 확대 (96/69 → 125/90) |
| 7 | 통합 슬롯 우선순위 | **고장 우선** (2개 슬롯 모두) |

### 플레이스홀더 금지
아이콘 아트를 **새로 만들지 않는다.** 기존 44×44 PNG를 리샘플 업스케일만 한다.

---

## 발견된 제약 (계획의 근거)

### 가로 공간이 병목이다
볼드 숫자 폭 = **0.660 em** (생성된 폰트 C 배열에서 실측).

- 속도 1.3배(148px) → 3자리 고정폭 226 → **293px**. AP 블록과 제한속도 표지가 들어갈 자리가 사라진다.
- 속도 1.2배(137px) → 3자리 고정폭 **271px** (x 576~847). 좌우 재배치로 수용 가능.

→ **속도만 1.2배**로 하향 조정하는 근거.

### 세로 280px도 빡빡하다
속도(137px, ink 높이 ~99px)와 상·하단 경고등이 세로로 충돌한다.
→ **하단 경고등 2개를 km/h 단위 텍스트 좌우로 분산**하여 세로 한 줄을 절약한다 (사용자 제안).

### 생성물이 stale이다
`assets/icons/telltale_turn_*.png`는 43×47로 갱신됐으나
`src/ui/generated/telltale_turn_left.c`는 아직 **66×66**이다. `gen_assets.py`를 안 돌린 상태.

### 아이콘 벡터 원본이 없다
`assets/icons`에 PNG만 존재. 44 → 58 업스케일은 엣지가 다소 물러진다 (임시 감수).

---

## 폰트 재생성 표

`tools/gen_assets.py`의 `FONTS` 리스트를 교체한다.

| 기존 | 역할 | 신규 | 배율 |
|---|---|---|---|
| `pretendard_20` | 소형 (단위, E/F, kW, %) | **26** | ×1.3 |
| `pretendard_24` | 속도 단위 km/h | **31** | ×1.3 |
| `pretendard_28` | 기어 (비활성) | **36** | ×1.3 |
| `pretendard_36` | SOC 숫자, 모터 kW 숫자 | **47** | ×1.3 |
| `pretendard_62` | 주행거리 숫자 | **81** | ×1.3 |
| `pretendard_bold_29` | "최대" | **bold_38** | ×1.3 |
| `pretendard_bold_47` | 제한속도(2자리) / AP 최대 | **bold_61** | ×1.3 |
| `pretendard_bold_37` | 제한속도(3자리) | **bold_48** | ×1.3 |
| `pretendard_bold_48` | 기어 (현재) | **bold_62** | ×1.3 |
| `pretendard_bold_114` | 메인 속도 | **bold_137** | **×1.2** |

**주의 — 이름 재사용**: 신규 `pretendard_36`(기어 비활성)과 `pretendard_bold_48`(제한속도 3자리)은
기존 파일명과 같지만 **역할이 다르다.** 크기가 같으므로 파일은 하나면 되고, 역할만 재배정한다.

**주의 — stale 파일**: 사라지는 크기(20/24/28/62, bold_29/37/47/114)의 `.c`는 남으면 빌드에 낀다.
`gen_assets.py`의 `gen_fonts()`에 **stale font `.c` 삭제 로직**을 추가한다 (현재 아이콘에만 있음).

---

## 확정 좌표

화면 1424×280, 중심 `kCenterX = 712`. 아이콘 `kIcon = 58`. 깜박이 43×47.

### 좌측 경고등 2열 × 4행

```
kGridX0 = 10,  kGridX1 = 76        (10 + 58 + 8)
kGridY[4] = {12, 78, 144, 210}     (step 66, 블록 12..268, 상하 여백 12)
```

| 행 | col1 (x=10) | col2 (x=76) |
|---|---|---|
| 0 | `telltale_beam_low` | `telltale_regen_limited` |
| 1 | `telltale_beam_high` / `_auto` (기존 src 스왑 로직 유지) | `telltale_abs` |
| 2 | `telltale_position_lamp` | **통합 슬롯: esc / traction_off** |
| 3 | `telltale_fog_front` | `telltale_fog_rear` |

→ 좌측에서 `telltale_brake`, `telltale_park_fault` 제거 (중앙 하단 통합 슬롯으로 이동).
→ `telltale_regen_limited`는 중앙 → 좌측으로 이동.

### 기어 갤러리 / 모터 게이지 (좌측, 크로스페이드)

```
kGearViewX = 146,  kGearViewY = 78,  kGearViewW = 250,  kGearViewH = 125
kGearStep  = 73    (56 × 1.3)
kGearFadeW = 78    (60 × 1.3)
폰트: 현재 기어 bold_62 / 비활성 기어 36

kMBarX = 146,  kMBarW = 250,  kMBarH = 18 (15 × 1.2),  kMBarY = 131
  → 바 131..149, 세로 중심 140 (기어 뷰 중심과 일치)
kMZeroX = kMBarX + kMBarW × kMotorZeroFrac,  0 마커 높이 24 (kMBarH + 6), y = 128
motorNum: 폰트 47, 바 중심 x=271 기준 중앙 정렬, 바 하단 + 여백(7 × 1.2 ≈ 8) → y ≈ 157
motorUnit: 폰트 26
```

기어 뷰 폭을 280 → **250**으로 줄인 이유: 좌측 아이콘이 58px가 되며 col2가 x=134까지 오고,
AP 블록 자리를 확보해야 하기 때문. 캐러셀은 row(73×4=292) > view(250)이라 클리핑 동작 정상.

### 메인 속도

```
폰트 bold_137 (×1.2)
kSpeedColW = MaxDigitAdvance(bold_137) ≈ 90   (런타임 산출, 하드코딩 금지)
speedRow  = kSpeedColW × 3 ≈ 271,  LV_ALIGN_CENTER (0, 0)
  → x 576..847,  digit ink ≈ y 91..190
```

3자리 고정폭 유지 (기존 커밋 `9f18a58`의 의도 — 숫자 흔들림 방지).

### 속도 단위 + 중앙 하단 경고등 (좌우 분산)

세로 절약을 위해 **한 줄에 배치**: `[park/brake] ← km/h → [door]`

```
unitLabel: 폰트 31, 컨테이너 폭 250 (192 × 1.3), x 중심 712, ink 중심 y ≈ 235

하단 아이콘 y = 206  (58px → 206..264, 하단 여백 16)
  좌: x = 595   [통합 슬롯: park / park_fault / brake]
  우: x = 771   telltale_door_open
  → 중심 624 / 800, 712 기준 ±88 대칭
```

### 깜박이 (완전 대칭)

```
크기 43×47, y = 10
blinkLeftX  = 480
blinkRightX = kScreenW - kBlinkW - blinkLeftX = 1424 - 43 - 480 = 901
  → 중심 501.5 / 922.5,  712 기준 ±210.5  (정확히 대칭)
```

**반드시 `blinkRightX`를 위 식으로 유도할 것.** 하드코딩하면 다시 어긋난다.
(현재 버그: 66px 기준 좌 ±204 / 우 ±218 → 우측이 바깥으로 치우침)

### 중앙 상단 경고등 (깜박이 사이, 주행중 시선 집중 구역)

```
3개 × 58px, y = 10, step 72 (58 + 14)
행 폭 202,  x0 = 712 - 101 = 611
  611  telltale_tpms
  683  telltale_seatbelt
  755  telltale_vehicle_hold
  → 813에서 끝남. 우측 깜박이(901) 와 충돌 없음 ✓
```

### 제한속도 표지 + AP 블록 (712 기준 좌우 대칭)

```
제한속도 원: 125×125 (96 × 1.3), 내부 원 90×90 (69 × 1.3)
  x = 877, y = 78   → 중심 (939, 140),  712 기준 +227
  폰트: bold_61 (2자리) / bold_48 (3자리)

AP 블록: 컨테이너 폭 130, x = 420  → 중심 485,  712 기준 −227  (제한속도의 거울상)
  apSpeedNum:  폰트 bold_61
  apMaxLabel:  폰트 bold_38, 파랑
  세로: 제한속도 원과 같은 중심 y=140. 숫자 위 / "최대" 아래.
        y는 DigitCenterOffset() 으로 ink 기준 유도할 것 (매직 넘버 금지)
```

기존에도 ±187로 대칭이었다 (AP 524 / 표지 898). 대칭 관계를 유지한다.

### 우측 tier (주행거리 / 배터리 / SOC)

```
kBarX = 1030,  kBarY = 131,  kBarW = 354,  kBarH = 18 (15 × 1.2)
  → 바 1030..1384, y 131..149, 중심 (1207, 140), 우측 여백 40 (기존 60)
구분선 4개: 2 × 18, x = kBarX + kBarW × i / 5

rangeNum:  폰트 81, x 중심 1207, 바 위. 바와의 시각 간격을 1.2배로 유지
rangeUnit: 폰트 26
E / F:     폰트 26, y = kBarY + kBarH + 2 = 151
socNum:    폰트 47, x 중심 1207, 바 아래 (기존 간격 22 × 1.2 ≈ 26) → y ≈ 175
socUnit:   폰트 26
```

바 x를 1010 → **1030**으로 민 이유: 제한속도 원(1002에서 끝남)이 밀고 들어옴.

### 요구사항 1 — 바 상하 라벨 재배치 원칙

> "progress 위 아래 글자를 늘어난 크기만큼 같은 느낌이 나도록 재배치"

바 높이가 15 → 18 (+3, 상하 각 1.5px 확장)되고 폰트도 커진다.
**y 좌표를 새 매직 넘버로 다시 박지 말 것.** 바 가장자리 + 시각 간격(기존값 × 1.2)에서
`DigitCenterOffset()` 을 써서 ink 기준으로 유도한다. 코드에 이미 이 헬퍼가 있다.

---

## 통합 슬롯 로직 (Update())

### 1) ESC / TractionOff 슬롯 — 좌측 col2, 행 2

| 우선순위 | 조건 | 아이콘 | 색 | 표현 |
|---|---|---|---|---|
| 1 | `escFault` | `telltale_esc` | 앰버 | solid |
| 2 | `escActive` | `telltale_esc` | 앰버 | **blink** (기존 `escBlink_` 타이머 유지) |
| 3 | `tractionControlOff` | `telltale_traction_off` | 앰버 | solid |
| — | 그 외 | — | — | hidden |

**`escActive` 와 `tractionControlOff` 는 서로 다른 ECU에서 온다** — 구조적 배타가 아니다.

```
escActive          ← ESP_espLampFlash                              (ESP 모듈)
tractionControlOff ← DI_tractionControlMode != 0 || UI_a018_SlipStartOn  (드라이브 인버터 / UI)
```

TC(구동 슬립)와 ESC(요 안정성)는 별개 서브시스템이라, Slip Start 중에 ESP가 요 제어로
개입하면 두 플래그가 동시에 설 수 있다. 실제로는 거의 없겠지만 **코드는 결정적이어야 하므로**
순서를 정의한다.

`escActive`(깜빡임)를 `tractionControlOff`(정적 상태)보다 위에 둔 이유: 깜빡임은 **일시적 개입
이벤트**라 그 순간 보여주는 값이 크고, 개입이 끝나면 TC off 표시로 자연히 복귀한다.
반대 순서면 개입 사실이 영영 안 보인다.

### 2) Park / Brake 슬롯 — 중앙 하단, 좌측

| 우선순위 | 조건 | 아이콘 | 색 | 표현 |
|---|---|---|---|---|
| 1 | `brakeFault` | `telltale_brake` | **빨강** | solid |
| 2 | `parkBrakeFault` | `telltale_park_fault` | 앰버 | solid |
| 3 | `parkBrakeOn` | `telltale_park` | 빨강 | solid |
| — | 그 외 | — | — | hidden |

브레이크 시스템 고장(`brakeFault`)이 갈 곳이 없어 이 슬롯에 합류시켰다 (사용자 결정:
"어차피 같이 뜨는 아이콘 아니니까 같은 위치 표시"). 세 상태가 동시에 뜨는 일은 사실상 없다.

---

## 실행 단계

### Phase 0 — 기준선
- [ ] 0.1 현재 코드로 Windows 시뮬 빌드 + 실행, **변경 전 스크린샷** 확보 (비교용)

### Phase 1 — 에셋 파이프라인 (`tools/gen_assets.py`)
- [ ] 1.1 `FONTS` 리스트를 위 표의 신규 크기로 교체
- [ ] 1.2 `gen_fonts()` 에 **stale font `.c` 삭제** 로직 추가 (아이콘에만 있는 것을 폰트에도)
- [ ] 1.3 아이콘 **업스케일 단계** 추가
      - 44×44 → 58×58, Lanczos 리샘플
      - `telltale_turn_*` (43×47) 은 **제외** — 네이티브 크기 사용
      - `assets/icons` 원본은 **보존**, 임시 디렉토리에서 리샘플 후 A8 변환
      - 이미 58×58인 원본이 들어오면 업스케일 **자동 생략** (추후 실제 아트 교체 대비)
      - Pillow 의존성 추가 → docstring의 prereq 갱신
- [ ] 1.4 `python tools/gen_assets.py` 실행 → `src/ui/generated/` 갱신
      (stale한 66×66 깜박이 아이콘도 이때 43×47로 정상화됨)

### Phase 2 — 헤더 재구성 (`src/ui/cluster_screen.h`)
- [ ] 2.1 텔테일 멤버 재정의
      - 좌측 8개: `ttLowBeam_` `ttHighBeam_` `ttPosLamp_` `ttFogFront_` / `ttRegen_` `ttAbs_` `ttStability_`(통합) `ttFogRear_`
      - 중앙 상단 3개: `ctTpms_` `ctBelt_` `ctHold_`
      - 중앙 하단 2개: `cbParkBrake_`(통합) `cbDoor_`
      - 제거: `ttBrake_` `ttEsc_` `ttTc_` `ttPark_` `sfParkOn_` `sfBelt_` `sfDoor_` `sfHold_` `sfRegen_` `sfTpms_`
- [ ] 2.2 상단 레이아웃 주석 블록(3-tier 설명)을 새 배치로 갱신

### Phase 3 — 좌표 / 생성 (`Create()`)
- [ ] 3.1 지오메트리 상수 테이블을 위 "확정 좌표"대로 재작성
- [ ] 3.2 좌측 2×4 그리드
- [ ] 3.3 기어 갤러리 + 모터 게이지 (폭 250, 바 높이 18)
- [ ] 3.4 속도(bold_137) + km/h 단위 + 하단 아이콘 좌우 분산
- [ ] 3.5 깜박이 대칭 배치 (`blinkRightX` 는 식으로 유도)
- [ ] 3.6 중앙 상단 3개
- [ ] 3.7 제한속도 원(125/90) + AP 블록 (712 대칭)
- [ ] 3.8 우측 tier (바 x=1030, h=18, 라벨 ink 기준 유도)

### Phase 4 — 갱신 로직 (`Update()`)
- [ ] 4.1 ESC/TC 통합 슬롯 우선순위 구현
- [ ] 4.2 Park/Brake 통합 슬롯 우선순위 구현
- [ ] 4.3 range/SOC 중심 x를 1187 → **1207** 로 (하드코딩된 곳 2군데: 736행, 751행)
- [ ] 4.4 `ApplyTheme()` 이 참조하는 스타일 핸들 / 폰트 갱신

### Phase 5 — 검증
- [ ] 5.1 `cmake --preset build-win` + `cmake --build --preset build-win` + `ctest`
- [ ] 5.2 시뮬 실행 → `scenario_normal_drive`, `scenario_ap_demo` 로 **모든 경고등 점등** 확인
- [ ] 5.3 스크린샷으로 좌표 충돌 / 여백 육안 검증 (특히 속도 ↔ 상·하단 아이콘, 제한속도 ↔ 배터리 바)
- [ ] 5.4 ESP32 빌드 크기 확인 (폰트 확대 영향)

### Phase 6 — 문서
- [ ] 6.1 `docs/ui-assets.md` — 폰트 표, 아이콘 크기(58×58), 레이아웃 & 매핑 섹션(160행~), 재생성 명령(Pillow 추가)
- [ ] 6.2 `docs/architecture.md` — LVGL UI 섹션(220행~) 화면 구성
- [ ] 6.3 `docs/can-telltales.md` — 통합 슬롯 2개의 우선순위 규칙 명시
- [ ] 6.4 `README.md` / `README.en.md` — 레이아웃 설명 있으면 갱신

---

## 리스크

| 리스크 | 영향 | 대응 |
|---|---|---|
| **ESP32 플래시 증가** | 폰트 C 배열이 ~1.7배 (면적비). `bold_137` 이 특히 큼 | Phase 5.4에서 빌드 크기 측정. 초과 시 한글 글리프 범위 축소 검토 |
| **아이콘 품질 저하** | 44 → 58 업스케일로 엣지 물러짐 | 임시 감수. 사용자가 추후 실제 58×58 아트로 교체 (파이프라인은 자동 대응) |
| **여백 소실** | 좌우 재배치로 전반적 여백 축소. 우측 여백 60 → 40 | Phase 5.3 육안 검증. 답답하면 속도를 1.15배로 추가 하향 |
| **폰트 재생성 의존성** | Node는 확인됨. **Pillow 미설치 가능성** | Phase 1 시작 시 `pip install pillow`. 생성물은 커밋되므로 일반 빌드에는 영향 없음 |
| **`DigitCenterOffset` 회귀** | ink 기준 정렬이 새 폰트 크기에서 어긋날 수 있음 | 헬퍼는 폰트 메트릭 기반이라 크기 독립적. 스크린샷으로 확인 |

---

## 확정된 부수 사항

1. **마일스톤 문서 추가 안 함.** `docs/milestone-v*.md` 는 시점 기록이므로 손대지 않는다.
2. **Node 설치 확인됨** — `npx lv_font_conv` 사용 가능. Pillow만 추가로 설치하면 된다.
3. **`telltale_brake` / `telltale_park_fault` PNG는 삭제하지 않는다** — 통합 슬롯에서 계속 쓰인다.

---

## 검증 기준 (Definition of Done)

- [ ] Windows 시뮬 빌드 성공, `ctest` 통과
- [ ] 모든 경고등이 시나리오에서 점등되고, **좌표 충돌 없음**
- [ ] 깜박이가 화면 중심 기준 **정확히 대칭** (좌우 픽셀 거리 동일)
- [ ] 제한속도 원과 내부 숫자의 시각 비율이 기존과 동일
- [ ] 바 상하 라벨의 시각 간격이 확대 전과 같은 "느낌"
- [ ] docs 4종 갱신 완료
