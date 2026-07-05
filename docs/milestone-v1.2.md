# Milestone V1.2 — Icons & Pleos Visual Polish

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
