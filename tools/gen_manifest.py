#!/usr/bin/env python3
"""Generate the Unicorn Overlord (010069401ADB8000, Western v1.05) companion package."""

from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PKG = ROOT / "packages" / "UnicornOverlord"
DS = PKG / "dualscreen"

TITLE_ID = "010069401ADB8000"
BUILD_FULL = "C841FFE2717FF03A13990480C51DA73F091C04FA000000000000000000000000"
BUILD_SHORT = "C841FFE2717FF03A"

# Palette — Royal Cornia Navy & Antique Gold (high contrast for AYN Thor bottom OLED)
BG_MAIN    = "#FF0B101D"
BG_HEADER  = "#FF10182B"
BG_CARD    = "#FF141E36"
BG_CARD2   = "#FF1A2744"
BG_BTN     = "#FF1D2C4D"
BG_BTN_ACT = "#FF2E497C"
BG_TABBAR  = "#FF0E1526"
BG_SLOT    = "#FF18243E"
BG_EMPTY   = "#FF101728"

COL_GOLD   = "#FFE8C068"
COL_GOLD_D = "#FF8A6F36"
COL_TEXT   = "#FFF2F6FC"
COL_MUTED  = "#FF9EB0CC"
COL_BLUE   = "#FF58B8FF"
COL_GREEN  = "#FF5CE094"
COL_RED    = "#FFFF6B6B"
COL_AMBER  = "#FFFFB84D"
COL_BORDER = "#FF2A3B5E"
COL_NONE   = "#00000000"


def rect(x, y, w, h, bg=BG_CARD, color=COL_BORDER, frame=2, **kw):
    d = {"type": "rect", "rect": [x, y, w, h], "bg": bg, "color": color, "frame": frame}
    d.update(kw)
    return d


def label(x, y, w, h, text="", bind_text=None, scale=3, color=COL_TEXT, align="left", **kw):
    # Note: Eden Duo draws label align="center" and "right" anchored at rect[0], not rect[0]+w!
    ax = x
    if align == "center":
        ax = x + w // 2
    elif align == "right":
        ax = x + w
    d = {
        "type": "label",
        "rect": [ax, y, w, h],
        "text_scale": scale,
        "color": color,
        "align": align,
    }
    if bind_text is not None:
        d["bind_text"] = bind_text
    else:
        d["text"] = text
    d.update(kw)
    return d


def btn(x, y, w, h, text, on_tap, bg=BG_BTN, color=COL_TEXT, scale=3, border=2, align="center", **kw):
    d = {
        "type": "button",
        "rect": [x, y, w, h],
        "text": text,
        "on_tap": on_tap,
        "bg": bg,
        "color": color,
        "text_scale": scale,
        "border": border,
        "align": align,
    }
    d.update(kw)
    return d


def bar(x, y, w, h, bind, max_val=100, color=COL_GOLD, bg=BG_EMPTY, frame=2, **kw):
    d = {
        "type": "bar",
        "rect": [x, y, w, h],
        "bind": bind,
        "max": max_val,
        "color": color,
        "bg": bg,
        "frame": frame,
    }
    d.update(kw)
    return d


def header_widgets():
    """Shared top bar (y=0..112): War Funds, Honors, Renown, Shards, Spoiler Toggle, Settings."""
    return [
        rect(0, 0, 1240, 112, bg=BG_HEADER, color=COL_GOLD_D, frame=2),

        rect(16, 10, 236, 56, bg=BG_CARD, color=COL_GOLD_D, frame=1),
        label(26, 14, 100, 16, "WAR FUNDS", scale=2, color=COL_GOLD),
        label(26, 36, 218, 24, bind_text="hdr.gold", scale=3, color=COL_TEXT),

        rect(262, 10, 140, 56, bg=BG_CARD, color=COL_GOLD_D, frame=1),
        label(272, 14, 100, 16, "HONORS", scale=2, color=COL_GOLD),
        label(272, 36, 120, 24, bind_text="hdr.honors", scale=3, color=COL_TEXT),

        rect(412, 10, 206, 56, bg=BG_CARD, color=COL_GOLD_D, frame=1),
        label(422, 14, 100, 16, "RENOWN", scale=2, color=COL_GOLD),
        label(422, 36, 188, 24, bind_text="hdr.renown", scale=3, color=COL_TEXT),

        rect(628, 10, 128, 56, bg=BG_CARD, color=COL_GOLD_D, frame=1),
        label(638, 14, 100, 16, "SHARDS", scale=2, color=COL_BLUE),
        label(638, 36, 108, 24, bind_text="hdr.shards", scale=3, color=COL_TEXT),

        btn(768, 10, 276, 56, "", "toggle_spoilers", bg=BG_BTN, color=COL_GOLD, scale=3, border=2),
        label(776, 28, 260, 24, bind_text="hdr.spoiler_pill", scale=3, color=COL_GOLD, align="center"),

        btn(1056, 10, 168, 56, "SETTINGS", "open_settings", bg=BG_BTN, color=COL_TEXT, scale=3, border=2),

        label(20, 78, 1200, 26, bind_text="hdr.status", scale=3, color=COL_BLUE),
    ]


