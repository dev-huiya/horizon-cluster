# Architecture

## 목표

| 플랫폼 | 역할 |
|--------|------|
| **ESP32-P4** | 실제 계기판 (제품) |
| **Windows** | 개발 환경 (Mock, UI, Decoder 검증) |

## 레이어 구조

```
CAN Source (TWAI or Virtual Vehicle)
        ↓
Queue<PtFrame> / Queue<VhFrame>
        ↓
DBC Decode → Signal Cache (per-bus, codegen)
        ↓
60Hz Tick → Snapshot (memcpy) → VehicleStateBuilder → Double Buffer Swap
        ↓
VehicleStateService::GetState()
        ↓
LVGL Cluster UI
```

### 금지

- UI에서 CAN Frame, CAN ID, DBC Signal, TWAI Driver 직접 접근
- DecodeTask / Core0에서 LVGL API 호출
- Shared 코드에 `#ifdef PLATFORM_WINDOWS` (platform `main()`에서만 조립)

## Repo 구조 (Monorepo)

```
project/
  src/                    # cluster_core — ESP32 + Windows 공유
    can/
      generated/          # DBC codegen (decode, cache structs)
      decoder/
    vehicle/
    ui/
    core/
  platform/
    esp32/                # TWAI, display, touch, power
    windows/              # Virtual Vehicle, Encoder, ImGui, SDL
  tools/
    dbc_codegen.py
  docs/
```

### Codegen 출력

| 출력 | 위치 | 컴파일 |
|------|------|--------|
| `decode_*.cpp`, `*_signal_cache.h` | `src/can/generated/` | ESP32 + Windows |
| `encode_*.cpp` | `platform/windows/generated/` | Windows only |

CMake + ESP-IDF 빌드 모두 codegen 자동 실행.

## Signal Cache

- **버스별 struct**: `PtSignalCache`, `VhSignalCache`, `ChSignalCache`, `BdSignalCache`
- **DBC codegen**: signal 이름 DBC와 1:1 (`DI_speed` → `speed`로 rename 금지)
- **Raw DBC 값만** 저장; enum/단위 변환은 Builder 책임 (speed는 passthrough 예외, 아래 참조)
- **Per-field timestamp**: codegen이 decode 시 갱신

### 0.9 Signal 목록 (시뮬레이터)

**PT**: VehicleSpeed 계열, Gear, AP_State, AP_Available, SpeedLimit, NavigationActive (1.0), BrakePressed (1.0), Regen (1.0)

**VH**: LeftBlink, RightBlink, LightState, HighBeam, AutoHighBeam, Door*, Trunk, Frunk (Door 계열 1.0)

**CH / BD**: 0.9 empty struct, 1.0+ 확장

## VehicleStateBuilder

- Snapshot만 읽음 (live SignalCache 직접 읽기 금지)
- Category 단위 stale timeout 적용
- DBC enum은 가능한 VehicleState에 보존

### Stale / Timeout

| Category | Timeout | Timeout 시 |
|----------|---------|------------|
| Driving (speed, gear, brake) | 500ms | `*Valid = false` → UI `--` |
| AP | 500ms | `apValid = false` → `AP --` |
| Blinker | 700ms | **OFF** (hold last 금지) |
| Lights | 1500ms | Hold last |
| Doors | 3000ms | Hold last (1.0) |
| Speed limit | 3000ms | 숨김 또는 `--` |

**0으로 fallback 금지** — 정차와 CAN dead 구분 불가.

### Bus Alive

```cpp
bool ptBusAlive;
bool vhBusAlive;
```

ImGui debug용. Cluster UI는 0.9에서 표시하지 않음.

## VehicleState (0.9)

```cpp
enum class Gear : uint8_t { Park, Reverse, Neutral, Drive };
enum class ApState : uint8_t {
    Disabled, Unavailable, Available,
    ActiveNominal, ActiveRestricted, ActiveNavigate,
    Aborting, Aborted, Fault,
};
enum class LightSwitchMode : uint8_t { Auto, On, Parking, Off };
enum class SpeedUnit : uint8_t { Unknown, Kmh, Mph };

struct VehicleState {
    bool ptBusAlive;
    bool vhBusAlive;

    float speed;           // DBC passthrough (UI_gpsVehicleSpeed)
    SpeedUnit speedUnit;   // DBC unit signal passthrough
    bool speedValid;

    Gear gear;
    bool gearValid;

    ApState apState;
    bool apValid;

    LightSwitchMode lightSwitch;
    bool lowBeam;
    bool highBeam;

    bool leftBlink;
    bool rightBlink;

    int speedLimit;
    bool speedLimitValid;
};
```

