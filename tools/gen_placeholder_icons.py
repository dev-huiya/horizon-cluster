#!/usr/bin/env python3
"""
gen_placeholder_icons.py — generate placeholder telltale icons (PNG) into assets/icons/.

Icons are SINGLE-COLOR SILHOUETTES (white shape on transparent, label punched out
as transparent). They are converted to A8 (alpha-only) by tools/gen_assets.py and
tinted at runtime with LVGL recolor — so color/severity is chosen in code, not baked
into the image. Replace each PNG with real single-color artwork later (same filename
= same C symbol), keeping a transparent background.

Shape differences (e.g. low vs high beam) still need distinct icons; color does not.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageChops

ROOT = Path(__file__).resolve().parent.parent
OUT  = ROOT / "assets" / "icons"
FONT = ROOT / "assets" / "fonts" / "Pretendard-Bold.otf"
SIZE = 44  # px, square RGBA (~5.3mm on the 212ppi panel; comfortable at ~70cm)

# (filename stem, short label). Color is applied at runtime via LVGL recolor.
ICONS = [
    # beam group — distinct shapes, one shown at a time (shared slot)
    ("telltale_beam_low",          "LO"),
    ("telltale_beam_high",         "HI"),
    ("telltale_beam_auto",         "AHB"),
    ("telltale_beam_auto_standby", "AHS"),
    # left col1 (status)
    ("telltale_position_lamp",     "PRK"),
    ("telltale_vehicle_hold",      "HOLD"),
    ("telltale_regen_limited",     "REGN"),
    ("telltale_power_limited",     "PWR"),
    # left col2 (warning)
    ("telltale_brake",             "BRK"),
    ("telltale_abs",               "ABS"),
    ("telltale_esc",               "ESC"),
    ("telltale_park",              "P!"),
    ("telltale_tpms",              "TPMS"),
    # center-bottom safety
    ("telltale_seatbelt",          "BELT"),
    ("telltale_door_open",         "DOOR"),
    ("telltale_fcw",               "FCW"),
    ("telltale_lane_departure",    "LDW"),
    ("telltale_traction_off",      "TC"),
    # deferred / separate location
    ("telltale_blind_spot_l",      "BSL"),
    ("telltale_blind_spot_r",      "BSR"),
    ("telltale_hands_on",          "HAND"),
    # turn-signal / hazard arrows (drawn as triangles, no label)
    ("telltale_turn_left",         ""),
    ("telltale_turn_right",        ""),
]


def load_font(px):
    try:
        return ImageFont.truetype(str(FONT), px)
    except Exception:
        return ImageFont.load_default()


def fit_font(draw, label):
    px = 20
    while px > 8:
        f = load_font(px)
        l, t, r, b = draw.textbbox((0, 0), label, font=f)
        if (r - l) <= SIZE - 8 and (b - t) <= SIZE - 8:
            return f
        px -= 1
    return load_font(8)


def draw_icon(stem, label):
    # Turn-signal / hazard arrows: filled triangle silhouette (no label).
    if stem.endswith("turn_left") or stem.endswith("turn_right"):
        img = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        m = 8
        if stem.endswith("turn_right"):
            pts = [(m, m), (m, SIZE - m), (SIZE - m, SIZE // 2)]
        else:
            pts = [(SIZE - m, m), (SIZE - m, SIZE - m), (m, SIZE // 2)]
        d.polygon(pts, fill=(255, 255, 255, 255))
        out = OUT / f"{stem}.png"
        img.save(out)
        return out

    # Opaque white rounded tile...
    tile = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    d = ImageDraw.Draw(tile)
    d.rounded_rectangle([2, 2, SIZE - 3, SIZE - 3], radius=10, fill=(255, 255, 255, 255))
    # ...with the label punched out as transparent (alpha holes).
    mask = Image.new("L", (SIZE, SIZE), 0)
    dm = ImageDraw.Draw(mask)
    font = fit_font(dm, label)
    l, t, r, b = dm.textbbox((0, 0), label, font=font)
    x = (SIZE - (r - l)) / 2 - l
    y = (SIZE - (b - t)) / 2 - t
    dm.text((x, y), label, font=font, fill=255)
    rr, gg, bb, aa = tile.split()
    aa = ImageChops.subtract(aa, mask)  # where label mask=255 → alpha 0 (hole)
    out = OUT / f"{stem}.png"
    Image.merge("RGBA", (rr, gg, bb, aa)).save(out)
    return out


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    # Clear stale placeholder PNGs so renamed icons don't linger.
    for p in OUT.glob("telltale_*.png"):
        p.unlink()
    for stem, label in ICONS:
        draw_icon(stem, label)
    print(f"{len(ICONS)} placeholder silhouettes written to {OUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