def nav_bar_widgets(active_page: str):
    """Shared bottom tab bar (y=986..1080): 6 big touch-first tabs."""
    tabs = [
        ("overview", "OVERVIEW", "go_overview"),
        ("squads",   "SQUADS",   "go_squads"),
        ("allies",   "ALLIES",   "go_allies"),
        ("rapport",  "RAPPORT",  "go_rapport"),
        ("quests",   "QUESTS",   "go_quests"),
        ("guide",    "GUIDE",    "go_guide"),
    ]
    w = [rect(0, 986, 1240, 94, bg=BG_TABBAR, color=COL_GOLD_D, frame=2)]
    tw = 196
    gap = 8
    x0 = 12
    for idx, (pid, title, act) in enumerate(tabs):
        x = x0 + idx * (tw + gap)
        is_act = (pid == active_page)
        w.append(btn(
            x, 998, tw, 70, title, act,
            bg=BG_BTN_ACT if is_act else BG_BTN,
            color=COL_GOLD if is_act else COL_TEXT,
            scale=3, border=3 if is_act else 1,
        ))
    return w


def build_waiting_page():
    return {
        "id": "waiting",
        "widgets": [
            rect(0, 0, 1240, 1080, bg=BG_MAIN, color=COL_NONE, frame=0),
            rect(110, 240, 1020, 480, bg=BG_CARD, color=COL_GOLD_D, frame=3),
            label(140, 290, 960, 56, "UNICORN OVERLORD", scale=7, color=COL_GOLD, align="center"),
            label(140, 380, 960, 36, "TACTICIAN COMPANION - V1.05", scale=4, color=COL_BLUE, align="center"),
            label(140, 466, 960, 36, "LOAD A SAVE FILE TO START LIVE TRACKING.", scale=3, color=COL_TEXT, align="center"),
            label(140, 518, 960, 32, "ALLIES - RAPPORT - SQUAD SYNERGY - QUESTS - VALOR", scale=3, color=COL_MUTED, align="center"),
            btn(450, 594, 340, 74, "OPEN SETTINGS", "open_settings", bg=BG_BTN, color=COL_GOLD, scale=3, border=2),
        ],
    }


