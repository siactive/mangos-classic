# Living Azeroth — CMaNGOS Classic 1.12.1 Core (`siactive/mangos-classic`)
[![Windows](../../actions/workflows/windows.yml/badge.svg)](../../actions/workflows/windows.yml) [![Ubuntu](../../actions/workflows/ubuntu.yml/badge.svg)](../../actions/workflows/ubuntu.yml) [![MacOS](../../actions/workflows/macos.yml/badge.svg)](../../actions/workflows/macos.yml)

> [!IMPORTANT]
> **Vanilla 1.12.1-Only Hard-Fork Compatibility Notice (`living-azeroth`):**
> - The **`living-azeroth`** branch (renamed from `local-custom`) is a permanent **CMaNGOS Classic (Vanilla 1.12.1)-only hard fork** designed to build and run strictly paired as **`siactive/mangos-classic` (`living-azeroth`) + `siactive/playerbots` (`living-azeroth`)**.
> - All TBC (`MANGOSBOT_ONE`), WotLK (`MANGOSBOT_TWO`), Death Knight, bundled PlayerBots `ahbot`, and non-CMaNGOS (`MANGOS`) code has been permanently removed. This branch **will not compile** on TBC, WotLK, or stock upstream `cmangos/mangos-classic`.
> - Need the last pre-hard-fork multi-expansion-compatible snapshot? Check out branch **`archive/pre-vanilla-hardfork`** or tag **`v2-pre-vanilla-fork-baseline`**. The `master` branch remains untouched at the upstream `cmangos` fork point.
> - **Phase 1 & Phase 2 Organic Living-World Architecture:** Paired with `siactive/playerbots` (`living-azeroth`), Phase 1 delivers owned `GoalLease` arbitration, bounded `TownErrandPlan` checklists, shared per-map `SquadBlackboard` coordination, `FactionMarketLedger` live faction AH tracking, `BotBudgetPlanner`, and organic consumable defaults (`CheatFreeAmmo = 0`, `CheatFreeFoodAndWater = 0`, `CheatFreePoisons = 0`; `CheatFreeClassReagents = 1`, `CheatFreeSoulShards = 1`, `taxi`, and `breath` remain QoL-exempt; `BUILD_PLAYERBOTS_TESTS = OFF`). Phase 2 adds persistent bot profiles/social graph/episodic memory & autonomous bot guilds (`4` additive `classiccharacters` tables auto-created on boot), a pooled 2-thread Keep-Alive actionable Ollama LLM worker, scoped dual-channel combat + 24-pt `SpatialUtilitySolver`, and a 139-spec data-driven `BossEncounterDriver` (`−8,623` net LOC, `−1.36 MB` binary shrink).

