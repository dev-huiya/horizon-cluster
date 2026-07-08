# Milestone V1.5 — White / Dark Theme

## 진행 현황 (2026-07-08)

**대부분 미착수** (현재 고정 Dark 테마). 단, 테마 확장을 위한 토대는 마련됨.

- ☐ Theme system (`src/ui/theme/`) — 미착수. 색은 현재 `cluster_screen.cpp` 상단 상수(kRed 등)에 하드코딩.
- ✅ Dark theme — 현재 기본 외관이 사실상 Dark(0x111111 배경).
- ☐ White theme — 미착수.
- ☐ 위젯의 theme 토큰 소비 — 미착수(색 하드코딩).
- ☐ Mock Controller 테마 토글 — 미착수.
- ✅ **틴트 가능 아이콘** — A8 단색 실루엣 + LVGL recolor로 **이미 충족**. 테마별 색 적용이 쉬움.

→ 다음 단계: 색 상수를 `ClusterTheme` 토큰으로 추출하면 White/Dark 전환이 비교적 간단.

## 목표

Cluster UI에 **White mode**와 **Dark mode** 테마를 추가한다.
Mock Controller에서 런타임 전환 가능 (개발·스크린샷용).

## Definition of Done

- [ ] Theme system in `src/ui/theme/` (shared)
- [ ] Dark theme (V1 default appearance formalized)
- [ ] White theme (Pleos day mode reference)
- [ ] `ClusterScreen` / widgets consume theme tokens (color, opacity)
- [ ] ImGui Mock Controller: theme toggle (Cluster only, Mock stays dark)
- [ ] Theme persists optional (config file — stretch)
- [ ] V1.2 icons support both themes (dual-color or tintable assets)

## Theme Tokens (예시)

```cpp
struct ClusterTheme {
    lv_color_t background;
    lv_color_t foreground;
    lv_color_t speedText;
    lv_color_t invalidText;
    lv_color_t apActive;
    lv_color_t apFault;
    // ...
};
```

## 설계 원칙

- VehicleState / Builder / CAN layer — **테마 무관**
- LVGL widgets only — theme 적용
- `#ifdef` 없이 theme pointer 주입

## 비범위

- Auto theme (ambient light sensor)
- Per-widget custom themes

## 의존

- V1.2 icons (tintable assets 필요)
