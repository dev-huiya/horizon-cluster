# Hardware Plan (1.0)

> **Status**: Datasheet / pinmap / IC info **미수령**. 수령 후 본 문서 업데이트.

## MCU

| Item | Selection |
|------|-----------|
| SoC | ESP32-P4 |
| Framework | ESP-IDF v5.3+ |
| Candidate board | **DFRobot FireBeetle 2 ESP32-P4 AI Vision** |

### Open Items (FireBeetle)

- [ ] MIPI DSI FPC footprint vs TXW700066S0 30-pin pinout
- [ ] **30-pin FPC connector adapter PCB** 설계·제작 필요
- [ ] TWAI GPIO assignment on this board
- [ ] PSRAM size for 1424×280 framebuffer
- [ ] 2.5V MIPI DPHY power (`VDD_MIPI_DPHY`)

## Display

| Item | Value |
|------|-------|
| Model | **TXW700066S0-CTP** |
| Interface | MIPI DSI direct (not HDMI) |
| Touch | Capacitive (CTP) |
| Connector | **30-pin** |
| Resolution | **1424 × 280** (landscape strip) — 프로젝트 LVGL 설정값; datasheet로 최종 confirm |
| Previous candidate | TXW700120B0 (HDMI, 280×1424) — **폐기** |

### Pending from Manufacturer

- [ ] Full datasheet (TXW700066S0-CTP_SPEC.pdf)
- [ ] 30-pin pin assignment (MIPI data/clock, power, backlight, touch I2C)
- [ ] Panel init sequence (DSI commands)
- [ ] Touch controller IC (GT911 / FT6336 / other) + I2C address + INT GPIO
- [ ] Backlight drive (PWM, enable pin)
- [ ] Operating voltage/current

## CAN — Tesla X179

| Bus | X179 Pins | TWAI | Speed | Mode |
|-----|-----------|------|-------|------|
| VH | 18 (H), 19 (L) | TWAI 0 | 500 kbps | Listen Only |
| PT | 13 (H), 14 (L) | TWAI 1 | 500 kbps | Listen Only |

| Pin | Function |
|-----|----------|
| 15 | +12V → buck → 5V (board VIN) |
| 20 or 26 | GND |

### Transceiver

- 2× 3.3V CAN transceiver (e.g. SN65HVD230)
- **Listen Only** — ACK 미전송 (ECU fault 방지)
- Termination: X179已有 termination — external 120Ω 제거/미연결 검토

### GPIO (draft — board dependent)

| Function | GPIO (example) |
|----------|----------------|
| TWAI0 TX/RX (VH) | GPIO 4 / 5 |
| TWAI1 TX/RX (PT) | GPIO 6 / 7 |

### Warning

2024+ Highland/Juniper 일부 빌드에서 X179 pinmap 변경 / DoIP 혼용 가능 — **실차 multimeter 확인 필수**.

## Power

```
X179 +12V → Buck 5V → ESP32-P4 VIN
GND common: X179, ESP32, transceivers
MIPI DPHY: 2.5V per ESP32-P4 schematic
```

## 0.9 vs 1.0

| | 0.9 (현재) | 1.0 |
|---|----|-----|
| Display | Windows SDL 1424×280 | MIPI TXW700066S0 |
| CAN | VirtualVehicle | X179 TWAI |
| Touch | None | Panel CTP |
| Mock | ImGui | N/A on device |

## Reference Links

- [ESP32-P4 MIPI DSI LCD — ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32p4/api-reference/peripherals/lcd/dsi_lcd.html)
- DFRobot FireBeetle 2 ESP32-P4 AI Vision — product page (board schematic)
