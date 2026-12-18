-- =============================================================================
-- Alterac Valley — Phase 4 True 2005 Patch 1.5 Mode (ClassicMode = 2)
-- Target database: classicmangos
-- Paired with BattleGroundAV Phase 4 (Events 70..74), ScriptDevAI
-- battleground_av.cpp, Conditions.cpp (Corpse* race support), and
-- GameObject.cpp (creature-owned trap visibility fix).
--
-- Allocated IDs (verified unused against ClassicDB 1.12.1 + Phases 0-3):
--   - battleground_events (map 30) : event1 = 70..74, event2 = 0
--   - creature.guid                : 3003030..3003065 (36 spawns)
--   - gameobject.guid              : 3001010..3001012 (3 spawns)
--   - gameobject_loot_template     : entry = 178584 (Ryson's All Seeing Eye)
--   - conditions.condition_entry   : 60010..60018 (children), 60021..60028 (AND)
--                                    (all uint16-safe <= 65535, child < parent)
--   - gossip_menu / npc_text       : 60110 (Zinfizzlex), 60111 (Ryson)
--   - scripted_event_id            : 7216, 7218, 7219 ('event_av_ryson_eye')
--
-- Locked ScriptNames:
--   - 'boss_av_korrak'        : 12159
--   - 'npc_av_winterax_troll' : 10984, 11679, 12156, 12157, 13956, 13957
--   - 'npc_av_mine_layer'     : 13356, 13357
--   - 'npc_av_zinfizzlex'     : 13377
--   - 'npc_av_shredder'       : 13378, 13416
--   - 'npc_av_ryson'          : 13151
--   - 'event_av_ryson_eye'    : 7216, 7218, 7219
--
-- Idempotent: safe to apply repeatedly with zero errors.
-- =============================================================================

USE `classicmangos`;

-- -----------------------------------------------------------------------------
-- 0. Register Phase 4 optional battleground_events buckets (70..74, event2 = 0)
--    All 5 buckets stay inactive (BG_EVENT_NONE) in ClassicMode = 0/1 and are
--    selectively enabled by BattleGroundAV::Reset() per config toggles.
-- -----------------------------------------------------------------------------
DELETE FROM `battleground_events`
WHERE `map` = 30
  AND `event1` BETWEEN 70 AND 74;

INSERT INTO `battleground_events` (`map`, `event1`, `event2`, `description`)
VALUES
    (30, 70, 0, 'Patch 1.5 - Korrak the Bloodrager & Winterax Trolls (Snowfall)'),
    (30, 71, 0, 'Patch 1.5 - Mine Layers & Explosives Experts'),
    (30, 72, 0, 'Patch 1.5 - Master Engineer Zinfizzlex (Shredders)'),
    (30, 73, 0, 'Patch 1.5 - Syndicate Master Ryson & All Seeing Eye'),
    (30, 74, 0, 'Patch 1.5 - Dense 2005 Road & Choke Battleguard Patrols');

-- Clear any previous Phase 4 spawns before idempotent re-insertion
DELETE FROM `creature_battleground`
WHERE `guid` BETWEEN 3003030 AND 3003065;

DELETE FROM `creature`
WHERE `guid` BETWEEN 3003030 AND 3003065;

DELETE FROM `gameobject_battleground`
WHERE `guid` BETWEEN 3001010 AND 3001012;

DELETE FROM `gameobject`
WHERE `guid` BETWEEN 3001010 AND 3001012;

-- -----------------------------------------------------------------------------
-- 1. EVENT 70 — Korrak the Bloodrager (12159) + 7 Winterax Trolls at Snowfall
--    Plateau (X in [-215..-192], Y in [-132..-94], Z = 78.5..80.0, 9-16y from
--    Snowfall Banner 180418; 14274 L1 stub is intentionally excluded).
-- -----------------------------------------------------------------------------
UPDATE `creature_template`
SET `AIName` = '',
    `ScriptName` = 'boss_av_korrak'
WHERE `Entry` = 12159;

UPDATE `creature_template`
SET `AIName` = '',
    `ScriptName` = 'npc_av_winterax_troll'
WHERE `Entry` IN (10984, 11679, 12156, 12157, 13956, 13957);

-- Korrak loot: flip 18148 (Skull of Korrak) -100 -> +100 so players & bots
-- can loot it without holding 7381/7382 in quest log; remove 5 stray -100
-- racial trophies from Korrak (those belong on player insignia corpses only).
UPDATE `creature_loot_template`
SET `ChanceOrQuestChance` = 100
WHERE `entry` = 12159
  AND `item` = 18148;

DELETE FROM `creature_loot_template`
WHERE `entry` = 12159
  AND `item` IN (18143, 18144, 18145, 18147, 18207);

-- Re-enable Korrak quests (were disabled with Method = 1 in ClassicDB):
--   7181 (H, 178) / 7202 (A, 77) : one-time kill Korrak (Method=2, SF=0)
--   7381 (H, 178) / 7382 (A, 77) : repeatable Skull of Korrak (Method=0, SF=1)
-- Wire authentic Map 0 questgivers (13840 Laggrond H / 13841 Haggerdin A) AND
-- allow in-AV repeatable Skull turn-ins on 13448 (Sgt. Yazra H) / 13447 (Cpl. Noreg A).
UPDATE `quest_template`
SET `Method` = 2,
    `SpecialFlags` = 0
WHERE `entry` IN (7181, 7202);

UPDATE `quest_template`
SET `Method` = 0,
    `SpecialFlags` = 1
WHERE `entry` IN (7381, 7382);

DELETE FROM `creature_questrelation`
WHERE (`id` = 13840 AND `quest` IN (7181, 7381))
   OR (`id` = 13841 AND `quest` IN (7202, 7382))
   OR (`id` = 13448 AND `quest` = 7381)
   OR (`id` = 13447 AND `quest` = 7382);

INSERT INTO `creature_questrelation` (`id`, `quest`)
VALUES
    (13840, 7181),
    (13840, 7381),
    (13841, 7202),
    (13841, 7382),
    (13448, 7381),
    (13447, 7382);

DELETE FROM `creature_involvedrelation`
WHERE (`id` = 13840 AND `quest` IN (7181, 7381))
   OR (`id` = 13841 AND `quest` IN (7202, 7382))
   OR (`id` = 13448 AND `quest` = 7381)
   OR (`id` = 13447 AND `quest` = 7382);

INSERT INTO `creature_involvedrelation` (`id`, `quest`)
VALUES
    (13840, 7181),
    (13840, 7381),
    (13841, 7202),
    (13841, 7382),
    (13448, 7381),
    (13447, 7382);

INSERT INTO `creature`
    (`guid`, `id`, `map`, `spawnMask`, `position_x`, `position_y`, `position_z`, `orientation`,
     `spawntimesecsmin`, `spawntimesecsmax`, `spawndist`, `MovementType`)
VALUES
    -- Korrak the Bloodrager (25m respawn while Snowfall stays neutral; core locks out once captured)
    (3003030, 12159, 30, 1, -207.50, -120.50, 78.65, 5.40, 1500, 1500, 0, 0),
    -- 2x Winterax Berserker (10984)
    (3003031, 10984, 30, 1, -212.50, -116.00, 78.80, 5.80,  600,  600, 5, 1),
    (3003032, 10984, 30, 1, -201.50, -125.50, 78.55, 4.90,  600,  600, 5, 1),
    -- 1x Winterax Witch Doctor (11679)
    (3003033, 11679, 30, 1, -213.00, -104.50, 79.35, 5.50,  600,  600, 5, 1),
    -- 2x Winterax Axe Thrower (12156)
    (3003034, 12156, 30, 1, -194.50, -121.00, 78.55, 4.30,  600,  600, 5, 1),
    (3003035, 12156, 30, 1, -206.50,  -99.50, 79.55, 5.10,  600,  600, 5, 1),
    -- 1x Winterax Shadow Hunter (12157)
    (3003036, 12157, 30, 1, -196.00, -102.50, 79.10, 4.10,  600,  600, 5, 1),
    -- 1x Winterax Mystic (13956)
    (3003037, 13956, 30, 1, -211.00, -126.50, 78.75, 5.90,  600,  600, 5, 1);

INSERT INTO `creature_battleground` (`guid`, `event1`, `event2`)
VALUES
    (3003030, 70, 0),
    (3003031, 70, 0),
    (3003032, 70, 0),
    (3003033, 70, 0),
    (3003034, 70, 0),
    (3003035, 70, 0),
    (3003036, 70, 0),
    (3003037, 70, 0);

-- -----------------------------------------------------------------------------
-- 2. EVENT 71 — Landmines (179324/179325) & Mine Layers / Explosives Experts
--    Note: lockId (data0) = 12 causes GameObject.cpp:455-456 to read data2
--    directly as radius -> keep data2 = 4 (4.0y trigger radius) and set
--    faction = 1214 (H) / 1216 (A) + data4 = 1 (single detonation charge).
-- -----------------------------------------------------------------------------
UPDATE `creature_template`
SET `AIName` = '',
    `ScriptName` = 'npc_av_mine_layer'
WHERE `Entry` IN (13356, 13357);

UPDATE `gameobject_template`
SET `faction` = 1214,
    `data2` = 4,
    `data4` = 1
WHERE `entry` = 179324;

UPDATE `gameobject_template`
SET `faction` = 1216,
    `data2` = 4,
    `data4` = 1
WHERE `entry` = 179325;

-- Link Defusing the Threat: 7367 (A) on 13598 (SP Explosives Expert) &
-- 7368 (H) on 13597 (FW Explosives Expert).
DELETE FROM `creature_questrelation`
WHERE (`id` = 13598 AND `quest` = 7367)
   OR (`id` = 13597 AND `quest` = 7368);

INSERT INTO `creature_questrelation` (`id`, `quest`)
VALUES
    (13598, 7367),
    (13597, 7368);

DELETE FROM `creature_involvedrelation`
WHERE (`id` = 13598 AND `quest` = 7367)
   OR (`id` = 13597 AND `quest` = 7368);

INSERT INTO `creature_involvedrelation` (`id`, `quest`)
VALUES
    (13598, 7367),
    (13597, 7368);

INSERT INTO `creature`
    (`guid`, `id`, `map`, `spawnMask`, `position_x`, `position_y`, `position_z`, `orientation`,
     `spawntimesecsmin`, `spawntimesecsmax`, `spawndist`, `MovementType`)
VALUES
    -- Alliance: 2x Stormpike Mine Layer (Icewing Pass & Stonehearth Choke) + 1x Explosives Expert (Stormpike/DB Bridge approach)
    (3003038, 13356, 30, 1,   245.76, -414.73, 34.81, 3.80, 420, 420, 12, 1),
    (3003039, 13356, 30, 1,    22.19, -244.84, 14.09, 3.40, 420, 420, 12, 1),
    (3003040, 13598, 30, 1,   629.34, -313.70, 30.13, 4.60, 420, 420,  0, 0),
    -- Horde: 2x Frostwolf Mine Layer (Iceblood Garrison north choke & Tower Point road) + 1x Explosives Expert (Frostwolf Village entrance)
    (3003041, 13357, 30, 1,  -462.60, -340.41, 31.36, 0.20, 420, 420, 12, 1),
    (3003042, 13357, 30, 1,  -726.36, -345.48, 66.81, 0.60, 420, 420, 12, 1),
    (3003043, 13597, 30, 1, -1066.70, -361.10, 51.39, 0.40, 420, 420,  0, 0);

INSERT INTO `creature_battleground` (`guid`, `event1`, `event2`)
VALUES
    (3003038, 71, 0),
    (3003039, 71, 0),
    (3003040, 71, 0),
    (3003041, 71, 0),
    (3003042, 71, 0),
    (3003043, 71, 0);

-- -----------------------------------------------------------------------------
-- 3. EVENT 72 — Master Engineer Zinfizzlex (13377) & Shredders (13378/13416)
--    Zinfizzlex sits at verified Snowfall neutral camp base (-154.95, -220.11,
--    16.62) — 112y south of Korrak, 35y north of FoS road, 0 nearby spawns.
-- -----------------------------------------------------------------------------
DELETE FROM `npc_text`
WHERE `ID` IN (60110, 60111);

INSERT INTO `npc_text` (`ID`, `text0_0`, `text0_1`, `prob0`)
VALUES
    (60110,
     'I was searching for materials to build my latest and greatest invention, the portable remote control shredder unit. Bring me proper salvage — or enough Armor Scraps or Mine Supplies — and I''ll deploy a battle-ready Shredder straight onto the Field of Strife!',
     'I was searching for materials to build my latest and greatest invention, the portable remote control shredder unit. Bring me proper salvage — or enough Armor Scraps or Mine Supplies — and I''ll deploy a battle-ready Shredder straight onto the Field of Strife!',
     1),
    (60111,
     'Your war in Alterac Valley means nothing to the Syndicate, soldier. Recover my All Seeing Eye and I will lend its sight to expose every shadow skulking across this valley.',
     'Your war in Alterac Valley means nothing to the Syndicate, soldier. Recover my All Seeing Eye and I will lend its sight to expose every shadow skulking across this valley.',
     1);

DELETE FROM `gossip_menu`
WHERE `entry` IN (60110, 60111);

INSERT INTO `gossip_menu` (`entry`, `text_id`, `script_id`, `condition_id`)
VALUES
    (60110, 60110, 0, 0),
    (60111, 60111, 0, 0);

UPDATE `creature_template`
SET `NpcFlags` = `NpcFlags` | 1,
    `GossipMenuId` = 60110,
    `AIName` = '',
    `ScriptName` = 'npc_av_zinfizzlex'
WHERE `Entry` = 13377;

UPDATE `creature_template`
SET `AIName` = '',
    `ScriptName` = 'npc_av_shredder'
WHERE `Entry` IN (13378, 13416);

-- Populate creature_template_spells for human PossessedAI Shredder action bar
DELETE FROM `creature_template_spells`
WHERE `entry` IN (13378, 13416)
  AND `setId` = 0;

INSERT INTO `creature_template_spells` (`entry`, `setId`, `spell1`)
VALUES
    (13378, 0, 21559),
    (13416, 0, 21559);

INSERT INTO `creature`
    (`guid`, `id`, `map`, `spawnMask`, `position_x`, `position_y`, `position_z`, `orientation`,
     `spawntimesecsmin`, `spawntimesecsmax`, `spawndist`, `MovementType`)
VALUES
    (3003044, 13377, 30, 1, -154.95, -220.11, 16.62, 4.20, 300, 300, 0, 0);

INSERT INTO `creature_battleground` (`guid`, `event1`, `event2`)
VALUES
    (3003044, 72, 0);

-- -----------------------------------------------------------------------------
-- 4. EVENT 73 — Syndicate Master Ryson (13151), 6 Syndicate Guards, All Seeing
--    Eye Chest (178584) & Beacon Spell Focuses (178606 H / 178608 A)
--    Placed on verified 1.12-accessible eastern plateau around (-58, -506, 44)
--    (>= 50y from Lt. Mancuso, > 75y from Bunker road, > 400y from Frostdagger).
-- -----------------------------------------------------------------------------
UPDATE `creature_template`
SET `Faction` = 35,
    `NpcFlags` = 3,
    `GossipMenuId` = 60111,
    `AIName` = '',
    `ScriptName` = 'npc_av_ryson'
WHERE `Entry` = 13151;

-- Wire 178584 chest lootId (data1) -> gameobject_loot_template 178584 (17354 +100%)
-- and clear data0 lockId=99 on 178605 Ryson's Beacon goober.
UPDATE `gameobject_template`
SET `data1` = 178584
WHERE `entry` = 178584;

DELETE FROM `gameobject_loot_template`
WHERE `entry` = 178584
  AND `item` = 17354;

INSERT INTO `gameobject_loot_template`
    (`entry`, `item`, `ChanceOrQuestChance`, `groupid`, `mincountOrRef`, `maxcount`, `condition_id`, `comments`)
VALUES
    (178584, 17354, 100, 0, 1, 1, 0, 'Master Ryson''s All Seeing Eye');

UPDATE `gameobject_template`
SET `data0` = 0
WHERE `entry` = 178605;

-- Fix quests 6847 (H) / 6848 (A): require 1x 17354 and clear external-event bit
-- (SpecialFlags 3 -> 1) so standard item turn-in to Ryson completes cleanly.
UPDATE `quest_template`
SET `ReqItemId1` = 17354,
    `ReqItemCount1` = 1,
    `SpecialFlags` = 1
WHERE `entry` IN (6847, 6848);

DELETE FROM `scripted_event_id`
WHERE `id` IN (7216, 7218, 7219);

INSERT INTO `scripted_event_id` (`id`, `ScriptName`)
VALUES
    (7216, 'event_av_ryson_eye'),
    (7218, 'event_av_ryson_eye'),
    (7219, 'event_av_ryson_eye');

INSERT INTO `creature`
    (`guid`, `id`, `map`, `spawnMask`, `position_x`, `position_y`, `position_z`, `orientation`,
     `spawntimesecsmin`, `spawntimesecsmax`, `spawndist`, `MovementType`)
VALUES
    -- Syndicate Master Ryson (neutral questgiver/gossip)
    (3003045, 13151, 30, 1, -58.00, -506.00, 44.00, 2.30, 300, 300, 0, 0),
    -- 3x Syndicate Brigand (13149, Fac 108)
    (3003046, 13149, 30, 1, -66.00, -503.00, 43.90, 2.10, 360, 360, 6, 1),
    (3003047, 13149, 30, 1, -53.00, -514.00, 44.10, 2.60, 360, 360, 6, 1),
    (3003048, 13149, 30, 1, -68.00, -513.00, 44.00, 1.90, 360, 360, 6, 1),
    -- 3x Syndicate Agent (13150, Fac 108)
    (3003049, 13150, 30, 1, -55.00, -499.00, 43.80, 2.40, 360, 360, 6, 1),
    (3003050, 13150, 30, 1, -63.00, -516.00, 44.10, 2.00, 360, 360, 6, 1),
    (3003051, 13150, 30, 1, -50.00, -507.00, 44.00, 2.80, 360, 360, 6, 1);

INSERT INTO `creature_battleground` (`guid`, `event1`, `event2`)
VALUES
    (3003045, 73, 0),
    (3003046, 73, 0),
    (3003047, 73, 0),
    (3003048, 73, 0),
    (3003049, 73, 0),
    (3003050, 73, 0),
    (3003051, 73, 0);

INSERT INTO `gameobject`
    (`guid`, `id`, `map`, `spawnMask`, `position_x`, `position_y`, `position_z`, `orientation`,
     `rotation0`, `rotation1`, `rotation2`, `rotation3`, `spawntimesecsmin`, `spawntimesecsmax`)
VALUES
    -- 178584 Ryson's All Seeing Eye chest
    (3001010, 178584, 30, 1, -65.00, -509.00, 43.95, 0.0, 0, 0, 0, 1, 120, 120),
    -- 178606 Horde Spell Focus (1164) & 178608 Alliance Spell Focus (1165)
    (3001011, 178606, 30, 1, -56.00, -503.00, 44.00, 0.0, 0, 0, 0, 1,  60,  60),
    (3001012, 178608, 30, 1, -60.00, -503.00, 44.00, 0.0, 0, 0, 0, 1,  60,  60);

INSERT INTO `gameobject_battleground` (`guid`, `event1`, `event2`)
VALUES
    (3001010, 73, 0),
    (3001011, 73, 0),
    (3001012, 73, 0);

-- -----------------------------------------------------------------------------
-- 5. EVENT 74 — 14 Dense 2005 Road & Choke Patrols (7x 14284 SP + 7x 14285 FW)
--    Keeps existing working 5-script EventAI on 14284/14285 untouched; every
--    spawn uses verified road waypoints while leaving Ram/Wolf pastures & mines
--    clear for own-team Cavalry Tamers and Mine Harvesters.
-- -----------------------------------------------------------------------------
INSERT INTO `creature`
    (`guid`, `id`, `map`, `spawnMask`, `position_x`, `position_y`, `position_z`, `orientation`,
     `spawntimesecsmin`, `spawntimesecsmax`, `spawndist`, `MovementType`)
VALUES
    -- 7x Stormpike Battleguard (14284): Stonehearth / Icewing / Alliance Slope / Stormpike road
    (3003052, 14284, 30, 1,  -11.27, -237.67, 10.78, 3.20, 300, 300, 18, 1),
    (3003053, 14284, 30, 1,  123.15, -375.13, 42.90, 3.60, 300, 300, 18, 1),
    (3003054, 14284, 30, 1,  170.28, -400.06, 42.80, 3.50, 300, 300, 18, 1),
    (3003055, 14284, 30, 1,  232.21, -406.17, 41.25, 3.40, 300, 300, 18, 1),
    (3003056, 14284, 30, 1,  315.12, -384.08, -0.80, 3.30, 300, 300, 18, 1),
    (3003057, 14284, 30, 1,  424.08, -380.07, -1.24, 3.10, 300, 300, 18, 1),
    (3003058, 14284, 30, 1,  578.91, -330.97, 28.25, 3.40, 300, 300, 18, 1),
    -- 7x Frostwolf Battleguard (14285): Iceblood / Tower Point / Frostwolf road
    (3003059, 14285, 30, 1, -421.08, -321.66, 17.79, 0.25, 300, 300, 18, 1),
    (3003060, 14285, 30, 1, -520.03, -342.16, 34.35, 0.20, 300, 300, 18, 1),
    (3003061, 14285, 30, 1, -579.70, -315.04, 46.35, 0.35, 300, 300, 18, 1),
    (3003062, 14285, 30, 1, -653.80, -387.04, 62.08, 0.45, 300, 300, 18, 1),
    (3003063, 14285, 30, 1, -711.44, -362.86, 66.75, 0.30, 300, 300, 18, 1),
    (3003064, 14285, 30, 1, -846.83, -355.18, 50.08, 0.20, 300, 300, 18, 1),
    (3003065, 14285, 30, 1, -970.16, -397.02, 49.23, 0.15, 300, 300, 18, 1);

INSERT INTO `creature_battleground` (`guid`, `event1`, `event2`)
VALUES
    (3003052, 74, 0),
    (3003053, 74, 0),
    (3003054, 74, 0),
    (3003055, 74, 0),
    (3003056, 74, 0),
    (3003057, 74, 0),
    (3003058, 74, 0),
    (3003059, 74, 0),
    (3003060, 74, 0),
    (3003061, 74, 0),
    (3003062, 74, 0),
    (3003063, 74, 0),
    (3003064, 74, 0),
    (3003065, 74, 0);

-- Safety guard: remove any creature_ai_scripts for newly ScriptDevAI-bound NPCs
-- so CreatureEventAI never logs startup warnings (leaves 14284/14285 intact).
DELETE FROM `creature_ai_scripts`
WHERE `creature_id` IN (
    12159, 10984, 11679, 12156, 12157, 13956, 13957,
    13356, 13357,
    13377, 13378, 13416,
    13151
);

-- -----------------------------------------------------------------------------
-- 6. 8 Racial Trophies (18142..18147, 18206, 18207) & Bounty Hunter Quests
--    - Allocate uint16-safe conditions 60010..60028 (child < parent required by
--      Conditions.cpp:606 for CONDITION_AND!):
--        60010      : CONDITION_PVP_SCRIPT(2597, 23 = AV_COND_RACIAL_TROPHIES_ENABLED)
--        60011..60018: CONDITION_RACE_CLASS (flags=2 SWAP_TARGETS) for Races 1..8
--        60021..60028: CONDITION_AND(60010, 60011..60018)
--    - Replace Phase 0 placeholder 60005 in reference_loot_template (entry = 1).
--    - Fix RequiredRaces, SpecialFlags, and repeatable rep rewards on 7361..7428.
--    - Wire all 16 quests to home-base Bounty Hunters (14185, 14186, 13448 H;
--      14187, 14188, 13447 A) + Wanted Boards (179437, 179438).
-- -----------------------------------------------------------------------------
DELETE FROM `conditions`
WHERE `condition_entry` BETWEEN 60010 AND 60028;

INSERT INTO `conditions`
    (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`, `comments`)
VALUES
    (60010, 38, 2597, 23, 0, 0, 0, 'AV Phase 4: EnableRacialTrophies config active (AV_COND_RACIAL_TROPHIES_ENABLED)'),
    (60011, 14,    1,  0, 0, 0, 2, 'AV Racial Trophy: Looted corpse/player is Human (raceMask 1 -> 18144)'),
    (60012, 14,    2,  0, 0, 0, 2, 'AV Racial Trophy: Looted corpse/player is Orc (raceMask 2 -> 18207)'),
    (60013, 14,    4,  0, 0, 0, 2, 'AV Racial Trophy: Looted corpse/player is Dwarf (raceMask 4 -> 18206)'),
    (60014, 14,    8,  0, 0, 0, 2, 'AV Racial Trophy: Looted corpse/player is Night Elf (raceMask 8 -> 18142)'),
    (60015, 14,   16,  0, 0, 0, 2, 'AV Racial Trophy: Looted corpse/player is Undead (raceMask 16 -> 18147)'),
    (60016, 14,   32,  0, 0, 0, 2, 'AV Racial Trophy: Looted corpse/player is Tauren (raceMask 32 -> 18145)'),
    (60017, 14,   64,  0, 0, 0, 2, 'AV Racial Trophy: Looted corpse/player is Gnome (raceMask 64 -> 18143)'),
    (60018, 14,  128,  0, 0, 0, 2, 'AV Racial Trophy: Looted corpse/player is Troll (raceMask 128 -> 18146)'),
    (60021, -1, 60010, 60011, 0, 0, 0, 'AV Racial Trophy: Enabled AND Human corpse (18144 Human Bone Chip)'),
    (60022, -1, 60010, 60012, 0, 0, 0, 'AV Racial Trophy: Enabled AND Orc corpse (18207 Orc Tooth)'),
    (60023, -1, 60010, 60013, 0, 0, 0, 'AV Racial Trophy: Enabled AND Dwarf corpse (18206 Dwarf Spine)'),
    (60024, -1, 60010, 60014, 0, 0, 0, 'AV Racial Trophy: Enabled AND Night Elf corpse (18142 Severed Night Elf Head)'),
    (60025, -1, 60010, 60015, 0, 0, 0, 'AV Racial Trophy: Enabled AND Undead corpse (18147 Forsaken Heart)'),
    (60026, -1, 60010, 60016, 0, 0, 0, 'AV Racial Trophy: Enabled AND Tauren corpse (18145 Tauren Hoof)'),
    (60027, -1, 60010, 60017, 0, 0, 0, 'AV Racial Trophy: Enabled AND Gnome corpse (18143 Tuft of Gnome Hair)'),
    (60028, -1, 60010, 60018, 0, 0, 0, 'AV Racial Trophy: Enabled AND Troll corpse (18146 Darkspear Troll Mojo)');

UPDATE `reference_loot_template` SET `condition_id` = 60021 WHERE `entry` = 1 AND `item` = 18144;
UPDATE `reference_loot_template` SET `condition_id` = 60022 WHERE `entry` = 1 AND `item` = 18207;
UPDATE `reference_loot_template` SET `condition_id` = 60023 WHERE `entry` = 1 AND `item` = 18206;
UPDATE `reference_loot_template` SET `condition_id` = 60024 WHERE `entry` = 1 AND `item` = 18142;
UPDATE `reference_loot_template` SET `condition_id` = 60025 WHERE `entry` = 1 AND `item` = 18147;
UPDATE `reference_loot_template` SET `condition_id` = 60026 WHERE `entry` = 1 AND `item` = 18145;
UPDATE `reference_loot_template` SET `condition_id` = 60027 WHERE `entry` = 1 AND `item` = 18143;
UPDATE `reference_loot_template` SET `condition_id` = 60028 WHERE `entry` = 1 AND `item` = 18146;

-- Intro bounty quests 7361..7366 (+500 city / +500 AV rep) -> one-time (SpecialFlags = 0)
UPDATE `quest_template`
SET `SpecialFlags` = 0
WHERE `entry` IN (7361, 7362, 7363, 7364, 7365, 7366);

-- Fix missing RequiredRaces (0 -> 77 Alliance / 178 Horde)
UPDATE `quest_template` SET `RequiredRaces` = 77  WHERE `entry` IN (7402, 7426, 7428);
UPDATE `quest_template` SET `RequiredRaces` = 178 WHERE `entry` = 7427;

-- Populate repeatable rep rewards (+10 AV faction + +10 matching capital city) on 7421..7428
UPDATE `quest_template` SET `RewRepFaction1` = 729, `RewRepValue1` = 10, `RewRepFaction2` = 530, `RewRepValue2` = 10 WHERE `entry` = 7421;
UPDATE `quest_template` SET `RewRepFaction1` = 729, `RewRepValue1` = 10, `RewRepFaction2` =  81, `RewRepValue2` = 10 WHERE `entry` = 7422;
UPDATE `quest_template` SET `RewRepFaction1` = 729, `RewRepValue1` = 10, `RewRepFaction2` =  68, `RewRepValue2` = 10 WHERE `entry` = 7423;
UPDATE `quest_template` SET `RewRepFaction1` = 729, `RewRepValue1` = 10, `RewRepFaction2` =  76, `RewRepValue2` = 10 WHERE `entry` = 7427;
UPDATE `quest_template` SET `RewRepFaction1` = 730, `RewRepValue1` = 10, `RewRepFaction2` =  54, `RewRepValue2` = 10 WHERE `entry` = 7424;
UPDATE `quest_template` SET `RewRepFaction1` = 730, `RewRepValue1` = 10, `RewRepFaction2` =  69, `RewRepValue2` = 10 WHERE `entry` = 7425;
UPDATE `quest_template` SET `RewRepFaction1` = 730, `RewRepValue1` = 10, `RewRepFaction2` =  72, `RewRepValue2` = 10 WHERE `entry` = 7426;
UPDATE `quest_template` SET `RewRepFaction1` = 730, `RewRepValue1` = 10, `RewRepFaction2` =  47, `RewRepValue2` = 10 WHERE `entry` = 7428;

-- Wire all 16 racial trophy quests to home-base Bounty Hunters & Officers
DELETE FROM `creature_questrelation`
WHERE `quest` IN (7361, 7362, 7363, 7364, 7365, 7366, 7401, 7402, 7421, 7422, 7423, 7424, 7425, 7426, 7427, 7428);

INSERT INTO `creature_questrelation` (`id`, `quest`)
VALUES
    -- Horde (Frostwolf Keep): 14185 Najak Hexxen (NE + Human), 14186 Ravak Grimtotem (Gnome), 13448 Sgt. Yazra (Dwarf)
    (14185, 7361), (14185, 7421),
    (14185, 7363), (14185, 7423),
    (14186, 7362), (14186, 7422),
    (13448, 7401), (13448, 7427),
    -- Alliance (Dun Baldar): 14187 Athramanis (Troll + Undead), 14188 Dirk Swindle (Tauren), 13447 Cpl. Noreg (Orc)
    (14187, 7365), (14187, 7425),
    (14187, 7366), (14187, 7426),
    (14188, 7364), (14188, 7424),
    (13447, 7402), (13447, 7428);

DELETE FROM `creature_involvedrelation`
WHERE `quest` IN (7361, 7362, 7363, 7364, 7365, 7366, 7401, 7402, 7421, 7422, 7423, 7424, 7425, 7426, 7427, 7428);

INSERT INTO `creature_involvedrelation` (`id`, `quest`)
VALUES
    (14185, 7361), (14185, 7421),
    (14185, 7363), (14185, 7423),
    (14186, 7362), (14186, 7422),
    (13448, 7401), (13448, 7427),
    (14187, 7365), (14187, 7425),
    (14187, 7366), (14187, 7426),
    (14188, 7364), (14188, 7424),
    (13447, 7402), (13447, 7428);

-- Wire Wanted Boards (179437 Wanted: ORCS! -> 7402; 179438 Wanted: DWARVES! -> 7401)
DELETE FROM `gameobject_involvedrelation`
WHERE (`id` = 179437 AND `quest` = 7402)
   OR (`id` = 179438 AND `quest` = 7401);

INSERT INTO `gameobject_involvedrelation` (`id`, `quest`)
VALUES
    (179437, 7402),
    (179438, 7401);
