#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Generate original map pin icons for the Unicorn Overlord companion.

All artwork is drawn procedurally with Pillow; zero game assets are used.
The Overworld / Battle map backdrop itself is decoded live at runtime from the
player's own romfs:/Unicorn.CPK (GUI/Minimap_BG.ftx) via native/uo_cpk.h.

Outputs into packages/UnicornOverlord/dualscreen/:
  - pin_player.png     (Gold player beacon)
  - pin_rapport.png    (Emerald ready-rapport pin)
  - pin_ally.png       (Royal blue ally squad shield)
  - pin_enemy.png      (Crimson enemy squad diamond)
"""

from __future__ import annotations

import pathlib
from PIL import Image, ImageDraw

ROOT = pathlib.Path(__file__).resolve().parents[1]
OUT = ROOT / "packages" / "UnicornOverlord" / "dualscreen"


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
    draw_pin_player()
    draw_pin_rapport()
    draw_pin_ally()
    draw_pin_enemy()
    for name in ("pin_player.png", "pin_rapport.png", "pin_ally.png", "pin_enemy.png"):
        p = OUT / name
        print(f"Wrote {p} ({p.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
