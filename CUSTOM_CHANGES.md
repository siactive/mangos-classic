# Living Azeroth — Custom Changes (`siactive/mangos-classic`, `living-azeroth`)

> [!IMPORTANT]
> **Vanilla 1.12.1-Only Hard-Fork Compatibility Notice (`living-azeroth`):**
> - The **`living-azeroth`** branch (renamed from `local-custom`) is a permanent **CMaNGOS Classic (Vanilla 1.12.1)-only hard fork** requiring paired **`siactive/mangos-classic` (`living-azeroth`) + `siactive/playerbots` (`living-azeroth`)**.
> - TBC (`MANGOSBOT_ONE`), WotLK (`MANGOSBOT_TWO`), Death Knight, bundled PlayerBots `ahbot`, and non-CMaNGOS (`MANGOS`) code have been permanently removed — this branch **will not compile** on TBC, WotLK, or stock upstream `cmangos/mangos-classic`.
> - For the last pre-hard-fork multi-expansion-compatible snapshot, use branch **`archive/pre-vanilla-hardfork`** or tag **`v2-pre-vanilla-fork-baseline`** (`master` remains untouched at the upstream `cmangos` fork point).
> - **Phase 1 & Phase 2 Organic Living-World Architecture:** Paired with `siactive/playerbots` (`living-azeroth`), Phase 1 introduces owned `GoalLease` arbitration, bounded `TownErrandPlan` checklists, shared per-map `SquadBlackboard` coordination, `FactionMarketLedger` live faction AH event hooks, `BotBudgetPlanner`, and organic consumable defaults (`CheatFreeAmmo = 0`, `CheatFreeFoodAndWater = 0`, `CheatFreePoisons = 0`; `CheatFreeClassReagents = 1`, `CheatFreeSoulShards = 1`, `taxi`, and `breath` remain QoL-exempt; `BUILD_PLAYERBOTS_TESTS = OFF`). Phase 2 adds persistent bot profiles/social graph/episodic memory & autonomous bot guilds (`m2a_bot_social_memory.sql`, auto-created on boot), pooled Keep-Alive actionable Ollama LLM chat, scoped dual-channel combat + `SpatialUtilitySolver`, and the 139-spec data-driven `BossEncounterDriver` (`−8,623` net LOC, `−1.36 MB` binary shrink).

