# Milestone V1.2 — Icons & Pleos Visual Polish

## 진행 현황 (2026-07-08)

3단 UI 재배치 + Pretendard 폰트 + 경고등 아이콘 작업으로 상당 부분 완료.

**완료**
- ✅ 아이콘 에셋 파이프라인 — `assets/icons/`(원본) + `src/ui/generated/`(변환), `tools/gen_assets.py`.
  단색 A8 실루엣 + LVGL recolor(틴트) 방식. (경로는 `src/assets`가 아니라 `assets/`)
- ✅ 폰트 에셋 — Pretendard(OFL). **단, 속도 숫자는 원안의 'thin'이 아니라 Bold(두껍게)** — 사용자 요청.
- ✅ 라이트/빔 상태 아이콘 — 하향/상향/오토/오토대기 공유 슬롯 + 주차등.
- ✅ 속도제한 표지 — LVGL 도형(흰 외곽선 + 두툼 빨강 링 + 흰 배경 + 숫자).
- ✅ 1424×280 레이아웃 폴리시 — 좌(아이콘 5×2)/중(속도·AP속도·제한·안전5)/우(배터리·거리) 3단.
- ✅ Windows + ESP32 공유 에셋 — 양쪽 CMake에 `src/ui/generated/*.c` 연결.
- ✅ 경고등 전반(브레이크/ABS/ESC/주차/TPMS/벨트/도어/FCW/LDW/트랙션/회생/출력/차량홀드) 아이콘화.

**부분/남음**
- ◐ 위젯 하이브리드화 — telltale은 아이콘, **속도/기어/AP는 아직 텍스트**.
- ◐ 방향지시등 — 500ms 애니메이션 O, **화살표 아이콘 X**(현재 `<`/`>` 텍스트).
- ☐ AP 상태별 아이콘 variant — 미완(현재 AP는 set-speed 텍스트).
- ◐ 기어 인디케이터 — 텍스트 badge(아이콘 스타일화 미완).
- ☐ **실제 아트 교체** — 현재 아이콘은 placeholder(단색 실루엣). 파일명 유지하고 교체 예정.
- ◐ 후측방(L/R)·핸들잡기 아이콘은 별도 위치 배치 예정(현재 미배치).

**추가된 것(원 계획 외)**: 배터리% + 주행거리(km) 우측 패널, 오토파일럿 설정 최고속도(중앙 좌).

## 목표

V1 텍스트 UI를 **Pleos / Tesla Juniper 스타일 아이콘·타이포**로 교체한다.
파이프라인·Builder·VehicleState API는 **변경 없음**.

## Definition of Done

- [ ] Icon asset pipeline (`src/assets/icons/`)
- [ ] Font assets (`src/assets/fonts/`) — Tesla-like thin speed numeral
- [ ] Widget refactor: text labels → icon + label hybrid
- [ ] AP state별 icon variant (Disabled / Available / Active* / Fault / Abort*)
- [ ] Turn signal arrow icons + animation
- [ ] Light / beam status icons
- [ ] Speed limit sign graphic
- [ ] Gear indicator stylized (P/R/N/D)
- [ ] Layout polish for 1424×280 landscape (Pleos reference)
- [ ] Windows + ESP32 동일 assets (shared `src/assets/`)

## Widget Mapping

| VehicleState field | V1.2 Widget |
|--------------------|-------------|
| `speed` + `speedValid` | Large thin numeral + unit |
| `gear` + `gearValid` | Gear badge |
| `apState` + `apValid` | AP icon (color by state) |
| `speedLimit` + `speedLimitValid` | Limit sign |
| `leftBlink` / `rightBlink` | Animated arrow icons |
| `lightSwitch`, `lowBeam`, `highBeam` | Light cluster icons |

## Animation

| Animation | Trigger |
|-----------|---------|
| Blinker on/off | 500ms, `Update()` or LVGL anim |
| AP Active pulse | optional subtle |
| Speed numeral change | optional ease (V1.2 stretch) |

## 비범위

- White/Dark theme (V1.5)
- Door icons (V2 — `DoorState` enum)
- Lane / nearby vehicle graphics (V3)

## 의존

- V1 Full Pipeline 완료
- Pleos / Juniper reference captures (screenshot or spec)
