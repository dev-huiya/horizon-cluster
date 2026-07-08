# Plan — 계기판 UI 3단 재배치 + 시뮬레이터 경고등 토글

## 목표
1424×280 클러스터를 **3단(좌 아이콘 / 중앙 속도 / 우 배터리·거리)** 으로 재배치하고,
아이콘 위치를 고정(collapse 금지)한다. 배터리%·주행거리 신호를 새로 디코딩하고,
시뮬레이터에 모든 경고등을 토글하는 컨트롤을 추가한다.

## 결정사항 (확정)
- 남은 거리: `UI_Range`(mi) → **항상 km 변환**(×1.609).
- 좌측 1단 = **아이콘 5×2 그리드만**(나머지 공간 TBD).
- 아이콘 배치: **본 계획이 제안**(아래 표), 검토 후 조정 가능.
- 새 신호: `UI_SOC` + `UI_Range` + `UI_idealRange` + `UI_odometer` 디코딩 추가.
- 상향등 계열 telltale은 한 번에 하나만 → **슬롯 1개 공유**(src 스왑).
- 아이콘 위치 고정: flex(collapse) → **절대 좌표 + show/hide**로 전환.

---

## 레이아웃 (1424 × 280) — 3단 폭 474 / 476 / 474, 경계 패딩 10px

```
 0            474              950                 1424
 +------------+-----------------+-------------------+
 | c1  c2     |  [<]       [>]   |    128 km         |
 | [ ][ ]     |                  | [==|==|==|==|  ]  |
 | [ ][ ]     |     1 2 8    (80)|       62 %        |
 | [ ][ ]     |     km/h    limit|                   |
 | [ ][ ]     |  [s][s][s][s][s] |                   |
 | [ ][ ]     |                  |                   |
 +------------+-----------------+-------------------+
   좌 474        중앙 476           우 474
```
- 좌 tier 0..474, 중앙 474..950(중점=712=화면중앙), 우 950..1424. 맞닿는 곳 10px 패딩.

### 좌측 1단 — 아이콘 5×2 (절대좌표, 고정)
- 여백: 상/좌/하 10px. 셀 52px(아이콘 48 + 간격 4). 세로: 10 + 5×52 = 270, 하단 10 → 280.
- 행 y = 10/62/114/166/218. 열 x = 10(col1) / 62(col2). 아이콘 48×48.
- 꺼진 아이콘도 자리 유지(`lv_obj_set_hidden`, flex 아님).

### 중앙 2단 — 속도/계기/제한속도/AP속도
- **속도**: 화면 절대중앙 x=712(= 중앙 tier 중점). 고정폭 라벨 + `LV_TEXT_ALIGN_CENTER`
  → 1~3자리 어떤 경우든 중앙 유지. Pretendard Bold. 하단에 `km/h`(CAN 단위).
- **깜박이**: 중앙 tier 상단 맨 좌/맨 우.
- **제한속도 표지**(중앙 tier 우측, 수직중앙, 우끝 x ≤ 950): **LVGL 도형으로 그림**
  (이미지 아님). 바깥→안: ①아주 얇은 흰색 외곽선 ②두툼한 빨간 링 ③흰색 배경 원
  ④제한속도 숫자(≤3자리, 검정). 구현: 원형 `lv_obj` 3겹(radius=50%) + 라벨.
- **AP 최고속도**(중앙 tier 좌측, 수직중앙 — 제한속도 반대편): 오토파일럿 ON일 때만
  `DAS_setSpeed`(AP 설정 최고속도) 표시. AP off면 숨김.
- **안전 아이콘 5개**: 중앙 하단, x=712 기준 가로 중앙정렬, y≈232. 고정 슬롯.

### 우측 3단 (950..1424) — 배터리/거리
- **거리**: 바 위 가운데. 숫자 크게 + `km` 작고 얇게(Regular 20). (limit 표지는 여기 아님)
- **배터리 progress 바**: 가로, 20%마다 수직 구분자 5구간(강조).
- **잔량 %**: 바 아래 숫자.

---

## 아이콘 슬롯 배치 (개정 — 검토 요망)

**제외/이연(별도 위치 추후)**: blind_spot_l/r(후측방), hands_on(핸들잡기) → 별도 위치.
trailer → 완전 제외. **공유 슬롯**: beam / brake(red·amber) / esc(active·fault) /
park(on·fault) 은 각각 한 번에 하나만 → 슬롯 1개 공유.

**좌 col1 (상시/status, 5) — 위→아래 순서 확정**
| 슬롯 | 아이콘 | 조건 |
|---|---|---|
| 1 | vehicle_hold | vehicleHold |
| 2 | **beam(공유)** | low/high/auto-on/auto-standby src 스왑 |
| 3 | position_lamp | lightSwitch=PARKING (신규 아이콘) |
| 4 | regen_limited | regenLimited |
| 5 | power_limited | powerLimited |

**좌 col2 (경고/warning, 5)**
| 슬롯 | 아이콘 | 조건 |
|---|---|---|
| 1 | **brake(공유)** | brakeFault→red / (노랑경고)→amber |
| 2 | abs | absFault |
| 3 | **esc(공유)** | escActive→점멸 / escFault→상시 |
| 4 | **park(공유)** | parkBrakeOn→빨강 / parkBrakeFault→주황 |
| 5 | tpms | tpmsSoft/Hard/Fault |

**중앙 하단 안전 (5)**
| 슬롯 | 아이콘 | 조건 |
|---|---|---|
| 1 | seatbelt | driver/passenger unbuckled |
| 2 | door_open | doorOpen |
| 3 | fcw | forwardCollisionWarn |
| 4 | lane_departure | laneDeparture≠None |
| 5 | traction_off | tractionControlOff |