This fork of [`cmangos/mangos-classic`](https://github.com/cmangos/mangos-classic) (based on `02156d7`) is designed to run **paired** with [`siactive/playerbots`](https://github.com/siactive/playerbots) (`living-azeroth` branch) to power a smooth, authentic Vanilla 1.12.1 realm with **2,000–2,300+ active bots**.

All new `mangosd.conf` settings default to **stock upstream behavior** until you turn them on.

## Paired Build Instructions

When `-DBUILD_PLAYERBOTS=ON` is set, `src/CMakeLists.txt` automatically fetches `https://github.com/siactive/playerbots.git` (`living-azeroth`).

If you clone both repositories locally and want offline or pinned builds (so CMake does not modify your local `PlayerBots` checkout), pass:

```powershell
-DFETCHCONTENT_FULLY_DISCONNECTED=ON `
-DFETCHCONTENT_UPDATES_DISCONNECTED=ON `
-DFETCHCONTENT_SOURCE_DIR_PLAYERBOTS="<path-to-playerbots>"
```

---

## 1. Smooth Performance at 2,000+ Bots

Stock CMaNGOS runs bot AI and pathfinding on the same thread that drives the game world, which causes big lag spikes once hundreds of bots roam Eastern Kingdoms and Kalimdor. This fork keeps a packed realm feeling silky smooth:

- **Thread-safe navigation and terrain lookups:** Navmeshes preload once into read-only memory (`mmap.preload = 1`), pathfinders use per-thread query state, and height/area/liquid map lookups are safe across worker threads.
- **Parallel bot thinking (4-phase continent update):** Continent maps run a safe barrier each tick—updating timers first, letting **worker threads** think for bots in parallel (with read-only tripwires preventing unsafe writes), and then applying the chosen actions on the map thread.
- **Low-overhead background handling:** The server skips sending client visibility packets to bots, skips visibility scans on empty maps, cuts unnecessary broadcast fan-out, and cleanly stops background workers (including `AhBot` and hidden Windows consoles) during shutdown.

### Verified Soak Benchmarks (i7-13700K, Windows Release x64)

| Run | Bots Online | `Avg Diff` (Mean / p50) | `Max Diff` (p95 / Peak) | Notes |
|---|---|---|---|---|
| Production Baseline (`57m23s`) | ~1,921–1,929 | 82.33 ms / 86 ms | 1,877 ms / 1,877 ms | Single-threaded bot AI + sync Detour probes (`1,775 ms` max `getFullPath`) |
| Phase 1+2 (`2h08m`) | ~1,943–1,965 (peak 1,973) | 81.4 ms / 87 ms | 200 ms / 200 ms | Async Detour (`BotAsyncTaskPool`, 0 drops over 405,449 jobs), `getFullPath` max `75.78 ms`, 0 crashes |
| Phase 1+2 + Option 1B (`1h19m`, concurrent w/ live prod) | ~1,619–1,628 | **55.58 ms / 57 ms** | **139 ms / 139 ms** | 8 sense + 6 async threads; compressed ~110.6 ms EK AI CPU down to ~51.8 ms main-thread wall (`senseWall` 8.52 ms), 0 crashes |
| Phase M0A (`1h30m`, concurrent w/ live prod) | ~2,115 | **38.03 ms EK / 27.88 ms Kal** | **71.63 ms EK / 57.79 ms Kal** | Flyweight factories + tick value cache + `m_isBot` + 82-trigger consolidation; RAM flatlined at `5.74 GiB` (vs prod `12.89 GB` @ 256m), `sense.wall` `5.77 ms` (`-40.6%`), `def` `0.20 ms` (`-96.7%`), 0 crashes |
| Milestone M0B (`30m`, standalone) | ~2,258 | **32.49 ms EK / 29.99 ms Kal** | **56.33 ms EK / 54.02 ms Kal** | Clean Vanilla 1.12.1 hard-fork strip (`~-55.8K` C++/.conf LOC + `-1.67M` SQL lines, build `-16%`), `2.616 MB/bot` Priv (`5.91 GB` flatline), bonus `Group.cpp` shutdown UAF caught & fixed (`CLEAN_SHUTDOWN`, 0 dumps) |
| Phase 1 M1A–M1C (`30m` each, concurrent w/ live prod) | ~2,207–2,292 | **31.60–34.29 ms EK / 30.61–35.04 ms Kal** | **63.97–81.39 ms EK / 58.74–81.28 ms Kal** | `GoalLease` + `TownErrandPlan` (`in_capitals -40`), `SquadBlackboard` (`in_dungeons +52%`, 16 boss `DONE` kills), `FactionMarketLedger` + `BotBudgetPlanner` + organic ammo/food/poisons (`AH +249`, `2.604 MB/bot` Priv, 0 crashes/asserts) |
| Phase 2 M2A–M2C (`30m` each, concurrent w/ live prod) | ~2,118–2,210 | **32.36–33.74 ms EK / 33.35–35.28 ms Kal** | **73.93–75.53 ms EK / 70.45–76.07 ms Kal** | Persistent social memory (`2,810` profiles / `6,930+` edges / `3,273+` memories), scoped dual-channel combat (`sense.apply -0.31 ms` EK) + 24-pt `SpatialUtilitySolver`, 139-spec `BossEncounterDriver` (`−8,623` LOC, `mangosd.exe −1.36 MB`, `+115` dungeon clears / 30m w/ `0` ghosts, `[TravelPath] 1.75 ms`, `0` crashes) |

### Windows Hybrid CPU Hosting Note (Intel 12th–14th Gen / Core Ultra P+E Cores)

When `mangosd.exe` runs headless (or in the background without a foreground window) on Windows 11 with a hybrid P-core + E-core CPU, **Intel Thread Director** and the `Balanced` power plan can shunt `mangosd.exe`'s continent-update and `SenseThreads` workers onto slower **Efficiency (E) cores**—and leave them parked there even after switching back to `Ultimate Performance`.

On a live **i7-13700K** soak at **2,244 online bots**, excluding E-cores from `mangosd.exe` immediately cut tick times nearly in half:
- **Map 0 (Eastern Kingdoms):** `88.77 ms` → **`47.64 ms`** (`-46.3%`, max `220 ms` → `99 ms`, `sense wall` `27.46 ms` → `11.79 ms`)
- **Map 1 (Kalimdor):** `58.13 ms` → **`35.14 ms`** (`-39.6%`, max `124 ms` → `72 ms`)

**Recommended host setup on hybrid Windows CPUs:**
- **Process Lasso:** Right-click `mangosd.exe` → **CPU Affinity → Always → No E-cores** (P-cores only, e.g. `0–15` / `0xFFFF` on an 8P+8E CPU), enable **Induce Performance Mode** (so `Ultimate Performance` stays active even when `WoW.exe` is closed), and set **Efficiency Mode → Always Off**.
- **Built-in Windows / PowerShell (no extra tools):** Pin `mangosd.exe` to your P-core mask after boot (e.g. `(Get-Process mangosd).ProcessorAffinity = 0xFFFF` on 8P/16T) and keep the `High Performance` or `Ultimate Performance` power plan active.
- **Note on `Avg Diff` when idle:** When no client requesting a 1 ms multimedia timer (like `WoW.exe`) is open, Windows uses `15.6 ms` sleep-timer granularity, so healthy `< 50 ms` ticks may report a flat `60 ms` `Avg Diff` even while `[MapProf]` shows `~47 ms` actual map work.

---

## 2. Living World, Progression & Quality of Life

- **4-Phase Content Progression (`ContentPhase`):** Progress your realm naturally through Vanilla eras—Phase 1 (MC, Onyxia, Dire Maul, and original Patch 1.4 Rank 7–10 blue PvP sets), Phase 2 (+BWL, ZG, R12–13 epics, original R14 weapons, WSG bracers), Phase 3 (+AQ20/40 and AV *Don Rodrigo's Band*), and Phase 4 (+Naxxramas, Patch 1.11 PvP armor revamp, added R14 weapons, WSG leggings). Supports live `.reload config`.
- **Population-Scaled Respawns (`DynamicRespawn.*`):** When a quest hub or zone gets crowded with players and bots, normal/elite mobs, corpses, herbs, and mineral veins respawn faster—while keeping rares, world bosses, guards, instances, quest chests, and long-timer herbs (like Black Lotus) strictly protected.
- **Fair Classic Honor Ranking & 6 Stock Fixes:** Bots can help keep the PvP pool healthy without drowning out real players, thanks to `Honor.BotCpMultiplier`, `Honor.BotWeeklyCpCap`, and `Honor.DecayRate`. Also fixes 6 long-standing core Honor bugs—including the Jan 1–7 New Year calendar rollover underflow, double-counted rank points, missing decay for inactive ranked characters, online session overwrites during maintenance, and slow N+1 database loading.
- **Smart `.instance reset` & `.instance status`:** Real players can safely reset normal dungeons with a single command (or our companion minimap button addon). Pre-flight checks verify nobody is dead, in combat, or fighting a boss; everyone is cleanly moved outside the remembered entrance portal before resetting. `Instance.MaxPerHour` lets you keep the Blizzlike 5/hour cap or set `0` for unlimited resets—and bots are exempted from sharing your account's hourly cap.
- **Optional Free Talent Respecs (`NoResetTalentsCost`):** Lets players and pets reset talents for free when enabled.
- **Multi-Tap Mining Skill-Ups:** Every player mining a multi-tap vein gets their rightful skill-up chance once per vein respawn.
- **Protecting Escort NPCs from Autonomous Bots:** When a solo bot (or bot-only group with no real players) starts an escort or follower quest, it auto-completes behind the scenes while leaving the NPC untouched in place—so bots never drag away, despawn, or kill escort NPCs that real players are waiting on.
- **World PvP Town Defense Alerts:** When an enemy player attacks or kills a faction guard or town civilian, the core queues a thread-safe defense alert so nearby bots can rally to defend the town.
- **Reliable Flight Paths & Local Chat:** Keeps `General`, `LocalDefense`, and `Trade - City` synced properly when taking flight paths or manually joining channels, fixes fast short-hop route starts, prevents cross-map/battleground/opposite-faction Neutral FM flight glitches, and cleans up safely if a transfer fails.
- **Playerless Dungeon Runtime & Remote Combat Ticks:** Keeps bot AI running smoothly inside dungeons even when no real player is inside, updates creatures fighting distant bots at a configurable interval (`BotRemoteCombatUpdateInterval`), and supports one-way off-mesh cliff/waterfall drops (Wailing Caverns and Maraudon).
- **Reliable Warsong Gulch Flag Spawns:** Fixes a core dynguid remove-list race and `SpawnManager` timer bug that could leave a WSG base flag missing for 24 hours, blocks same-team/stale flag clicks, fixes the offline flag-carrier respawn typo, and adds a 5-second watchdog so WSG matches can never stall over a missing flag.

---

## 3. True 2005 Alterac Valley (`BattleGround.AV.ClassicMode`)

Choose between stock AV (`Mode 0`), War-Machine AV (`Mode 1`), or **True 2005 Patch 1.5 AV (`Mode 2`)**—all live-reloadable for the next match:

- **No-Reinforcement Tug-of-War (`Mode 2`):** Removes ticket bleed, sets 5-minute capture timers, strengthens guards/officers/bosses (`1.35×`), and triggers periodic Captain & General warcry buffs.
- **Elemental Lords (Ivus & Lokholar):** Full turn-in, escort, 10-player summoning circle ritual, staging, march, anti-kite leash, and automatic deadlock recovery if a summoner dies.
- **Wing Commanders & Air Strikes:** Captive rescue escorts, home-base fleet turn-ins, enemy-disarmable Sky Strike beacons, and orbiting elite flyers strafing enemies below.
- **Cavalry Charges & Infantry Ground Assaults:** Ram/Wolf taming and hide deliveries launch armor-tiered 8-rider Cavalry charges; mine supply quotas unlock armored Commando/Reaver infantry pushes.
- **Patch 1.5 Classics:** Korrak the Bloodrager and Winterax Trolls at Snowfall (with respawn lockout after capture), patrolling Mine Layers planting faction-safe Landmines, Master Engineer Zinfizzlex's autonomous Shredders, Syndicate Master Ryson's stealth-detection Eye, and 8 Racial Trophies with Bounty Hunter quests.
- **Boss-Room Anti-Exploit & `/bg` Tactical Nudges:** Keeps Vanndar/Drek'Thar and their Marshals/Warmasters linked (preventing split-pulling and >45y kiting), supports optional early-rush protection (`MinMatchTimeBeforeRushSec`), lets real players nudge bots via `/bg` keywords (plus GM `.debug av nudge`), cleans up all temporary war-machine spawns at match end, and logs per-instance AV tick profiling.

---

## 4. Classic Dungeon & Raid Script Fixes

Dozens of stock ScriptDevAI crashes, soft-locks, missing spawns, and broken boss phases have been fixed across Classic PvE:

- **13+ Classic 5-Man Dungeons:** Fixed Mr. Smite's chest loading and soft-lock in **Deadmines**; Voidwalker door persistence in **Shadowfang Keep**; Disciple death recovery and off-mesh chasm links in **Wailing Caverns**; Kelris/shrine wave guards in **BFD**; Thermaplugg null checks in **Gnomeregan**; Ward Keeper death guards in **RFK**; Whitemane's door soft-lock and save/load in **Scarlet Monastery**; gong mob filtering in **RFD**; Stone Keeper resets in **Uldaman**; Larva Spewer logging in **Maraudon**; Avatar flames and protector restores in **Sunken Temple**; Phalanx/Lyceum/bar patrol/Moira/door saves in **BRD**; Flamewreath loop, Emberseer wipe reset, and Drakkisath door in **BRS**; Dreadsteed crash and Ironbark reload in **Dire Maul**; Gandling side-room wipe resets in **Scholomance**; and Abomination iterator-erase crash, Postmaster/Black Guards persistence, Baron fallback, and Rat Trap fixes in **Stratholme**.
- **Classic Raid Script Fixes (Part 6):**
  - **Zul'Gurub:** Fixed High Priestess Mar'li using Venoxis's spell lists instead of her own.
  - **AQ20:** Fixed Ossirian wipe crystal cleanup and enabled Rajaxx's wave delay progression for waves 1–6 (not just wave 7).
  - **AQ40:** Kept the Twin Emperors entrance gate properly closed until Huhuran dies, and gave Eye Tentacles *Mind Flay* instead of *Hamstring*.
  - **Naxxramas:** Fixed Thaddius completion & Phase 1 add fake-deaths (which previously broke progression), swapped Four Horsemen Zeliek's inverted actions & guarded Shield Walls on HP%, reset Sapphiron's Icebolt counter between air phases, enabled Kel'Thuzad's `<40%` Phase 2 Guardians & broadcast texts, fixed Noth's Balcony Phases 2 & 3, and fixed Gothik's combat gate reopen & dead-player side check.
  - **BWL Access:** Allowed autonomous bots to use the *Orb of Command* (`GO 179879`) once BWL is unlocked by `ContentPhase`, while keeping the attunement quest strictly required for real players.

---

## 5. Core Stability, Crash & Memory Leak Fixes

- **MySQL Client Upgrade (`8.4.0.0 → 8.4.13.1 LTS`):** Eliminates the upstream MySQL Bug `#37202066` prepared-statement memory leak that was leaking ~350 MB over 20 minutes on busy servers.
- **Crash Fixes:** Resolved the logout/group-invite use-after-free crash (`Group::m_invitees`), the charmed `PlayerAI`/`UnitAI` mid-cast self-destruction crash, the `GameObject::SetFakeCaster` spell-cancel crash (e.g., trap casts after a temporary caster leaves), and `World::CleanupsBeforeStop` shutdown races.
- **Gameplay & Log Hygiene:** Fixed stale `Mail::has_items = 1` flags on gold-only/emptied mail, cleaned up orphaned `item_loot` rows on buyback purge/delete, hardened Guild Charter petition checks, restored SFK *Haunting Spirits* (`7057`) summons, prevented blank Paladin *Judgement* casts (`20271`), stopped non-trap unlock abuse on trap GameObjects, fixed `npc_garments_of_questsAI` escort spam, fixed *Defias Overseer* summon path errors, added missing continent/Hyjal graveyards, and added `shared_mutex` locks to Guild and Group maps.
- **Windows Console Freeze-Proofing (`src/mangosd/Main.cpp`):** Automatically disables Windows Console QuickEdit Mode on startup so accidental clicks inside the `mangosd.exe` console window cannot enter `"Select"` mode and stall `stdout` / `WorldRunnable`.

---

## 6. Custom SQL Migrations (`sql/custom/`)

Apply to the world database (`classicmangos`) as needed (except `m2a_bot_social_memory.sql`, which targets `classiccharacters` and also auto-creates on boot). All scripts are designed to be idempotent:

| SQL File | Purpose |
|---|---|
| `pvp_content_phase_vendors.sql` | Restores original Patch 1.4 Rank 7–10 PvP vendor sets for `ContentPhase` gating (phases 1–3). |
| `av_phase0_foundations.sql` | Epic AV step 1: turn-in/loot conditions, mine crate gating, NPC gossip flags, Warmaster Garrick spawn. |
| `av_phase2_elementals.sql` | Epic AV step 2: Ivus & Lokholar boss/summoner bindings, rituals, and Thurloga gossip menu. |
| `av_phase3_warmachine.sql` | Epic AV step 3: Wing Commanders, Beacons, Cavalry, Ground Assaults, gossip menus, and quest conditions. |
| `av_phase4_patch15.sql` | Epic AV step 4: Korrak, Mine Layers, Zinfizzlex/Shredders, Ryson/Eye, patrols, and 8 Racial Trophy quests. |
| `av_phase5_polish.sql` | Epic AV step 5: Boss-room Marshal/Warmaster aggro linking and Horde *Empty Stables* rep parity. |
| `wc_travelnodes_offmesh_links.sql` | Adds navmesh-verified Wailing Caverns chasm jump/drop bot travel links. |
| `r3_graveyard_and_deadmines_fixes.sql` | Adds Map 0/1 graveyard fallbacks, Mount Hyjal graveyard link, and fixes Defias Overseer spawn pathing. |
| `raid_mechanics_fixes.sql` | Starts AQ40's Twin Emperors gate closed until Huhuran falls and fixes Eye Tentacle *Mind Flay*. |
| `m2a_bot_social_memory.sql` | **(`classiccharacters`, auto-created on boot):** Creates `ai_playerbot_profile`, `ai_playerbot_social`, `ai_playerbot_memory`, and `ai_playerbot_guild_culture` for Phase 2 persistent bot identity, social graph, episodic memory, and autonomous bot guild culture. |

---

## 7. Quick-Start `mangosd.conf` Options

All options below are documented in `src/mangosd/mangosd.conf.dist.in` with their stock upstream defaults.

| Key | C++ Default | Recommended (1,500+ Bots) | Purpose |
|---|---|---|---|
| `MapUpdate.Threads` | `3` | `8` | Parallel map update threads |
| `mmap.preload` | `0` | `1` | Preload navmeshes (**required** for `AiPlayerbot.SenseThreads > 0`) |
| `BotRemoteCombatUpdateInterval` | `0` | `200` | Update interval (ms) for distant bot combat & pets/totems |
| `ContentPhase` | `4` | `1`–`4` | Realm progression gate (`1`=MC/Ony/DM .. `4`=Naxx) |
| `NoResetTalentsCost` | `0` | `0` or `1` | Free player and pet talent resets |
| `Instance.MaxPerHour` | `5` | `0` or `5` | Normal dungeon resets/entries per hour (`0`=unlimited) |
| `TaxiFlightChatFix` | `0` | `1` | Restore local chat channels cleanly after taxi flights on 1.12.1 |
| `DynamicRespawn.Enabled` | `0` | `1` | Speed up crowded overworld mob & corpse respawns |
| `Rate.Creature.Respawn` | `1.0` | `1.0` | Base creature respawn multiplier |
| `DynamicRespawn.Range` | `150.0` | `120.0` | Radius (yd) to count nearby players and bots |
| `DynamicRespawn.Threshold` | `1` | `6` | Nearby pop before creature speedup begins |
| `DynamicRespawn.ScalePerPlayer` | `0.5` | `0.15` | Speedup per extra player/bot |
| `DynamicRespawn.MinTime` | `15` | `65` | Minimum creature respawn floor (sec) |
| `DynamicRespawn.LootedCorpseDelay` | `8` | `12` | Looted corpse decay floor (sec) |
| `DynamicRespawn.UnlootedCorpseMin` | `35` | `65` | Unlooted corpse decay floor (sec) |
| `DynamicRespawn.ResourceEnabled` | `0` | `1` | Speed up herb and ore respawns in busy zones |
| `Rate.Resource.Respawn` | `1.0` | `1.0` | Base resource node respawn multiplier |
| `DynamicRespawn.ResourceThreshold` | `10` | `10` | Zone pop before resource speedup begins |
| `DynamicRespawn.ResourceScalePerPlayer` | `0.04` | `0.04` | Resource speedup per extra zone player |
| `DynamicRespawn.ResourceMaxSpeedup` | `4.0` | `4.0` | Max speedup for normal herb/mine nodes |
| `DynamicRespawn.ResourceMinTime` | `75` | `75` | Minimum respawn floor for normal nodes (sec) |
| `DynamicRespawn.ResourceRareThresholdSec` | `1800` | `1800` | Threshold identifying rare nodes like Black Lotus (sec) |
| `DynamicRespawn.ResourceRareMaxSpeedup` | `2.0` | `2.0` | Max speedup cap for rare nodes |
| `DynamicRespawn.ResourceRareMinTime` | `1800` | `1800` | Minimum respawn floor for rare nodes (sec) |
| `BattleGround.AV.ClassicMode` | `0` | `2` | AV mode (`0`=stock, `1`=War-Machine, `2`=True 2005 Patch 1.5) |
| `BattleGround.AV.EnableReinforcements` | `-1` | `-1` | Tickets (`-1`=inherit: on Mode 0/1, off Mode 2; `0`/`1`) |
| `BattleGround.AV.CaptureTimerSeconds` | `0` | `0` | Capture time (`0`=inherit: `240s` Mode 0/1, `300s` Mode 2) |
| `BattleGround.AV.EnableWarMachine` | `-1` | `-1` | War-machine turn-ins/buffs/bosses (`-1`=inherit Mode `>=1`) |
| `BattleGround.AV.EnableKorrak` | `-1` | `-1` | Korrak & Winterax at Snowfall (`-1`=inherit Mode `2`) |
| `BattleGround.AV.EnableLandmines` | `-1` | `-1` | Patrolling Mine Layers & traps (`-1`=inherit Mode `2`) |
| `BattleGround.AV.EnableShredders` | `-1` | `-1` | Zinfizzlex & autonomous Shredders (`-1`=inherit Mode `2`) |
| `BattleGround.AV.EnableSyndicate` | `-1` | `-1` | Ryson & stealth-detection Eye (`-1`=inherit Mode `2`) |
| `BattleGround.AV.EnableRacialTrophies` | `-1` | `-1` | 8 racial corpse-loot trophies (`-1`=inherit Mode `2`) |
| `BattleGround.AV.NpcStrengthMultiplier` | `0.0` | `0.0` | AV NPC HP+damage mult (`0.0`=inherit: `1.0` / `1.35` Mode 2) |
| `BattleGround.AV.QuotaScalePercent` | `100` | `100` | Turn-in quota scale percentage (`10..500`, `100`=authentic) |
| `BattleGround.AV.SwellOfSoulsMode` | `1` | `1` | Boss kill-growth (`0`=off, `1`=Lokholar only, `2`=both) |
| `BattleGround.AV.MinMatchTimeBeforeRushSec` | `0` | `0` | Optional early-rush boss protection timer (sec, `0`=off) |
| `Honor.BotCpMultiplier` | `1.0` | `0.25` | Scales autonomous bot Honor CP gain (players unaffected) |
| `Honor.BotWeeklyCpCap` | `0` | `100000` | Caps weekly bot standing CP (`0`=uncapped) |
| `Honor.DecayRate` | `0.20` | `0.10`–`0.20` | Weekly Classic Honor RP decay rate (Blizzlike `0.20`) |

---

## 8. Technical Commit & Architecture Reference

<details>
<summary>Technical Commit & Architecture Changelog (Click to Expand)</summary>

## 4. Bug Fixes

| Issue | Commit | Summary |
|---|---|---|
| [`#1`](https://github.com/siactive/mangos-classic/issues/1) | `4b83e18fa` | Defer cross-map `ObjectAccessor::ConvertCorpseForPlayer` mutations to `targetMap->GetMessager()` so parallel continent sense never hits `IsReadOnlySenseActive()` asserts. |
| [`#2`](https://github.com/siactive/mangos-classic/issues/2) | `74dbb7b36` | Allow gather skill-ups in `Spell::EffectOpenLock` on refilled multi-tap mineral veins (`GetUseCount() > 0 && GetLootState() == GO_READY`) once per player via `IsInSkillupList`, and transition `GO_READY` -> `GO_ACTIVATED` in `Spell::SendLoot`. |
| [`#3`](https://github.com/siactive/mangos-classic/issues/3) | `3a23b6de6` | Guard `Player::UpdateAI` with `IsInWorld()` after `Player::Update` inside `Map::Update`. |
| [`#4`](https://github.com/siactive/mangos-classic/issues/4) | `c20d90559` | Guard unloaded-grid relocations, join `AhBot` workers before `World` stops, and guard Windows hidden-console CLI input with `GetConsoleMode`. |
| — | `2da502130` | Track `GAMEOBJECT_TYPE_FISHINGNODE` in `NeedsBotRespawnTracking` and resolve `TARGET_LOCATION_CASTER_FISHING_SPOT` via DB `skill_fishing_base_level` + first valid water/LoS spot. |
| — | `d2bf68578` | Dispatch `UpdateLocalChannels` to the World thread and snapshot/restore local chat channels across taxi flights. |
| — | `996887eef` | Add `World::IsVendorItemUnlockedByContentPhase` and enforce `ContentPhase` gating in `Player::CanSeeVendorItem` / `BuyItemFromVendor`. |
| — | `1d36d5289` | Keep bot AI and nearby cells active in playerless `IsDungeon()` instances; add `std::recursive_mutex` + two-pass priority + null/UAF guards in `LFGQueue` and multi-bit role priority in `LFGMgr`. |
| — | `fb5b95206` | Fix comma-operator filter in `TerrainBuilder::loadOffMeshConnections`, add 1-way `dir`, fix `PathFinder::findSmoothPath` (`newStartPos`/`newEndPos`), and add WC/Maraudon drops. |
| — | `d0e235ada` | **Batch A:** Teleport master-following pets in `FollowMovementGenerator::Move` across `> 15y` Z-drops, `> 60y` detours, `PATHFIND_INCOMPLETE`, or multi-hop `> 10y` LoS trims once master lands. |
| — | `c0491b373` | **Batch C:** Exempt `GetPlayerbotAI()` bots from shared account 5/hr instance caps (`CanEnterNewInstance`/`AddNewInstanceId`/DB timers) under `ENABLE_PLAYERBOTS`. |
| — | `a740a85b3` | Re-send `MakeYouJoined` for built-in (`IsConstant()`) channels in `Channel::Join` and `Player::RestoreTaxiLocalChannels` to fix 1.12.1 taxi/manual `/join` desync; auto-complete `npc_escortAI`/`FollowerAI` quests for autonomous bots (`ENABLE_PLAYERBOTS`) with `BotEscortCreatureStateGuard` restoring NPC state cleanly. |
| — | `4831276e1` | Clear `RemoveTimedQuest` + `m_timer = 0` + quest slot timer on auto-completed timed bot escorts (e.g., *Mist* `938`) and skip re-arming completed timed-quest timers for bots in `Player::_LoadQuestStatus`. |
| — | `5cb0887c2` | Default-initialize `Mail::has_items = false` (`src/game/Mails/Mail.h`), explicitly assign `m->has_items = has_items;` in `MailDraft::SendMailTo` (`src/game/Mails/Mail.cpp`), and reset `has_items = false` in `Mail::RemoveItem` when `items.empty() && !mailTemplateId` so gold-only and collected AH mails never persist with stale `has_items = 1`. |
| — | `ce0a50feb` | Guard `WorldSession::HandleOfferPetitionOpcode` (`src/game/Entities/PetitionsHandler.cpp`) on `_player->GetGuildId() == 0`, held petition item (`GetItemByGuid`), `player != _player`, and matching `petition.ownerguid` before sending `SMSG_PETITION_SHOW_SIGNATURES` (eliminating orphaned Guild Charter petition error spam), and expose O(1) `GuildMgr::GetGuildsCount()` (`src/game/Guilds/GuildMgr.h`) for thread-safe guild-cap checks. |
| — | `a49fa6ac5` | **Taxi & Flight Master Core Bugfixes (`Player.{h,cpp}`, `Taxi.cpp`, `PathMovementGenerator.cpp`):** (1) **Fast Segment-0 Skip-Start (`Player::OnTaxiFlightUpdate`):** root cause was `Unit::UpdateSplineMovement` advancing past `wpt[1]` before `i_motionMaster.UpdateMotion` on FMs with `d(FM, wpt[1]) < 32 * diff / 1000` (29 routes/15 FMs `<100ms`, 85 routes/36 FMs `<200ms`), making `start = (!waypointIndex && !GetCurrentWaypoint())` false and skipping `next = 0` (`OnTaxiFlightRouteStart` fare deduction & `m_locationIndex` sync); fixed via `start = !GetCurrentWaypoint()` with `waypointIndex >= current` & `waypointIndex < map.size()` bounds checks. (2) **Free/Non-Commercial Taxi Cost (`Player::ActivateTaxiPathTo`, `Taxi::Tracker::AddRoute`/`UpdateRoute`):** added optional `bool freeFlight = false` (real players unchanged; eliminates PlayerBots `SetMoney` hacks), initialized `Route.cost = 0` for `!commercial` routes regardless of `LongFlightPathsPersistence`, guarded `ModifyMoney` on `cost > 0`, and clamped `m_cost` subtraction against uint32 underflow. (3) **Cross-Map / BG / Neutral-FM Faction Validation (`Player::ActivateTaxiPathTo`, `Taxi::Tracker::AddRoute`):** validate every destination `nodes[i]` (`i >= 1`) against missing/cross-map/instanceable NPC routes and out-of-BG battleground destinations (blocking AV map-30 paths `314`/`383` while preserving scripted `SPELL_EFFECT_SEND_TAXI` flights), and require explicit own-faction `MountCreatureID[teamIdx]` on both `from` and `to` nodes when `requireModel` is true (working around `ObjectMgr::GetTaxiMountDisplayId`'s opposite-faction fallback on Neutral FMs Ratchet/Marshal's Refuge). (4) **Failed Cross-Map / Spline Resume Cleanup (`PathMovementGenerator.cpp`, `Player::OnTaxiFlightSplineUpdate`):** moved `if (GetMountID()) OnTaxiFlightSplineEnd()` into the same-map branch so cross-map transitions don't prematurely set `TRACKER_TRANSFER` and skip `TeleportTo`, and eject/clear tracker cleanly on failed `TeleportTo`, stuck `TRACKER_TRANSFER`, or failed `Move(unit)` launch. |
| — | `44d91e628` | **GameObject `SetFakeCaster` Use-After-Free & `Spell::cancel` Null-Deref Fix (`Spell.{h,cpp}`):** Track `ObjectGuid m_fakeCasterGuid` in `Spell::SetFakeCaster()` and re-resolve `m_caster` via `Spell::UpdateFakeCasterPointer()` inside both `Spell::UpdatePointers()` and `Spell::cancel()` (clearing `m_caster = nullptr` if the temporary/fake caster logged out, teleported, despawned, or `m_trueCaster` left world); guard `m_caster` in `Spell::cancel()` (`GetSpellModOwner()` and `SPELL_STATE_LANDING`/`SPELL_STATE_CHANNELING` cleanup), `Spell::DoSpellHitOnUnit` (`IsVisibleForOrDetect`), and `~SpellEvent` error logging. Fixes `C0000005` crashes when a pending `GameObject::CastSpell` cast (e.g., cast-time trap `Tharnarun's Cure` `177187` / spell `9457` or UBRS `Rookery Egg Spawner` `175622`) resumes or aborts after its temporary caster has been freed. |
| — | `8112e971a` | **AV Phase 0+1 (`av-epic`):** Wire `Player::RewardQuest` → `BattleGround::HandleQuestComplete`; fix `BattleGroundAV::HandleQuestComplete` (node 6 Frostwolf Hut, slot `[3]`, Mine Supplies `28` OR `7`, latched scaled quotas) and `PopulateNode` active-defender despawn; fix `Conditions.cpp` (`CONDITION_PVP_SCRIPT` missing from `IsValid()` / `TARGET_PLAYER`, swapped indices `5`/`6` breaking `CONDITION_TEAM` on `Corpse*`); implement `IsConditionFulfilled`, mine crate chest guards, 13 `BattleGround.AV.*` configs, Captain/Warcry buffs, LT/Cmdr rewards, NPC scaling, 17-getter `SenseThreads`-safe query API, and `sql/custom/av_phase0_foundations.sql` (`60001..60005`). |
| — | `450839d78` | **AV Phase 2 (`av-epic`):** Implement 8-state deadlock-proof Elemental Boss state machine + `GetElemental*Pos` `SenseThreads` getters in `BattleGroundAV.{h,cpp}`; add `battleground_av.cpp` (`npc_av_elemental_summoner`, `boss_av_elemental_lord`, `event_av_summon_elemental`, `SwellOfSoulsMode`, anti-kite leash & OOC stuck recovery) registered in `ScriptLoader.cpp`; add Creature-owned BG summoning ritual support & telemetry in `GameObject.cpp`, Map 30 guard auto-aggro suppression in `Relations.cpp`, and idempotent `sql/custom/av_phase2_elementals.sql` (`60006`, `gossip_menu 60100`, EventAI cleanup). |
| — | `2da2707e0` | **AV Phase 3 (`av-epic`):** Implement Wing Commanders & Air Strikes (`WC_CAPTIVE..WC_DEFEATED`, 6 Spell Focus GOs, `npc_av_wing_commander` passive `1.35×` escape sprint + `120s` respawn + `1× BHU`/`25` rep/*Fallen Sky Lords* credit, `event_av_beacon_plant`, `60s` arming & enemy-only `CanPlayerDisarmBeacon`/`go_av_airstrike_beacon` disarm, `<= 3`/side `npc_av_aerial_unit` elevated `4s`-GCD strafing), Cavalry Charges (`npc_av_tameable_mount` `21866/21794` + `21863/21827` + `AreaExploredOrEventHappens` + `<= 10` visuals, `npc_av_cavalry_commander`, `8×` tier-scaled `13576`/`13440`), Ground Assaults (`npc_av_quartermaster`, `npc_av_ground_assault_marshal`, `6×` Commandos/Reavers + `2×` Rangers/Outrunners via `npc_av_war_assault_unit`), 6 new `SenseThreads` getters, and idempotent `sql/custom/av_phase3_warmachine.sql` (`178547`/`178549`, `60007..60009`, `60101..60107`, EventAI cleanup). |
| — | `12fc0c657` | **AV Phase 4 (`av-epic`):** Fix `CONDITION_RACE_CLASS` `Corpse*` UB/crash (`Conditions.cpp`) and creature-owned trap enemy visibility (`GameObject.cpp`); explicitly init `m_activeEvents[70..74]` in `BattleGroundAV::Reset()` for Mode 0/1 isolation; implement Korrak Snowfall respawn lockout, unowned `8/side` faction-safe Landmines (`179324`/`179325`), dual-path Zinfizzlex autonomous Shredders (`13416`/`13378`, `20` Scraps / `10` Supplies, `10m` CD), Ryson's Eye (`13221` + `21403`), `AV_COND_RACIAL_TROPHIES_ENABLED = 23`, 12 new `SenseThreads`-safe getters, 7 ScriptDevAI scripts (`boss_av_korrak`, `npc_av_winterax_troll`, `npc_av_mine_layer`, `npc_av_zinfizzlex`, `npc_av_shredder`, `npc_av_ryson`, `event_av_ryson_eye`), and idempotent `sql/custom/av_phase4_patch15.sql` (Events `70..74`, `60010..60028` 8 Racial Trophies + 16 Bounty Hunter quests, Korrak/Defusing/Ryson repairs). |
| — | `50119c51f` | **AV Phase 5 (`av-epic`):** Implement boss-room `45y` leash & split-pull guard (`UpdateBossRoomGuards` preserving EventAI on Vanndar/Drek'Thar/Marshals/Warmasters/Drakan/Duros), real-player `/bg` tactical nudge POD API (`AVTacticalNudgeType`, 10s dedupe, `120s` auto-expiry, `SenseThreads`-safe getters), `MinMatchTimeBeforeRushSec` wiring (`GetMatchElapsedSec`, `IsEarlyRushProtected`), `CleanupAllWarMachineEntities()` in `EndBattleGround()`, thread-safe per-`Map` instance `60s` `[MapProf] Map 30 (AV inst=%u)` profiling (`Map.{h,cpp}`), GM/SOAP `.debug av nudge` command (`Chat.{h,cpp}`, `debugcmds.cpp`), and idempotent `sql/custom/av_phase5_polish.sql` (AC `#10460` `creature_linking_template` `flag |= 2` on 10 rows + Horde `7001` Orgrimmar `+10` rep parity) + `av_phase0_foundations.sql` re-run guard & `av_phase3_warmachine.sql` comment fix. |
| — | `646675259` | **`CAN_WIELD_LOOT` Spawn Pre-Roll Assignment & Warlock Demon Grimoire Validation (`Creature.cpp`, `LootMgr.{h,cpp}`, `Spell.cpp`):** (1) Added `Loot::FinalizeSpawnLoot(Player*)` / `Loot::ApplyLootRights()` so spawn-time pre-rolled `CAN_WIELD_LOOT` corpse loot defers lootable/fake-loot flags and loot-recipient/group rights until death (`Creature::PrepareBodyLootState`, honoring `CAN_BE_MULTITAPPED`); (2) added `IsLearnPetSpellValidForPet()` in `Spell::CheckCast()` to validate Warlock Demon Grimoire learn spells against `SKILL_PET_IMP` / `SKILL_PET_FELHUNTER` / `SKILL_PET_VOIDWALKER` / `SKILL_PET_SUCCUBUS` pet families. |
| — | `4bb4fb7a0` | **Off-Mesh Connection Flag Normalization, WC Disciple Escort Recovery & TravelNode Links (`MoveMap.cpp`, `TerrainBuilder.cpp`, `wailing_caverns.cpp`, `wailing_cavernsScripts.cpp`, `sql/custom/wc_travelnodes_offmesh_links.sql`):** Normalize loaded `DT_POLYTYPE_OFFMESH_CONNECTION` polygons with `flags == 0xFF` to `NAV_GROUND` in `MMapManager::loadMap()` and bake `NAV_AREA_GROUND`/`NAV_GROUND` in `TerrainBuilder` so Detour ground filters traverse off-mesh drops; report `TYPE_DISCIPLE = FAIL` in `npc_disciple_of_naralexAI::JustDied()` and block `FAIL -> SPECIAL` promotion in `instance_wailing_caverns::SetData()` while the Disciple is dead; add `sql/custom/wc_travelnodes_offmesh_links.sql` bridging Skum (`1242`) -> Lord Serpentis (`866`) -> WC Entrance (`1660`) / Kresh (`817`) across the WC chasm. |
| — | `04d59329a` | **Multi-Threaded Guild & Group Map Locking (`GuildMgr.{h,cpp}`, `ObjectMgr.{h,cpp}`):** Added `mutable std::shared_mutex` guards (`m_guildMapMutex`, `m_groupMapMutex`) around `AddGuild`/`RemoveGuild` and `AddGroup`/`RemoveGroup` (`unique_lock`) and concurrent read accessors (`shared_lock`) to prevent heap/RB-tree corruption across `MapUpdater` and `BotSenseTaskPool` threads. Paired with `siactive/playerbots@82324a13`. |
| — | `3e15111d2` | **Bot Gold Multiplier & `Server.log` Error Cleanup (`LootMgr.cpp`, `Player.cpp`, `PathMovementGenerator.cpp`, `LootHandler.cpp`, `BattleGround.cpp`, `Pet.cpp`, `SpellAuras.cpp`):** Scaled mob-loot (`Loot::SendGold`) and positive quest-reward (`Player::RewardQuest`) copper by `AiPlayerbot.RandomBotGoldMultiplier` for autonomous random bots only (default `1.0`); stopped active splines directly in `TaxiMovementGenerator::Initialize` (lazy empty `m_path`); suppressed `Player::AddCooldown` errors on 0-duration active cooldowns; downgraded `HandleLootMoneyOpcode` `!pLoot` race to `DEBUG_LOG`; skipped missing Classic DBC spells (`43475/43483/43484`) in `BattleGround::RewardQuestComplete`; repaired `pet_number == 0` in `Pet::LoadPetFromDB`/`SavePetToDB` and deleted corrupt `id = 0` rows; and guarded 5 `TeamForRace` calls in `HandleAuraModShapeshift` against `race == 0` creatures. Paired with `siactive/playerbots@339047f6`. |
| — | `80d01e5e6` | **MySQL Client Upgrade (`8.4.0.0 → 8.4.13.1 LTS`, `dep/lib/`):** Replaced bundled Windows `libmysql.dll`, `libmysql.lib`, and `dep/lib/include/mysql/*` across all 4 MSVC configs to fix upstream **MySQL Bug #37202066** (`MySqlPreparedStatement::bind` → `mysql_stmt_bind_param`/`mysql_stmt_bind_named_param` `stmt->mem_root` memory leak). Verified live via 20-minute `AllocWatch`: leak dropped from `348.3 MB` → `0.00 MB` (`0` hits), `AllocWatch` total flatlined (`+1.09 MB` in last 5m), and `PrivateUsage` dropped `-383.1 MB` at T+20m. |
| — | `8abc22786` | **`Group::m_invitees` Use-After-Free Crash Fix (`WorldSession.cpp`, `Player.cpp`, `Group.cpp`):** Moved `_player->UninviteFromGroup()` outside `#ifndef ENABLE_PLAYERBOTS` in `WorldSession::LogoutPlayer()` (keeping only `RemoveFromGroup()` guarded), and added destructor safety nets calling `UninviteFromGroup()` in `Player::CleanupsBeforeDelete()` and `RemoveAllInvites()` in `Group::~Group()`. Eliminates recurring `0xc0000005` read-at-`0x19` `_Erase_tree()` crashes (`c2ddf48d` Dec 25, `c23606c3` Dec 27) caused by dangling `Player*` entries zeroed at `m_originalGroup+0x30` after LFH recycled freed `Player` pages into `0x80`-byte `std::map` nodes. Paired with `siactive/playerbots@713745e7`. |
| — | `923db7879` | **Deadmines Mr. Smite Chest Grid-Load & SFK `TYPE_VOIDWALKER` Persistence (`boss_mr_smite.cpp`, `instance_shadowfang_keep.cpp`):** (1) `boss_mr_smiteAI::PhaseEquipStart()` now calls `GetSingleGameObjectFromStorage(GO_SMITE_CHEST, true)`, loads grid `(2.7f, -781.6f)` and retries if the chest GO is unloaded, always transitions `m_uiPhase = PHASE_EQUIP_NULL`, and falls back to `(1.1f, -780.7f, 9.8f)` if still absent—eliminating `SD2Errors.log` `GO_SMITE_CHEST` lookup spam and phase-transition soft-locks; (2) `instance_shadowfang_keep::GetData()` adds `case TYPE_VOIDWALKER: return m_auiEncounter[5];` and `Load()` restricts `IN_PROGRESS → NOT_STARTED` cleanup to `i < 5` while restoring `m_auiEncounter[5] = 4` when `m_auiEncounter[2] == DONE`, preventing Arugal's Voidwalker door counter from breaking on save/reload. Paired with `siactive/playerbots@64507cd4`. |
| — | `26e1eda4e` | **All 14 Future Classic Dungeons ScriptDevAI Crash, Soft-Lock & `SD2Errors.log` Fixes (23 files across 13 dungeons; paired with `siactive/playerbots@4b8e065d`):** BFD (`GetPlayerInMap()` Kelris-corpse fallback, `MAX_FIRES` OOB & wave-timer guard), Gnomeregan (explosive list clear guard & Thermaplugg null checks), RFK (`uint8` underflow & Ward Keeper guard), SM (post-res Whitemane door soft-lock fix, `Save`/`Load`, `JustSummoned`), RFD (`IsTemporarySummon()` gong mob filter), Uldaman (`m_uiStoneKeepersFallen` reset & `SPECIAL` load guard), Maraudon (`GO_LARVA_SPEWER` `skipDebugLog`), Sunken Temple (Avatar Eternal Flame `SPELL_SUPPRESSION` check before `GO_FLAG_NO_INTERACT`, protector underflow & reload restores), BRD (`Load()` `TYPE_IRON_HALL - 1` off-by-one, `m_auiEncounter[7]` save, door restores, `HandleBarPatrol(0)` `break;`, Phalanx door open, Lyceum `DONE` guard, `m_phase` init, Moira null-check), BRS (Flamewreath `IN_PROGRESS` loop fix, Emberseer `16048` wipe reset, Drakkisath door restore), Dire Maul (`TYPE_DREADSTEED` null-deref crash fix, `NPC_OLD_IRONBARK → 14241` reload fix, `skipDebugLog`), Scholomance (`DoSpawnGandlingIfCan` `skipDebugLog`, wipe side-room reopen & add cleanup), and Stratholme (`m_abominationGUIDs` safe iterator-erase crash fix, `TYPE_BLACK_GUARDS`/`TYPE_POSTMASTER` `GetData`/`Save`/`Load`, Baron `GetPlayerInMap()` fallback, Rat Trap underflow, `Z=134.18f`). |
| — | `a74a56131` | **`CastSpell: unknown spell id 0` Fixes — `Haunting Spirits` (`7057`) & Paladin `Judgement` (`20271`) (`SpellAuras.cpp`, `Paladin.cpp`):** (1) Restored Classic `7067` (*Summon Haunting Spirit*) fallback in `Aura::PeriodicDummyTick()` (`case 7057`) when `m_modifier.m_amount <= 0` (Classic 1.12.1 `spell_template` has `EffectBasePoints1 = 0`, whereas a 2011 WotLK backport replaced hardcoded `7067` with `m_modifier.m_amount`, breaking SFK `Haunted Servitor` spirit summons and spamming `Server.log`); (2) added `spell_judgement::OnCheckCast()` requiring an active judgeable Seal (`SPELL_AURA_DUMMY` with `IsSealSpell && EFFECT_INDEX_2 && CalculateSimpleValue(EFFECT_INDEX_2) > 1`, returning `SPELL_FAILED_CASTER_AURASTATE` otherwise) and guarded `caster->CastSpell(unitTarget, spellId2, ...)` with `if (spellId2)`. |
| — | `a5bcf07c0` | **Charmed `PlayerAI` / `UnitAI` Mid-Cast Destruction Use-After-Free Crash Fix (`PlayerAI.cpp`, `UnitAI.cpp`):** When a charmed bot casts a spell that synchronously ends charm, `Unit::RemoveCharmedBy()` → `Player::DeleteCharmInfo()` → `CharmInfo::~CharmInfo()` destroys `m_ai` (`PlayerAI`) while `PlayerAI::ExecuteSpells()` / `UnitAI::DoCastSpellIfCan()` / `UnitAI::UpdateAI()` are still on the stack, causing `std::bad_function_call` / UAF crashes. Initialized `m_executeTargetChange(false)` in `PlayerAI::PlayerAI()`, null-checked `data.targetFinder`, saved `Player* const player = m_player` on the stack, and exited immediately if `player->AI() != this` after `AttackStart()` and `DoCastSpellIfCan()`; similarly guarded `UnitAI::DoCastSpellIfCan()` after `CastSpell()` and `UnitAI::UpdateAI()` after `UpdateTimers()`, `UpdateEventTimers()`, `ExecuteActions()`, and `UpdateSpellLists()`. |
| — | `cfcdc027f` | **Wave 1 Core — Classic Honor 6-Bug Fix & Fairness Configs, `item_loot` Leak Fix & Trap `lockType` Guard (`World.{h,cpp}`, `ObjectMgr.{h,cpp}`, `Formulas.h`, `Player.{h,cpp}`, `Item.cpp`, `Spell.cpp`, `mangosd.conf.dist.in`; paired with `siactive/playerbots@f353232d`):** (1) **Honor Calendar Date Rollover & Half-Open Window (`World.{h,cpp}`):** replaced unsafe static `localtime()` & raw `-7` subtraction (Jan 1–7 New Year underflow on `(tm_year << 16) \| tm_yday`) with thread-safe `ShiftPackedDate(uint32, int32)` via noon `mktime()`, converted standing queries from 8-day inclusive `BETWEEN` to 7-day half-open `[dateBegin, dateEnd)`, self-healed legacy invalid day-of-year in `InitServerMaintenanceCheck()`, and moved maintenance/standing boot init right after `sPlayerbotAIConfig.Initialize()`; (2) **Honor Standing Pass-by-Ref, Double-Add, Inactive Decay, Online Clobber & O(N) Perf (`ObjectMgr.{h,cpp}`, `Formulas.h`, `Player.{h,cpp}`):** changed `GetStandingListBySide` to return `HonorStandingList&`, removed double-addition of `rpEarning` in `FlushRankPoints`, added weekly decay for inactive ranked chars (`stored_honor_rating > 0`), saved online sessions *before* maintenance flush and pushed updated RP via `Player::OnHonorMaintenanceFlush()`, replaced N+1 SQL in `LoadStandingList` with a single `GROUP BY`/`HAVING` query + `std::shared_mutex`-guarded O(1) flat vectors/guid maps, guarded `CalculateRpEarning` against `i == 0` and `denom <= 0` (`NaN`), and added live-reloadable `Rate.Honor` + `Honor.BotCpMultiplier` (default `1.0`), `Honor.BotWeeklyCpCap` (default `0`), and `Honor.DecayRate` (default `0.20`); (3) **Orphaned `item_loot` Leak (`Player.cpp`, `Item.cpp`):** deleted `item_loot` when `HasSavedLoot()` in buyback purge (`_SaveInventory`) and `Item::DeleteFromDB()`; (4) **Trap `lockType` Defense (`Spell.cpp`):** rejected non-`NONE`/`DISARM_TRAP`/`OPEN_ATTACKING` lockTypes on `GAMEOBJECT_TYPE_TRAP` in `Spell::CanOpenLock`. |

---

## 4b. Tracks 1–5 Audit Remediation (`2d79779ba`, `living-azeroth`)

Paired with `siactive/playerbots@eb9097cf`.

- **WSG Dropped-Flag Getter Exposure (`src/game/BattleGround/BattleGroundWS.h`):** Made `GetDroppedFlagGuid(Team)` and `GetFlagState(Team)` public on `BattleGroundWS` so PlayerBots can detect and recover dropped Warsong Gulch flags (`BG_WS_FLAG_STATE_ON_GROUND`).
- **Phase 1->2 `shouldUpdateBot` Propagation (`src/game/Maps/Map.cpp`):** Recorded Phase 1 `shouldUpdateBot` per bot in `s_phase1ShouldUpdate` and passed `(sPlayerbotAIConfig.disableBotOptimizations ? false : !shouldUpdateBot)` as `minimal` into `UpdateAIPreSense` during parallel continent sense without duplicating distance checks.
- **ScriptDevAI `npc_garments_of_questsAI` Fix (`src/game/AI/ScriptDevAI/scripts/world/npcs_special.cpp`):** Cleared `m_bCanRun = false` and guarded `Start(true)` on `!HasEscortState(STATE_ESCORT_ESCORTING)` (plus early-return when already escorting), eliminating repeated `EscortAI attempt to Start while already escorting` `SD2Errors.log` spam.
- **Defias Overseer Summon Path & Graveyard Fallbacks (`src/game/Entities/Object.cpp`, `sql/custom/r3_graveyard_and_deadmines_fixes.sql`):** Set `WAYPOINT_MOTION_TYPE` automatically in `WorldObject::SummonCreature` when `settings.pathId != 0 && settings.movegen == -1`, paired with idempotent `sql/custom/r3_graveyard_and_deadmines_fixes.sql` (`creature_template.entry = 634` `MovementType = 0` preserving `guid = 3600200`'s 26-point path and `dbscripts_on_go_template_use` `17155` `PathId = 1` while stopping `dbscripts_on_event 619` `waypoint path 0` errors, plus `game_graveyard_zone` Map 0/1 fallbacks and Zone `616` Mount Hyjal link `(511, 616, 0, 0)`).

---

## 4c. Part 6 Classic Raid Mechanics — ScriptDevAI, DB & Portal Access Fixes (`944b371f3`, `living-azeroth`)

Paired with `siactive/playerbots@bbc894d9`.

- **Zul'Gurub Mar'li Spell Lists (`src/game/AI/ScriptDevAI/scripts/eastern_kingdoms/zulgurub/boss_marli.cpp`):** Fixed `SPELL_LIST_PHASE_1 = 1451001` and `SPELL_LIST_PHASE_2 = 1451002` (was Venoxis's `1450701`/`1450702`).
- **AQ20 Rajaxx Wave Despawn & Ossirian Wipe Reset (`src/game/AI/ScriptDevAI/scripts/kalimdor/ruins_of_ahnqiraj/ruins_of_ahnqiraj.cpp`):** Fixed `if (type == FAIL)` → `if (data == FAIL)` in `SetData(TYPE_OSSIRIAN, ...)` so extra `GO_OSSIRIAN_CRYSTAL` spawns clean up on wipe, and advanced `m_armyDelayTimer = 2000` in `OnCreatureGroupDespawn` for Waves 1–6 (`AQ20_QEEZ`..`AQ20_PAKKON`) alongside Wave 7 (`AQ20_ZERRAN`).
- **AQ40 Twin Emperors Gate & Eye Tentacle Mind Flay (`src/game/AI/ScriptDevAI/scripts/kalimdor/temple_of_ahnqiraj/temple_of_ahnqiraj.cpp`, `sql/custom/raid_mechanics_fixes.sql`):** Enforced explicit `GO_STATE_READY` / `GO_STATE_ACTIVE` on `GO_TWINS_ENTER_DOOR` (`180634`) across `OnObjectCreate` and `SetData` (`TYPE_HUHURAN`/`TYPE_TWINS`), paired with idempotent `sql/custom/raid_mechanics_fixes.sql` (`gameobject_template` `180634` `data0 = 0`, and `creature_spell_list` `1572600` `Position = 0` `SpellId = 26143` *Mind Flay* for `15726` *Eye Tentacle*).
- **Naxxramas Thaddius Completion & Add Fake-Death (`src/game/AI/ScriptDevAI/scripts/eastern_kingdoms/naxxramas/boss_thaddius.cpp`):** Fixed `boss_thaddiusAI::JustDied` calling `BossAI::Aggro(killer)` → `BossAI::JustDied(killer)` (unlocking `GO 181121`, `GO 181576`, and Frostwyrm `AT 4156`), and overrode `boss_thaddiusAddsAI::JustDied` (`CombatAI::JustDied`) + `boss_stalaggAI`/`boss_feugenAI` death broadcasts so Phase 1 add fake-deaths do not falsely set `TYPE_THADDIUS = DONE`.
- **Naxxramas Four Horsemen Zeliek & Shield Walls (`src/game/AI/ScriptDevAI/scripts/eastern_kingdoms/naxxramas/boss_four_horsemen.cpp`):** Swapped `ZELIEK_ENRAGE` and `ZELIEK_SPECIAL` switch bodies back to their proper actions, and guarded all 4 Horsemen's `*_SHIELD_WALL_50` / `*_SHIELD_WALL_20` actions on `GetHealthPercent() <= 50.0f` / `<= 20.0f`.
- **Naxxramas Sapphiron Icebolt Reset (`src/game/AI/ScriptDevAI/scripts/eastern_kingdoms/naxxramas/boss_sapphiron.cpp`):** Reset `m_iceboltCount = 0` in `HandleGroundPhase()` and when entering `PHASE_LIFT_OFF` so subsequent air phases cast all 5 Icebolts.
- **Naxxramas Kel'Thuzad P2 Guardians & BroadcastTexts (`src/game/AI/ScriptDevAI/scripts/eastern_kingdoms/naxxramas/boss_kelthuzad.cpp`):** Enabled `KELTHUZAD_PHASE_GUARDIANS` in `StartPhase2()` (`< 40%` HP `16441` spawns) and switched `DoScriptText` → `DoBroadcastText` for positive BroadcastText IDs (`SAY_CHAIN1`/`2`, `SAY_FROST_BLAST`, `SAY_SPECIAL1_MANA_DET`, `SAY_ANSWER_REQUEST`, `SAY_REQUEST_AID`).
- **Naxxramas Noth Balcony Phases 2 & 3 (`src/game/AI/ScriptDevAI/scripts/eastern_kingdoms/naxxramas/boss_noth.cpp`):** Fixed `NOTH_PHASE_GROUND` to call `ResetCombatAction(NOTH_PHASE_BALCONY, ...)` / `DisableCombatAction(NOTH_PHASE_BALCONY)` instead of `NOTH_PHASE_GROUND` timers so Balcony Phases 2 & 3 trigger.
- **Naxxramas Gothik Gate Reopen & Side Check (`src/game/AI/ScriptDevAI/scripts/eastern_kingdoms/naxxramas/naxxramas.cpp`, `boss_gothik.cpp`):** Saved `prevState` before overwriting `m_auiEncounter[TYPE_GOTHIK]` so `GO_MILI_GOTH_COMBAT_GATE` reopens on wipe/early kill, and fixed `CheckGothikSide` `return;` → `continue;` on `!player->IsAlive()`.
- **Autonomous Bot BWL `Orb of Command` Gossip Bypass (`src/game/Entities/Player.cpp`):** In `Player::PrepareGossipMenu` under `#ifdef ENABLE_PLAYERBOTS`, allowed `!isRealPlayer()` autonomous bots to see `GO 179879` (*Orb of Command*) `conditionId == 249` when `sPlayerbotAIConfig.classicRaidMechanics && World::IsMapUnlockedByContentPhase(469)` while keeping quest `7761` strictly enforced for real players.

---

## 4d. Real-Player Continent Background Bot Cadence Fix (`f50f61213`, `living-azeroth`)

Paired with `siactive/playerbots@2ef4ee32`.

- **Coprime Group-Synchronized Background Continent Slice (`src/game/Maps/Map.cpp`):** Fixed `Map::Update` (`useParallelSense` and serial fallback) where `hadRealPlayers == true` previously hard-set `shouldUpdateBot = false` (`0 Hz`, `minimal = true` forever) for every bot outside `HasActiveZone` on a real player's continent—freezing distant capital AH/mail errands and overworld dungeon squads whenever a real player was logged in on that continent. Added per-continent atomic slice counter `s_continentBgSlice[2]` with load-scaled coprime prime strides (`{11, 13, 17, 19, 23, 29, 31, 37}` around `avgDiff * 0.26f`, `gcd(20, bgStride) == 1`) keyed by `plr->GetGroup() ? plr->GetGroup()->GetId() : plr->GetGUIDLow()`, preserving full `20 Hz` AI within `ActiveZonePlayerRange` (`220y`) of real players, in combat, in battlegrounds, and in dungeons while keeping all background zones and party members advancing smoothly in lockstep without `237ms` burst waves.

---

## 4e. Warsong Gulch Dynguid Flag Despawn Race, `SpawnManager` Timer Reset & Offline FC Fix (`342e525da`, `living-azeroth`)

Paired with `siactive/playerbots@d967aed4`.

- **Remove-List Race in `BattleGround::ChangeBgObjectSpawnState` & `ChangeBgCreatureSpawnState` (`src/game/BattleGround/BattleGround.cpp`, `src/game/Entities/GameObject.h`):** Treated objects already in `map->IsInRemoveList(obj)` as absent so respawn requests route through `SpawnManager::RespawnGameObject` / `RespawnCreature` instead of calling `Respawn()` on a doomed dynguid object about to be deleted at `World.cpp:1722` (which previously left dynguid WSG flags `90000`/`90001` stuck despawned for 24 hours while `m_activeEvents` remained active); also added `GameObject::SetForcedDespawn(bool forced = true)` and cleared `m_forcedDespawn` on immediate respawn of a live `GO_JUST_DEACTIVATED` object.
- **`SpawnManager` Zero-Delay Reset & Deferred List Scan (`src/game/Maps/SpawnManager.cpp`):** Updated `RespawnGameObject` and `RespawnCreature` to always reset `spawnInfo.SetRespawnTime(now + respawnDelay)` even when `respawnDelay == 0` (so a same-tick `ConstructForMap` deferral retries on the next tick instead of staying at `+86400s`) and to scan `m_deferredSpawns` alongside `m_spawns`.
- **WSG Flag Click Validation, Offline FC Respawn & 5s Self-Heal Watchdog (`src/game/Entities/GameObject.cpp`, `src/game/BattleGround/BattleGroundWS.{h,cpp}`):** Added `GAMEOBJECT_TYPE_FLAGSTAND` / `GAMEOBJECT_TYPE_FLAGDROP` guards in `GameObject::CanUseNow` requiring `GO_READY`, `!IsInRemoveList`, and opposing-team base flag clicks; made `ProcessFlagPickUpFromBase` / `ProcessDroppedFlagActions` return `bool` so `BattleGroundWS::HandleEvent` only deactivates the GO when accepted (stripping phantom carrier auras on rejected/duplicate clicks when not the actual carrier); fixed `BattleGroundWS::RemovePlayer` offline FC respawn (`GetTeamIdByTeamIndex(data.second)` instead of `data.first`); and added a 5-second watchdog in `BattleGroundWS::Update` that respawns any missing/deactivated base flag whenever logically `ON_BASE && !m_flagOnRespawn && !IsFlagPickedUp && IsActiveEvent`.

---

## 4f. Windows Console QuickEdit Freeze-Proofing (`b467cdbb4`, `living-azeroth`)

- **Disable QuickEdit Mode at Interactive Startup (`src/mangosd/Main.cpp`):** Clears `ENABLE_QUICK_EDIT_MODE` (with `ENABLE_EXTENDED_FLAGS`) on `STD_INPUT_HANDLE` under `#ifdef _WIN32` after service-mode argument dispatch so accidental clicks inside the `mangosd.exe` console window cannot enter Windows `"Select"` selection mode and block `Log::outBasic` (`stdout`) / `WorldRunnable`. Gracefully no-ops when `stdin` is redirected or running without a console.

---

## 4g. Phase M0A: Fast `Player::m_isBot` Flag (`eaad267e6`, `living-azeroth`)

Paired with `siactive/playerbots@745ed977` (verified via 90-minute concurrent soak in `mt-test`: 0 crashes/asserts, `CLEAN_SHUTDOWN`, RAM flatlined at `5.74 GiB` vs prod `12.89 GB`, EK avg `38.03 ms` vs concurrent prod `48.7 ms`).

- **Replace `"disconnected/bot"` String Checks With Inline `m_isBot` (`src/game/Entities/Player.{h,cpp}`, `src/game/Server/WorldSession.cpp`):** Replaced hot-path `Player::isRealPlayer()` `GetRemoteAddress() != "disconnected/bot"` string allocations/comparisons with an inline `bool m_isBot` member initialized in `Player::Player` and kept synchronized across `SetSession`, `WorldSession::SetPlayer`, `SetOffline`, reconnect (`m_requestSocket`), and `LogoutPlayer` kick.

---

## 4h. Milestone M0B Core Cleanup & `Group::m_invitees` Direct-Join UAF Fix (`49d2f1da7`, `142cba437`, `living-azeroth`)

Paired with `siactive/playerbots@a104d710` (verified via 30-minute parity soak at `2,258` bots + 5-minute clean-shutdown verification at `2,297` bots: `CLEAN_SHUTDOWN`, `0` crash dumps, `0` warnings).

- **Remove Bundled PlayerBots `ahbot` Core Hooks (`49d2f1da7`, `src/game/World/World.cpp`, `src/game/Chat/Chat.{h,cpp}`, `src/mangosd/CMakeLists.txt`):** Removed bundled PlayerBots `ahbot` includes, update/shutdown hooks, `.ahbot` chat wiring, and post-build config copy (`-22` lines), preserving core `#ifdef BUILD_AHBOT` `AuctionHouseBot` intact while safely ignoring any `ahbot.conf` on disk.
- **`Group::_addMember` / `Group::Create` Dangling `m_invitees` UAF Fix (`142cba437`, `src/game/Groups/Group.cpp`):** Fixed a pre-existing shutdown/disband `0xC0000005` UAF in `ObjectMgr::~ObjectMgr() -> Group::~Group() -> Group::RemoveAllInvites()` where `Group::_addMember()` called `player->SetGroupInvite(nullptr)` without removing `player` from `oldInvite->m_invitees` on direct group joins (e.g., BG raid groups or LFM `Group::Create`/`AddMember`), causing `LogoutPlayer()`'s `UninviteFromGroup()` to skip unlinking and leave a dangling `Player*` in `oldInvite->m_invitees`. Now cleanly unlinks `player` via `RemoveInvite(player)` (when `oldInvite == this`) or `player->UninviteFromGroup()` (when `oldInvite != this`) in `_addMember`, and unlinks `leader`'s stale `oldInvite` in `Group::Create` *before* `CharacterDatabase.BeginTransaction()` so `Disband(true)` cannot trigger nested-transaction asserts.

---

## 4i. Phase 1 (`M1C`): `FactionMarketLedger` Core AH Event Hooks & `living-azeroth` Branch Pairing (`9979ff5cc`, `living-azeroth`)

Paired with `siactive/playerbots` Phase 1 (`M1A` `da73e43a` + `M1B` `a4e56232` + `M1C` `4364d54e`; verified via 30-minute concurrent economy soak at `2,207–2,240` bots: `CLEAN_SHUTDOWN`, `0` crashes/asserts/warnings, EK `32.65 ms` / Kal `33.09 ms`, RAM `2.604 MB/bot`, AH `2,770 → 3,019` `+249`).

- **Live Auction Sale & Expiry Hooks (`src/game/AuctionHouse/AuctionHouseMgr.cpp`, `+14` lines):** Under `#ifdef ENABLE_PLAYERBOTS`, hooked `AuctionHouseMgr::SendAuctionSuccessfulMail()` to notify `sFactionMarketLedger.OnAuctionSold(auction->houseid, auction->itemTemplate, auction->itemCount, auction->bid)` and `AuctionHouseMgr::SendAuctionExpiredMail()` to notify `sFactionMarketLedger.OnAuctionExpired(auction->houseid, auction->itemTemplate, auction->itemCount)` (O(1) dedicated history lock, zero DB queries, zero lock nesting).
- **FetchContent Pairing (`src/CMakeLists.txt`):** Updated PlayerBots `FetchContent_Declare` `GIT_TAG` from `local-custom` to `living-azeroth`.

---

## 4j. Phase 2 (`M2A`–`M2C`): Persistent Social Memory DB Schema & Clean Shutdown Flush (`464e51c6b`, `living-azeroth`)

Paired with `siactive/playerbots` Phase 2 (`M2A` `7aa1ed38` + `M2B` `4d4c7a58` + `M2C` `66568903`; verified across three 30-minute concurrent soaks at `2,118–2,210` bots: `CLEAN_SHUTDOWN`, `0` crashes/asserts/warnings, EK `32.36–33.74 ms`, RAM `~2.60–2.68 MB/bot`, `mangosd.exe −1.36 MB`).

- **Additive Social Memory Schema (`sql/custom/m2a_bot_social_memory.sql`, `+58` lines):** Idempotent `CREATE TABLE IF NOT EXISTS` migration for `classiccharacters` defining `ai_playerbot_profile`, `ai_playerbot_social`, `ai_playerbot_memory`, and `ai_playerbot_guild_culture` (also auto-executed idempotently at boot by `BotSocialMgr::Init()`).
- **Clean Shutdown Flush & LLM Worker Pool Stop (`src/game/World/World.cpp`, `+11` lines):** Under `#ifdef ENABLE_PLAYERBOTS`, stops/joins the pooled `PlayerbotLLMInterface` worker threads and flushes all dirty `sBotSocialMgr` and `sAutonomousGuildMgr` records cleanly inside `World::CleanupsBeforeStop()` before MariaDB shutdown.

---

</details>