def build_overview_page():
    w = header_widgets()
    # Mode / Battle Banner
    w += [
        rect(20, 126, 1200, 152, bg=BG_CARD, color=COL_BLUE, frame=2),
        label(42, 144, 1156, 34, bind_text="ov.mode_title", scale=4, color=COL_GOLD),
        label(42, 194, 1156, 28, bind_text="ov.mode_sub", scale=3, color=COL_TEXT),
        label(42, 236, 150, 26, "VALOR:", scale=3, color=COL_BLUE, need_bind="in_stage"),
        bar(196, 236, 480, 28, bind="valor", max_val=10, color=COL_BLUE, bg=BG_EMPTY, frame=2, need_bind="in_stage"),
        label(696, 238, 500, 24, "SPEND ON ROYAL ORDER / RESCUE", scale=2, color=COL_MUTED, need_bind="in_stage"),
    ]

    # Renown Rank Progress Card
    w += [
        rect(20, 292, 1200, 124, bg=BG_CARD, color=COL_GOLD_D, frame=2),
        label(42, 306, 1156, 26, "RENOWN AND PROMOTION PROGRESS", scale=3, color=COL_GOLD),
        bar(42, 342, 1156, 26, bind="ov.renown_pct", max_val=100, color=COL_GOLD, bg=BG_EMPTY, frame=2),
        label(42, 378, 1156, 28, bind_text="ov.renown_txt", scale=3, color=COL_TEXT),
    ]

    # Live Actionable Next Steps Card
    w += [
        rect(20, 430, 1200, 352, bg=BG_CARD, color=COL_BORDER, frame=2),
        label(42, 446, 1156, 32, "COMMANDER NEXT STEPS - LIVE", scale=4, color=COL_GREEN),

        rect(40, 496, 1160, 60, bg=BG_CARD2, color=COL_GREEN, frame=1),
        label(56, 516, 1128, 28, bind_text="ov.next0", scale=3, color=COL_GREEN),

        rect(40, 566, 1160, 60, bg=BG_CARD2, color=COL_GOLD_D, frame=1),
        label(56, 586, 1128, 28, bind_text="ov.next1", scale=3, color=COL_GOLD),

        rect(40, 636, 1160, 60, bg=BG_CARD2, color=COL_BLUE, frame=1),
        label(56, 656, 1128, 28, bind_text="ov.next2", scale=3, color=COL_TEXT),

        rect(40, 706, 1160, 60, bg=BG_CARD2, color=COL_BORDER, frame=1),
        label(56, 726, 1128, 28, bind_text="ov.next3", scale=3, color=COL_MUTED),
    ]

    # Quick Jump Action Cards (4 big touch buttons)
    w += [
        btn(20,  802, 288, 166, "SQUAD SYNERGY", "go_squads",  bg=BG_BTN, color=COL_GOLD,  scale=3, border=2),
        btn(324, 802, 288, 166, "RAPPORT STEPS", "go_rapport", bg=BG_BTN, color=COL_GREEN, scale=3, border=2),
        btn(628, 802, 288, 166, "ALLIES ROSTER", "go_allies",  bg=BG_BTN, color=COL_BLUE,  scale=3, border=2),
        btn(932, 802, 288, 166, "QUEST TRACKER", "go_quests",  bg=BG_BTN, color=COL_AMBER, scale=3, border=2),
    ]

    w += nav_bar_widgets("overview")
    return {"id": "overview", "widgets": w}


