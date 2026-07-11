# ESP32-P4 Firmware Build

## 사전 요구사항

- [ESP-IDF](https://docs.espressif.com/projects/esp-idf/) **v5.3+** (CI: v5.4)
- esp32p4 타겟 지원 필수
- USB 드라이버 — 1.0 실기 연동 시 (0.9 compile-only 빌드에는 불필요)

```powershell
# ESP-IDF 설치 후 (예: C:\Espressif\frameworks\esp-idf-v5.4)
. $env:IDF_PATH\export.ps1
```

Linux/macOS:

```bash
. $IDF_PATH/export.sh
```

서브모듈:

```powershell
git submodule update --init --recursive
```

## 빌드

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

## 0.9 vs 1.0

| | 0.9 (현재) | 1.0 |
|---|-----------|-----|
| Display | stub | MIPI TXW700066S0 |
| CAN | stub | X179 TWAI |
| Touch | stub | Panel CTP |
| Mock | N/A | N/A on device |

하드웨어 상세: [hardware.md](./hardware.md)
