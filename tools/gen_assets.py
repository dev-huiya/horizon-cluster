#!/usr/bin/env python3
"""
gen_assets.py — regenerate UI assets (fonts + telltale icons) into src/ui/generated/.

Fonts:  Pretendard (assets/fonts/*.otf) -> LVGL C fonts via `lv_font_conv` (npm).
Icons:  assets/icons/*.png              -> LVGL C images via LVGL's LVGLImage.py.

Prereqs (run once):
    npm  i -g lv_font_conv          # or use npx (this script uses npx --yes)
    pip  install pypng lz4 pillow   # pillow: icon upscaling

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
import tempfile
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
#
# 2026-07 rescale: the physical display reads much smaller than expected, so every
# glyph grew 1.3x. The main speed number is the ONE exception at 1.2x — at 1.3x its
# 3-digit fixed-width group (0.660 em per digit) grows to 293px and squeezes the AP
# block and the speed-limit sign out of the centre tier.
FONTS = [
    ("pretendard_26",       "Pretendard-Regular.otf", 26,  KOREAN),  # small: units, E/F, kW, %   (20 * 1.3)
    ("pretendard_31",       "Pretendard-Regular.otf", 31,  KOREAN),  # speed unit KM/H·MPH        (24 * 1.3)
    ("pretendard_36",       "Pretendard-Regular.otf", 36,  KOREAN),  # gear (dim, non-current)    (28 * 1.3)
    ("pretendard_47",       "Pretendard-Regular.otf", 47,  KOREAN),  # SOC number, motor kW       (36 * 1.3)
    ("pretendard_81",       "Pretendard-Regular.otf", 81,  ""),      # range number               (62 * 1.3)
    ("pretendard_bold_38",  "Pretendard-Bold.otf",    38,  KOREAN),  # "최대" (needs Korean)       (29 * 1.3)
    ("pretendard_bold_48",  "Pretendard-Bold.otf",    48,  ""),      # speed-limit (3-digit)      (37 * 1.3)
    ("pretendard_bold_61",  "Pretendard-Bold.otf",    61,  ""),      # speed-limit (2-digit) / AP (47 * 1.3)
    ("pretendard_bold_62",  "Pretendard-Bold.otf",    62,  ""),      # gear (current)             (48 * 1.3)
    ("pretendard_bold_137", "Pretendard-Bold.otf",    137, ""),      # main speed number         (114 * 1.2)
]

# Telltale icons are drawn 1:1 (no runtime transform) so they must be generated at
# their on-screen size. The left grid went 2x5 -> 2x4 to make room for bigger icons.
# Real 58x58 source art is coming later; until then the 44x44 PNGs are resampled up.
# A source that is already >= this size is used as-is (no upscale, no downscale).
ICON_SIZE = 58

# The turn arrows are not square and are used at their native size (padding was
# stripped from the source PNGs), so they are excluded from the upscale.
ICON_NO_SCALE = ("telltale_turn_left", "telltale_turn_right")


def run(cmd):
    print("  $", " ".join(str(c) for c in cmd))
    subprocess.run(cmd, check=True)


def gen_fonts():
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    # Drop fonts from a previous size set — a stale pretendard_*.c still compiles and
    # silently bloats the binary (and on ESP32 that is flash you cannot spare).
    keep = {f"{name}.c" for name, *_ in FONTS}
    for c in OUT_DIR.glob("pretendard_*.c"):
        if c.name not in keep:
            c.unlink()
            print(f"  [stale] removed {c.name}")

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


def stage_icons(dest):
    """Copy assets/icons into `dest`, upscaling the square telltales to ICON_SIZE.

    assets/icons keeps the original artwork untouched; the resize happens on the way
    into the codegen. Sources already at ICON_SIZE (the real art, once it lands) pass
    through byte-for-byte.
    """
    from PIL import Image

    pngs = sorted(ICON_DIR.glob("*.png"))
    if not pngs:
        sys.exit(f"no PNGs in {ICON_DIR}")

    scaled = 0
    for p in pngs:
        img = Image.open(p)
        if p.stem in ICON_NO_SCALE or img.width >= ICON_SIZE:
            img.save(dest / p.name)
            continue
        img.resize((ICON_SIZE, ICON_SIZE), Image.LANCZOS).save(dest / p.name)
        scaled += 1

    if scaled:
        print(f"  [icons] upscaled {scaled} icon(s) to {ICON_SIZE}x{ICON_SIZE} (Lanczos)")
    return pngs


def gen_icons():
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    # Clear stale generated icon C so renamed icons don't linger in the build.
    for c in OUT_DIR.glob("telltale_*.c"):
        c.unlink()

    with tempfile.TemporaryDirectory() as tmp:
        staged = Path(tmp)
        pngs = stage_icons(staged)
        # A8 = alpha-only silhouettes; tinted at runtime via LVGL recolor.
        # variable name = file stem.
        run([sys.executable, str(LVGL_IMG),
             "--ofmt", "C", "--cf", "A8",
             "-o", str(OUT_DIR), str(staged)])

    # Normalize the include to "lvgl.h" (matches the lvgl root on the include path;
    # the default emitted "lvgl/lvgl.h" needs the parent dir instead).
    for p in pngs:
        c = OUT_DIR / f"{p.stem}.c"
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