def build_squads_page():
    w = header_widgets()

    # Squad selector row 1..10 (y=124..178)
    for s in range(10):
        x = 20 + s * 120
        w.append(btn(x, 124, 114, 54, "", f"sq_sel_{s}", bg=BG_BTN, color=COL_TEXT, scale=3, border=2))
        w.append(rect(x, 124, 114, 54, bg=BG_BTN_ACT, color=COL_GOLD, frame=3, need_bind=f"sq.sel{s}"))
        w.append(label(x + 4, 141, 106, 26, bind_text=f"sq.tab{s}", scale=3, color=COL_TEXT, align="center"))

    # Squad Header + View Toggle
    w += [
        rect(20, 190, 916, 82, bg=BG_CARD, color=COL_GOLD_D, frame=2),
        label(38, 202, 880, 30, bind_text="sq.title", scale=3, color=COL_GOLD),
        label(38, 238, 880, 26, bind_text="sq.meta", scale=3, color=COL_TEXT),

        btn(950, 190, 270, 82, "COUNTERS", "sq_view_toggle", bg=BG_BTN_ACT, color=COL_AMBER, scale=3, border=2),
    ]

    # View 0: 2x3 Live Formation Grid + Live Advisor
    w.append(label(24, 284, 700, 24, "FRONT ROW - TAKES MELEE / PROTECTS BACK", scale=3, color=COL_BLUE, hide_bind="sq.view", hide_eq=1))
    for k in range(3):
        x = 20 + k * 404
        y = 314
        w += [
            rect(x, y, 392, 144, bg=BG_SLOT, color=COL_BLUE, frame=2, hide_bind="sq.view", hide_eq=1),
            label(x + 14, y + 16, 276, 30, bind_text=f"sq.slot{k}.name", scale=3, color=COL_GOLD, hide_bind="sq.view", hide_eq=1),
            label(x + 294, y + 16, 84, 26, bind_text=f"sq.slot{k}.role", scale=3, color=COL_GREEN, align="right", hide_bind="sq.view", hide_eq=1),
            label(x + 14, y + 58, 364, 26, bind_text=f"sq.slot{k}.cls", scale=3, color=COL_TEXT, hide_bind="sq.view", hide_eq=1),
            label(x + 14, y + 100, 364, 24, bind_text=f"sq.slot{k}.stat", scale=2, color=COL_MUTED, hide_bind="sq.view", hide_eq=1),
        ]

    w.append(label(24, 470, 760, 24, "BACK ROW - SUPPORT / MAGIC / RANGED", scale=3, color=COL_GOLD, hide_bind="sq.view", hide_eq=1))
    for k in range(3, 6):
        x = 20 + (k - 3) * 404
        y = 500
        w += [
            rect(x, y, 392, 144, bg=BG_SLOT, color=COL_GOLD_D, frame=2, hide_bind="sq.view", hide_eq=1),
            label(x + 14, y + 16, 276, 30, bind_text=f"sq.slot{k}.name", scale=3, color=COL_GOLD, hide_bind="sq.view", hide_eq=1),
            label(x + 294, y + 16, 84, 26, bind_text=f"sq.slot{k}.role", scale=3, color=COL_BLUE, align="right", hide_bind="sq.view", hide_eq=1),
            label(x + 14, y + 58, 364, 26, bind_text=f"sq.slot{k}.cls", scale=3, color=COL_TEXT, hide_bind="sq.view", hide_eq=1),
            label(x + 14, y + 100, 364, 24, bind_text=f"sq.slot{k}.stat", scale=2, color=COL_MUTED, hide_bind="sq.view", hide_eq=1),
        ]

    # Live Battle Arrangement Advisor Card
    w += [
        rect(20, 660, 1200, 312, bg=BG_CARD, color=COL_GREEN, frame=2, hide_bind="sq.view", hide_eq=1),
        label(40, 676, 1160, 28, "LIVE BATTLE ARRANGEMENT ADVISOR", scale=3, color=COL_GREEN, hide_bind="sq.view", hide_eq=1),
        label(40, 720, 1160, 52, bind_text="sq.adv0", scale=3, color=COL_TEXT, wrap_width=1160, max_lines=2, hide_bind="sq.view", hide_eq=1),
        label(40, 780, 1160, 52, bind_text="sq.adv1", scale=3, color=COL_TEXT, wrap_width=1160, max_lines=2, hide_bind="sq.view", hide_eq=1),
        label(40, 840, 1160, 52, bind_text="sq.adv2", scale=3, color=COL_TEXT, wrap_width=1160, max_lines=2, hide_bind="sq.view", hide_eq=1),
        label(40, 902, 1160, 52, bind_text="sq.adv3", scale=3, color=COL_AMBER, wrap_width=1160, max_lines=2, hide_bind="sq.view", hide_eq=1),
    ]

    # View 1: Class Counter Cheat Sheet
    counters = [
        ("CAVALRY - KNIGHT / PALADIN / HIGH LORD",  "2X VS INFANTRY - WEAK TO FLIERS 2X AND SOLDIERS", COL_GOLD),
        ("FLIERS - GRYPHON / WYVERN / ANGELS",      "2X VS CAVALRY + 50% EVADE - WEAK TO ARCHERS 2X", COL_BLUE),
        ("ARCHERS - HUNTER / ARBALIST / FEATHERBOW","2X VS FLIERS + TRUESTRIKE - WEAK TO ARMORED", COL_GREEN),
        ("MAGIC / BREAKER - WIZARD / WITCH / WARRIOR", "SHREDS ARMORED TANKS - WEAK TO RADIANT / SCOUTS", COL_AMBER),
        ("ARMORED - HOPLITE / FIGHTER / WEREBEAR",  "WALLS PHYSICAL AND ARCHERS - WEAK TO MAGIC", COL_TEXT),
        ("SCOUTS - THIEF / WEREFOX",                "HIGH EVADE FRONT + STEAL PP - WEAK TO TRUESTRIKE", COL_RED),
        ("HEALERS / SHAMANS - CLERIC / DRUID",      "PURIFY DEBUFFS AND HEAL - KEEP IN BACK ROW", COL_GREEN),
    ]
    w.append(rect(20, 282, 1200, 690, bg=BG_CARD, color=COL_AMBER, frame=2, hide_bind="sq.view", hide_eq=0))
    w.append(label(40, 298, 900, 32, "CLASS MATCHUP AND COUNTER MATRIX", scale=3, color=COL_AMBER, hide_bind="sq.view", hide_eq=0))
    w.append(btn(960, 292, 240, 50, "BACK TO GRID", "sq_view_grid", bg=BG_BTN_ACT, color=COL_GOLD, scale=3, border=2, hide_bind="sq.view", hide_eq=0))
    for i, (t, desc, col) in enumerate(counters):
        cy = 354 + i * 86
        w.append(rect(40, cy, 1160, 76, bg=BG_CARD2, color=COL_BORDER, frame=1, hide_bind="sq.view", hide_eq=0))
        w.append(label(56, cy + 12, 1128, 26, t, scale=3, color=col, hide_bind="sq.view", hide_eq=0))
        w.append(label(56, cy + 44, 1128, 24, desc, scale=2, color=COL_TEXT, hide_bind="sq.view", hide_eq=0))

    w += nav_bar_widgets("squads")
    return {"id": "squads", "widgets": w}


