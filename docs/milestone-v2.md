# Milestone V2 — ESP32 Hardware + Extended Signals

## 목표

Windows에서 검증된 **동일 `cluster_core`** 를 ESP32-P4에 flash하고,
X179 CAN 실연동 + MIPI 패널 + 확장 VehicleState를 완성한다.

## Definition of Done

### Hardware

- [ ] ESP32-P4 carrier (FireBeetle 2 ESP32-P4 AI Vision or custom)
- [ ] TXW700066S0-CTP MIPI panel + 30-pin FPC connector board
- [ ] Panel driver (`esp_lcd` MIPI DSI) from datasheet init sequence
- [ ] Touch controller I2C (panel module IC — TBD from datasheet)
- [ ] 2× CAN transceiver (SN65HVD230), TWAI0 VH / TWAI1 PT
- [ ] X179 Listen-Only wiring, 500kbps
- [ ] 12V → 5V buck, GND common, termination review

### Firmware

- [ ] `platform/esp32/` — CanRxTask, DecodeTask, LvglTask (architecture.md)
- [ ] Core0 IO / Core1 UI affinity
- [ ] PSRAM framebuffer, RGB565 or RGB888 per panel
- [ ] Watchdog (productization)
- [ ] No Mock / ImGui / Encoder in ESP32 binary

### VehicleState V2 Additions

```cpp
bool brake;
bool brakeValid;

DoorState doorFL, doorFR, doorRL, doorRR;
DoorState trunk;
DoorState frunk;

bool navigationActive;
```

- `DoorState`: Unknown, Closed, WaitForShortDrop, ReleasingLatch, OpenOrAjar
- UI: enum → Closed / Open / Opening visual mapping (widgets 내부)
- Door timeout: Hold last (3000ms)

### Mock Controller V2

- Door, brake, navigation controls in ImGui
- Encoder emits corresponding CAN frames

### Replay (재검토)

- V1에서 삭제; V2에서 실차 로그 기반 CSV replay 검토
- `CanBus` enum + single file interleave

## CH / BD Bus (V2 stretch)

- `ChSignalCache`, `BdSignalCache` codegen populate
- Third/fourth TWAI or future hardware revision
- Decode drain order: PT → VH → CH → BD

## V2 SOC / Regen (stretch → V2.1)

| Signal | VehicleState |
|--------|--------------|
| Regen | `bool regen` |
| SOC | `int soc`, `bool socValid` |
| Range | `int rangeKm`, `bool rangeValid` |

## 비범위 (V3)

- Lane detection, nearby vehicles
- AP road visualization

## 의존

- V1 pipeline stable on Windows
- TXW700066S0-CTP datasheet (pinmap, IC, init, touch)
- 30-pin FPC connector mechanical design

## 위험

| Risk | Mitigation |
|------|------------|
| Datasheet 지연 | V1 Windows only 계속 |
| 30-pin adapter | FireBeetle FPC footprint 확인 |
| Panel init fail | ESP-IDF DSI examples + manufacturer sequence |
| CAN pinmap variant (Highland/Juniper) | Multimeter verify before connect |
