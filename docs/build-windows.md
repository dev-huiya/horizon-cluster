# Windows Simulator Build

> 전체 빌드 가이드: [build.md](./build.md)

## 원인 (방금 겪은 오류)

| 오류 | 원인 |
|------|------|
| `Ninja not found` | `CMakePresets.json`이 Ninja generator 사용 — Ninja 미설치 |
| `CMAKE_CXX_COMPILER not set` | Ninja preset은 VS 개발 환경 없이 실행하면 컴파일러를 못 찾음 |

**해결:** preset을 **Visual Studio 17 2022** 로 변경함 (Ninja 불필요).

## 사전 요구사항

- **Visual Studio 2022** — Desktop development with C++ 워크로드
- **CMake** 3.20+ (4.x OK)
- **Python 3.x**
- **Git** (서브모듈)

서브모듈 (이미 clone 했다면 생략):

```powershell
git submodule update --init --recursive
```

## 빌드 (권장)

```powershell
cd F:\WorkSpaces\70-tesla-cluster

cmake --preset windows-sim
cmake --build build/windows --config Debug
```

실행:

```powershell
.\build\windows\Debug\tesla_cluster_sim.exe
```

## Visual Studio Developer Prompt에서 빌드

일반 PowerShell에서 preset이 실패하면:

```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64
cd F:\WorkSpaces\70-tesla-cluster
cmake --preset windows-sim
cmake --build build/windows --config Debug
```

## SDL2

SDL2가 설치되어 있지 않으면 CMake가 **자동으로 SDL2 2.30.10을 다운로드**합니다 (첫 빌드만 시간이 걸림).

수동 설치 시 (vcpkg):

```powershell
vcpkg install sdl2:x64-windows
cmake --preset windows-sim -DCMAKE_TOOLCHAIN_FILE=C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake
```

## Ninja를 쓰고 싶다면

```powershell
winget install Ninja-build.Ninja
# VS Developer Shell 안에서:
cmake --preset windows-sim-ninja
cmake --build build/ninja
```

## 문제 해결

| 증상 | 조치 |
|------|------|
| `lv_conf.h not found` | `platform/windows/lv_conf.h` 존재 확인 (CMake가 LV_BUILD_CONF_PATH로 지정) |
| `LVGL not found` | `git submodule update --init third_party/lvgl` |
| `ImGui not found` | `git submodule update --init third_party/imgui` |
| 링크 오류 SDL | `build/windows` 삭제 후 cmake 재실행 |
