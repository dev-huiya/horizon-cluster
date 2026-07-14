# 계기판 경고등(Telltale) CAN 맵

메인 스크린(센터 디스플레이)에 뜨는 경고/표시등을 우리 계기판에도 동일하게 띄우기 위한 CAN 신호 정리.
[can-id-map.md](./can-id-map.md)(주행/AP/경고 신호)와 짝을 이루는 문서다.

- **출처**: `tools/Model3CAN.dbc`. 비트 위치는 DBC 기준.
- **수집 우선순위**: `T1`=핵심(반드시 수집), `T2`=권장, `T3`=있으면 좋음 / DBC에 직접 신호 없음.
- 데이터 수집에 실패하면 **T1만이라도** 띄운다. 목표는 최대한 많이 수집.

> ✅ 아래 신호는 `tools/dbc_codegen.py` 매니페스트 + `VehicleStateBuilder`에 반영되어 **디코딩된다**.
> `VehicleState`에 T1/T2 텔테일이 필드로 노출된다: `blindSpotLeft/Right`, `sideCollision`,
> `forwardCollisionWarn`, `laneDeparture`, `handsOn`, `brakeFault`, `absFault`, `absActive`,
> `escActive`/`escFault`, `parkBrakeOn`/`parkBrakeFault`, `tractionControlOff`,
> `tpmsSoft`/`tpmsHard`/`tpmsFault`, `driverBeltUnbuckled`/`passengerBeltUnbuckled`,
> `doorOpen`/`trunkOpen`/`frunkOpen`, `autoHighBeam`, `frontFogOn`, `rearFogOn`,
> `trailerMode`, `vehicleHold`, `regenLimited`, `setSpeed`/`accSpeedLimit`.
> (T3 및 DBC에 신호 없는 항목은 미노출 — 아래 표의 우선순위 참고.)
>
> ⚠️ `forwardCollisionWarn`/`laneDeparture`/`blindSpotLeft·Right`/`handsOn`은 필드·디코드·빌더 매핑은
> 유지되지만 **클러스터 화면 텔테일에서는 제거**되었다(추후 별도 기능으로 재구현 예정).
> `powerLimited`(`BMS_powerLimitsState`)는 필드·신호·아이콘 모두 **완전히 삭제**되었다.

---

## 오토파일럿 / ADAS 경고 (요청 답변 포함)

모두 `0x399` (921) `DAS_status`, PT/Chassis 버스. 한 프레임에 좌·우·전방이 함께 온다.

| 표시 | 신호 | 비트 | 값 | 우선순위 |
|------|------|------|-----|:--:|
| **핸들 잡아 (hands-on nag)** | `DAS_autopilotHandsOnState` | `42\|4` | 1=DETECTED, 3=VISUAL, 4/5=CHIME_1/2, 9/10=ESCALATED_CHIME, 6=SLOWING, 7=STRUCK_OUT | T1 |
| **좌 후측방 경고** | `DAS_blindSpotRearLeft` | `4\|2` | 0=없음, 1=LEVEL_1, 2=**LEVEL_2(강)**, 3=SNA | T1 |
| **우 후측방 경고** | `DAS_blindSpotRearRight` | `6\|2` | 0=없음, 1=LEVEL_1, 2=**LEVEL_2(강)**, 3=SNA | T1 |
| **측면 충돌 경고(방향)** | `DAS_sideCollisionWarning` | `34\|2` | 0=없음, 1=좌, 2=우, 3=좌우 | T2 |
| **측면 충돌 회피(조향개입)** | `DAS_sideCollisionAvoid` | `32\|2` | 0=없음, 1=좌회피, 2=우회피 | T2 |
| **전방 충돌 경고 (FCW)** | `DAS_forwardCollisionWarning` | `22\|2` | 0=없음, 1=경고, 3=SNA | T1 |
| **차선 이탈 경고 (LDW)** | `DAS_laneDepartureWarning` | `37\|3` | 1=좌, 2=우, 3=좌강, 4=우강 | T2 |

> **후측방 경고 escalation**: 방향지시등과 조합 계산 불필요. DAS 모듈이 방향지시등·드리프트를 반영해
> `WARNING_LEVEL_2`를 직접 실어 보낸다. 우리는 레벨 값만 읽어 색/점멸 강도를 바꾸면 된다.

