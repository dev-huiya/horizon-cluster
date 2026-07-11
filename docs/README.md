# Project Horizon Cluster — Documentation

ESP32-P4 기반 Tesla Model Y Juniper / Pleos 스타일 디지털 계기판 프로젝트.

| 문서 | 설명 |
|------|------|
| [architecture.md](./architecture.md) | 아키텍처, 레이어, 스레드, API 계약 |
| [development.md](./development.md) | 듀얼 타겟 원칙, 개발 환경, 프로젝트 구조, CI |
| [build.md](./build.md) | Windows / ESP32 빌드 (요약) |
| [build-windows.md](./build-windows.md) | Windows 시뮬레이터 빌드 (상세) |
| [build-esp32.md](./build-esp32.md) | ESP32-P4 펌웨어 빌드 |
| [hardware.md](./hardware.md) | 하드웨어 계획 (1.0), 패널/보드/CAN |
| [can-id-map.md](./can-id-map.md) | CAN ID · 신호 맵 |
| [can-telltales.md](./can-telltales.md) | 경고등(telltale) CAN 신호 |
| [ui-assets.md](./ui-assets.md) | 폰트·아이콘 에셋 파이프라인 |
| [milestone-v0.5.md](./milestone-v0.5.md) | 0.5 — Windows 파이프라인 + 텍스트 UI |
| [milestone-v0.7.md](./milestone-v0.7.md) | 0.7 — 아이콘 에셋 및 Pleos-style 비주얼 |
| [milestone-v0.9.md](./milestone-v0.9.md) | **0.9 — 기어·테마·시뮬레이터 완성 (현재)** |
| [milestone-v1.0.md](./milestone-v1.0.md) | 1.0 — ESP32 실기, CAN 실연동, 확장 신호 |

## 마일스톤 요약

```
0.5     Windows dev env + Full Pipeline + 텍스트 Cluster (1424×280)     ✅
0.7     아이콘 + Pleos 비주얼 + telltale + 3단 레이아웃                  ✅
0.9     기어 갤러리 + Dark/White 테마 + 시뮬레이터 완성                  ← 현재
1.0     ESP32-P4 + MIPI + X179 CAN + Door/Brake/Nav
```

## 절대 원칙

**UI는 CAN을 절대로 몰라야 한다.** UI는 `VehicleState`만 읽는다.

CAN/DBC 구조가 변경되어도 UI 수정이 발생하면 실패한 설계이다.
