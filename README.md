# Project Horizon

Tesla digital instrument cluster for a Pleos-inspired slim display.

ESP32-P4 기반 Pleos 슬림 클러스터 스타일 Tesla Model Y Juniper 디지털 계기판.

## 듀얼 타겟 원칙

이 저장소는 **항상 두 개의 빌드 타겟**을 유지합니다.

| 타겟 | 역할 | 빌드 |
|------|------|------|
| **Windows Simulator** | 실제 개발 환경 (SDL + ImGui Mock) | `cmake -B build-win` → `cmake --build build-win` |
| **ESP32-P4 Firmware** | 제품 펌웨어 (하드웨어 없어도 컴파일 가능) | `idf.py set-target esp32p4` → `idf.py build` |

PR 및 커밋마다 **두 타겟 모두 warning 없이 빌드 성공**해야 합니다 (CI에서 검증).

### 절대 원칙

- 공통 로직은 `src/`에만 존재한다.
- 플랫폼 의존 코드는 `platform/windows`, `platform/esp32`에만 존재한다.
- `src/` 안에 `#ifdef _WIN32`로 VehicleState / Builder / Decoder / UI 로직을 넣지 않는다.
- UI는 `VehicleStateService::GetState()`만 읽는다. CAN/DBC를 UI가 알면 설계 실패.

```
platform/windows     SDL, ImGui, Mock Controller (VirtualVehicle)
platform/esp32       ESP-IDF, TWAI, MIPI DSI, Touch (V1은 stub)
src/                 VehicleState, Builder, Decoder, Widgets, LVGL UI
```

---

## 개발 환경 구성

### 공통

| 도구 | 버전 | 용도 |
|------|------|------|
| Git | 최신 | 서브모듈 포함 clone |
| Python | 3.x | DBC codegen (`tools/dbc_codegen.py`) |
| CMake | ≥ 3.20 | Windows 빌드 |

```powershell
git clone --recursive <repo-url>
cd 70-tesla-cluster

# 이미 clone 했다면:
git submodule update --init --recursive
```

### Windows Simulator

| 도구 | 용도 |
|------|------|
| Visual Studio 2022 (Desktop C++) | MSVC 컴파일러 |
| SDL2 | 선택 — 없으면 CMake FetchContent으로 자동 다운로드 |

### ESP32-P4 Firmware

| 도구 | 용도 |
|------|------|
| [ESP-IDF](https://docs.espressif.com/projects/esp-idf/) **v5.3+** (CI: v5.4) | esp32p4 타겟 지원 필수 |
| USB 드라이버 | V2 실기 연동 시 (V1 빌드에는 불필요) |

```powershell
# ESP-IDF 설치 후 (예: C:\Espressif\frameworks\esp-idf-v5.4)
. $env:IDF_PATH\export.ps1
```

Linux/macOS:

```bash
. $IDF_PATH/export.sh
```

---

## 빌드 방법

### Windows Simulator

```powershell
cmake -B build-win
cmake --build build-win --config Debug
.\build-win\Debug\tesla_cluster_sim.exe
```

또는 스크립트 / preset:

```powershell
.\tools\build_windows.ps1
# cmake --preset build-win && cmake --build --preset build-win
```

**단위 테스트** (VehicleStateBuilder):

```powershell
cmake --build build-win --config Debug --target tesla_cluster_test
ctest --test-dir build-win -C Debug --output-on-failure
```

Windows 레이아웃:

- Window 1 (1424×280): LVGL 클러스터
- Window 2 (480×1200): ImGui Mock Controller

### ESP32-P4 Firmware

하드웨어 없이도 **항상 컴파일 가능**합니다. TWAI / MIPI / Touch는 V1 stub이며 V2에서 교체됩니다.

```powershell
. $env:IDF_PATH\export.ps1
idf.py set-target esp32p4
idf.py build
```

또는:

```powershell
.\tools\build_esp32.ps1
```

### 두 타겟 한 번에

```powershell
.\tools\build_all.ps1
```

Linux/macOS:

```bash
./tools/build_all.sh
```

---

## DBC Codegen

빌드 시 자동 실행됩니다. 수동 실행:

```bash
python tools/dbc_codegen.py
```

입력: `tools/Model3CAN.dbc`  
출력:

- `src/can/generated/` — decode, signal_cache (Windows + ESP32 공유)
- `platform/windows/generated/` — encode (Mock Controller 전용)

---

## 프로젝트 구조

```
src/                         # cluster_core — 두 타겟 공유
  can/                       # CAN frame, queue, codegen decode
  core/                      # decode_task, timeout, perf
  vehicle/                   # VehicleState, Builder, Service
  ui/                        # LVGL ClusterScreen

platform/
  windows/                   # SDL, ImGui, VirtualVehicle, scenarios
  esp32/                     # TWAI/MIPI/Touch stub, FreeRTOS tasks

  ui/generated/              # 변환된 폰트/아이콘 C (커밋됨)

assets/                      # 폰트 원본(Pretendard OTF) / 경고등 아이콘 PNG

tools/
  dbc_codegen.py
  gen_assets.py              # 폰트+아이콘 → src/ui/generated/
  gen_placeholder_icons.py
  build_windows.ps1
  build_esp32.ps1
  build_all.ps1

main/                        # ESP-IDF component (CMakeLists.txt)
third_party/lvgl, imgui      # git submodule
docs/                        # 마일스톤 / 아키텍처 / CAN / UI 에셋 문서
```

---

## CI

`.github/workflows/ci.yml`:

- **windows** job: `cmake -B build-win`, 빌드, `ctest`
- **esp32** job: ESP-IDF v5.4, `idf.py set-target esp32p4`, `idf.py build`

---

## 마일스톤

| 마일스톤 | 내용 |
|----------|------|
| **V1** | Windows Full Pipeline + 텍스트 UI + ESP32 compile-only stub ← 현재 |
| V1.2 | 아이콘 + Pleos 비주얼 |
| V1.5 | White / Dark 테마 |
| V2 | ESP32-P4 + MIPI + X179 CAN 실연동 |
| V3 | 차선, 주변 차량, AP 시각화 |

자세한 내용: [docs/](docs/)