- Gear INVALID/SNA → `gearValid = false`
- Blinker FAULT/SNA → Builder에서 OFF (0.9)
- Door/brake/navigation → **1.0**

## VehicleStateService

- `IVehicleProvider` **폐기**
- Singleton `VehicleStateService::GetState()` — UI 유일 API
- Double buffer: Builder → back → Swap → front (const ref)

## FreeRTOS Tasks (ESP32, 1.0)

| Task | Core | Priority | Stack |
|------|------|----------|-------|
| CanRxTask | 0 | 15 | 4KB |
| DecodeTask | 0 | 10 | 12KB |
| LvglTask | 1 | 8 | 24KB |

### CanRxTask

```
while (true) {
    while (TWAI1 has frame) ptQueue.pushDropOldest();
    while (TWAI0 has frame) vhQueue.pushDropOldest();
    vTaskDelay(0);
}
```

### DecodeTask (cooperative, lockless)

```
while (true) {
    if (needTick()) { snapshot(); build(); swap(); }

    budget = 32 frames OR 8ms;
    drain PT → tick check;
    drain VH → tick check;

    vTaskDelay(0);
}
```

- Queue: PT 128, VH 256, Drop Oldest
- Drain order: PT → VH → CH → BD

### LvglTask

```
while (true) {
    ReadTouch();
    clusterScreen.Update(VehicleStateService::GetState());
    lv_timer_handler();
    flush();
    vTaskDelayUntil(16ms);
}
```

## Windows Pipeline

```
VirtualVehicle (Manual + Scenario)
        ↓
DBC Encoder (codegen, Windows only)
        ↓
PtQueue / VhQueue
        ↓
DecodeTask (shared)
        ↓
Builder + Swap (shared)
        ↓
SDL Window #1 — LVGL Cluster (1424×280)
SDL Window #2 — ImGui Mock Controller + Signal Monitor + Perf Stats
```

- Mock Controller: ImGui (LVGL 아님)
- Scenario: 코드 기반 (`Scenario_NormalDrive` 등), Replay는 1.0+ 재검토
- Signal Monitor: **마지막 Snapshot** 표시 (Builder 입력과 동일)
- PerfStats: `decode_us`, `builder_us`, `swap_us`, `lvgl_us`

## LVGL UI Update

- **Central Update**: `ClusterScreen::Update(const VehicleState&)`
- LvglTask에서만 `GetState()` 1회 + 위젯 갱신
- Blinker 500ms toggle: `Update()` 내부

## Display

| 항목 | 값 |
|------|-----|
| 해상도 | **1424 × 280** (가로 strip, landscape) |
| LVGL | `LV_HOR_RES=1424`, `LV_VER_RES=280` |

### 화면 구성 (2026-07 재확대 이후)

실물 패널의 체감 크기가 시뮬보다 작아 전 요소를 키우고 재배치했다 — 글자 1.3배(속도만 1.2배),
경고등 아이콘 44 → 58px, progress 바 높이 15 → 18px.

```
┌─────────────────────────────────────────────────────────────────────────┐
│ [경고등]   [기어]          ◀  tpms belt hold  ▶                          │
│ [ 2×4  ]                                              412 KM             │
│ [ 그리드]  N  D       120     1 8 8       (100)     ▓▓▓▓▓▓░░░            │
│                       최대          KM/H            E        F           │
│                          [park]    [door]              76 %             │
└─────────────────────────────────────────────────────────────────────────┘
   좌측: 경고등 2×4 + 기어 갤러리(항시 표시)
   중앙: 속도(x=712 고정) · 방향지시등(중심 대칭) · AP 최대 / 제한속도
         경고등 상단 밴드(주행 중) / 하단 밴드(정차 시, 속도 단위 좌우 분산)
   우측: 주행가능거리 · 배터리 바(우측 정렬) · SOC
```

- **통합 슬롯 2개** — 좌측 col2-3(ESC + 트랙션오프), 중앙 하단(브레이크 고장 + 주차브레이크
  고장/작동). 둘 다 **고장 우선**으로 해소한다. 상세: [can-telltales.md](./can-telltales.md)
- **모터 파워 게이지는 비활성**(주석 처리) — 기어를 항시 표시로 바꾸며 자리가 없어졌다.
- 좌표·폰트 표: [ui-assets.md](./ui-assets.md)

## CAN (1.0)

- X179: VH (TWAI0), PT (TWAI1), 500kbps, Listen Only
- `CanBus` enum: PT, VH, CH, BD (로깅/디버그용)
- Bus별 frame type: `PtFrame`, `VhFrame`
