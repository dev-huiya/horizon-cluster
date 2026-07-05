# Tesla Juniper Digital Cluster — Documentation

ESP32-P4 기반 Tesla Model Y Juniper 스타일 디지털 계기판 프로젝트.

| 문서 | 설명 |
|------|------|
| [architecture.md](./architecture.md) | 아키텍처, 레이어, 스레드, API 계약 |
| [milestone-v1.md](./milestone-v1.md) | V1 — Windows 목업, Full Pipeline, 텍스트 UI |
| [milestone-v1.2.md](./milestone-v1.2.md) | V1.2 — 아이콘 에셋 및 Pleos-style 비주얼 |
| [milestone-v1.5.md](./milestone-v1.5.md) | V1.5 — White / Dark 테마 |
| [milestone-v2.md](./milestone-v2.md) | V2 — ESP32 하드웨어, CAN 실연동, 확장 신호 |
| [milestone-v3.md](./milestone-v3.md) | V3 — 고급 AP/차선/주변 차량 |
| [hardware.md](./hardware.md) | 하드웨어 계획 (V2), 패널/보드/CAN — datasheet 대기 |

## 마일스톤 요약

```
V1      Windows dev env + Full Pipeline + 텍스트 Cluster (1424×280)
V1.2    아이콘
V1.5    White / Dark mode
V2      ESP32-P4 + MIPI + X179 CAN + Door/Brake/Nav
V3      Lane, nearby vehicles, AP visualization, road info
```

## 절대 원칙

**UI는 CAN을 절대로 몰라야 한다.** UI는 `VehicleState`만 읽는다.

CAN/DBC 구조가 변경되어도 UI 수정이 발생하면 실패한 설계이다.
