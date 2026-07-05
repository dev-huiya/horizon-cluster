# Milestone V3 — Advanced Driving Visualization

## 목표

고급 주행 보조 시각화 — 차선, 주변 차량, AP road, 도로 정보.

## Definition of Done

- [ ] `VehicleState` extensions:

```cpp
bool laneDetected;
bool leftLane;
bool rightLane;
std::vector<VehicleObject> nearbyVehicles;
```

- [ ] SignalCache codegen for lane / object signals (bus TBD)
- [ ] Builder mapping + stale policy per category
- [ ] LVGL widgets: lane lines, vehicle blobs, AP path
- [ ] Performance budget: Builder + LVGL within 16ms @ 1424×280
- [ ] Windows Scenario: highway + AP visualization demo

## VehicleObject (draft)

```cpp
struct VehicleObject {
    float x;        // relative lane position
    float y;        // distance ahead
    float width;
    float length;
    // types TBD from DBC
};
```

## UI

- AP active road overlay (Pleos reference)
- Adjacent lane vehicle rendering
- Lane departure hints

## 비범위

- Full FSD visualization parity with Tesla IC
- Navigation map rendering (separate infotainment scope)

## 의존

- V2 hardware stable on vehicle
- DBC signals for Juniper-specific lane/object messages identified
- V1.2 icons + V1.5 themes

## Performance

- Monitor `builder_us` / `lvgl_us` via PerfStats
- Snapshot size growth — profile `memcpy` cost with `nearbyVehicles`
