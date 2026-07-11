# Development Guide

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
platform/esp32       ESP-IDF, TWAI, MIPI DSI, Touch (0.9까지 stub)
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
| USB 드라이버 | 1.0 실기 연동 시 (0.9 compile-only 빌드에는 불필요) |

```powershell
# ESP-IDF 설치 후 (예: C:\Espressif\frameworks\esp-idf-v5.4)
. $env:IDF_PATH\export.ps1
```

Linux/macOS:

```bash
. $IDF_PATH/export.sh
```

---

## 프로젝트 구조

```
src/                         # cluster_core — 두 타겟 공유
  can/                       # CAN frame, queue, codegen decode
  core/                      # decode_task, timeout, perf
  vehicle/                   # VehicleState, Builder, Service
  ui/                        # LVGL ClusterScreen
    generated/               # 변환된 폰트/아이콘 C (커밋됨)

platform/
  windows/                   # SDL, ImGui, VirtualVehicle, scenarios
  esp32/                     # TWAI/MIPI/Touch stub, FreeRTOS tasks

assets/                      # 폰트 원본(Pretendard OTF) / 경고등 아이콘 PNG

tools/
  dbc_codegen.py
  gen_assets.py              # 폰트+아이콘 → src/ui/generated/
  build_windows.ps1
  build_esp32.ps1
  build_all.ps1

main/                        # ESP-IDF component (CMakeLists.txt)
third_party/lvgl, imgui      # git submodule
docs/                        # 마일스톤 / 아키텍처 / CAN / UI 에셋 문서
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

## CI

`.github/workflows/ci.yml`:

- **windows** job: `cmake -B build-win`, 빌드, `ctest`
- **esp32** job: ESP-IDF v5.4, `idf.py set-target esp32p4`, `idf.py build`