def build_allies_page():
    w = header_widgets()
    w += [
        btn(20,  124, 244, 54, "RECRUITED",   "ally_f0", bg=BG_BTN, color=COL_GREEN, scale=3, border=2),
        btn(276, 124, 200, 54, "BENCH",       "ally_f1", bg=BG_BTN, color=COL_BLUE,  scale=3, border=2),
        btn(488, 124, 268, 54, "PROMOTABLE",  "ally_f2", bg=BG_BTN, color=COL_GOLD,  scale=3, border=2),
        btn(768, 124, 452, 54, "UNRECRUITED GUIDE", "ally_f3", bg=BG_BTN, color=COL_AMBER, scale=3, border=2),

        label(24, 188, 860, 26, bind_text="ally.summary", scale=3, color=COL_GOLD),
        label(890, 188, 330, 26, bind_text="ally.page_txt", scale=3, color=COL_MUTED, align="right"),
    ]

    for r in range(8):
        y = 222 + r * 64
        w += [
            btn(20, y, 1200, 56, "", f"ally_sel_{r}", bg=BG_CARD, color=COL_BORDER, scale=3, border=1),
            label(36, y + 18, 760, 26, bind_text=f"ally.r{r}.l", scale=3, color=COL_TEXT),
            label(800, y + 18, 404, 26, bind_text=f"ally.r{r}.r", scale=3, color=COL_GOLD, align="right"),
        ]

    w += [
        rect(20, 744, 920, 228, bg=BG_CARD2, color=COL_GOLD_D, frame=2),
        label(40, 760, 880, 30, bind_text="ally.detail_title", scale=3, color=COL_GOLD),
        label(40, 804, 880, 152, bind_text="ally.detail_body", scale=3, color=COL_TEXT, wrap_width=880, max_lines=5),

        btn(956, 744, 264, 108, "PREV PAGE", "ally_prev", bg=BG_BTN, color=COL_TEXT, scale=3, border=2),
        btn(956, 864, 264, 108, "NEXT PAGE", "ally_next", bg=BG_BTN, color=COL_GOLD, scale=3, border=2),
    ]

    w += nav_bar_widgets("allies")
    return {"id": "allies", "widgets": w}


