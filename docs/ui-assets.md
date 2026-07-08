# UI 에셋 (폰트 · 경고등 아이콘)

계기판 UI에서 쓰는 **한글 폰트(Pretendard)** 와 **경고등 아이콘**을 어떻게 만들고 갱신하는지 정리한다.

## 폴더 구조

```
assets/
  fonts/
    Pretendard-Regular.otf     # 원본 (OFL 라이선스)
    Pretendard-Bold.otf
    OFL.txt                    # SIL Open Font License
  icons/
    telltale_*.png             # 경고등 원본 이미지 (48×48 RGBA)
src/ui/generated/              # ← 변환 결과 (C). 커밋됨. 빌드는 이것만 씀.
    pretendard_20.c / _28.c / _48.c / pretendard_bold_56.c
    telltale_*.c
tools/
    gen_assets.py              # 폰트+아이콘 변환 파이프라인
    gen_placeholder_icons.py   # 임시 아이콘 PNG 생성기 (PIL)
```

> `src/ui/generated/*.c`는 **커밋한다.** (CAN 코드젠과 달리 빌드마다 재생성하지 않음 →
> 일반 빌드에 Node/pip 불필요.) 에셋이 바뀔 때만 `tools/gen_assets.py`를 수동 실행.

## 폰트 (Pretendard)

- 방식: **오프라인 서브셋 변환** (`lv_font_conv`). 실제 쓰는 글자만 넣어 플래시 최소화.
- 크기/굵기:
  | C 심볼 | 원본 | 크기 | 용도 |
  |--------|------|------|------|
  | `pretendard_bold_56` | Bold | 56 | **메인 속도 숫자** (두껍게) |
  | `pretendard_48` | Regular | 48 | 기어 / 방향지시 / AP |
  | `pretendard_28` | Regular | 28 | 중간 텍스트 |
  | `pretendard_20` | Regular | 20 | 작은 텍스트 |
- 글리프: 라틴 `0x20-0x7F` + 한글 서브셋(현재 81자). Bold는 라틴만(숫자 표시용).

### 한글 글자 추가하기

1. `tools/gen_assets.py`의 `KOREAN` 문자열에 필요한 글자를 추가(중복은 자동 제거).
2. 재생성: `python tools/gen_assets.py --fonts`
3. 커밋.

> ⚠️ Windows에서 한글은 **코드포인트(`--range 0xXXXX`)로** 넘긴다. `--symbols`에 raw UTF-8을
> 주면 `npx.cmd`/cmd.exe가 인코딩을 깨뜨린다(글리프 0개). 스크립트가 이미 코드포인트로 변환한다.

## 경고등 아이콘 (단색 A8 + LVGL recolor)

- 방식: **단색 알파 실루엣** PNG → LVGL C 배열(`lv_image_dsc_t`, **A8**), `LVGLImage.py` 사용.
  런타임에 `lv_obj_set_style_image_recolor()`로 상황별 색을 입힌다(색은 코드가 결정).
- 현재는 **플레이스홀더**(흰 실루엣, 라벨은 투명하게 뚫음). `tools/gen_placeholder_icons.py`가 생성.
- **색 = 코드에서 틴트**: 같은 아이콘을 상태별로 재사용(brake red/amber, park on/fault,
  esc 정상/고장, TPMS soft/hard 등). **모양이 다르면**(하향빔≠상향빔) 아이콘은 별도.
- 빔 공유 슬롯: `beam_low/high/auto/auto_standby` 중 하나를 src 스왑 + recolor.
- 실제 아트로 교체: `assets/icons/`의 PNG를 **같은 파일명·단색·투명배경**으로 덮어쓰고
  `python tools/gen_assets.py --icons` 재실행. 파일명(=C 심볼명)이 바뀌면
  `cluster_screen.cpp`의 extern 선언도 고쳐야 한다.

### 레이아웃 & 아이콘 ↔ VehicleState 매핑

3단 절대좌표 배치(474/476/474). 상세는 [`.sisyphus/plans/ui-redesign.md`](../.sisyphus/plans/ui-redesign.md).
아이콘은 **고정 위치 + show/hide + recolor**(collapse 없음). `Update()`의 `SetTell(obj, on, color)`.

**좌측 5×2 그리드**(x=10/62, y=10/62/114/166/218)
| 위치 | 아이콘 | 조건 / 색 |
|---|---|---|
| col1-1 | vehicle_hold | vehicleHold / green |
| col1-2 | **beam(공유)** | low/high/auto/standby 스왑, green·blue |
| col1-3 | position_lamp | lightSwitch=PARKING / green |
| col1-4 | regen_limited | regenLimited / amber |
| col1-5 | power_limited | powerLimited / amber |
| col2-1 | brake | brakeFault / red |
| col2-2 | abs | absFault / amber |
| col2-3 | esc | escActive→amber · escFault→red |
| col2-4 | park | parkBrakeOn→red · parkBrakeFault→amber |
| col2-5 | tpms | tpmsHard→red · soft→amber |

**중앙 하단 안전 5**: seatbelt(red) · door_open(red) · fcw(red) · lane_departure(amber) · traction_off(amber)

**별도 위치 예정(미배치)**: blind_spot_l/r, hands_on. **제외**: trailer.

(신호 매핑 근거: [can-telltales.md](./can-telltales.md))

## 재생성 명령

```bash
# 사전 준비 (1회)
npm i -g lv_font_conv          # 또는 npx 자동 사용
pip install pypng lz4 pillow

python tools/gen_placeholder_icons.py   # (임시 아이콘 다시 그릴 때만)
python tools/gen_assets.py              # 폰트 + 아이콘 → src/ui/generated/
python tools/gen_assets.py --fonts      # 폰트만
python tools/gen_assets.py --icons      # 아이콘만
```

## LVGL 설정

- 아이콘은 **절대좌표 고정 배치**(collapse 없음) → flex 불필요. `lv_conf.h`의 `LV_USE_FLEX 1`은
  남겨두었으나 현재 미사용. 오프라인 C 폰트·컴파일 인라인 A8 이미지는 별도 conf 플래그 불필요.
- recolor: `lv_obj_set_style_image_recolor()` + `_recolor_opa(LV_OPA_COVER)` — A8이라 알파가 곧 모양.
- 생성된 `.c`는 **C로 컴파일**되고, `cluster_screen.cpp`(C++)에서 `extern "C"`로 선언해 링크한다
  (MSVC 심볼 데코레이션 회피). 심볼명 = 파일명.

## 빌드 검증 메모

이 저장소는 `/WX`·`-Werror`(경고=에러)로 빌드한다. LVGL v9.6에서 `lv_obj_add_flag/remove_flag`는
**deprecated**이므로 UI 코드는 `lv_obj_set_hidden()` / `lv_obj_set_scrollable()` 같은 per-flag
setter를 써야 한다.
