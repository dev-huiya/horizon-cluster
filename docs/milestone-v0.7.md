# Milestone 0.7 — Icons & Pleos Visual Polish

**상태: 완료**

## 목표

0.5 텍스트 UI를 **Pleos / Tesla Juniper 스타일 아이콘·타이포**로 교체한다.
파이프라인·Builder·VehicleState API는 **변경 없음**.

## Definition of Done

- [x] Icon asset pipeline — `assets/icons/` + `src/ui/generated/`, `tools/gen_assets.py`
- [x] Font assets — Pretendard(OFL), 속도 숫자 Bold
- [x] 라이트/빔 상태 아이콘 — 하향/상향/오토/오토대기 + 주차등
- [x] 속도제한 표지 — LVGL 도형(흰 외곽선 + 빨강 링 + 숫자)
- [x] 1424×280 레이아웃 — 좌(아이콘 5×2)/중(속도·AP·제한)/우(배터리·거리) 3단
- [x] Windows + ESP32 공유 에셋
- [x] 경고등 telltale 아이콘화 (브레이크, ABS, ESC, TPMS, 벨트, 도어 등)
- [x] 배터리% + 주행거리(km) 우측 패널
- [x] 오토파일럿 설정 최고속도 표시

## 0.9로 이관

| 항목 | 마일스톤 |
|------|----------|
| White/Dark theme | 0.9 |
| 기어 갤러리·인디케이터 | 0.9 |
| AP 상태별 아이콘 variant | 0.9 (선택) |
| 방향지시등 화살표 아이콘 | 0.9 (선택) |
| Door icons | 1.0 — `DoorState` enum |

## Widget Mapping

| VehicleState field | 0.7 Widget |
|--------------------|------------|
| `speed` + `speedValid` | Large Bold numeral + unit |
| `gear` + `gearValid` | 텍스트 badge (0.9에서 갤러리로 개선) |
| `apState` + `apValid` | AP set-speed 텍스트 |
| `speedLimit` + `speedLimitValid` | Limit sign |
| `leftBlink` / `rightBlink` | 텍스트 `<`/`>` (0.9에서 개선 가능) |
| `lightSwitch`, `lowBeam`, `highBeam` | Light cluster icons |

## 의존

- [milestone-v0.5.md](./milestone-v0.5.md) 완료

## 다음

→ [milestone-v0.9.md](./milestone-v0.9.md)