관련: AEB `DAS_aebEvent`(`0x2B9`), 임박충돌 `DAS_pmmObstacleSeverity`(`0x389`) — [can-id-map.md §2.4](./can-id-map.md#24-더-큰-경고--상위중대-경고-코드) 참고.

---

## 브레이크 계열

`ESP_status` = `0x145` (325), Chassis. 브레이크/ABS/ESC 텔테일의 핵심 소스.

| 표시 (색) | 신호 | ID | 비트 | 값 | 우선순위 |
|-----------|------|-----|------|-----|:--:|
| **빨강 브레이크 (EBD 고장/중대)** | `ESP_ebdFaultLamp` | `0x145` | `16\|1` | 1=ON | T1 |
| **빨강 브레이크 (브레이크액 부족)** | `UI_a031_BrakeFluidLow` | `0x123` | `30\|1` | 1=ON | T1 |
| **노랑 ABS 경고** | `ESP_absFaultLamp` | `0x145` | `17\|1` | 1=ON | T1 |
| **노랑 브레이크 (일반 주의)** | `ESP_espFaultLamp` + `UI_a049_BrakeShiftRequired`(`0x123` `48\|1`) | `0x145` | `18\|1` | 1=ON | T2 |
| 브레이크등(제동 중) | `ESP_brakeLamp` | `0x145` | `21\|1` | 1=ON | T3 |
| **초록 ABS 작동(점멸)** | `ESP_absBrakeEvent2` | `0x145` | `22\|2` | 0=미작동, 1=전후, 2=전, 3=후 (모두 작동으로 처리) | T1 |

- **노란 브레이크**는 Model 3 DBC에 전용 램프 신호가 없다. `ESP_espFaultLamp`(솔리드)와
  `UI_a049_BrakeShiftRequired`를 조합해 근사 표시. 정확 매핑은 실차 검증 필요.
- **초록 ABS**: `absFault`(고장, 상시)가 우선하고, 고장이 없을 때만 `absActive`(작동, 점멸)를 표시한다.

## 주차 브레이크

| 표시 (색) | 신호 | ID | 비트 | 값 | 우선순위 |
|-----------|------|-----|------|-----|:--:|
| **빨강 주차 브레이크 작동** | `DI_epbRequest` | `0x118` (280) | `44\|2` | 1=PARK(작동), 2=UNPARK | T1 |
| **주황 주차 브레이크 전기 고장** | `UI_a019_ParkBrakeFault` | `0x123` (291) | `18\|1` | 1=ON | T2 |

보조: `UI_parkBrakeRequest`(`0x293` `5\|2`) — 버튼 요청 상태.

### 화면 표시 — park/brake 통합 슬롯

브레이크 시스템 고장·주차브레이크 고장·주차브레이크 작동은 계기판에서 **한 칸을 공유**한다
(중앙 하단, 속도 단위 왼쪽). 좌측 그리드가 2×5 → 2×4로 축소되며 브레이크 고장등의 자리가
없어졌고, 세 상태가 실제로 함께 뜨는 일이 사실상 없어 통합했다. 표시 우선순위:

| 우선순위 | 조건 | 아이콘 | 색 |
|:--:|---|---|---|
| 1 | `brakeFault` | `telltale_brake` | 빨강 |
| 2 | `parkBrakeFault` | `telltale_park_fault` | 주황 |
| 3 | `parkBrakeOn` | `telltale_park` | 빨강 |

---

## 타이어 공기압 (TPMS)

`UI_alertMatrix1` = `0x123` (291), Vehicle 버스.

| 표시 | 신호 | 비트 | 우선순위 |
|------|------|------|:--:|
| **압력 낮음(soft)** | `UI_a014_TPMSSoftWarning` | `13\|1` | T1 |
| **압력 심각(hard)** | `UI_a013_TPMSHardWarning` | `12\|1` | T1 |
| 과압 | `UI_a015_TPMSOverPressureWarning` | `14\|1` | T2 |
| 온도 경고 | `UI_a016_TPMSTemperatureWarning` | `15\|1` | T2 |
| **시스템 고장(점멸)** | `UI_a017_TPMSSystemFault` | `16\|1` | T1 |

- 점멸 조건 = `a017_TPMSSystemFault`=1 (TPMS 자체 고장).
- 개별 타이어 압력값이 필요하면 `VCSEC_TPMSPressure0~3`(멀티플렉스 `VCSEC_TPMSDataIndex`, 단위 0.025 bar) 사용.

---

## 안전벨트 / 에어백

`VCFRONT_vehicleStatus` = `0x3A1` (929), Vehicle 버스.

| 표시 | 신호 | ID | 비트 | 값 | 우선순위 |
|------|------|-----|------|-----|:--:|
| **운전석 벨트 미착용** | `VCFRONT_driverUnbuckled` | `0x3A1` | `32\|2` | 1=착석+미착용 | T1 |
| 동승석 벨트 미착용 | `VCFRONT_passengerUnbuckled` | `0x3A1` | `34\|2` | 1=착석+미착용 | T2 |
| 2열 좌/중/우 미착용 | `VCFRONT_2RowLeft/Center/RightUnbuckled` | `0x3A1` | `36/38/40\|2` | 1=착석+미착용 | T3 |
| 뒷좌석 벨트(알림matrix) | `UI_a021_RearSeatbeltUnbuckled` | `0x123` | `20\|1` | 1=ON | T3 |
| **에어백(SRS) 경고등** | — | — | — | DBC에 SRS 경고 램프 신호 없음. `GTW_airbagCutoffSwitch`(동승석 에어백 OFF 표시)만 존재 | T3 |

> **에어백 SRS 텔테일은 이 DBC에 없다.** 안전 관련이라 표시하려면 별도 소스 필요. 현 단계 미수집.

---

## 조명 (헤드라이트 / 하이빔 / 주차등 / 안개등)

램프 상태: `VCFRONT_lighting` = `0x3F5` (1013). 오토하이빔 설정: `UI_vehicleControl` = `0x273` (627).
하이빔 결정: `DAS_bodyControls` = `0x3E9` (1001). 라이트 스위치: `0x3B3` (947).
후면 안개등: `VCRIGHT_lightStatus` = `0x3E3` (995).

| 표시 | 조건 (신호) | ID | 우선순위 |
|------|-------------|-----|:--:|
| **주차등/차폭등** | `UI_lightSwitch`=2(PARKING) **또는** 로우빔/하이빔 켜짐 | `0x3B3` / `0x3F5` | T2 |
| **로우빔(초록)** | `VCFRONT_lowBeamLeftStatus`=1(ON) | `0x3F5` `28\|2` | T1 |
| **하이빔 ON + 오토하이빔 OFF (파랑)** | `VCFRONT_highBeamLeftStatus`=1 **AND** `UI_autoHighBeamEnabled`=0 | `0x3F5` `32\|2` / `0x273` `41\|1` | T1 |
| **오토하이빔 ON + 하이빔 ON** | `UI_autoHighBeamEnabled`=1 **AND** `DAS_highLowBeamDecision`=2(ON) | `0x273` / `0x3E9` `11\|2` | T2 |
| **오토하이빔 ON + 하이빔 대기(빛 감지)** | `UI_autoHighBeamEnabled`=1 **AND** `DAS_highLowBeamDecision`=1(OFF) | `0x273` / `0x3E9` | T2 |
| **전면 안개등(초록)** | `VCFRONT_fogLeftStatus`=1 **또는** `VCFRONT_fogRightStatus`=1 | `0x3F5` `40\|2` / `42\|2` | T2 |
| **후면 안개등(주황)** | `VCRIGHT_rearFogLightStatus`=1 | `0x3E3` `8\|2` | T2 |
| 주간주행등(DRL) | `VCFRONT_DRLLeftStatus`=1 | `0x3F5` `36\|2` | T3 |

램프 값 공통: 0=OFF, 1=ON, 2=FAULT, 3=SNA. `DAS_highLowBeamDecision`: 0=미결정, 1=OFF, 2=ON, 3=SNA.
`DAS_highLowBeamOffReason`(`0x3E9` `15\|3`)로 "빛 감지로 꺼짐" 사유 구분 가능.
안개등 색은 ISO 2575 관례를 따름(전면=초록, 후면=주황).

---

## 안정성 제어 (ESC / 트랙션)

| 표시 (색) | 신호 | ID | 비트 | 값 | 우선순위 |
|-----------|------|-----|------|-----|:--:|
| **ESC 능동 제어 중(주황 점멸)** | `ESP_espLampFlash` | `0x145` (325) | `20\|1` | 1=FLASH | T1 |
| **ESC 고장(주황 상시)** | `ESP_espFaultLamp` | `0x145` | `18\|1` | 1=ON | T1 |
| **트랙션 컨트롤 OFF / Slip Start** | `DI_tractionControlMode` | `0x118` (280) | `40\|3` | 0=Standard, 1=Slip Start, 6=Offroad | T1 |
| 트랙션 OFF (알림matrix) | `UI_a018_SlipStartOn` | `0x123` | `17\|1` | 1=ON | T2 |
| 트랙 모드 | `DI_trackModeState` | `0x118` | `48\|2` | 1=가용, 2=ON | T3 |

- 점멸(능동)과 상시(고장) 구분: `espLampFlash`=1 이면 점멸, `espFaultLamp`=1(플래시 아님) 이면 상시.
- "트랙션 최소화 중단(OFF)" = `DI_tractionControlMode`≠0 또는 `UI_a018_SlipStartOn`=1.

### 화면 표시 — 안정성 통합 슬롯

ESC와 트랙션 오프는 계기판에서 **한 칸을 공유**한다(좌측 그리드 col2-3). 표시 우선순위:

| 우선순위 | 조건 | 아이콘 | 표현 |
|:--:|---|---|---|
| 1 | `escFault` | `telltale_esc` | 주황 상시 |
| 2 | `escActive` | `telltale_esc` | 주황 점멸 |
| 3 | `tractionControlOff` | `telltale_traction_off` | 주황 상시 |

> 두 상태는 **서로 다른 ECU**에서 온다 — ESC는 ESP 모듈(`0x145`), 트랙션 오프는 드라이브
> 인버터(`0x118`)/UI(`0x123`). 구조적으로 동시 발생이 배제되지 않으므로 우선순위가 필요하다.
> 일시적인 ESC 개입을 정적인 트랙션-오프 상태보다 위에 두는 이유: 개입이 끝나면 트랙션-오프가
> 저절로 복귀하지만, 반대 순서면 개입 사실이 영영 표시되지 않는다.

---

## 주행/파워트레인 상태

| 표시 | 신호 | ID | 비트 | 값 | 우선순위 |
|------|------|-----|------|-----|:--:|
| **트레일러 모드** | `UI_trailerMode` | `0x293` (659) | `12\|1` | 1=ON | T2 |
| 트레일러 감지 | `DI_trailerDetected` | `0x267` (615) | `12\|1` | 1=감지 | T3 |
| **차량 홀드(브레이크 유지)** | `DI_vehicleHoldTelltaleOn` | `0x2B6` (694) | `10\|1` | 1=ON | T1 |
| **회생 제동 제한** | `DI_regenLight` | `0x118` (280) | `26\|1` | 1=ON | T1 |
| 회생 제한 사유 | `DI_limitRegenPower`/`DI_limitRegenTorque`/`DI_limitTCRegen` | `0x1D6` (470) | `7`/`11`/`13`\|1 | 1=제한 | T3 |
| 시스템 파워 상한(kW) | `UI_systemPowerLimit` | `0x334` (820) | `0\|5` | ×20+20 kW | T3 |
| 구동 시스템 상태 | `DI_systemState` | `0x118` (280) | `16\|3` | 0=불가,1=IDLE,2=STANDBY,3=FAULT,4=ABORT,5=ENABLE | T3 |
| **청색 눈송이(추운 배터리)** | — | — | — | 전용 신호 없음. `CP_coldWeatherMode`(`0x264` `60\|1`), `UI_requestActiveBatteryHeating`, `DI_regenLight` 조합 파생 | T3 |

> **청색 눈송이는 전용 CAN 신호가 없다.** 센터 UI가 배터리 온도로 파생 계산한다. 근사 표시하려면
> `CP_coldWeatherMode` 또는 회생 제한(`DI_regenLight`)을 대용으로 쓰되, 정확도는 낮다.

---

## 도어 / 트렁크

`UI_alertMatrix1` = `0x123` (291).

| 표시 | 신호 | 비트 | 우선순위 |
|------|------|------|:--:|
| **운전석 도어 열림** | `UI_a001_DriverDoorOpen` | `0\|1` | T1 |
| **기타 도어 열림** | `UI_a002_DoorOpen` | `1\|1` | T1 |
| **트렁크 열림** | `UI_a003_TrunkOpen` | `2\|1` | T1 |
| **프렁크 열림** | `UI_a004_FrunkOpen` | `3\|1` | T1 |
| 도어 열림+헤드라이트 켜짐 | `UI_a005_HeadlightsOnDoorOpen` | `4\|1` | T3 |

---

## 수집 우선순위 요약 (수집 실패 시 최소 세트 = T1)

**T1 (핵심 — 반드시)**: hands-on nag, 좌/우 후측방, FCW, 빨강 브레이크(EBD/브레이크액), 노랑 ABS,
초록 ABS 작동, 빨강 주차브레이크, TPMS soft/hard/시스템고장, 운전석 벨트, 로우빔, 하이빔, ESC 점멸/고장,
트랙션 OFF, 차량 홀드, 회생 제한, 도어/트렁크/프렁크 열림.

**T2**: 측면충돌, LDW, 노랑 브레이크(근사), 주차브레이크 전기고장, TPMS 과압/온도, 동승석 벨트,
주차등, 오토하이빔 상태, 전면/후면 안개등, 트레일러 모드.

**T3 / 미수집 (DBC에 직접 신호 없음)**: 에어백 SRS 램프, 청색 눈송이 — 파생/외부 소스 필요.

> 참고: FCW/LDW/후측방 경고(블라인드스팟)/hands-on nag는 신호 자체는 계속 수집·디코딩되지만
> **클러스터 화면 텔테일에는 더 이상 표시되지 않는다**(로직 보존, 추후 별도 기능 예정).
> 전원(파워) 제한(`BMS_powerLimitsState`)은 수집/표시 모두 완전히 제외되었다.

---

## 메시지 ID 색인 (이 문서)

| ID | 메시지 | 버스 | 담는 텔테일 |
|----|--------|------|-------------|
| `0x118` (280) | DriveSystemStatus | VH | 기어, EPB, 회생등, 트랙션모드, systemState |
| `0x123` (291) | UI_alertMatrix1 | VH | 도어/트렁크, TPMS, 브레이크액, 주차고장, 슬립스타트, 뒷벨트 |
| `0x145` (325) | ESP_status | CH | EBD/ABS(고장+작동)/ESP 램프, 브레이크등 |
| `0x1D6` (470) | DI_limits | VH | 회생 제한 사유 |
| `0x267` (615) | DI_vehicleEstimates | VH | 트레일러 감지 |
| `0x273` (627) | UI_vehicleControl | VH | 오토하이빔 설정 |
| `0x293` (659) | UI_chassisControl | VH | 트레일러 모드, 주차브레이크 요청 |
| `0x2B6` (694) | DI_chassisControlStatus | VH | 차량 홀드 텔테일 |
| `0x334` (820) | UI_powertrainControl | VH | 시스템 파워 상한 |
| `0x399` (921) | DAS_status | CH | AP 상태/hands-on/후측방/FCW/LDW/측면충돌 |
| `0x3A1` (929) | VCFRONT_vehicleStatus | VH | 안전벨트 |
| `0x3B3` (947) | UI_vehicleControl2 | VH | 라이트 스위치 |
| `0x3E2` (994) | VCLEFT lighting | VH | 테일라이트 |
| `0x3E3` (995) | VCRIGHT_lightStatus | VH | 후면 안개등 |
| `0x3E9` (1001) | DAS_bodyControls | VH | 하이/로우빔 결정, 비상등 요청 |
| `0x3F5` (1013) | VCFRONT_lighting | VH | 로우/하이빔, 전면 안개등, 방향지시등, DRL |