> **A Vanilla 1.12.1 server core tuned for a bustling, living Azeroth.** This fork of [`cmangos/mangos-classic`](https://github.com/cmangos/mangos-classic) pairs with **[`siactive/playerbots`](https://github.com/siactive/playerbots)** (`living-azeroth` branch) to run **2,000–2,300+ active bots** smoothly alongside real players—without sacrificing the classic 2005 feel. See **[CUSTOM_CHANGES.md](CUSTOM_CHANGES.md)** for the full plain-English feature guide, soak benchmarks, configuration tables, and expandable commit log.

## What Makes This Fork Different

- **Built for 2,000+ Concurrent Bots:** Multithreaded navigation, preloaded navmeshes, parallel bot AI thinking, inline `Player::m_isBot` classification, O(1) `FactionMarketLedger` Auction House event hooks, and clean shutdown flushes for persistent bot social memory & pooled LLM workers keep a packed Vanilla realm responsive (~32–35 ms continent ticks, ~2.6 MB/bot RAM) instead of bogging down under lag spikes. *(**Windows hybrid CPU tip:** On Intel 12th–14th gen / Core Ultra P+E CPUs, pin `mangosd.exe` to **P-cores only** (`No E-cores`) with `Ultimate Performance` active so Windows Thread Director doesn't shunt headless map/sense threads onto slower E-cores—see [CUSTOM_CHANGES.md](CUSTOM_CHANGES.md).)*
- **True 2005 Alterac Valley (`BattleGround.AV.ClassicMode` `1` / `2`):** Bring back multi-hour War-Machine and Patch 1.5 Alterac Valley battles—complete with Ivus & Lokholar summons and marches, Wing Commanders & Air Strikes, Cavalry Charges, Infantry Ground Assaults, Korrak the Bloodrager at Snowfall, Landmines, Shredders, Syndicate Ryson's Eye, Racial Trophies, anti-exploit boss-room leashing, and live Match 30 profiling.
- **A Living World With Fair Progression:**
  - **4-Phase Content Unlocks (`ContentPhase`):** Step naturally from Phase 1 (Molten Core / Onyxia / Dire Maul and original Patch 1.4 PvP blues) through Phase 4 (Naxxramas and the Patch 1.11 PvP revamp).
  - **Population-Scaled Respawns:** Overworld mobs, herbs, and mineral veins speed up automatically when zones get busy—while protecting rares, world bosses, guards, and Black Lotus timers.
  - **Fair Classic Honor Ranking:** Fixes 6 stock Honor bugs (including the New Year calendar rollover and inactive-player decay) and lets you scale/cap 24/7 bot Honor so real players can actually rank up.
  - **Player-Friendly QoL:** Adds `.instance reset` and `.instance status` (with a configurable hourly cap), optional free talent respecs, multi-tap mining skill-ups, World PvP guard/town-defense alerts, and automatic bot escort quest completion so bots never drag away or break escort NPCs you need.
- **Bug-Free Classic Dungeons & Raids:** Fixes dozens of crashes, soft-locks, missing spawns, and broken boss phases across **13 five-man dungeons** plus **Zul'Gurub, BWL, AQ20, AQ40, and Naxxramas**.
- **Rock-Solid Core Stability:** Upgrades the bundled Windows MySQL client to `8.4.13.1 LTS` (closing a 348 MB prepared-statement memory leak), fixes logout/direct-join `Group::m_invitees` and charmed-AI use-after-free crashes, hardens GameObject trap casts, fixes flight-path and local-chat bugs, cleans up orphaned mail/loot records, disables Windows QuickEdit console freezes, and locks Guild/Group maps for safe multithreading.

## Paired Build & Custom SQL Quick Start

- **Automatic PlayerBots pairing:** Building with `-DBUILD_PLAYERBOTS=ON` automatically fetches `https://github.com/siactive/playerbots.git` (`living-azeroth`). For offline or pinned local checkouts, use the `FETCHCONTENT_*` flags shown in [CUSTOM_CHANGES.md](CUSTOM_CHANGES.md).
- **Optional custom world SQL (`classicmangos`, in `sql/custom/`):**
  - `pvp_content_phase_vendors.sql` — Restores original Patch 1.4 Rank 7–10 PvP vendor gear for `ContentPhase` gating (phases 1–3).
  - `av_phase0_foundations.sql` → `av_phase2_elementals.sql` → `av_phase3_warmachine.sql` → `av_phase4_patch15.sql` → `av_phase5_polish.sql` — World data for Epic 2005 Alterac Valley (apply in order).
  - `wc_travelnodes_offmesh_links.sql` — Navmesh-verified Wailing Caverns jump/drop travel links for bots.
  - `r3_graveyard_and_deadmines_fixes.sql` — Continent graveyard fallbacks, Mount Hyjal graveyard link, and Deadmines Defias Overseer patrol fix.
  - `raid_mechanics_fixes.sql` — Starts AQ40's Twin Emperors gate closed until Huhuran falls and gives Eye Tentacles Mind Flay instead of Hamstring.
- **Character DB SQL (`classiccharacters`, in `sql/custom/`):**
  - `m2a_bot_social_memory.sql` — Creates the 4 additive persistent bot identity/social/memory/guild-culture tables (`ai_playerbot_profile`, `ai_playerbot_social`, `ai_playerbot_memory`, `ai_playerbot_guild_culture`; idempotent and also auto-created automatically on server boot).

---

## Upstream C(ontinued)-MaNGOS README

This file is part of the CMaNGOS Project. See [AUTHORS](AUTHORS.md) and [COPYRIGHT](COPYRIGHT.md) files for Copyright information

## Welcome to C(ontinued)-MaNGOS

CMaNGOS is a free project with the following goal:

  **Doing Emulation Right!**

This means, we want to focus on:

* Doing
  * This project is focused on developing software!
  * Also there are many other aspects that need to be done and are
    considered equally important.
  * Anyone who wants to do stuff is very welcome to do so!

* Emulation
  * This project is about developing a server software that is able to
    emulate a well known MMORPG service.

* Right
  * Our goal must always be to provide the best code that we can.
  * Being 'right' is defined by the behaviour of the system
    we want to emulate.
  * Developing things right also includes documenting and discussing
    _how_ to do things better, hence...
  * Learning and teaching are very important in our view, and must
    always be a part of what we do.

To be able to accomplish these goals, we support and promote:

* Freedom
  * of our work: Our work - including our code - is released under the GPL.
    So everybody is free to use and contribute to this open source project.
  * for our developers and contributors on things that interest them.
    No one here is telling anybody _what_ to do.
    If you want somebody to do something for you, pay them,
    but we are here to enjoy.
  * to have FUN with developing.

* A friendly environment
  * We try to leave personal issues behind us.
  * We only argue about content and not about thin air!
  * We follow the [Netiquette](http://tools.ietf.org/html/rfc1855).

-- The C(ontinued)-MaNGOS Team!

## Further information

  You can find further information about CMaNGOS at the following places:
  * [CMaNGOS Discord](https://discord.gg/Dgzerzb)
  * [GitHub repositories](https://github.com/cmangos/)
  * [Issue tracker](https://github.com/cmangos/issues/issues)
  * [Pull Requests](https://github.com/cmangos/mangos-classic/pulls)
  * [Wiki](https://github.com/cmangos/issues/wiki) with additional information on installation
  * [Contributing Guidelines](CONTRIBUTING.md)
  * Documentation can be found in the doc/ subdirectory and on the GitHub wiki

## License

  CMaNGOS is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA


  You can find the full license text in the file [COPYING](COPYING) delivered with this package.

### Exceptions to GPL

  World of Warcraft® ©2004 Blizzard Entertainment, Inc. All rights reserved.
  World of Warcraft® content and materials mentioned or referenced are copyrighted by
  Blizzard Entertainment, Inc. or its licensors.
  World of Warcraft, WoW, Warcraft, The Frozen Throne, The Burning Crusade, Wrath of the Lich King,
  Cataclysm, Mists of Pandaria, Ashbringer, Dark Portal, Darkmoon Faire, Frostmourne, Onyxia's Lair,
  Diablo, Hearthstone, Heroes of Azeroth, Reaper of Souls, Starcraft, Battle Net, Blizzcon, Glider,
  Blizzard and Blizzard Entertainment are trademarks or registered trademarks of
  Blizzard Entertainment, Inc. in the U.S. and/or other countries.

  Any World of Warcraft® content and materials mentioned or referenced are copyrighted by
  Blizzard Entertainment, Inc. or its licensors.
  CMaNGOS project is not affiliated with Blizzard Entertainment, Inc. or its licensors.

  Some third-party libraries CMaNGOS uses have other licenses, that must be
  upheld.  These libraries are located within the dep/ directory

  In addition, as a special exception, the CMaNGOS project
  gives permission to link the code of its release of MaNGOS with the
  OpenSSL project's "OpenSSL" library (or with modified versions of it
  that use the same license as the "OpenSSL" library), and distribute
  the linked executables.  You must obey the GNU General Public License
  in all respects for all of the code used other than "OpenSSL".  If you
  modify this file, you may extend this exception to your version of the
  file, but you are not obligated to do so.  If you do not wish to do
  so, delete this exception statement from your version.