def build_rapport_page():
    w = header_widgets()
    w += [
        btn(20,  124, 390, 54, "READY CONVS",   "rap_f0", bg=BG_BTN_ACT, color=COL_GREEN, scale=3, border=2),
        btn(424, 124, 390, 54, "NEAR NEXT LV",  "rap_f1", bg=BG_BTN,     color=COL_GOLD,  scale=3, border=2),
        btn(828, 124, 392, 54, "ALL BONDS",     "rap_f2", bg=BG_BTN,     color=COL_BLUE,  scale=3, border=2),

        label(24, 188, 880, 26, bind_text="rap.summary", scale=3, color=COL_GOLD),
        label(910, 188, 310, 26, bind_text="rap.page_txt", scale=3, color=COL_MUTED, align="right"),
    ]

    for r in range(8):
        y = 222 + r * 68
        w += [
            rect(20, y, 1200, 60, bg=BG_CARD, color=COL_BORDER, frame=1),
            label(36, y + 20, 680, 26, bind_text=f"rap.r{r}.l", scale=3, color=COL_TEXT),
            label(720, y + 20, 484, 26, bind_text=f"rap.r{r}.r", scale=3, color=COL_GREEN, align="right"),
        ]

    w += [
        rect(20, 776, 820, 196, bg=BG_CARD2, color=COL_GREEN, frame=2),
        label(40, 792, 780, 26, "RELATIONSHIP NEXT-STEP GUIDE", scale=3, color=COL_GREEN),
        label(40, 830, 780, 130, bind_text="rap.tip", scale=3, color=COL_TEXT, wrap_width=780, max_lines=4),

        btn(856, 776, 176, 196, "PREV", "rap_prev", bg=BG_BTN, color=COL_TEXT, scale=3, border=2),
        btn(1044, 776, 176, 196, "NEXT", "rap_next", bg=BG_BTN, color=COL_GOLD, scale=3, border=2),
    ]

    w += nav_bar_widgets("rapport")
    return {"id": "rapport", "widgets": w}


def build_quests_page():
    w = header_widgets()
    w += [
        btn(20,  124, 286, 54, "ACTIVE",    "q_f0", bg=BG_BTN_ACT, color=COL_GREEN, scale=3, border=2),
        btn(320, 124, 286, 54, "COMPLETED", "q_f1", bg=BG_BTN,     color=COL_BLUE,  scale=3, border=2),
        btn(620, 124, 286, 54, "BY REGION", "q_f2", bg=BG_BTN,     color=COL_GOLD,  scale=3, border=2),
        btn(920, 124, 300, 54, "MISSABLES", "q_f3", bg=BG_BTN,     color=COL_AMBER, scale=3, border=2),

        rect(20, 188, 1200, 48, bg=BG_CARD2, color=COL_GOLD_D, frame=1),
        label(36, 202, 820, 26, bind_text="q.pinned", scale=3, color=COL_GOLD),
        label(864, 202, 340, 26, bind_text="q.page_txt", scale=3, color=COL_MUTED, align="right"),

        label(24, 246, 1192, 24, bind_text="q.summary", scale=3, color=COL_BLUE),
    ]

    for r in range(8):
        y = 278 + r * 72
        w += [
            rect(20, y, 1200, 64, bg=BG_CARD, color=COL_BORDER, frame=1),
            label(36, y + 22, 650, 26, bind_text=f"q.r{r}.l", scale=3, color=COL_TEXT),
            label(692, y + 22, 512, 26, bind_text=f"q.r{r}.r", scale=3, color=COL_AMBER, align="right"),
        ]

    w += [
        btn(20,  868, 590, 102, "PREV PAGE", "q_prev", bg=BG_BTN, color=COL_TEXT, scale=3, border=2),
        btn(630, 868, 590, 102, "NEXT PAGE", "q_next", bg=BG_BTN, color=COL_GOLD, scale=3, border=2),
    ]

    w += nav_bar_widgets("quests")
    return {"id": "quests", "widgets": w}


