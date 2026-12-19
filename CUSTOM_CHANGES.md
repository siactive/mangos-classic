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
- **Taxi Flight Local Chat Channels, World Threading & Flight Hardening:** `UpdateLocalChannels` dispatches updates safely onto the World thread via `sWorld.GetMessager()`, skips city-only channels, snapshots/restores `General`/`LocalDefense`/`Trade - City` across taxi flights cleanly, and re-sends `MakeYouJoined` in `Channel::Join` / `Player::RestoreTaxiLocalChannels` for built-in (`IsConstant()`) channels so 1.12.1 clients never stay desynced after landing or manual `/join`. `Player::ActivateTaxiPathTo` / `OnTaxiFlightUpdate` / `OnTaxiFlightSplineUpdate`, `Taxi::Tracker`, and `TaxiMovementGenerator::Resume` also fix fast segment-0 route-start skips, zero non-commercial/optional `freeFlight` costs cleanly (default `false`, real players unchanged), reject cross-map/instanceable/out-of-BG and opposite-faction Neutral FM destinations, and clean up failed cross-map transfers without stranding `TRACKER_TRANSFER`.
- **Autonomous Bot Escort/Follower Auto-Complete (`ENABLE_PLAYERBOTS`):** When an autonomous bot (no real player master and no real player in its group) accepts an `npc_escortAI` or `FollowerAI` quest (via `OnQuestAccept` or DB `SCRIPT_COMMAND_SEND_AI_EVENT`), `npc_escortAI::Start` / `FollowerAI::StartFollow` auto-complete the quest for the bot (and nearby bot groupmates) while `BotEscortCreatureStateGuard` restores any pre/post-Start faction, flag, and stand-state mutations so escort NPCs are never moved, despawned, or killed away from real players. Real players, master-owned altbots, bots grouped with real players, and non-quest dungeon escorts (`quest == nullptr`) still run normally.
- **Playerless Dungeon Bot Runtime & One-Way Off-Mesh Drops:** `Map::Update` keeps full bot AI and nearby cells updating in `IsDungeon()` maps even without real players; `TerrainBuilder::loadOffMeshConnections` supports optional 1-way `dir` (`0`/`1`) with Wailing Caverns (`43`) and Maraudon (`349`) drops in `contrib/extractor_scripts/offmesh.txt`.
- **Bot 5/hr Instance Cap Exemption:** Under `#ifdef ENABLE_PLAYERBOTS`, `PlayerbotAI` bots are exempted from shared `account_instances_entered` tracking while preserving the 5/hr limit for real player accounts.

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
| — | `5cb0887c2` | Default-initialize `Mail::has_items = false` (`src/game/Mails/Mail.h`), explicitly assign `m->has_items = has_items;` in `MailDraft::SendMailTo` (`src/game/Mails/Mail.cpp`), and reset `has_items = false` in `Mail::RemoveItem` when `items.empty() && !mailTemplateId` so gold-only and collected AH mails never persist with stale `has_items = 1`. |
| — | `ce0a50feb` | Guard `WorldSession::HandleOfferPetitionOpcode` (`src/game/Entities/PetitionsHandler.cpp`) on `_player->GetGuildId() == 0`, held petition item (`GetItemByGuid`), `player != _player`, and matching `petition.ownerguid` before sending `SMSG_PETITION_SHOW_SIGNATURES` (eliminating orphaned Guild Charter petition error spam), and expose O(1) `GuildMgr::GetGuildsCount()` (`src/game/Guilds/GuildMgr.h`) for thread-safe guild-cap checks. |
| — | `a49fa6ac5` | **Taxi & Flight Master Core Bugfixes (`Player.{h,cpp}`, `Taxi.cpp`, `PathMovementGenerator.cpp`):** (1) **Fast Segment-0 Skip-Start (`Player::OnTaxiFlightUpdate`):** root cause was `Unit::UpdateSplineMovement` advancing past `wpt[1]` before `i_motionMaster.UpdateMotion` on FMs with `d(FM, wpt[1]) < 32 * diff / 1000` (29 routes/15 FMs `<100ms`, 85 routes/36 FMs `<200ms`), making `start = (!waypointIndex && !GetCurrentWaypoint())` false and skipping `next = 0` (`OnTaxiFlightRouteStart` fare deduction & `m_locationIndex` sync); fixed via `start = !GetCurrentWaypoint()` with `waypointIndex >= current` & `waypointIndex < map.size()` bounds checks. (2) **Free/Non-Commercial Taxi Cost (`Player::ActivateTaxiPathTo`, `Taxi::Tracker::AddRoute`/`UpdateRoute`):** added optional `bool freeFlight = false` (real players unchanged; eliminates PlayerBots `SetMoney` hacks), initialized `Route.cost = 0` for `!commercial` routes regardless of `LongFlightPathsPersistence`, guarded `ModifyMoney` on `cost > 0`, and clamped `m_cost` subtraction against uint32 underflow. (3) **Cross-Map / BG / Neutral-FM Faction Validation (`Player::ActivateTaxiPathTo`, `Taxi::Tracker::AddRoute`):** validate every destination `nodes[i]` (`i >= 1`) against missing/cross-map/instanceable NPC routes and out-of-BG battleground destinations (blocking AV map-30 paths `314`/`383` while preserving scripted `SPELL_EFFECT_SEND_TAXI` flights), and require explicit own-faction `MountCreatureID[teamIdx]` on both `from` and `to` nodes when `requireModel` is true (working around `ObjectMgr::GetTaxiMountDisplayId`'s opposite-faction fallback on Neutral FMs Ratchet/Marshal's Refuge). (4) **Failed Cross-Map / Spline Resume Cleanup (`PathMovementGenerator.cpp`, `Player::OnTaxiFlightSplineUpdate`):** moved `if (GetMountID()) OnTaxiFlightSplineEnd()` into the same-map branch so cross-map transitions don't prematurely set `TRACKER_TRANSFER` and skip `TeleportTo`, and eject/clear tracker cleanly on failed `TeleportTo`, stuck `TRACKER_TRANSFER`, or failed `Move(unit)` launch. |
| — | `44d91e628` | **GameObject `SetFakeCaster` Use-After-Free & `Spell::cancel` Null-Deref Fix (`Spell.{h,cpp}`):** Track `ObjectGuid m_fakeCasterGuid` in `Spell::SetFakeCaster()` and re-resolve `m_caster` via `Spell::UpdateFakeCasterPointer()` inside both `Spell::UpdatePointers()` and `Spell::cancel()` (clearing `m_caster = nullptr` if the temporary/fake caster logged out, teleported, despawned, or `m_trueCaster` left world); guard `m_caster` in `Spell::cancel()` (`GetSpellModOwner()` and `SPELL_STATE_LANDING`/`SPELL_STATE_CHANNELING` cleanup), `Spell::DoSpellHitOnUnit` (`IsVisibleForOrDetect`), and `~SpellEvent` error logging. Fixes `C0000005` crashes when a pending `GameObject::CastSpell` cast (e.g., cast-time trap `Tharnarun's Cure` `177187` / spell `9457` or UBRS `Rookery Egg Spawner` `175622`) resumes or aborts after its temporary caster has been freed. |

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
