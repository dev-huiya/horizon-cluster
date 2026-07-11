# Build Guide

Windows 시뮬레이터와 ESP32-P4 펌웨어 빌드 방법.

| 플랫폼 | 문서 |
|--------|------|
| Windows Simulator | [build-windows.md](./build-windows.md) |
| ESP32-P4 Firmware | [build-esp32.md](./build-esp32.md) |

---

## Windows Simulator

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

자세한 내용: [build-windows.md](./build-windows.md)

---

## ESP32-P4 Firmware

하드웨어 없이도 **항상 컴파일 가능**합니다. TWAI / MIPI / Touch는 0.9까지 stub이며 1.0에서 교체됩니다.

```powershell
. $env:IDF_PATH\export.ps1
idf.py set-target esp32p4
idf.py build
```

또는:

```powershell
.\tools\build_esp32.ps1
```

자세한 내용: [build-esp32.md](./build-esp32.md)

---

## 두 타겟 한 번에

```powershell
.\tools\build_all.ps1
```

Linux/macOS:

```bash
./tools/build_all.sh
```
