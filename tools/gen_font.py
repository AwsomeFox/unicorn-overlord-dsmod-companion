#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Generate a crisp anti-aliased MFNT + PNG font atlas for the Unicorn Overlord companion.

Uses Inter (SIL Open Font License 1.1) rendered with Pillow.
Run with a local Inter variable TTF (or any TTF):

    python3 tools/gen_font.py /path/to/Inter[opsz,wght].ttf

The generated packages/UnicornOverlord/dualscreen/font.mfnt and font.png are
committed directly so CI and offline builds need no font download.
"""

from __future__ import annotations

import math
import pathlib
import struct
import sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = pathlib.Path(__file__).resolve().parents[1]
OUT = ROOT / "packages" / "UnicornOverlord" / "dualscreen"


def load_font(ttf_path: str, size: int, weight: int = 600) -> ImageFont.FreeTypeFont:
    f = ImageFont.truetype(ttf_path, size)
    try:
        axes = f.get_variation_axes()
        vals = []
        for ax in axes:
            name = ax.get("name", b"").decode("ascii", "ignore").lower()
            if "weight" in name or ax.get("tag") == b"wght":
                vals.append(weight)
            elif "optical" in name or ax.get("tag") == b"opsz":
                vals.append(min(max(size, ax["minimum"]), ax["maximum"]))
            else:
                vals.append(ax["default"])
        if vals:
            f.set_variation_by_axes(vals)
    except Exception:
        pass
    return f


def build_font_atlas(ttf_path: str, cap: int = 60, weight: int = 600) -> None:
    """Build MFNT metrics + RGBA PNG atlas (white fill, alpha = anti-aliased coverage).

    Eden Duo / Peanuts Native scales MFNT glyphs to `text_scale * 5` px cap height
    using nearest sampling, so `cap = 60` gives exact integer ratios at:
      - text_scale=4  -> 20 px (1/3)
      - text_scale=5  -> 25 px
      - text_scale=6  -> 30 px (1/2)
      - text_scale=12 -> 60 px (1/1)
    A light 0.5px blur softens downscaled edges cleanly without making letters fuzzy.
    """
    size = 16
    while load_font(ttf_path, size, weight).getbbox("H", anchor="ls")[1] > -cap:
        size += 1
    f = load_font(ttf_path, size, weight)

    cols, cw, ch = 16, 112, 112
    baseline_y = 84
    pad_x = 12
    first, last = 0x20, 0xFF
    rows = math.ceil((last - first + 1) / cols)
    atlas = Image.new("L", (cols * cw, rows * ch + 2), 0)

    # Record 0 is .notdef; records 1..N map codepoints 0x20..0xFF
    space_adv = max(16, round(f.getlength(" ")))
    recs: list[tuple[int, int, int, int, int, int, int]] = [
        (0, rows * ch + 1, 1, 1, 0, 0, space_adv)
    ]

    for i, cp in enumerate(range(first, last + 1)):
        ch_str = chr(cp)
        adv = max(1, round(f.getlength(ch_str)))
        gx, gy = (i % cols) * cw, (i // cols) * ch
        if ch_str.isspace() or 0x7F <= cp < 0xA1 or cp == 0xAD:
            recs.append((0, rows * ch + 1, 1, 1, 0, 0, adv))
            continue

        cell = Image.new("L", (cw, ch), 0)
        ImageDraw.Draw(cell).text((pad_x, baseline_y), ch_str, 255, f, anchor="ls")
        cell = cell.filter(ImageFilter.GaussianBlur(0.55)).point(lambda v: 0 if v < 12 else v)
        bbox = cell.getbbox()
        if not bbox:
            recs.append((0, rows * ch + 1, 1, 1, 0, 0, adv))
            continue
        x0, y0, x1, y1 = bbox
        atlas.paste(cell, (gx, gy))
        recs.append((
            gx + x0,
            gy + y0,
            x1 - x0,
            y1 - y0,
            x0 - pad_x,
            baseline_y - y0,
            adv,
        ))

    OUT.mkdir(parents=True, exist_ok=True)
    rgba = Image.new("RGBA", atlas.size, (255, 255, 255, 0))
    rgba.putalpha(atlas)
    png_path = OUT / "font.png"
    rgba.save(png_path, optimize=True)

    head = bytearray(0x60)
    head[0:4] = b"MFNT"
    struct.pack_into("<II", head, 0x1C, cap, len(recs))
    struct.pack_into("<I", head, 0x28, 0x60)
    mfnt_path = OUT / "font.mfnt"
    mfnt_path.write_bytes(bytes(head) + b"".join(struct.pack("<HHHHhhH", *r) for r in recs))
    print(f"Wrote {mfnt_path} ({mfnt_path.stat().st_size} bytes, {len(recs)-1} glyphs, cap={cap}px)")
    print(f"Wrote {png_path} ({png_path.stat().st_size} bytes, {atlas.size[0]}x{atlas.size[1]})")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        raise SystemExit(f"Usage: {sys.argv[0]} /path/to/Inter[opsz,wght].ttf")
    build_font_atlas(sys.argv[1])
