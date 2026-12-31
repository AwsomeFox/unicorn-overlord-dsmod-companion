# Unicorn Overlord — Second-Screen Companion (`.dsmod.zip`)

A live second-screen companion package for **Unicorn Overlord** (`010069401ADB8000`, Western v1.05) designed for **Peanuts Native** and **Eden Duo** on dual-screen Android handhelds such as the **AYN Thor**.

> **Status: Released (`1.3.0`)** — Included in the official [eden-duo-companions](https://github.com/igawa6/eden-duo-companions) catalog (installable directly inside **Peanuts Native** and **Eden Duo** via **Settings → App → Companions**, or sideloaded from [Releases](../../releases)). Live-verified against Western v1.05 across multiple ASLR boots, real overworld & stage battle gameplay, and on-device testing on an AYN Thor.

**This companion changes your game.** Tapping an active quest row (or **Unpin**) updates the pinned active quest ID in the running game (`SAVE_BUF + 0x4231A0`), tapping **Fast Travel** or **Warp** repositions Alain and the Overworld camera to a legally discovered and liberated settlement, and Overworld management actions in **Squads** and **Allies** (**Gear** / **Tactics** / **Inventory**) write directly to live save-buffer structs (`SAVE_CHARAS`, `SAVE_ITEMS`, `SAVE_SQUADS`). All writes are strictly Overworld-gated (`!in_stage`) and guard-checked, and the **Hide Top-Screen Minimap** setting is off by default and never writes to your save. Use these at your own risk and keep a backup of your save.

| Overworld Map & Fast Travel | HD Stage Battle Map | Squads & Portraits | Quests & Warp |
| :---: | :---: | :---: | :---: |
| <img src="screenshots/01-map.png" width="220" alt="Overworld Map"> | <img src="screenshots/02-battle.png" width="220" alt="Live Stage Battle"> | <img src="screenshots/03-squads.png" width="220" alt="Squads & Synergy"> | <img src="screenshots/05-quests.png" width="220" alt="Quests & Pinning"> |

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
- **Live Hand-Painted Character Portraits (Decoded at Runtime):** Decodes Unicorn Overlord's own hand-painted Vanillaware bust portraits (`CharaImg/CharaImg*.ftx`) for all **62 unique playable heroes** directly from your own `romfs:/UnicornPatch.CPK` / `Unicorn.CPK` (4×4 supersampled on the fly to crisp `160×160` RGBA8) — displayed across **Home**, **Battle** squad cards, **Squads** 3×2 formation slots, **Allies** roster rows & detail card, and **Rapport** dual-portrait bond pairs (automatically hidden for unrecruited heroes when Spoiler Shield is ON).
- **HD Hand-Painted Map, Real In-Game Symbols & Clickable Fast Travel (Decoded at Runtime):** Dedicated full-screen **Map** tab (plus split-screen **Battle** minimap) decoding Unicorn Overlord's `GUI/Minimap_BG.ftx` and real in-game map icon atlases (`GUI/Interface_Field.ftx`, `GUI/Interface.ftx`, `GUI/Interface_Battle_00.ftx`) plus localized facility names (`MsgSheet/UcFacilityList.fms`) live at runtime from your own `romfs:/Unicorn.CPK`. Renders a sharpened Catmull-Rom 2560×1440 Overworld map with auto-follow, **`-` / `+`** zoom presets (`Full` / `Wide` / `Med` / `Close` / `Near`), **`Follow`** recenter, touch pan/pinch-zoom, and 6 instant layer filters (**All**, **Deliver**, **Towns**, **Quests**, **Tasks**, **Rapport**). Plots authentic in-game icons for **Towns, Harbors (anchor), Walled Cities, Coliseum, Cathedrals, Forts, Ruins, Quarries/Dig Sites, Gates, Checkpoints, Bridges, Sanctuaries, Carvings, Hero's Monuments, Blacksmith, Black Market Dealers, Stone Circles, Cemeteries, Anemoi Monuments, Quests, Rapport Hearts, Treasure Chests, and Alain's compass dagger** (with amber delivery badges). Tap any pin to inspect its localized name/status and tap **Fast Travel** (or **Warp Near**) to warp directly on the Overworld! During Stage Battles, dynamically crops and sharpens the active battlefield into a crisp 1000×600 tactical war-table map with real icons for Command Posts, Garrisons, Watchtowers, Catapults, Barricades, Loot Chests, Ally/Enemy squads with HP bars, and the Stage Boss.
- **Hide Top-Screen Minimap & Top-Corner Quest Banner (Optional):** Configurable in Settings (`Off` / `Map Tab` / `Map + Battle`) to cleanly hide the entire top-right Overworld minimap container (map, wooden frame, and sun/moon clock dial — no leftover black box, zero flicker) and Stage Battle minimap while the bottom-screen map is open, while smoothly shifting the Overworld `ZR` quest objective banner up into the freed top-right corner and restoring both automatically when you switch tabs or turn off the second screen.
- **Persistent Top Header:** Live Gold, Honors, Renown rank & points, Divine Shards, current region / in-game clock / `(X, Y)` overworld coordinates (or live Stage Battle Valor, Gauge %, Timer, and Ally vs. Enemy unit count), plus a quick Spoiler Shield toggle.
- **Live Battle HUD & Deploy Matchup Advisor (Auto-Switch):** Automatically switches to the **Battle** tab when entering a Stage Battle (toggleable in Settings) — pairing a split-screen **Live Tactical Minimap** on the left with live deployed squad **HP bars** and **Stamina** cards on the right, plus Valor/Gauge bars, Stage Clock, and a **Deploy Matchup** view that scans every live enemy squad's classes and levels on the battlefield to score your `U1–U10` squads, warn of stage threats, flag Front/Back arrangement issues, and recommend concrete Bench swaps from your recruited roster.
- **Overview Tab:** Live campaign dashboard with Renown rank progress bar and next-step callouts (ready Rapport conversations, promotable allies, active/pinned quests, roster & gear counts).
- **Squads & Battle Arrangements Tab (Interactive + Optimizers):** Manage all 10 unit formations on a live 3×2 Front/Back grid with runtime-decoded hero portraits, Leader badge, Class, Level, live effective AP/PP (including equipped gear), Role, intra-squad Rapport links, live **Synergy Advisor**, and **Class Counter Matrix** toggle. During Overworld free-roam, tap any slot to **Swap Pos**, assign **Leader**, move **To Bench**, open the portrait **Bench Picker** (`+ Add From Bench`), **Opt Gear** for the squad, **Opt Grid** (auto-arrange Front/Back durability & best Leader), or **Opt Squad** (auto-fill open slots from the bench for balanced Tank/Heal/Magic/Anti-Flier/DPS synergy and arrange).
- **Allies, Gear, Tactics & Inventory Workbench (4-Mode Armory + Optimizers):**
  - **Roster:** Browse all recruited allies, filter by **Recruited / Bench / Promotable / Unrecruited**, see per-unit stats and Rapport heart totals, and view missable recruitment alerts.
  - **Gear:** 2×2 live equipment slots (Weapon, Shield, Accessories, with promotion lock indicators), best-first role-scored compatible bag list (localized from `UcItemList.fms` with full stat/AP/PP/granted-skill summaries), one-tap Equip/Unequip, and per-hero **Opt Gear**.
  - **Tactics:** Live learned class & equipment skill strip (`UcSkillList.fms`), 8-slot tactics editor (pages 1–4 / 5–8) with localized condition labels (`UcFactorList.fms`), **Up** / **Down** priority reorder, **On/Off** toggle, **Skill** / **Cond 1** / **Cond 2** cycling, **Clear**, and role-aware **Opt Tactics** (pairs Anti-Cavalry/Flying/Armor skills, Row/Column AoEs, Heals, Covers, and Guards with optimal target conditions).
  - **Inventory:** Categorized bag manager (**Weapons**, **Shields**, **Accs**, **Items**) showing owner/bag status and full stat/skill tags, quick-equip to the active hero, and one-tap **Opt All Gear** across every active squad.
- **Rapport & Next-Step Relationship Tracker (with One-Tap Warp):** Cross-references your live bond points and watched-conversation bitmasks against the game's own in-memory Rapport table to highlight **Ready Now** conversations (with optional map coordinates and one-tap **Warp** buttons to fast-travel to the nearest unlocked settlement), **Close to Next Level** pairs, and **All Active Bonds**, with exact points needed for Lv 1 / Lv 2 / Lv 3.
- **Quests Tab (with Tap-to-Pin Active Quest & Warp):** Tracks Active, Completed, By Region, and Missable quests directly from live game memory. Tap any active quest row to **pin/switch your active quest live in-game** (immediately updating Unicorn Overlord's top-screen quest objective HUD and moving the Gold Star pin on the bottom-screen Map), tap **Warp** to fast-travel to the nearest unlocked settlement, or tap **Unpin** to clear it.
- **Guide Tab:** Quick-reference tabs for **Renown & Honors**, **Class Counters**, **Tactics & Priority**, and **Valor / Stamina / Town Guards**.
- **Spoiler Shield & Guide Settings (`@settings`):** Persisted toggles to hide unrecruited hero names/hints (**Spoiler Shield**, ON by default), toggle **Guide Tips**, and toggle **Rapport Map Coordinates**.

## Installing in Peanuts Native / Eden Duo

**Recommended (Official Catalog):**
1. Open **Peanuts Native** (or **Eden Duo**) and go to **Settings → App → Companions**.
2. Find **Unicorn Overlord (`010069401ADB8000`)** and tap **Install**.

**Manual / Pre-release Testing (`.dsmod.zip`):**
1. Download `010069401ADB8000.dsmod.zip` from this repo's [Releases](../../releases) page.
2. Open **Settings → App → Companions → Import a file** and pick `010069401ADB8000.dsmod.zip`.
3. Launch **Unicorn Overlord (Western v1.05)** and load a save.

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

This repository and its `.dsmod.zip` releases contain **zero copyrighted game assets, ROM files, decryption keys, firmware, or extracted game data**. All class definitions, Rapport conversation definitions, quest metadata, the in-game map texture (`GUI/Minimap_BG.ftx`), and character portraits (`CharaImg/CharaImg*.ftx`) are read directly from the user's own running game memory and `romfs` CPKs at runtime.

## Credits & License

- Built for the [Eden Duo](https://github.com/igawa6/eden-duo) / [Eden Duo Companions](https://github.com/igawa6/eden-duo-companions) `.dsmod.zip` specification and ABI (also used by Peanuts Native).
- Vendored ABI headers (`include/core/mods/`) and packager (`tools/build_dualscreen_package.py`) are from `igawa6/eden-duo` and `igawa6/eden-duo-companions` under GPL-3.0-or-later.
- Vendored single-header BC7 decoder (`include/third_party/bcdec.h`) by Sergii Kudlai under MIT / Public Domain (Unlicense).
- Bundled UI font (`font.mfnt` + `font.png`) rasterized from [Inter](https://rsms.me/inter/) SemiBold under the SIL Open Font License 1.1.
- Licensed under the **GNU General Public License v3.0 or later** — see [LICENSE](LICENSE).
