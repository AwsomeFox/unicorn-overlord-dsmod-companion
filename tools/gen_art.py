#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Generate original tactical map backgrounds and map pin icons for Unicorn Overlord companion.

All artwork is drawn procedurally with Pillow; zero game assets are used.
Outputs into packages/UnicornOverlord/dualscreen/:
  - map_overworld.png  (Fevrith tactical world chart calibrated to X[-40000..26000], Y[-24000..16000])
  - map_battle.png     (Stage battle tactical command grid)
  - pin_player.png     (Gold player beacon)
  - pin_rapport.png    (Emerald ready-rapport pin)
  - pin_ally.png       (Royal blue ally squad shield)
  - pin_enemy.png      (Crimson enemy squad diamond)
"""

from __future__ import annotations

import math
import pathlib
from PIL import Image, ImageDraw, ImageFilter

ROOT = pathlib.Path(__file__).resolve().parents[1]
OUT = ROOT / "packages" / "UnicornOverlord" / "dualscreen"

# Overworld coordinate bounds (with map_y = -world_y so North is UP)
OW_X0, OW_X1 = -40000.0, 26000.0
OW_Y0, OW_Y1 = -24000.0, 16000.0


def wx(x: float, w: int) -> float:
    return (x - OW_X0) / (OW_X1 - OW_X0) * w


def wy(y: float, h: int) -> float:
    # Larger map_y = top of image (y=0)
    return (OW_Y1 - y) / (OW_Y1 - OW_Y0) * h


def draw_overworld_map(w: int = 1320, h: int = 800) -> None:
    """Stylized tactical parchment-navy world chart of Fevrith's 5 regions."""
    img = Image.new("RGBA", (w, h), (10, 19, 36, 255))
    d = ImageDraw.Draw(img, "RGBA")

    # Subtle ocean depth gradient
    for y in range(h):
        t = y / max(1, h - 1)
        r = int(9 + 6 * math.sin(t * math.pi))
        g = int(18 + 10 * math.sin(t * math.pi))
        b = int(34 + 14 * math.sin(t * math.pi))
        d.line([(0, y), (w, y)], fill=(r, g, b, 255))

    # Stylized continent/region silhouettes calibrated to real verified region clusters
    # (Bastorias North, Albion West Island, Cornia Central, Elheim SW, Drakenhold SE)
    regions = [
        # (name, fill_rgba, border_rgba, world_polygon[(x, map_y), ...])
        ("Bastorias", (44, 62, 86, 210), (140, 185, 225, 190), [
            (-21000, 14500), (-8000, 15000), (8000, 13500), (14000, 8500),
            (9000, 3500), (-3000, 3000), (-14000, 4200), (-20500, 8200),
        ]),
        ("Albion", (62, 66, 84, 215), (218, 196, 130, 195), [
            (-38200, 7500), (-27000, 9200), (-20000, 5000), (-18800, -1500),
            (-25000, -5200), (-35500, -3000), (-39000, 2000),
        ]),
        ("Cornia", (34, 58, 54, 225), (120, 195, 140, 200), [
            (-16500, 2200), (-4000, 2600), (11000, 1200), (17500, -4500),
            (11000, -10000), (-1000, -11000), (-12500, -9500), (-17500, -3500),
        ]),
        ("Elheim", (28, 62, 60, 220), (88, 210, 170, 195), [
            (-30500, -6500), (-18000, -5500), (-11000, -10000), (-9500, -19500),
            (-18500, -22500), (-29500, -19500), (-32000, -12500),
        ]),
        ("Drakenhold", (68, 42, 46, 220), (225, 140, 110, 195), [
            (-2500, -10500), (11500, -9000), (23000, -7000), (24200, -15500),
            (16500, -22000), (2000, -21500), (-4500, -15500),
        ]),
    ]

    land_layer = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    ld = ImageDraw.Draw(land_layer, "RGBA")
    for _, fill, border, poly in regions:
        pts = [(wx(x, w), wy(y, h)) for x, y in poly]
        # Soft outer coastal glow
        ld.polygon(pts, fill=fill)
        ld.line(pts + [pts[0]], fill=border, width=3)

    glow = land_layer.filter(ImageFilter.GaussianBlur(8))
    img = Image.alpha_composite(img, glow)
    img = Image.alpha_composite(img, land_layer)
    d = ImageDraw.Draw(img, "RGBA")

    # Crisp tactical grid every 10,000 world units
    for gx in range(-40000, 26001, 5000):
        px = wx(gx, w)
        major = (gx % 10000 == 0)
        d.line([(px, 0), (px, h)], fill=(120, 155, 205, 42 if major else 18), width=2 if major else 1)
    for gy in range(-24000, 16001, 5000):
        py = wy(gy, h)
        major = (gy % 10000 == 0)
        d.line([(0, py), (w, py)], fill=(120, 155, 205, 42 if major else 18), width=2 if major else 1)

    # Compass rose (top-right corner)
    cx, cy, r = w - 68, 68, 36
    d.ellipse((cx - r, cy - r, cx + r, cy + r), outline=(232, 192, 104, 150), width=2)
    d.polygon([(cx, cy - r + 4), (cx - 8, cy), (cx + 8, cy)], fill=(232, 192, 104, 210))
    d.polygon([(cx, cy + r - 4), (cx - 6, cy), (cx + 6, cy)], fill=(140, 160, 195, 130))
    d.line([(cx - r + 6, cy), (cx + r - 6, cy)], fill=(140, 160, 195, 130), width=2)

    img.convert("RGB").save(OUT / "map_overworld.png", optimize=True)


