# Milestone 0.5 — Windows Pipeline + Text UI

**상태: 완료**

## 목표

실차 없이 **Decode → Builder → LVGL** 전체 파이프라인을 Windows에서 검증한다.
UI는 **숫자 + 텍스트**만 사용한다 (아이콘 없음).

실차 연동은 **1.0**.

## Definition of Done

- [x] Monorepo scaffold (`src/`, `platform/windows/`, `tools/dbc_codegen.py`)
- [x] `cluster_core` static library — shared decode, builder, vehicle, ui
- [x] DBC codegen: decode + `PtSignalCache` / `VhSignalCache`
- [x] Windows-only DBC encode codegen
- [x] Dual Queue (PT 128 / VH 256, Drop Oldest)
- [x] DecodeTask cooperative loop (tick-first, 32 frame / 8ms budget)
- [x] SignalCache Snapshot → VehicleStateBuilder → double buffer
- [x] VehicleStateService singleton
- [x] Stale/timeout + Valid flags (category table)
- [x] SDL Window #1: LVGL Cluster **1424×280**, 1:1 pixel
- [x] SDL Window #2: ImGui Mock Controller
- [x] VirtualVehicle → Encoder → Queue → Decode (슬라이더가 SignalCache 직접 쓰지 않음)
- [x] Manual mode: speed, gear, AP, blinker, light, speed limit
- [x] Scenario: `NormalDrive`, `APDemo` (최소 2개)
- [x] Signal Monitor (last Snapshot)
- [x] PerfStats panel (decode / builder / swap / lvgl µs)
- [x] Cluster widgets (text only): speed, gear, AP, limit, blinkers, light

## UI Scope (당시)

| 위젯 | 표시 |
|------|------|
| Speed | `"103 km/h"` or `"--"` |
| Gear | `P/R/N/D` or `"--"` |
| AP | `ApState` enum 문자열 or `AP --` |
| Speed limit | 숫자 or 숨김/`--` |
| Blinkers | 텍스트 `◀` / `▶`, 500ms toggle |
| Light | `LightSwitchMode` + low/high beam 텍스트 |

## 이후 마일스톤으로 이관

| 항목 | 마일스톤 |
|------|----------|
| 아이콘·Pleos 비주얼 | 0.7 |
| White/Dark theme, 기어 갤러리 | 0.9 |
| Door, brake, navigation, 실차 CAN | 1.0 |

## Primary DBC Signals

| 기능 | Signal |
|------|--------|
| 속도 | `UI_gpsVehicleSpeed` + unit signal |
| 기어 | `DI_gear` |
| 제한속도 | `DAS_fusedSpeedLimit` |
| AP | `DAS_autopilotState` |
| HandsOn | `DAS_autopilotHandsOnState` (Builder 참고) |
| 좌깜박이 | `VCFRONT_turnSignalLeftStatus` |
| 우깜박이 | `VCFRONT_turnSignalRightStatus` |
| 라이트 스위치 | `UI_lightSwitch` |
| 하향/상향 | `VCFRONT_lowBeam*`, `VCFRONT_highBeam*` |

## Build

| Target | Tool |
|--------|------|
| Windows sim | CMake → `tesla_cluster_sim.exe` |
| ESP32 | ESP-IDF (0.9까지 compile-only stub, 1.0에서 flash) |

## 성능 목표 (Windows)

| Metric | Target |
|--------|--------|
| LVGL loop | 60Hz (`vTaskDelayUntil` 16ms) |
| Builder | < 2ms typical |
| Full pipeline latency | < 33ms |

## 다음

→ [milestone-v0.7.md](./milestone-v0.7.md)