def build_guide_page():
    w = header_widgets()
    w += [
        btn(20,  124, 288, 56, "ECONOMY",    "g_t0", bg=BG_BTN, color=COL_GOLD,  scale=3, border=2),
        btn(322, 124, 288, 56, "COUNTERS",   "g_t1", bg=BG_BTN, color=COL_RED,   scale=3, border=2),
        btn(624, 124, 288, 56, "TACTICS",    "g_t2", bg=BG_BTN, color=COL_BLUE,  scale=3, border=2),
        btn(926, 124, 294, 56, "VALOR/TOWN", "g_t3", bg=BG_BTN, color=COL_GREEN, scale=3, border=2),

        rect(20, 194, 1200, 776, bg=BG_CARD, color=COL_GOLD_D, frame=2),
        label(42, 212, 1156, 36, bind_text="g.title", scale=4, color=COL_GOLD),
    ]

    for r in range(6):
        y = 268 + r * 114
        w += [
            rect(40, y, 1160, 102, bg=BG_CARD2, color=COL_BORDER, frame=1),
            label(58, y + 20, 1124, 68, bind_text=f"g.r{r}", scale=3, color=COL_TEXT, wrap_width=1124, max_lines=3),
        ]

    w += nav_bar_widgets("guide")
    return {"id": "guide", "widgets": w}


def build_manifest():
    actions = {
        "open_settings":   {"kind": "page", "page": "@settings", "transition": "fade", "duration_ms": 150},
        "toggle_spoilers": {"kind": "flag", "flag": "hide_spoilers"},

        "go_overview": {"kind": "page", "page": "overview", "transition": "fade", "duration_ms": 120},
        "go_squads":   {"kind": "page", "page": "squads",   "transition": "fade", "duration_ms": 120},
        "go_allies":   {"kind": "page", "page": "allies",   "transition": "fade", "duration_ms": 120},
        "go_rapport":  {"kind": "page", "page": "rapport",  "transition": "fade", "duration_ms": 120},
        "go_quests":   {"kind": "page", "page": "quests",   "transition": "fade", "duration_ms": 120},
        "go_guide":    {"kind": "page", "page": "guide",    "transition": "fade", "duration_ms": 120},

        "sq_view_toggle": {"kind": "module", "action": "squad_view", "argument": 1},
        "sq_view_grid":   {"kind": "module", "action": "squad_view", "argument": 0},

        "ally_f0":   {"kind": "module", "action": "ally_filter", "argument": 0},
        "ally_f1":   {"kind": "module", "action": "ally_filter", "argument": 1},
        "ally_f2":   {"kind": "module", "action": "ally_filter", "argument": 2},
        "ally_f3":   {"kind": "module", "action": "ally_filter", "argument": 3},
        "ally_prev": {"kind": "module", "action": "ally_page",   "argument": -1},
        "ally_next": {"kind": "module", "action": "ally_page",   "argument": 1},

        "rap_f0":   {"kind": "module", "action": "rapport_filter", "argument": 0},
        "rap_f1":   {"kind": "module", "action": "rapport_filter", "argument": 1},
        "rap_f2":   {"kind": "module", "action": "rapport_filter", "argument": 2},
        "rap_prev": {"kind": "module", "action": "rapport_page",   "argument": -1},
        "rap_next": {"kind": "module", "action": "rapport_page",   "argument": 1},

        "q_f0":   {"kind": "module", "action": "quest_filter", "argument": 0},
        "q_f1":   {"kind": "module", "action": "quest_filter", "argument": 1},
        "q_f2":   {"kind": "module", "action": "quest_filter", "argument": 2},
        "q_f3":   {"kind": "module", "action": "quest_filter", "argument": 3},
        "q_prev": {"kind": "module", "action": "quest_page",   "argument": -1},
        "q_next": {"kind": "module", "action": "quest_page",   "argument": 1},

        "g_t0": {"kind": "module", "action": "guide_tab", "argument": 0},
        "g_t1": {"kind": "module", "action": "guide_tab", "argument": 1},
        "g_t2": {"kind": "module", "action": "guide_tab", "argument": 2},
        "g_t3": {"kind": "module", "action": "guide_tab", "argument": 3},
    }
    for s in range(10):
        actions[f"sq_sel_{s}"] = {"kind": "module", "action": "squad_select", "argument": s}
    for r in range(8):
        actions[f"ally_sel_{r}"] = {"kind": "module", "action": "ally_select", "argument": r}

    return {
        "format": 1,
        "title_id": TITLE_ID,
        "name": "Unicorn Overlord",
        "version": "1.0.0",
        "min_runtime": 17,
        "canvas_w": 1240,
        "canvas_h": 1080,
        "background": BG_MAIN,
        "requires_module": True,
        "module": {
            "abi": 1,
            "build_ids": [BUILD_FULL],
        },
        "nav": False,
        "flags": {
            "hide_spoilers": 1,
            "show_tips": 1,
            "show_rapport_locs": 0,
        },
        "persist_flags": ["hide_spoilers", "show_tips", "show_rapport_locs"],
        "settings": [
            {
                "flag": "hide_spoilers",
                "label": "HIDE SPOILERS",
                "type": "toggle",
                "choices": ["OFF", "ON"],
                "default": True,
            },
            {
                "flag": "show_tips",
                "label": "GUIDE TIPS",
                "type": "toggle",
                "choices": ["OFF", "ON"],
                "default": True,
            },
            {
                "flag": "show_rapport_locs",
                "label": "RAPPORT COMPASS",
                "type": "toggle",
                "choices": ["OFF", "ON"],
                "default": False,
            },
        ],
        "actions": actions,
        "page_binds": [
            {
                "point": "in_game",
                "equals": 1,
                "when_equal": {"page": "overview", "transition": "fade", "duration_ms": 200},
                "when_not_equal": {"page": "waiting", "transition": "fade", "duration_ms": 200},
            }
        ],
        "pages": [
            build_waiting_page(),
            build_overview_page(),
            build_squads_page(),
            build_allies_page(),
            build_rapport_page(),
            build_quests_page(),
            build_guide_page(),
        ],
    }


