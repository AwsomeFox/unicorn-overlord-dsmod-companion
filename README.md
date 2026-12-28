# Unicorn Overlord — Second-Screen Companion (`.dsmod.zip`)

A live, read-only second-screen companion package for **Unicorn Overlord** (`010069401ADB8000`, Western v1.05) designed for **Peanuts Native** and **Eden Duo** on dual-screen Android handhelds such as the **AYN Thor**.

> **Status: Alpha (`v0.1.0-alpha.2`)** — Live-verified against Western v1.05 across multiple ASLR boots and real mid-game / early-game saves. Layout and features are still actively evolving; feedback and bug reports are welcome!

## Supported Game Version

| Field | Value |
| --- | --- |
| Title ID | `010069401ADB8000` (USA / Western) |
| Game Version | **v1.05** (`v262144`) |
| NSO `main` Build ID | `C841FFE2717FF03A13990480C51DA73F091C04FA000000000000000000000000` |
| Minimum DSMod Runtime | `18` |
| Target Platform | `android-arm64-v8a` |

## Features

- **Crisp Anti-Aliased Typography:** Ships a custom Inter SemiBold (SIL OFL 1.1) MFNT font atlas (`font.mfnt` + `font.png`) sized for effortless glance readability on handheld OLEDs.
- **Live Interactive Map (Overworld & Battle):** Dedicated full-screen **Map** tab with touch pan, pinch zoom, and Recenter — showing a live Fevrith Overworld chart with your moving player beacon and emerald pins for **Ready Rapport conversations**, and automatically switching to a live **Stage Battle Tactical Map** plotting deployed Ally shields and Enemy diamonds with live HP bars.
- **Hide Top-Screen Minimap (Optional):** Configurable in Settings (`Off` / `Map Tab` / `Map + Battle`) to cleanly hide the in-game top-screen minimap while the bottom-screen map is open, restoring it automatically when you switch tabs.
- **Persistent Top Header:** Live Gold, Honors, Renown rank & points, Divine Shards, current region / in-game clock / `(X, Y)` overworld coordinates (or live Stage Battle Valor, Gauge %, Timer, and Ally vs. Enemy unit count), plus a quick Spoiler Shield toggle.
- **Live Battle HUD (Auto-Switch):** Automatically switches to the **Battle** tab when entering a Stage Battle (toggleable in Settings) — pairing a split-screen **Live Tactical Minimap** on the left with live deployed squad **HP bars** and **Stamina** cards on the right, plus Valor/Gauge bars, Stage Clock, and quick Counter & Valor Skill reminders.
- **Overview Tab:** Live campaign dashboard with Renown rank progress bar and next-step callouts (ready Rapport conversations, promotable allies, active/pinned quests, roster & gear counts).
- **Squads & Battle Arrangements Tab:** Inspect all 10 unit formations (3×2 Front/Back grid with Leader badge, Class, Level, AP/PP, Stamina, Role, and intra-squad Rapport links) plus a live **Synergy Advisor** (frontline durability, healer/sustain check, anti-armor & anti-flier coverage, leader mobility/assist tip) and a **Class Counter Matrix** toggle.
- **Allies & Roster Tab:** Browse all recruited allies, filter by **All / Promotable / Benched / Unrecruited**, see per-unit stats and Rapport heart totals, and view missable recruitment alerts.
- **Rapport & Next-Step Relationship Tracker:** Cross-references your live bond points and watched-conversation bitmasks against the game's own in-memory Rapport table to highlight **Ready Now** conversations (with optional map coordinates), **Close to Next Level** pairs, and **All Active Bonds**, with exact points needed for Lv 1 / Lv 2 / Lv 3.
- **Quests Tab:** Tracks Active, Completed, All, and Pinned quests by region directly from live game memory.
- **Guide Tab:** Quick-reference tabs for **Renown & Honors**, **Class Counters**, **Tactics & Priority**, and **Valor / Stamina / Town Guards**.
- **Spoiler Shield & Guide Settings (`@settings`):** Persisted toggles to hide unrecruited hero names/hints (**Spoiler Shield**, ON by default), toggle **Guide Tips**, and toggle **Rapport Map Coordinates**.

## Installing in Peanuts Native / Eden Duo

1. Download `010069401ADB8000.dsmod.zip` from the [Releases](../../releases) page.
2. Transfer the `.dsmod.zip` file to your Android handheld (e.g., AYN Thor).
3. Open **Peanuts Native** (or **Eden Duo**) and navigate to:
   **Settings → App → Companions → Install from file**
4. Select `010069401ADB8000.dsmod.zip`.
5. Launch **Unicorn Overlord (Western v1.05)** and load a save.

## Building from Source

### Prerequisites
- Python 3.10+
- Android NDK (r27 tested; `ANDROID_NDK_HOME` set, or installed in `~/Library/Android/sdk/ndk/` / `~/Android/Sdk/ndk/`)
- Host C compiler (`cc`) for running ABI tests or building a local macOS/desktop test module

### Commands

```bash
# Regenerate dualscreen/manifest.json and C841FFE2717FF03A.json
make manifest

# Cross-compile android-arm64-v8a module and pack dist/010069401ADB8000.dsmod.zip
make package

# Run native ABI and build-ID gate test
make test

# Optional: build a local macOS arm64 module for desktop eden-cli testing
make macos
```

## No Copyrighted Game Assets

This repository and its `.dsmod.zip` releases contain **zero copyrighted game assets, ROM files, decryption keys, firmware, or extracted game data**. All class definitions, Rapport conversation definitions, and quest metadata are read directly from the user's own running game process memory at runtime.

## Credits & License

- Built for the [Eden Duo](https://github.com/igawa6/eden-duo) / [Eden Duo Companions](https://github.com/igawa6/eden-duo-companions) `.dsmod.zip` specification and ABI (also used by Peanuts Native).
- Vendored ABI headers (`include/core/mods/`) and packager (`tools/build_dualscreen_package.py`) are from `igawa6/eden-duo` and `igawa6/eden-duo-companions` under GPL-3.0-or-later.
- Licensed under the **GNU General Public License v3.0 or later** — see [LICENSE](LICENSE).
