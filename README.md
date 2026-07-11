# Project Horizon Cluster

**한국어** | [English](README.en.md)

> Tesla Model Y Juniper를 위한 Pleos 스타일의 슬림 디지털 계기판 — ESP32-P4 위에서 동작하는 오픈소스 클러스터 프로젝트


![cluster_win_white](./docs/media/cluster-win-white.png)

---

## 소개

**Project Horizon Cluster**는 차량 계기판을 **1424×280** 슬림 스트립 디스플레이에 올려, 실시간 CAN 데이터로 속도·기어·경고등·주행 보조 정보를 보여주는 프로젝트입니다.

정면에 계기판이 없는 테슬라 모델 Y의 불편함을 해소하고 운전에 도움을 주는 걸 목적으로 합니다. 

---

## 영감

### Pleos 슬림 클러스터

현대·기아 **Pleos** 계기판의 **9.9 슬림 디스플레이에서 영감을 받았습니다.**  

운전자의 시야를 가리지 않는 얇은 스트립 화면 안에 속도·경고등·주행 정보를 배치하는 방식, 3단(좌·중·우) 구성 등을 참고했습니다. (상표·면책: [아래](#면책-초안))

---

## 하드웨어


| 구성        | 선택                                      | 비고                               |
| --------- | --------------------------------------- | -------------------------------- |
| **MCU**   | ESP32-P4                                | ESP-IDF v5.3+                    |
| **개발 보드** | DFRobot FireBeetle 2 ESP32-P4 AI Vision | 후보                               |
| **디스플레이** | TXW700066S0-CTP                         | MIPI DSI, 1424×280, 정전식 터치, 60Hz |
| **CAN**   | Tesla X179 (VH + PT)                    | 500 kbps, Listen Only            |
| **트랜시버**  | SN65HVD230 × 2                          | ACK 미전송 (ECU 보호)                 |


> **0.9**까지는 Windows 시뮬레이터만 사용합니다. ESP32 실기·패널·CAN 배선은 **1.0**에서 연동합니다.

상세 스펙·핀맵·전원: [docs/hardware.md](docs/hardware.md)

---



## 기능



### 현재 (0.9)

- **1424×280 클러스터 UI** — Pleos 참고 3단 레이아웃 (좌: telltale / 중: 속도·AP / 우: 배터리·거리)
- **주행 정보** — 속도, 기어 갤러리(P/R/N/D), Autopilot 상태, 설정 최고속도, 제한속도 표지
- **조명·방향지시** — 하향/상향/오토/주차등 아이콘, 방향지시등 애니메이션
- **경고등 (telltale)** — 브레이크, ABS, ESC, TPMS, 안전벨트, 도어, 주차, 트랙션 등
- **테마** — Dark / White 모드 (Mock Controller에서 전환)
- **Windows 시뮬레이터** — LVGL 클러스터 + ImGui Mock Controller (슬라이더·시나리오로 CAN 주입)
- **공유 코어** — `src/`의 decode → builder → UI 파이프라인을 Windows·ESP32 양쪽에서 동일하게 사용



### 로드맵


| 버전      | 내용                                            | 상태       |
| ------- | --------------------------------------------- | -------- |
| **0.5** | Windows 파이프라인 + 텍스트 UI                        | ✅        |
| **0.7** | 아이콘·telltale·Pleos 비주얼                        | ✅        |
| **0.9** | 기어 갤러리·Dark/White 테마                          | **← 현재** |
| **1.0** | ESP32-P4 + MIPI 패널 + X179 CAN 실연동, 도어·브레이크·내비 | 예정       |


자세한 로드맵: [docs/README.md](docs/README.md)

---



## 데모

*데모 영상 — Coming soon*

### 실물 사진

*하드웨어 프로토타입 — Coming soon*



---



## 빠른 시작

```powershell
git clone --recursive https://github.com/dev-huiya/horizon-cluster
cd horizon-cluster
git submodule update --init --recursive

# Windows 시뮬레이터
cmake -B build-win
cmake --build build-win --config Debug
.\build-win\Debug\tesla_cluster_sim.exe
```

빌드·개발 환경·ESP32 펌웨어: [docs/build.md](docs/build.md)

---



## 문서


| 문서                                           | 설명                    |
| -------------------------------------------- | --------------------- |
| [docs/README.md](docs/README.md)             | 문서 목록 · 마일스톤 요약       |
| [docs/hardware.md](docs/hardware.md)         | 하드웨어 계획 (1.0)         |
| [docs/architecture.md](docs/architecture.md) | 아키텍처 · CAN → UI 파이프라인 |
| [docs/build.md](docs/build.md)               | Windows / ESP32 빌드    |
| [docs/development.md](docs/development.md)   | 개발 환경 · 프로젝트 구조 · CI  |


---



## 면책



### Pleos / 현대·기아

**Pleos**는 현대자동차·기아 주식회사(및 그 계열사)의 상표 또는 등록상표입니다.

본 프로젝트(**Project Horizon Cluster**)는 현대자동차, 기아, Pleos, 또는 이들과 관련된 어떠한 법인·단체와도 **제휴·후원·승인·공식 지원 관계가 없습니다**. Pleos 명칭 및 해당 UI·디스플레이 개념에 대한 **사용 허가·승인·허락을 받은 바 없습니다**.

UI 레이아웃·디자인은 개인 취미·연구 목적의 **독립적인 재구현**이며, Pleos 제품·소프트웨어·브랜드 자산을 복제·대체·경쟁하기 위한 것이 아닙니다.

### Tesla

**Tesla**, **Model Y**, **Model 3**, **Autopilot** 및 관련 명칭은 Tesla, Inc. 및/또는 그 계열사의 상표일 수 있습니다.

본 프로젝트는 Tesla, Inc.와 **무관**하며, Tesla로부터 **어떠한 허가·승인·허락도 받지 않았습니다**. 차량 CAN 데이터 해석은 공개된 DBC·커뮤니티 자료를 참고한 **비공식** 구현입니다.

### 기타

- 본 저장소의 소프트웨어·문서·미디어는 **「있는 그대로(as-is)」** 제공되며, 상품성·특정 목적 적합성 등에 대한 **명시적·묵시적 보증을 하지 않습니다**.
- 실차 CAN 연동·하드웨어 개조·주행 중 사용 등은 **사용자 책임** 하에 이루어져야 하며, 차량 손상·안전 사고·법적 분쟁에 대해 프로젝트 기여자는 **책임을 지지 않습니다**.
- 제3자 상표·제품명은 각 소유자의 자산입니다.

---



## 라이선스

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](https://gnu.org)

이 프로젝트는 **GPL-3.0** 라이선스 하에 배포됩니다. 소스 코드를 수정하거나 배포할 경우, GPL-3.0 조건에 따라 전체 소스 코드를 공개해야 합니다. 자세한 내용은 [LICENSE](LICENSE) 파일을 참고해 주세요.

Copyright (c) 2026 dev-huiya