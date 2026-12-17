# Custom Changes (`siactive/mangos-classic`)

Based on [`cmangos/mangos-classic`](https://github.com/cmangos/mangos-classic) (`02156d7`), built to run **paired** with [`siactive/playerbots`](https://github.com/siactive/playerbots) (`local-custom` branch) for high-population Vanilla 1.12.1 + PlayerBots servers (1,500–2,000+ concurrent bots).

## Paired Build Instructions

`src/CMakeLists.txt` is configured to fetch `https://github.com/siactive/playerbots.git` (`local-custom`) automatically when `-DBUILD_PLAYERBOTS=ON` is set.

If you clone both repositories locally and want offline/pinned builds (so CMake does not touch your local `PlayerBots` checkout), pass:

```powershell
-DFETCHCONTENT_FULLY_DISCONNECTED=ON `
-DFETCHCONTENT_UPDATES_DISCONNECTED=ON `
-DFETCHCONTENT_SOURCE_DIR_PLAYERBOTS="<path-to-playerbots>"
```

All new `mangosd.conf` settings default to **upstream-compatible behavior** (`0` / off, or Phase 4) unless explicitly enabled in your server config.

---

## 1. Multithreading & Concurrency (Phase 1+2 + Option 1B)

- **Thread-Safe Navigation & Geometry:**
  - `MoveMap` / `PathFinder`: read-only preloaded navmeshes (`mmap.preload = 1`) and thread-local (`thread_local`) `dtNavMeshQuery` handling without cross-thread use-after-free on teardown.
  - `VMap` / `DynamicTree` / `MapTree`: shared read/lookup thread safety.
  - `GridMap`: atomic lazy height/area/liquid cache reads safe across concurrent worker threads.
  - `ObjectAccessor` / `ObjectMgr`: hardened concurrent read/lookup locking.
- **Map Workers & Read-Only Bot Sense/Think Barrier (Option 1B):**
  - `src/game/Maps/BotSenseState.h` (`ReadOnlySenseScope` tripwire) + 4-phase continent barrier in `Map::Update`:
    1. **Stage 0 (Serial PreSense):** updates bot state/timers safely on the map thread.
    2. **Stage A (Parallel Sense/Think):** dispatches ready continent bots to `BotSenseTaskPool` worker threads under `m_readOnlySenseActive` + `Player`/`Spell`/`Database` write-trap guards.
    3. **Stage B (Serial Apply/Execute):** applies planned triggers/actions safely on the map thread, falling back seamlessly for any deferred cross-bot state changes.

### Verified Soak Benchmarks (i7-13700K, Windows Release x64)

| Run | Bots Online | `Avg Diff` (Mean / p50) | `Max Diff` (p95 / Peak) | Notes |
|---|---|---|---|---|
| Production Baseline (`57m23s`) | ~1,921–1,929 | 82.33 ms / 86 ms | 1,877 ms / 1,877 ms | Single-threaded bot AI + sync Detour probes (`1,775 ms` max `getFullPath`) |
| Phase 1+2 (`2h08m`) | ~1,943–1,965 (peak 1,973) | 81.4 ms / 87 ms | 200 ms / 200 ms | Async Detour (`BotAsyncTaskPool`, 0 drops over 405,449 jobs), `getFullPath` max `75.78 ms`, 0 crashes |
| Phase 1+2 + Option 1B (`1h19m`, concurrent w/ live prod) | ~1,619–1,628 | **55.58 ms / 57 ms** | **139 ms / 139 ms** | 8 sense + 6 async threads; compressed ~110.6 ms EK AI CPU down to ~51.8 ms main-thread wall (`senseWall` 8.52 ms), 0 crashes |

---

## 2. Gameplay & World Features

- **Raid & PvP Content Phasing (`ContentPhase`):** Gates raids and Honor/BG vendor rewards cleanly across 4 phases (`1` = MC/Ony/DM + original Patch 1.4 `16xxx` R7–10 blue sets, `2` = +BWL/ZG + R12–13 epics / original R14 weapons / WSG Epic Bracers, `3` = +AQ20/40 + AV *Don Rodrigo's Band*, `4` = +Naxx + Patch 1.11 R7–10 revamp / `234xx` R14 caster & fast-OH weapons / WSG Epic Leggings); supports live `.reload config` (paired with `sql/custom/pvp_content_phase_vendors.sql`).
- **Free Talent Respecs (`NoResetTalentsCost`):** Optional zero-cost player and pet talent resets.
- **Dynamic Overworld Creature & Resource Respawn Scaling:**
  - Scales normal/elite creature respawn and corpse cleanup by nearby player+bot density (`DynamicRespawn.*`, `Rate.Creature.Respawn`), excluding rares, world bosses, instances, and guards.
  - Scales Herbalism/Mining node respawns by zone population (`DynamicRespawn.Resource*`, `Rate.Resource.Respawn`), strictly excluding quest/treasure chests and protecting long-timer rare herbs (e.g. Black Lotus `>= 1800s`).
  - `Map::CollectPendingBotRespawns` lightweight sweep so non-`DYNGUID` mobs/objects respawn cleanly in bot-occupied zones even without real players nearby.
- **Remote Bot Combat Updates (`BotRemoteCombatUpdateInterval`):** Keeps creatures fighting/evading bots and bot pets/totems updating at configurable intervals outside real-player range.
- **World PvP Guard/Civilian Defense Hook:** `Creature::SendZoneUnderAttackMessage` fires on both `CreatureAI::EnterCombat` (guard/civilian aggro) and `guardAI::JustDied` (guard death), queueing under-attack alerts thread-safely into `PlayerBots` town defense.
- **Multi-Tap Mineral Vein Skill-Ups:** `Spell::EffectOpenLock` grants gather skill-ups on refilled multi-tap `GAMEOBJECT_TYPE_CHEST` veins (`GetUseCount() > 0 && GetLootState() == GO_READY`) once per player until respawn (`IsInSkillupList`), and `Spell::SendLoot` transitions refilled `GO_READY` chest loot back to `GO_ACTIVATED` on open.
- **Taxi Flight Local Chat Channels & World Threading:** `UpdateLocalChannels` dispatches updates safely onto the World thread via `sWorld.GetMessager()`, skips city-only channels, snapshots/restores `General`/`LocalDefense`/`Trade - City` across taxi flights cleanly, and re-sends `MakeYouJoined` in `Channel::Join` / `Player::RestoreTaxiLocalChannels` for built-in (`IsConstant()`) channels so 1.12.1 clients never stay desynced after landing or manual `/join`.
- **Autonomous Bot Escort/Follower Auto-Complete (`ENABLE_PLAYERBOTS`):** When an autonomous bot (no real player master and no real player in its group) accepts an `npc_escortAI` or `FollowerAI` quest (via `OnQuestAccept` or DB `SCRIPT_COMMAND_SEND_AI_EVENT`), `npc_escortAI::Start` / `FollowerAI::StartFollow` auto-complete the quest for the bot (and nearby bot groupmates) while `BotEscortCreatureStateGuard` restores any pre/post-Start faction, flag, and stand-state mutations so escort NPCs are never moved, despawned, or killed away from real players. Real players, master-owned altbots, bots grouped with real players, and non-quest dungeon escorts (`quest == nullptr`) still run normally.
- **Playerless Dungeon Bot Runtime & One-Way Off-Mesh Drops:** `Map::Update` keeps full bot AI and nearby cells updating in `IsDungeon()` maps even without real players; `TerrainBuilder::loadOffMeshConnections` supports optional 1-way `dir` (`0`/`1`) with Wailing Caverns (`43`) and Maraudon (`349`) drops in `contrib/extractor_scripts/offmesh.txt`.
- **Bot 5/hr Instance Cap Exemption:** Under `#ifdef ENABLE_PLAYERBOTS`, `PlayerbotAI` bots are exempted from shared `account_instances_entered` tracking while preserving the 5/hr limit for real player accounts.
- **Epic 2005 Alterac Valley — Phase 0 + Phase 1 Core Foundations (`av-epic`, `8112e971a`):**
  - **Live-Reloadable Config Architecture (`World.{h,cpp}`, `mangosd.conf.dist.in`):** Added 13 live-reloadable `BattleGround.AV.*` config options (`ClassicMode`, `EnableReinforcements`, `CaptureTimerSeconds`, `EnableWarMachine`, `EnableKorrak`, `EnableLandmines`, `EnableShredders`, `EnableSyndicate`, `EnableRacialTrophies`, `NpcStrengthMultiplier`, `QuotaScalePercent`, `SwellOfSoulsMode`, `MinMatchTimeBeforeRushSec`) with upstream-compatible C++ defaults (`ClassicMode = 0`) and per-instance snapshotting in `BattleGroundAV::Reset()` so `.reload config` applies cleanly to the next AV match without mutating active instances.
  - **Quest Turn-In Pipeline & `HandleQuestComplete` Fixes (`BattleGround.h`, `Player.cpp`, `BattleGroundAV.{h,cpp}`):** Wired `Player::RewardQuest` → `BattleGround::HandleQuestComplete`; fixed skipped Frostwolf Relief Hut (`i <= BG_AV_NODES_FROSTWOLF_HUT`), Ichman/Mulverick slot `[3]` check, and Mine Supplies `28` home OR `7` enemy threshold; added latched quota-scaled crossings (`ScaledQuota()`), updated `PopulateNode()` to use scaled Armor Scrap tiers and despawn the exact active `prevOwner` defender event, and updated war-machine state snapshots on quota crossing with diagnostic `outDetail`/`outBasic` logging.
  - **PvP Script Conditions & Mine Crate Ownership Gating (`BattleGroundAV.{h,cpp}`, `GameObject.cpp`, `SpellEffects.cpp`, `Conditions.cpp`):** Implemented `BattleGroundAV::IsConditionFulfilled` with `AVScriptCondition` (`1, 2, 10..15, 20..22`), made `CanPlayerDoMineQuest(uint32, Team) const` public, and guarded AV mine supply chests (`178784`/`178785`) in both `GameObject::CanUseNow` and `Spell::SendLoot` so non-owners cannot open or despawn crates. Fixed `Conditions.cpp` so `CONDITION_PVP_SCRIPT` (`38`) passes `ConditionEntry::IsValid()` with `CONDITION_REQ_TARGET_PLAYER`, and fixed swapped `ConditionTargetsInternal` indices `5`/`6` (`CONDITION_REPUTATION_RANK_MIN` → `TARGET_PLAYER`, `CONDITION_TEAM` → `TARGET_PLAYER_OR_CORPSE`) so swapped `CONDITION_TEAM` works on released `Corpse*`.
  - **Mode 2 Pacing, Periodic Buffs, Officer Kills & NPC Scaling (`BattleGroundAV.{h,cpp}`):** Added reinforcement toggle (Mode 2 hides score UI, no-ops `UpdateScore`, and skips mine ticket ticks), configurable capture timers (`300s` in Mode 2, `240s` in Mode 0/1, keeping Snowfall first cap `>= m_cfgCapTimeMs`), periodic Captain (`23693` Balinda / `22751` Galvangar) + General's Warcry (`28418..28420`) buffs (`180s` after doors open, then every `120s`), 20 Lieutenant/Commander kill rewards (`1× BHU` honor + `12/18` holiday rep + `lieutnantCount`), and `NpcStrengthMultiplier` (`1.35×` in Mode 2) HP & weapon-damage scaling in `HandleCreatureCreate` for Tower Bowmen, LTs/Cmdrs, Marshals/Warmasters, Captains, and Generals.
  - **Read-Only `SenseThreads`-Safe Query API (`BattleGroundAV.{h,cpp}`):** Exposed `AVElementalState`, `AVWingCmdrState`, `AVCavalryState`, `AVAssaultState`, and 17 `const` POD/`ObjectGuid` getters (`IsEpicAvMode`, `GetTeamQuestProgress`, `GetTeamQuestQuota`, `GetArmorScrapTier`, `GetElementalState/SummonerGuid/AltarGuid/BossGuid`, `GetWingCommanderState/Guid`, `GetActiveBeaconGuid`, `GetCavalryState`, `GetGroundAssaultState`, `GetMineOwner`, `GetKorrakGuid`, `GetNodeOwner`, `GetNodeState`) updated on Map `Update()` for lock-free parallel PlayerBots reads.
  - **Idempotent World DB Foundations (`sql/custom/av_phase0_foundations.sql`):** Allocated uint16-safe `conditions` `60001..60005` (`reference_loot_template` Blood `17306` & Storm Crystal `17423` fixed to `+80%` with swapped `CONDITION_TEAM`; `gameobject_loot_template` `15760`/`15804` mine crates flipped to `+100%` with `CONDITION_PVP_SCRIPT`; 8 corrupted racial trophies safely silenced until Phase 4), fixed 126 AV `creature_loot_template` `17306` rows to `+80%` (faction-gated alongside 129 `17423` rows), set `UNIT_NPC_FLAG_GOSSIP` (`NpcFlags |= 1`) on 8 AV NPCs, and fixed Warmaster Garrick (`13449`, Faction `1214`) with a Map 30 spawn at `guid 3003028`.
- **Epic 2005 Alterac Valley — Phase 2 Ivus & Lokholar State Machine, ScriptDevAI & SQL (`av-epic`, `450839d78`):**
  - **8-State Deadlock-Proof Elemental Machine (`BattleGroundAV.{h,cpp}`):** Implemented `ELEM_COLLECTING -> ELEM_ESCORT_READY` (90s auto-start or gossip launch) `-> ELEM_ESCORTING` (summoner + 3 acolytes, 20m timeout) `-> ELEM_RITUAL_READY` (spawns `178670` Circle of Calling at `(-206.645, -264.661, 6.668)` / `178465` Altar of Summoning at `(-360.257, -299.908, 9.757)` with `dbGuid = 0`, 15m timeout) `-> ELEM_SUMMONED_STAGING` (`max(120s, 600s * QuotaScalePercent / 100)`, `1× BHU` honor + `50` faction rep reward, safe spawn visuals `21649` / `15876` without duplicate-spawning `21287`) `-> ELEM_MARCHING -> ELEM_FINISHED`, plus `ELEM_ESCORT_RESET` (`180s` recovery respawning summoner + acolytes at home base while preserving `200/200` turn-ins) and `[EpicAV]` transition telemetry.
  - **Read-Only `SenseThreads`-Safe Position Getters (`BattleGroundAV.{h,cpp}`):** Added `GetElementalRitualPos`, `GetElementalSummonerPos`, and `GetElementalBossPos` backed by 500ms Map `Update()` POD snapshots (keeping all 17 Phase 1 getters untouched).
  - **ScriptDevAI (`src/game/AI/ScriptDevAI/scripts/battlegrounds/battleground_av.cpp`, `ScriptLoader.cpp`):** Added `'npc_av_elemental_summoner'` (`13442` Renferal / `13236` Thurloga: gossip launch option `0` / `GOSSIP_SENDER_MAIN` / `GOSSIP_ACTION_INFO_DEF + 1`, verified road escort waypoints, non-resetting evade, `35y` combat anchor leash, ritual channel, and `4.5s`/`9.0s` OOC stuck-progress recovery), `'boss_av_elemental_lord'` (`13419` Ivus / `13256` Lokholar: staging patrol, full road assault march, enemy fortress courtyard patrol, `60y`/`70y` non-healing anti-kite leash pruning distant kiters without stripping buffs, `4.5s`/`9.0s` OOC stuck-progress recovery, `SwellOfSoulsMode` gating `21307` on player kills + Mode 1 `0.85×` Lokholar base HP, selective player/pet/opposing-boss aggro, authentic spell rotations), and `'event_av_summon_elemental'` (`7268` / `7060`), registered via `AddSC_battleground_av()`.
  - **Creature-Owned BG Summoning Ritual (`GameObject.cpp`):** Extended `GameObject::CanUseNow` and `GameObject::Use` (`GAMEOBJECT_TYPE_SUMMONING_RITUAL`) for Creature-owned Map 30 rituals (`178670` Alliance / `178465` Horde) with live-owner + team checks, stale/dead/non-channeling clicker pruning, `animSpell` (`11206`) cast validation, `GO_READY` double-trigger guard, clean `GO_JUST_DEACTIVATED` deletion (`!HasStaticDBSpawnData()`), and `[EpicAV]` clicker telemetry (`1, 3, 5, 8, 10/10` + trigger).
  - **Guard Auto-Aggro Suppression (`Relations.cpp`):** Updated `Unit::CanAttackOnSight` on Map 30 so passive AV road/base guards do not auto-aggro Ivus (`13419`) or Lokholar (`13256`) on sight while players, player pets, and opposing Elemental Lords engage freely (and guards still retaliate if attacked).
  - **Idempotent World DB Migration (`sql/custom/av_phase2_elementals.sql`):** Bound `ScriptName`s (`boss_av_elemental_lord`, `npc_av_elemental_summoner`, `event_av_summon_elemental`), registered `scripted_event_id` `7060`/`7268`, allocated uint16-safe `conditions` `60006` (`AV_COND_ELEM_COLLECTING`) on quests `6881/7386/6801/7385`, linked Primalist Thurloga (`13236`) to `gossip_menu` `60100 -> npc_text 6100`, and deleted obsolete `creature_ai_scripts` on `13419/13256/13442/13236` (keeping acolyte EventAI intact).
- **Epic 2005 Alterac Valley — Phase 3 Wing Commanders & Air Strikes, Cavalry Charges, Ground Assaults & SQL (`av-epic`, `2da2707e0`):**
  - **Wing Commanders & Air Strikes (`BattleGroundAV.{h,cpp}`, `battleground_av.cpp`, `GameObject.cpp`):** Implemented full 7-state Wing Commander lifecycle (`WC_CAPTIVE -> WC_ESCORTING -> WC_AT_BASE -> WC_AIRSTRIKE_READY -> WC_BEACON_ARMING -> WC_AIRBORNE -> WC_DEFEATED`) gated on `m_cfgWarMachine` (preserving `ClassicMode = 0` parity in `IsConditionFulfilled`). Spawns all 6 Beacon Spell Focus GOs (`178728/178727/178729` A; `178546/178548/178550` H) across Field of Strife & Snowfall in `StartingEventOpenDoors()`. `npc_av_wing_commander` handles captive rescue gossip (`GOSSIP_ACTION_INFO_DEF + 1`), verified bunker/tower spiral exits + valley road escape sprint (`REACT_PASSIVE`, `SetCombatMovement(false)`, `1.35×` speed so rooftop Tower Bowmen never freeze escapes, plus `4.5s`/`9.0s` OOC stuck recovery and `120s` prison respawn if slain en route), home-base `SetRespawnCoord` anchoring on arrival, team-wide `BG_AV_KILL_GET_COMMANDER` (`1× BHU`) + `25` faction rep + *Fallen Sky Lords* (`7301`/`7302`) trigger credits (`14026..14031`), Fleet turn-in unlock (`WC_AIRSTRIKE_READY`), and Beacon conjure gossip (`GOSSIP_ACTION_INFO_DEF + 2`, Revered rep check for humans / bypassed for bots). `event_av_beacon_plant` (`7323/7327/7319/7143/7150/7158`) spawns arming Beacon GOs (`178725/178724/178726` A; `178545/178547/178549` H) for `60s`; `GameObject::CanUseNow` (`CanPlayerDisarmBeacon`) + `go_av_airstrike_beacon` restrict disarm clicks strictly to the enemy team. On `60s` survival, spawns **1** matching elite flyer (`14946/14948/14947` A; `14943/14944/14945` H; strict cap `<= 3`/faction) flying an elevated `+13y` `FORCED_MOVEMENT_FLIGHT` loop (`npc_av_aerial_unit`, `21190` `+150%` speed) strafing enemies within `45y` (`15285` Fireball Volley `<= 19y` / `21188` Stun Bomb Attack) on a strict `4.0s` spell GCD.
  - **Cavalry Charges (`BattleGroundAV.{h,cpp}`, `battleground_av.cpp`):** Implemented `CAV_COLLECTING -> CAV_READY -> CAV_CHARGING -> CAV_COOLDOWN`. `npc_av_tameable_mount` (`10990` Alterac Ram / `10981` Frostwolf) handles `21866`/`21794` Collar/Muzzle taming with `21863`/`21827` dummy auras, `60y`/death leash break, and Stable Master (`13617`/`13616`) delivery crediting `AreaExploredOrEventHappens(7027/7001)` (so `HandleQuestComplete` increments `[8]` with zero double-counting) and spawning stabled corral visuals (`13676`/`13618`, capped at `10`/side). Reaching scaled Hide + Mount quotas unlocks `npc_av_cavalry_commander` (`13577`/`13441`) launch gossip + `90s` auto-launch spawning **8×** Armor-Tier-scaled `2.0×`-speed `13576`/`13440` riders marching down the valley road via `npc_av_war_assault_unit` (`30y` combat-anchor leash, OOC stuck recovery, `10m` max wave / `15m` cooldown).
  - **Ground Assaults (`BattleGroundAV.{h,cpp}`, `battleground_av.cpp`):** Implemented `GA_COLLECTING -> GA_READY -> GA_MARCHING -> GA_COOLDOWN`. Reaching scaled home (`28`) or enemy (`7`) Mine Supply quotas unlocks `npc_av_quartermaster` (`12096`/`12097`) gossip (`21398`/`21654` -> Attack Orders `17353`/`17442`) and `npc_av_ground_assault_marshal` (`13446` Teravaine / `13449` Garrick) quest `6846`/`6901` + gossip launch + `90s` auto-launch spawning **6×** Armor-Tier-scaled Commandos/Reavers (`13524..13527` / `13528..13531`) + **2×** Rangers/Outrunners (`13520..13523` / `13516..13519`) marching via `npc_av_war_assault_unit` (`10m` max wave / `15m` cooldown).
  - **Read-Only `SenseThreads`-Safe Query Getters (`BattleGroundAV.{h,cpp}`):** Added 6 new `const` POD getters (`GetWingCommanderPos`, `GetBeaconFocusPos`, `GetActiveBeaconPos`, `GetCavalryPos`, `GetGroundAssaultPos`, `GetBeaconItemId`) backed by 500ms Map `Update()` snapshots alongside all 20 prior getters.
  - **Idempotent World DB Migration (`sql/custom/av_phase3_warmachine.sql`):** Inserted missing Horde Beacon GO templates `178547` (*Jeztor's Beacon*) & `178549` (*Mulverick's Beacon*), normalized `data0 = 0` & bound `go_av_airstrike_beacon` on all 6 Beacon GOs, registered `scripted_event_id` `7323/7327/7319/7143/7150/7158` -> `event_av_beacon_plant`, set `InhabitType = 7` on `14943..14948`, allocated uint16-safe `conditions` `60007..60009` (`AV_COND_WC0..2_AT_BASE_COLLECT`) on Fleet quests (`6941..6943`, `6825..6827`), added missing `gossip_menu` `60101..60107`, bound all 7 creature `ScriptName`s (`38` entries), and deleted superseded `creature_ai_scripts`.

---

## 3. High-Bot-Count Performance, Stability & Build Fixes

- Skips bot client visibility/UpdateData/zlib packet serialization, skips visibility grid scans on playerless maps, filters area-broadcast fan-out (`ShouldDeliverBroadcastToBot`), scopes `ActiveZonePlayerRange` checks, guards unloaded-grid relocations, and guards `Player::UpdateAI` with `IsInWorld`.
- Ensures `World::CleanupsBeforeStop` joins `AhBot` worker threads cleanly before halting, guards Windows CLI input threads (`GetConsoleMode`) for hidden/non-interactive launches, and installs `mangosd.pdb` in `Release` builds.

---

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
| — | `8112e971a` | **AV Phase 0+1 (`av-epic`):** Wire `Player::RewardQuest` → `BattleGround::HandleQuestComplete`; fix `BattleGroundAV::HandleQuestComplete` (node 6 Frostwolf Hut, slot `[3]`, Mine Supplies `28` OR `7`, latched scaled quotas) and `PopulateNode` active-defender despawn; fix `Conditions.cpp` (`CONDITION_PVP_SCRIPT` missing from `IsValid()` / `TARGET_PLAYER`, swapped indices `5`/`6` breaking `CONDITION_TEAM` on `Corpse*`); implement `IsConditionFulfilled`, mine crate chest guards, 13 `BattleGround.AV.*` configs, Captain/Warcry buffs, LT/Cmdr rewards, NPC scaling, 17-getter `SenseThreads`-safe query API, and `sql/custom/av_phase0_foundations.sql` (`60001..60005`). |
| — | `450839d78` | **AV Phase 2 (`av-epic`):** Implement 8-state deadlock-proof Elemental Boss state machine + `GetElemental*Pos` `SenseThreads` getters in `BattleGroundAV.{h,cpp}`; add `battleground_av.cpp` (`npc_av_elemental_summoner`, `boss_av_elemental_lord`, `event_av_summon_elemental`, `SwellOfSoulsMode`, anti-kite leash & OOC stuck recovery) registered in `ScriptLoader.cpp`; add Creature-owned BG summoning ritual support & telemetry in `GameObject.cpp`, Map 30 guard auto-aggro suppression in `Relations.cpp`, and idempotent `sql/custom/av_phase2_elementals.sql` (`60006`, `gossip_menu 60100`, EventAI cleanup). |
| — | `2da2707e0` | **AV Phase 3 (`av-epic`):** Implement Wing Commanders & Air Strikes (`WC_CAPTIVE..WC_DEFEATED`, 6 Spell Focus GOs, `npc_av_wing_commander` passive `1.35×` escape sprint + `120s` respawn + `1× BHU`/`25` rep/*Fallen Sky Lords* credit, `event_av_beacon_plant`, `60s` arming & enemy-only `CanPlayerDisarmBeacon`/`go_av_airstrike_beacon` disarm, `<= 3`/side `npc_av_aerial_unit` elevated `4s`-GCD strafing), Cavalry Charges (`npc_av_tameable_mount` `21866/21794` + `21863/21827` + `AreaExploredOrEventHappens` + `<= 10` visuals, `npc_av_cavalry_commander`, `8×` tier-scaled `13576`/`13440`), Ground Assaults (`npc_av_quartermaster`, `npc_av_ground_assault_marshal`, `6×` Commandos/Reavers + `2×` Rangers/Outrunners via `npc_av_war_assault_unit`), 6 new `SenseThreads` getters, and idempotent `sql/custom/av_phase3_warmachine.sql` (`178547`/`178549`, `60007..60009`, `60101..60107`, EventAI cleanup). |

---

## 5. Quick-Start `mangosd.conf` Options

All options below are documented in `src/mangosd/mangosd.conf.dist.in` with their upstream-compatible defaults.

| Key | C++ Default | Recommended (1,500+ Bots) | Purpose |
|---|---|---|---|
| `MapUpdate.Threads` | `3` | `8` | Parallel map update threads |
| `mmap.preload` | `0` | `1` | Preload navmeshes (**required** for `AiPlayerbot.SenseThreads > 0`) |
| `BotRemoteCombatUpdateInterval` | `0` | `200` | 5 Hz updates for remote bot combat & pets/totems |
| `ContentPhase` | `4` | `1`–`4` | Progression gate (`1`=MC/Ony/DM .. `4`=Naxx) |
| `NoResetTalentsCost` | `0` | `0` or `1` | Free player/pet talent resets |
| `DynamicRespawn.Enabled` | `0` | `1` | Scale overworld mob respawn/corpse decay by nearby pop |
| `Rate.Creature.Respawn` | `1.0` | `1.0` | Base creature respawn multiplier |
| `DynamicRespawn.Range` | `150.0` | `120.0` | Nearby player+bot scan radius (yd) |
| `DynamicRespawn.Threshold` | `1` | `4` | Players+bots before creature speedup begins |
| `DynamicRespawn.ScalePerPlayer` | `0.5` | `0.25` | Speedup per extra player/bot |
| `DynamicRespawn.MinTime` | `15` | `45` | Minimum creature respawn floor (sec) |
| `DynamicRespawn.LootedCorpseDelay` | `8` | `12` | Looted corpse decay floor (sec) |
| `DynamicRespawn.UnlootedCorpseMin` | `35` | `45` | Unlooted corpse decay floor (sec) |
| `DynamicRespawn.ResourceEnabled` | `0` | `1` | Scale Herbalism/Mining node respawns by zone pop |
| `Rate.Resource.Respawn` | `1.0` | `1.0` | Base resource node respawn multiplier |
| `DynamicRespawn.ResourceThreshold` | `10` | `10` | Zone players+bots before node speedup starts |
| `DynamicRespawn.ResourceScalePerPlayer` | `0.04` | `0.04` | Resource speedup per extra zone player |
| `DynamicRespawn.ResourceMaxSpeedup` | `4.0` | `4.0` | Max speedup for standard herb/mine nodes |
| `DynamicRespawn.ResourceMinTime` | `75` | `75` | Min respawn floor for standard nodes (sec) |
| `DynamicRespawn.ResourceRareThresholdSec` | `1800` | `1800` | Base respawn threshold identifying rare nodes (sec) |
| `DynamicRespawn.ResourceRareMaxSpeedup` | `2.0` | `2.0` | Max speedup cap for rare nodes |
| `DynamicRespawn.ResourceRareMinTime` | `1800` | `1800` | Min respawn floor for rare nodes (sec) |
| `BattleGround.AV.ClassicMode` | `0` | `2` | AV mode (`0`=stock, `1`=War-Machine, `2`=True 2005 Patch 1.5) |
| `BattleGround.AV.EnableReinforcements` | `-1` | `-1` | Tickets (`-1`=inherit: on Mode 0/1, off Mode 2; `0`=off; `1`=on) |
| `BattleGround.AV.CaptureTimerSeconds` | `0` | `0` | GY/tower cap time (`0`=inherit: `240s` Mode 0/1, `300s` Mode 2; `1..600`) |
| `BattleGround.AV.EnableWarMachine` | `-1` | `-1` | War-machine turn-ins/buffs/bosses (`-1`=inherit Mode `>=1`, `0`/`1`) |
| `BattleGround.AV.EnableKorrak` | `-1` | `-1` | Korrak & Winterax at Snowfall (`-1`=inherit Mode `2`, `0`/`1`) |
| `BattleGround.AV.EnableLandmines` | `-1` | `-1` | Patrolling Mine Layers & Landmine traps (`-1`=inherit Mode `2`, `0`/`1`) |
| `BattleGround.AV.EnableShredders` | `-1` | `-1` | Master Engineer Zinfizzlex & Shredders (`-1`=inherit Mode `2`, `0`/`1`) |
| `BattleGround.AV.EnableSyndicate` | `-1` | `-1` | Syndicate Master Ryson & Eye (`-1`=inherit Mode `2`, `0`/`1`) |
| `BattleGround.AV.EnableRacialTrophies` | `-1` | `-1` | 8 racial corpse-loot trophies (`-1`=inherit Mode `2`, `0`/`1`) |
| `BattleGround.AV.NpcStrengthMultiplier` | `0.0` | `0.0` | AV guard/officer/boss HP+dmg mult (`0.0`=inherit: `1.0` Mode 0/1, `1.35` Mode 2) |
| `BattleGround.AV.QuotaScalePercent` | `100` | `100` | Turn-in quota scale percentage (`10..500`, `100`=authentic) |
| `BattleGround.AV.SwellOfSoulsMode` | `1` | `1` | Swell of Souls kill-growth (`0`=off, `1`=Lokholar only, `2`=both) |
| `BattleGround.AV.MinMatchTimeBeforeRushSec` | `0` | `0` | Optional early-rush boss protection timer (`0..3600`, `0`=off) |
