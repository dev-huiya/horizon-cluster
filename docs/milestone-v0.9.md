# Milestone 0.9 — Simulator Complete

**상태: 현재 ←**

Windows 시뮬레이터에서 클러스터 UI·테마·기어 표시까지 완성하고, **1.0 실차 연동 전 최종 단계**로 둔다.

## 목표

0.7 아이콘 UI 위에 **기어 갤러리**, **Dark/White 테마**, Mock Controller 연동을 완료한다.
ESP32는 compile-only stub을 유지한다.

## Definition of Done

### 완료

- [x] `ClusterTheme` 토큰 — Dark / White (`cluster_screen.cpp`)
- [x] `ApplyTheme()` — 배경·텍스트·기어·배터리 색 retint
- [x] Mock Controller **Daylight (white theme)** 토글 — `UI_isSunUp` 연동
- [x] 기어 갤러리 — P/R/N/D 캐러셀, 슬라이드·스케일·페이드 애니메이션
- [x] 0.7 telltale·속도·배터리 UI와 테마 호환

### 선택 (1.0 전 polish)

- [ ] AP 상태별 아이콘 variant (Disabled / Available / Active* / Fault)
- [ ] 방향지시등 화살표 아이콘 (현재 `<`/`>` 텍스트)
- [ ] placeholder 아이콘 → 최종 아트 교체
- [ ] 후측방(L/R)·핸들잡기 아이콘 배치
- [ ] 테마 설정 파일 persist (stretch)

## Theme Tokens

```cpp
struct ClusterTheme {
    uint32_t bg, textMain, textDim, gearActive, gearDim, batEmpty, batFull;
};
```

- Semantic warning colour (red/amber/green/blue), 속도제한 표지는 테마와 무관하게 고정
- VehicleState / Builder / CAN layer — **테마 무관**

## 설계 원칙

- LVGL widgets only — theme 적용
- `#ifdef` 없이 theme pointer 주입
- Auto theme (ambient sensor) — 비범위

## 비범위

- MIPI display driver
- TWAI / X179 wiring
- Touch input
- Door, brake, navigation CAN (→ 1.0)

## 의존

- [milestone-v0.7.md](./milestone-v0.7.md) 완료

## 다음

→ [milestone-v1.0.md](./milestone-v1.0.md) — ESP32 실기 + X179 CAN 실연동
