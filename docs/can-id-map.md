# CAN ID 맵 — 상황별 신호 정리

Model 3 계기판(cluster)에서 사용하거나 사용할 예정인 CAN 신호를 **상황별**로 정리한 문서다.

- **출처**: `tools/Model3CAN.dbc` (원본 DBC, 신호 비트 위치의 최종 근거)
- **코드**: `src/vehicle/vehicle_state_builder.cpp`, `src/vehicle/vehicle_state.h`, `tools/dbc_codegen.py`
- **버스 표기**: `PT`=Powertrain/Chassis 계열, `VH`=Vehicle Bus. DBC의 `ChassisBus`/`VehicleBus` 노드를 따른다.
- **계기판 경고등**(브레이크/ABS/벨트/조명/ESC 등 텔테일)은 별도 문서 [can-telltales.md](./can-telltales.md) 참고.
- **ID 표기**: `0xNNN (십진)` 형식. DBC의 `BO_`는 십진, 펌웨어 디코더는 16진 `case`를 쓴다.

> ✅ **구현 완료**: 이 문서의 모든 신호는 `tools/dbc_codegen.py`의 `V1_SIGNALS` 매니페스트(0.9 시뮬레이터 신호 세트)에
> 반영되어 디코딩된다(비트 위치·ID·스케일 모두 DBC 기준으로 수정·추가됨).
> 과거 플레이스홀더 값과의 차이는 아래 [코드 ↔ DBC 불일치 (수정 완료)](#코드--dbc-불일치-수정-완료) 참고.
> 라운드트립 디코드 테스트로 검증됨.

---

## 1. 현재 구현된 신호 (0.9)

`VehicleStateBuilder::Build()`가 실제로 읽어 `VehicleState`로 노출하는 신호.

| 상황 | 신호 (DBC) | CAN ID | 버스 | 비트 (start\|len@order) | 스케일/단위 | 값 의미 |
|------|-----------|--------|------|------------------------|-------------|---------|
| **속도** | `UI_gpsVehicleSpeed` | `0x3D9` (985) | PT/Chassis | `24\|16@1+` | ×0.00390625 kph | 0–250.996 |
| **속도 단위** | `UI_mapSpeedLimitUnits` / `UI_userSpeedOffsetUnits` | `0x3D9` (985) | PT/Chassis | `46\|1` / `47\|1` | 0=kph, 1=mph | 단위 플래그 |
| **기어** | `DI_gear` | `0x118` (280) | VH | `21\|3@1+` | — | 0=INVALID, 1=P, 2=R, 3=N, 4=D, 7=SNA |
| **오토파일럿 상태** | `DAS_autopilotState` | `0x399` (921) | PT/Chassis | `0\|4@1+` | — | [§2.1](#21-오토파일럿-상태) 표 |
| **속도 제한(융합)** | `DAS_fusedSpeedLimit` | `0x399` (921) | PT/Chassis | `8\|5@1+` | ×5 kph/mph | 0–150 |
| **좌 방향지시등** | `VCFRONT_turnSignalLeftStatus` | `0x3F5` (1013) | VH | `50\|2@1+` | — | 0=OFF, 1=ON, 2=FAULT, 3=SNA |
| **우 방향지시등** | `VCFRONT_turnSignalRightStatus` | `0x3F5` (1013) | VH | `52\|2@1+` | — | 0=OFF, 1=ON, 2=FAULT, 3=SNA |
| **하향등** | `VCFRONT_lowBeamLeftStatus` | `0x3F5` (1013) | VH | `28\|2@1+` | — | 0=OFF, 1=ON, 2=FAULT, 3=SNA |
| **상향등** | `VCFRONT_highBeamLeftStatus` | `0x3F5` (1013) | VH | `32\|2@1+` | — | 0=OFF, 1=ON, 2=FAULT, 3=SNA |
| **라이트 스위치** | `UI_lightSwitch` | `0x3B3` (947) | VH | `9\|3@1+` | — | 0=AUTO, 1=ON, 2=PARKING, 3=OFF, 4=SNA |

타임아웃 정책은 `src/core/timeout_policy.h` 참조(방향지시등은 타임아웃 시 강제 OFF, 라이트는 hold-last).

---

## 2. 추가 요청 신호

이번 요청으로 추가한 신호. **모두 `V1_SIGNALS` 매니페스트 + `VehicleStateBuilder`에 반영되어
디코딩된다.** (`VehicleState`의 `setSpeed`/`blindSpotLeft`/`forwardCollisionWarn` 등으로 노출.)

### 2.1 오토파일럿 상태 (참고 — DBC 원본 값)

`DAS_autopilotState` — `0x399` (921), `0|4@1+`

| 값 | 의미 |
|----|------|
| 0 | DISABLED |
| 1 | UNAVAILABLE |
| 2 | AVAILABLE |
| 3 | ACTIVE_NOMINAL |
| 4 | ACTIVE_RESTRICTED |
| 5 | ACTIVE_NAV |
| 8 | ABORTING |
| 9 | ABORTED |
| 14 | FAULT |
| 15 | SNA |

> ✅ `MapApState()`는 DBC 원본 값(8=ABORTING, 9=ABORTED, 14=FAULT)으로 수정됨. `ApState` enum 값도 raw와 일치.

### 2.2 오토파일럿 설정 최고 속도 (AP set / max speed)

| 상황 | 신호 (DBC) | CAN ID | 버스 | 비트 | 스케일/단위 | 값 의미 |
|------|-----------|--------|------|------|-------------|---------|
| **AP 설정 속도(TACC/AP 목표)** | `DAS_setSpeed` | `0x2B9` (697) | PT/Chassis | `0\|12@1+` | ×0.1 kph | 0–409.4, `4095`=SNA |
| **ACC 속도 상한** | `DAS_accSpeedLimit` | `0x389` (905) | PT/Chassis | `0\|10@1+` | ×0.2 mph | 0–204.6, `0`=NONE, `1023`=SNA |
| **적응형 설정속도 활성** | `UI_adaptiveSetSpeedEnable` | `0x3F8` (1016) | PT/Chassis | `39\|1@1+` | — | 0/1 |

- **"설정 최고 속도"로 계기판에 표시할 값**: 보통 `DAS_setSpeed`(운전자가 맞춘 목표 속도)를 쓴다.
  도로/맵 기반 상한을 표시하려면 `DAS_accSpeedLimit`을 함께 본다.
- `4095`(setSpeed) / `1023`(accSpeedLimit)은 **SNA(신호 없음)** 이므로 반드시 `Valid=false` 처리.

### 2.3 양쪽 측후방 경고 (블라인드 스팟 / 측면 충돌)

모두 `0x399` (921) `ID399DAS_status`, PT/Chassis 버스. 하나의 프레임에서 좌/우가 함께 온다.

| 상황 | 신호 (DBC) | 비트 | 값 의미 |
|------|-----------|------|---------|
| **좌 후측방 경고** | `DAS_blindSpotRearLeft` | `4\|2@1+` | 0=NO_WARNING, 1=WARNING_LEVEL_1, 2=WARNING_LEVEL_2, 3=SNA |
| **우 후측방 경고** | `DAS_blindSpotRearRight` | `6\|2@1+` | 0=NO_WARNING, 1=WARNING_LEVEL_1, 2=WARNING_LEVEL_2, 3=SNA |
| **측면 충돌 경고(방향)** | `DAS_sideCollisionWarning` | `34\|2@1+` | 0=NONE, 1=WARN_LEFT, 2=WARN_RIGHT, 3=WARN_LEFT_RIGHT |
| **측면 충돌 회피(조향)** | `DAS_sideCollisionAvoid` | `32\|2@1+` | 0=NONE, 1=AVOID_LEFT, 2=AVOID_RIGHT, 3=SNA |
| **측면 충돌 억제** | `DAS_sideCollisionInhibit` | `36\|1@1+` | 0=NO_INHIBIT, 1=INHIBIT |

- **양쪽 경고 표시 로직**: 좌 = `blindSpotRearLeft ≥ 1` 또는 `sideCollisionWarning ∈ {1,3}`.
  우 = `blindSpotRearRight ≥ 1` 또는 `sideCollisionWarning ∈ {2,3}`.
- `WARNING_LEVEL_2`가 `LEVEL_1`보다 심각(더 가까움/임박). 계기판에서 색/점멸 강도를 구분하면 좋다.

### 2.4 "더 큰 경고" — 상위/중대 경고 코드

전방·차선·장기 충돌 등 **후측방보다 상위 우선순위**로 띄울 경고들.

| 상황 | 신호 (DBC) | CAN ID | 비트 | 값 의미 |
|------|-----------|--------|------|---------|
| **전방 충돌 경고 (FCW)** | `DAS_forwardCollisionWarning` | `0x399` (921) | `22\|2@1+` | 0=NONE, 1=FORWARD_COLLISION_WARNING, 3=SNA |
| **차선 이탈 경고 (LDW)** | `DAS_laneDepartureWarning` | `0x399` (921) | `37\|3@1+` | 0=NONE, 1=LEFT, 2=RIGHT, 3=LEFT_SEVERE, 4=RIGHT_SEVERE, 5=SNA |
| **장기 충돌 경고 (분류)** | `DAS_longCollisionWarning` | `0x389` (905) | `48\|4@1+` | 0=NONE … 대상 분류(보행자/차량/신호 등), 15=SNA |
| **AEB 이벤트** | `DAS_aebEvent` | `0x2B9` (697) | `16\|2@1+` | 0=NOT_ACTIVE, 1=ACTIVE, 2=FAULT, 3=SNA |
| **PMM 장애물 심각도** | `DAS_pmmObstacleSeverity` | `0x389` (905) | `10\|3@1+` | 0=NONE, 1=IMMINENT_REAR, 2=IMMINENT_FRONT, 3=BRAKE_REQUEST, 4=CRASH_REAR, 5=CRASH_FRONT, 6=ACCEL_LIMIT, 7=SNA |

**권장 경고 우선순위(높음→낮음)**:
`AEB ACTIVE / PMM CRASH·IMMINENT` → `FCW` → `측면 충돌 WARN` → `차선 이탈 SEVERE` → `후측방 LEVEL_2` → `차선 이탈 일반` → `후측방 LEVEL_1`.

#### UI 경고 매트릭스 (도어·타이어·시스템 알림 비트필드)

`0x123` (291) `ID123UI_alertMatrix1` (VH) — 각 비트가 개별 알림. 계기판 하단 알림 아이콘/문구용.

예: `UI_a001_DriverDoorOpen`(bit0), `UI_a013_TPMSHardWarning`(bit12), `UI_a019_ParkBrakeFault`(bit18), `UI_a020_SteeringReduced`(bit19) …
전체 목록은 DBC `BO_ 291` 블록 참조. (`alertMatrix2/3` 프레임에 추가 알림이 이어짐.)

---

### 2.5 배터리 / 주행거리 (우측 패널)

| 상황 | 신호 (DBC) | CAN ID | 버스 | 비트 | 값 의미 |
|------|-----------|--------|------|------|---------|
| **배터리 잔량 %** | `UI_SOC` | `0x33A` (826) | VH | `48\|7` | 0–100 % |
| **남은 거리** | `UI_Range` | `0x33A` (826) | VH | `0\|10` | **mi** → builder에서 ×1.609 = km |
| 이상적 거리 | `UI_idealRange` | `0x33A` (826) | VH | `16\|10` | mi → km |
| 총 주행거리 | `UI_odometer` | `0x3F3` (1011) | VH | `0\|24` | ×0.1 km |

> `UI_Range`/`UI_idealRange`는 DBC상 **마일**. `VehicleStateBuilder`가 km로 변환해
> `rangeKm`/`idealRangeKm`로 노출(원신호는 mi 보존). 배터리%는 `batterySoc`.

### 2.6 화면 제어 (주야간 / 밝기 / on-off)

| 상황 | 신호 (DBC) | CAN ID | 버스 | 비트 | 값 의미 |
|------|-----------|--------|------|------|---------|
| **주야간(테마)** | `UI_isSunUp` | `0x2D3` (723) | PT/Chassis | `25\|2` | 0=밤, 1=낮, 3=SNA |
| 화면 밝기 | `UI_displayBrightnessLevel` | `0x273` (627) | VH | `32\|8` | ×0.5 % |
| 화면 on/off | `UI_displayOn` | `0x00C` (12) | VH | `5\|1` | 0/1 |

> `UI_isSunUp`가 **화이트(낮)/다크(밤) 테마 자동 전환**을 구동한다(→ `VehicleState.daylight`).
> 밝기/on-off는 향후 화면 디밍·절전에 활용 가능.

### 2.7 모터 출력 / 과속

| 상황 | 신호 (DBC) | CAN ID | 버스 | 비트 | 값 의미 |
|------|-----------|--------|------|------|---------|
| **후륜 모터 출력** | `RearPower266` | `0x266` (614) | VH | `0\|11@1-` | ×0.5 kW, **부호(+구동/−회생)** |
| **전륜 모터 출력** | `FrontPower2E5` | `0x2E5` (741) | VH | `0\|11@1-` | ×0.5 kW, 부호 |
| 과속 (점멸용) | — | — | — | **직접 신호 없음**. `speed > speedLimit+5`로 계산 |

> ⚠️ `RearPower266`/`FrontPower2E5`는 **11비트 부호(@1-)**. 코드젠은 부호확장을 안 하므로
> 빌더에서 `(raw & 0x400) ? raw-0x800 : raw` 로 확장 후 ×0.5 → `VehicleState.motorPowerKw`(전+후 합).
> 기어 숨김 시 좌측 영역에 대칭 게이지로 표시. 과속은 `DAS_suppressSpeedWarning`(억제 플래그)만
> 존재해 직접 판정 불가 → 속도-제한 비교로 계산해 표지를 점멸.

## 3. 상황 → 신호 빠른 조회

| 상황 | 주 신호 | CAN ID |
|------|---------|--------|
| 현재 속도 | `UI_gpsVehicleSpeed` | `0x3D9` |
| 기어 P/R/N/D | `DI_gear` | `0x118` |
| 오토파일럿 on/off/상태 | `DAS_autopilotState` | `0x399` |
| **오토파일럿 설정 최고 속도** | `DAS_setSpeed` (+ `DAS_accSpeedLimit`) | `0x2B9` / `0x389` |
| 표시 속도 제한 | `DAS_fusedSpeedLimit` | `0x399` |
| **좌 후측방 경고** | `DAS_blindSpotRearLeft` | `0x399` |
| **우 후측방 경고** | `DAS_blindSpotRearRight` | `0x399` |
| 측면 충돌(좌/우) | `DAS_sideCollisionWarning` | `0x399` |
| **전방 충돌 경고(큰 경고)** | `DAS_forwardCollisionWarning` | `0x399` |
| **차선 이탈 경고** | `DAS_laneDepartureWarning` | `0x399` |
| **AEB / 임박 충돌** | `DAS_aebEvent` / `DAS_pmmObstacleSeverity` | `0x2B9` / `0x389` |
| 방향지시등 좌/우 | `VCFRONT_turnSignal*Status` | `0x3F5` |
| 상/하향등 | `VCFRONT_low/highBeamLeftStatus` | `0x3F5` |
| 라이트 스위치 | `UI_lightSwitch` | `0x3B3` |
| 비상등 요청 | `DAS_hazardLightRequest` / `VCFRONT_hazardLightRequest` | `0x3E9` / `0x3F5` |
| 도어·타이어·시스템 알림 | `UI_alertMatrix1` 비트필드 | `0x123` |

---

## 코드 ↔ DBC 불일치 (수정 완료)

아래는 과거 `V1_SIGNALS`가 실제 DBC와 어긋났던 항목이며 **모두 수정됨**. (참고용 기록)

| 신호 | 과거(잘못된) 값 | 수정된 값 (DBC 기준) |
|------|----------------|----------------------|
| `UI_gpsVehicleSpeed` | `0x3D9`, `0\|12`, ×0.1 | `0x3D9`, **`24\|16`, ×0.00390625** |
| 속도 단위 | `UI_speedUnits` (DBC에 없음) | **`UI_mapSpeedLimitUnits` `0x3D9 46\|1`** (0=MPH,1=KPH) |
| `DI_gear` | `0x118 20\|3` (PT) | `0x118` **`21\|3` (VH 버스)** |
| `DAS_fusedSpeedLimit` | `0x399 8\|8`, ×1 | `0x399` **`8\|5`, ×5** |
| `UI_lightSwitch` | `0x3E9 0\|3` | **`0x3B3`(947) `9\|3`** |
| `VCFRONT_turnSignalLeftStatus` | `0x3F5 0\|2` | `0x3F5` **`50\|2`** |
| `VCFRONT_turnSignalRightStatus` | `0x3F5 2\|2` | `0x3F5` **`52\|2`** |
| `VCFRONT_lowBeamLeftStatus` | `0x3F5 4\|2` | `0x3F5` **`28\|2`** |
| `VCFRONT_highBeamLeftStatus` | `0x3F5 6\|2` | `0x3F5` **`32\|2`** |
| `ApState` enum (`MapApState`) | `6=Aborting,7=Aborted,8=Fault` | **`8=ABORTING,9=ABORTED,14=FAULT`** |

> 참고: `DI_gear`(0x118)는 DBC상 VehicleBus라서 **PT→VH 버스로 이동**했다. 빌더는 이제
> `s.vh.DI_gear`를 읽는다. 인코드/디코드 라운드트립 테스트로 전 신호 검증 완료.
