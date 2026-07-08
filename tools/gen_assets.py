#!/usr/bin/env python3
"""
gen_assets.py — regenerate UI assets (fonts + telltale icons) into src/ui/generated/.

Fonts:  Pretendard (assets/fonts/*.otf) -> LVGL C fonts via `lv_font_conv` (npm).
Icons:  assets/icons/*.png              -> LVGL C images via LVGL's LVGLImage.py.

Prereqs (run once):
    npm  i -g lv_font_conv          # or use npx (this script uses npx --yes)
    pip  install pypng lz4

The generated *.c files are COMMITTED to the repo (like src/can/generated), so a
normal build does NOT need Node/pip. Only re-run this when fonts or icons change.

Usage:
    python tools/gen_assets.py            # fonts + icons
    python tools/gen_assets.py --icons    # icons only
    python tools/gen_assets.py --fonts    # fonts only
"""
import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FONT_DIR = ROOT / "assets" / "fonts"
ICON_DIR = ROOT / "assets" / "icons"
OUT_DIR  = ROOT / "src" / "ui" / "generated"
LVGL_IMG = ROOT / "third_party" / "lvgl" / "scripts" / "LVGLImage.py"

# Latin + punctuation covers digits, gear letters, AP text, units.
LATIN_RANGE = "0x20-0x7F"

# Korean glyphs the cluster may display (telltale names, common terms).
# Add words here as the UI grows, then re-run. Deduped automatically.
KOREAN = (
    "주정차브레이크경고등안전벨트미착용도어트렁크프렁크열림"
    "후측방충돌차선이탈전방핸들오토파일럿설정속도제한"
    "하이빔로우빔자동주간주행등견인트레일러모드차량홀드"
    "회생제동전력출력제한타이어공기압점검안개방향지시등"
    "기어주차중립후진준비경고오류없음켜짐꺼짐최대고"
)

# (out_name, otf_file, size, extra_symbols)
FONTS = [
    ("pretendard_20",       "Pretendard-Regular.otf", 20,  KOREAN),  # range/SOC unit, E/F
    ("pretendard_24",       "Pretendard-Regular.otf", 24,  KOREAN),  # speed unit KM/H·MPH (20 * 1.2)
    ("pretendard_28",       "Pretendard-Regular.otf", 28,  KOREAN),  # gear (dim, non-current)
    ("pretendard_36",       "Pretendard-Regular.otf", 36,  KOREAN),  # SOC number (28 * 1.3)
    ("pretendard_62",       "Pretendard-Regular.otf", 62,  ""),      # range number (48 * 1.3)
    ("pretendard_bold_29",  "Pretendard-Bold.otf",    29,  KOREAN),  # "최대" (24 * 1.2, needs Korean)
    ("pretendard_bold_47",  "Pretendard-Bold.otf",    47,  ""),      # speed-limit (2-digit) / AP-max number
    ("pretendard_bold_30",  "Pretendard-Bold.otf",    30,  ""),      # speed-limit (3-digit), sized to fit the sign
    ("pretendard_bold_48",  "Pretendard-Bold.otf",    48,  ""),      # gear (current)
    ("pretendard_bold_114", "Pretendard-Bold.otf",    114, ""),      # main speed number (76 * 1.5)
]


def run(cmd):
    print("  $", " ".join(str(c) for c in cmd))
    subprocess.run(cmd, check=True)


def gen_fonts():
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    npx = "npx.cmd" if sys.platform == "win32" else "npx"
    for name, otf, size, symbols in FONTS:
        src = FONT_DIR / otf
        if not src.exists():
            sys.exit(f"missing font: {src}")
        out = OUT_DIR / f"{name}.c"
        cmd = [npx, "--yes", "lv_font_conv",
               "--font", str(src),
               "--size", str(size),
               "--bpp", "4",
               "--format", "lvgl",
               "--no-compress",
               "--lv-include", "lvgl.h",
               "--range", LATIN_RANGE,
               "-o", str(out)]
        # Pass Korean as ASCII hex codepoints via --range (NOT --symbols):
        # raw UTF-8 text gets corrupted through npx.cmd/cmd.exe on Windows.
        uniq = list(dict.fromkeys(symbols))
        if uniq:
            cmd += ["--range", ",".join(f"0x{ord(c):04X}" for c in uniq)]
        run(cmd)
        print(f"  [font] {out.relative_to(ROOT)}  (size {size})")


def gen_icons():
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    pngs = sorted(ICON_DIR.glob("*.png"))
    if not pngs:
        sys.exit(f"no PNGs in {ICON_DIR}")
    # Clear stale generated icon C so renamed icons don't linger in the build.
    for c in OUT_DIR.glob("telltale_*.c"):
        c.unlink()
    # A8 = alpha-only silhouettes; tinted at runtime via LVGL recolor.
    # variable name = file stem.
    run([sys.executable, str(LVGL_IMG),
         "--ofmt", "C", "--cf", "A8",
         "-o", str(OUT_DIR), str(ICON_DIR)])
    # Normalize the include to "lvgl.h" (matches the lvgl root on the include path;
    # the default emitted "lvgl/lvgl.h" needs the parent dir instead).
    for stem, *_ in [(p.stem,) for p in pngs]:
        c = OUT_DIR / f"{stem}.c"
        if c.exists():
            c.write_text(c.read_text(encoding="utf-8").replace(
                '#include "lvgl/lvgl.h"', '#include "lvgl.h"'), encoding="utf-8")
    print(f"  [icons] {len(pngs)} images -> {OUT_DIR.relative_to(ROOT)}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--fonts", action="store_true")
    ap.add_argument("--icons", action="store_true")
    args = ap.parse_args()
    do_all = not (args.fonts or args.icons)
    if args.fonts or do_all:
        gen_fonts()
    if args.icons or do_all:
        gen_icons()
    print("Asset codegen complete.")


if __name__ == "__main__":
    main()