def draw_battle_map(size: int = 1024) -> None:
    """Crisp dark tactical command-table radar grid for Stage Battles."""
    img = Image.new("RGB", (size, size), (12, 17, 32))
    d = ImageDraw.Draw(img, "RGBA")

    # Subtle radial vignette
    cx, cy = size // 2, size // 2
    for ring_r in (128, 256, 384, 480):
        d.ellipse((cx - ring_r, cy - ring_r, cx + ring_r, cy + ring_r),
                  outline=(90, 135, 200, 42), width=2)

    # Grid lines
    step = 64
    for p in range(0, size + 1, step):
        major = (p % 256 == 0)
        col = (120, 165, 225, 58 if major else 24)
        d.line([(p, 0), (p, size)], fill=col, width=2 if major else 1)
        d.line([(0, p), (size, p)], fill=col, width=2 if major else 1)

    # Center crosshair
    d.line([(cx - 18, cy), (cx + 18, cy)], fill=(232, 192, 104, 120), width=2)
    d.line([(cx, cy - 18), (cx, cy + 18)], fill=(232, 192, 104, 120), width=2)
    img.save(OUT / "map_battle.png", optimize=True)


def draw_pin_player(s: int = 64) -> None:
    """Glowing gold diamond/crown beacon for the live player position."""
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img, "RGBA")
    c = s // 2
    d.ellipse((4, 4, s - 4, s - 4), fill=(232, 192, 104, 75))
    d.ellipse((11, 11, s - 11, s - 11), fill=(255, 214, 102, 255), outline=(14, 20, 38, 255), width=4)
    d.polygon([(c, 16), (c + 11, c + 8), (c, c + 3), (c - 11, c + 8)], fill=(18, 26, 48, 255))
    img.save(OUT / "pin_player.png", optimize=True)


def draw_pin_rapport(s: int = 48) -> None:
    """Emerald heart-badge pin for ready Rapport conversations."""
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img, "RGBA")
    d.ellipse((3, 3, s - 3, s - 3), fill=(92, 224, 148, 95))
    d.ellipse((7, 7, s - 7, s - 7), fill=(62, 214, 130, 255), outline=(12, 24, 34, 255), width=3)
    # Crisp white heart inside
    d.ellipse((14, 15, 25, 26), fill=(255, 255, 255, 255))
    d.ellipse((23, 15, 34, 26), fill=(255, 255, 255, 255))
    d.polygon([(15, 22), (33, 22), (24, 35)], fill=(255, 255, 255, 255))
    img.save(OUT / "pin_rapport.png", optimize=True)


def draw_pin_ally(s: int = 48) -> None:
    """Royal blue & gold shield pin for live deployed Ally squads."""
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img, "RGBA")
    pts = [(24, 5), (41, 11), (39, 28), (24, 43), (9, 28), (7, 11)]
    d.polygon(pts, fill=(58, 165, 255, 255), outline=(238, 205, 112, 255))
    d.line(pts + [pts[0]], fill=(242, 212, 128, 255), width=3)
    d.ellipse((18, 17, 30, 29), fill=(245, 250, 255, 240))
    img.save(OUT / "pin_ally.png", optimize=True)


def draw_pin_enemy(s: int = 48) -> None:
    """Crimson tactical diamond for live deployed Enemy squads."""
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img, "RGBA")
    pts = [(24, 5), (43, 24), (24, 43), (5, 24)]
    d.polygon(pts, fill=(235, 68, 78, 255))
    d.line(pts + [pts[0]], fill=(255, 218, 218, 255), width=3)
    d.ellipse((19, 19, 29, 29), fill=(34, 10, 14, 230))
    img.save(OUT / "pin_enemy.png", optimize=True)


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    draw_overworld_map()
    draw_battle_map()
    draw_pin_player()
    draw_pin_rapport()
    draw_pin_ally()
    draw_pin_enemy()
    for name in ("map_overworld.png", "map_battle.png", "pin_player.png",
                 "pin_rapport.png", "pin_ally.png", "pin_enemy.png"):
        p = OUT / name
        print(f"Wrote {p} ({p.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