def build_data_file():
    """Verified static pointer chains for Unicorn Overlord Western v1.05 (C841FFE2717FF03A).
    Chain semantics: addr = ptr[0]; for hop in ptr[1:]: addr = [addr] + hop; final = addr + offset.
    """
    return {
        "build_id": BUILD_FULL,
        "points": {
            "pt_gold":         {"type": "u32", "ptr": ["main+0x28FE100", "0xF8", "0x0"], "offset": "0x20"},
            "pt_fame":         {"type": "u32", "ptr": ["main+0x28FE100", "0xF8", "0x0"], "offset": "0x24"},
            "pt_honors_sl11":  {"type": "u16", "ptr": ["main+0x28FE100", "0xF8", "0x0"], "offset": "0x184"},
            "pt_chara_count":  {"type": "u32", "ptr": ["main+0x28FE100", "0xF8", "0x0"], "offset": "0x63984"},
            "pt_pinned_quest": {"type": "s32", "ptr": ["main+0x28FE100", "0xF8", "0x0"], "offset": "0x4231A0"},
            "pt_clock_frames": {"type": "u64", "ptr": ["main+0x2904348", "0x0"], "offset": "0xAD78"},
            "pt_in_stage":     {"type": "u64", "ptr": ["main+0x2904348", "0x0"], "offset": "0xAEC8"},
            "pt_player_x":     {"type": "f32", "ptr": ["main+0x2904348", "0xAE40", "0x3F8", "0x0"], "offset": "0xB0"},
            "pt_player_y":     {"type": "f32", "ptr": ["main+0x2904348", "0xAE40", "0x3F8", "0x0"], "offset": "0xB8"},
            "pt_valor_gauge":  {"type": "u32", "ptr": ["main+0x2904948", "0x0"], "offset": "0x9E4"},
            "pt_valor":        {"type": "u32", "ptr": ["main+0x2904948", "0x0"], "offset": "0x9E8"},
            "pt_stage_timer":  {"type": "u64", "ptr": ["main+0x2904948", "0x0"], "offset": "0x8B0"},
        },
    }


def main():
    DS.mkdir(parents=True, exist_ok=True)
    manifest = build_manifest()
    data = build_data_file()
    (DS / "manifest.json").write_text(json.dumps(manifest, indent=1) + "\n", encoding="utf-8")
    (DS / f"{BUILD_SHORT}.json").write_text(json.dumps(data, indent=1) + "\n", encoding="utf-8")
    print(f"Wrote {DS / 'manifest.json'} ({(DS / 'manifest.json').stat().st_size} bytes)")
    print(f"Wrote {DS / f'{BUILD_SHORT}.json'} ({(DS / f'{BUILD_SHORT}.json').stat().st_size} bytes)")


if __name__ == "__main__":
    main()