→ 전 telltale 배치 완료(후측방·핸들잡기·트레일러 제외). blind_spot/hands_on 별도 위치는 추후.

**beam 공유 슬롯 상태머신**
- highBeam && !autoHighBeam → `high_beam`(수동 상향, 파랑)
- highBeam && autoHighBeam → `auto_high_beam`(오토+상향 on)
- autoHighBeam && !highBeam → `auto_high_beam_standby`(오토 on, 빛감지 대기) [신규]
- lowBeam → `low_beam`
- else → hidden

---

## 작업 단계

### Phase 1 — 새 CAN 신호 (배터리/거리/주행거리)
- `tools/dbc_codegen.py` VH에 추가: `UI_SOC`(0x33A 48|7), `UI_Range`(0x33A 0|10),
  `UI_idealRange`(0x33A 16|10), `UI_odometer`(0x3F3 0|24 ×0.1).
- 재생성.
- `vehicle_state.h`: `batterySoc`+`Valid`, `rangeKm`+`Valid`, `idealRangeKm`, `odometerKm`.
- `vehicle_state_builder.{h,cpp}`: 매핑 + **mi→km 변환**(Range/idealRange ×1.609) + 타임아웃.
- `docs/can-id-map.md` 갱신.

### Phase 2 — 아이콘: 단색 실루엣 + A8 recolor 전환
- `gen_placeholder_icons.py`: 컬러 타일 → **흰 실루엣(투명배경)** 로 변경.
  중복 색 아이콘 제거(brake_amber 등 불필요). `position_lamp`,
  `auto_high_beam_standby` 추가. 최종 셋: beam(low/high/auto/standby), position_lamp,
  vehicle_hold, regen_limited, power_limited, brake, abs, esc, park, tpms, seatbelt,
  door_open, fcw, lane_departure, traction_off (+ 후속: blind_spot, hands_on).
- `gen_assets.py`: 아이콘 변환을 `--cf A8`로.
- `cluster_screen.cpp` extern/테이블 갱신.

### Phase 3 — cluster_screen 재배치 (핵심)
- flex 스트립 제거 → **절대좌표 3단**(474/476/474, 패딩 10px).
- 좌 5×2 고정 그리드(셀 52px, 아이콘 48). col1 순서: hold/beam/park등/회생/출력.
  beam·esc·park 공유 슬롯 + recolor로 색/상태 표현.
- 중앙: 절대중앙 속도(고정폭 center-align) + km/h + 깜박이 좌우 + 안전 5아이콘(하단) +
  **제한속도 도형**(중앙 우, 흰외곽선/두툼빨강링/흰배경/숫자) +
  **AP최고속도**(중앙 좌, AP ON일 때 DAS_setSpeed).
- 우(950..): 배터리 바(5구간 20% 구분자) + 거리(km, 큰숫자+작은km) + %.
- `cluster_screen.h` 멤버 재구성(슬롯 배열 + 우측/중앙 위젯 포인터).
- 모든 아이콘 show/hide + recolor(위치 고정, collapse 금지).

### Phase 4 — 시뮬레이터 컨트롤
- `virtual_vehicle.{h,cpp}`: telltale/경고 setter 일괄 추가(brakeFault, abs, esc,
  park, tpms, seatbelt, door, blindspot, fcw, ldw, handsOn, trailer, hold, regen,
  power, traction), SOC/Range setter, 라이트 종류(low/high/autoHigh/parking).
  (EmitAll이 이미 전 ID 전송 → cache 필드만 세팅하면 흐름.)
- `mock_controller.cpp`: ImGui 섹션 추가 — 경고등 토글(Checkbox 그룹), 라이트
  세분화(Combo/Checkbox), 배터리%/거리 슬라이더, 제한속도.

### Phase 5 — 빌드/검증/문서
- MSVC 빌드(`/WX`), `tesla_cluster_test.exe` 실행, 시뮬 실행 + 스크린샷 확인.
- `docs/ui-assets.md`(배치/슬롯표), `docs/can-id-map.md`, README 갱신.

---

## 아이콘 컬러링 전략 (사용자 질문 답 — 채택: 단색+recolor)
- **단색(알파) 실루엣 + LVGL recolor**. `--cf A8`(알파 전용)로 변환, 표시 시
  `lv_obj_set_style_image_recolor(icon, color, 0)` + `recolor_opa(LV_OPA_COVER)`로 틴트.
- 상황별 색을 코드에서 지정 → 색만 다른 아이콘 파일 불필요:
  - brake: red/amber 틴트 / park: on=red·fault=amber / esc: 정상=amber·고장=red /
    blind_spot: L1=amber·L2=red / tpms: soft=amber·hard=red.
- **모양이 다른 것은 아이콘 별도**(하향빔≠상향빔≠오토빔 실루엣). 색만 recolor.
- gen_placeholder_icons를 **흰색 실루엣(투명배경)** 으로 변경, gen_assets를 `--cf A8`로.
- **파일명 = C 심볼명** 유지. 48×48 정사각 권장.
- 실제 아트 교체: 단색 실루엣 PNG로 같은 파일명 덮어쓰고 `gen_assets.py --icons` → 커밋.

## 리스크 / 주의
- 절대좌표 → 해상도 변경 시 재조정 필요(현재 1424×280 고정이라 OK).
- 오버플로 아이콘 5종 배치 미정(검토 필요).
- mi→km 변환은 표시에만; 원신호는 mi 보존.
- 제한속도 원(빨강 링+흰 배경)은 LVGL 도형으로 구현(이미지 아님).
- 두 타겟(Win/ESP32) 공유 cluster_screen → 양쪽 빌드 확인.
