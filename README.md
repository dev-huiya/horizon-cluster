# Tesla Juniper Digital Cluster

ESP32-P4 기반 Tesla Model Y Juniper 스타일 디지털 계기판.

## 현재 상태: V1 — Windows 개발 환경

실차 없이 전체 파이프라인(CAN → Decode → Builder → LVGL)을 Windows에서 검증합니다.

## 빠른 시작 (Windows)

### 1. 사전 요구사항

```
cmake >= 3.20
Python 3.x
SDL2 (vcpkg: vcpkg install sdl2:x64-windows)
```

### 2. 서브모듈 설치

```bash
git submodule add https://github.com/lvgl/lvgl third_party/lvgl
git -C third_party/lvgl checkout release/v9.2

git submodule add https://github.com/ocornut/imgui third_party/imgui
```

### 3. Codegen (수동 실행 또는 CMake 자동)

```bash
python tools/dbc_codegen.py
```

DBC 파일(`tools/Model3CAN.dbc`)이 없으면 stub 구현으로 생성됩니다.

### 4. 빌드

```bash
cmake --preset windows-sim
cmake --build build/windows
./build/windows/tesla_cluster_sim.exe
```

## 프로젝트 구조

```
src/                    # cluster_core — ESP32 + Windows 공유
  can/                  # CAN frame types, queue, codegen output
  vehicle/              # VehicleState, Builder, Service
  ui/                   # LVGL ClusterScreen
  core/                 # PerfStats, TimeoutPolicy

platform/
  windows/              # 개발 환경 전용
    virtual_vehicle/    # VirtualVehicle, CanSourceTask
    imgui_controller/   # MockController, SignalMonitor
    scenarios/          # 코드 기반 시나리오
  esp32/                # V2 firmware stub

tools/
  dbc_codegen.py        # DBC → SignalCache + Decode + Encode

docs/                   # 마일스톤 문서
```

## 절대 원칙

**UI는 CAN을 절대로 몰라야 한다.**  
UI는 `VehicleState`만 읽는다.  
CAN/DBC 구조가 변경되어도 UI 수정이 발생하면 실패한 설계이다.

## 마일스톤

| 마일스톤 | 내용 |
|---------|------|
| **V1** | Windows Full Pipeline + 텍스트 UI ← 현재 |
| V1.2 | 아이콘 + Pleos 비주얼 |
| V1.5 | White / Dark 테마 |
| V2 | ESP32-P4 + MIPI + X179 CAN 실연동 |
| V3 | 차선, 주변 차량, AP 시각화 |

자세한 내용은 [docs/](docs/) 참고.
