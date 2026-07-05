# Milestone V1 — Windows Dev Environment + Full Pipeline

## 목표

실차 없이 **Decode → Builder → LVGL** 전체 파이프라인을 Windows에서 검증한다.
UI는 **숫자 + 텍스트**만 사용한다 (아이콘 없음).

ESP32 하드웨어 연동은 **V2**.

## Definition of Done

- [ ] Monorepo scaffold (`src/`, `platform/windows/`, `tools/dbc_codegen.py`)
- [ ] `cluster_core` static library — shared decode, builder, vehicle, ui
- [ ] DBC codegen: decode + `PtSignalCache` / `VhSignalCache`
- [ ] Windows-only DBC encode codegen
- [ ] Dual Queue (PT 128 / VH 256, Drop Oldest)
- [ ] DecodeTask cooperative loop (tick-first, 32 frame / 8ms budget)
- [ ] SignalCache Snapshot → VehicleStateBuilder → double buffer
- [ ] VehicleStateService singleton
- [ ] Stale/timeout + Valid flags (category table)
- [ ] SDL Window #1: LVGL Cluster **1424×280**, 1:1 pixel
- [ ] SDL Window #2: ImGui Mock Controller
- [ ] VirtualVehicle → Encoder → Queue → Decode (슬라이더가 SignalCache 직접 쓰지 않음)
- [ ] Manual mode: speed, gear, AP, blinker, light, speed limit
- [ ] Scenario: `NormalDrive`, `APDemo` (최소 2개)
- [ ] Signal Monitor (last Snapshot)
- [ ] PerfStats panel (decode / builder / swap / lvgl µs)
- [ ] Cluster widgets (text only): speed, gear, AP, limit, blinkers, light

## UI Scope

### 포함

| 위젯 | 표시 |
|------|------|
| Speed | `"103 km/h"` or `"--"` |
| Gear | `P/R/N/D` or `"--"` |
| AP | `ApState` enum 문자열 or `AP --` |
| Speed limit | 숫자 or 숨김/`--` |
| Blinkers | 텍스트 `◀` / `▶` or LEFT/RIGHT, 500ms toggle |
| Light | `LightSwitchMode` + low/high beam 텍스트 |

### 제외 (이후 마일스톤)

| 항목 | 마일스톤 |
|------|----------|
| 아이콘 | V1.2 |
| White/Dark theme | V1.5 |
| Door, brake, navigation | V2 |
| Custom Tesla font | V1.2+ |

### 레이아웃 (1424×280 landscape)

```
┌──────────────────────────────────────────────────────────────────────────┐  1424px
│  ◀          103 km/h          ▶     D    AP:ActiveNominal    Limit:80   │
│                              Light: Auto  Low  High                      │
└──────────────────────────────────────────────────────────────────────────┘  280px
```

실제 배치는 Pleos 참고하여 V1.2에서 polish. V1은 가독성 있는 placeholder.

## Mock Controller (ImGui)

### Manual Mode

- Speed slider 0–250 (100ms 주기 CAN frame 생성)
- Gear P/R/N/D
- AP state (full `ApState` enum)
- Left/Right blink (500ms auto toggle CAN)
- Light switch + high/low beam
- Speed limit presets (30/50/80/100/110)

### Scenario Mode

코드 기반 시나리오. Signal 직접 변경 금지 — `VirtualVehicle::SetSpeed()` → Encoder → CAN.

- `Scenario_NormalDrive`
- `Scenario_APDemo`
- (V1 stretch) `Scenario_BlinkTest`

### Signal Monitor

Builder가 사용한 **Snapshot** 필드 실시간 표시:

```
UI_gpsVehicleSpeed = 53.4
DAS_autopilotState = ActiveNominal
...
```

## V1 Primary DBC Signals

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
| Windows sim | CMake → `tesla-cluster-sim.exe` |
| ESP32 | ESP-IDF (V1: scaffold only, V2 flash) |

## 성능 목표 (Windows)

| Metric | Target |
|--------|--------|
| LVGL loop | 60Hz (`vTaskDelayUntil` 16ms) |
| Builder | < 2ms typical |
| Full pipeline latency | < 33ms |

## 비범위

- MIPI display driver
- TWAI / X179 wiring
- Touch input (V2)
- Replay / CSV log playback
- Icon assets
- Theme switching
