# Milestone V1.5 — White / Dark Theme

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
