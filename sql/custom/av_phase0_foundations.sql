-- =============================================================================
-- Alterac Valley — Phase 0 Foundations (Epic 2005 AV Overhaul)
-- Target database: classicmangos
-- Paired with BattleGroundAV::IsConditionFulfilled (AVScriptCondition enum)
-- and Conditions.cpp (CONDITION_PVP_SCRIPT IsValid + CONDITION_TEAM Corpse fix).
--
-- Allocated IDs (verified unused against ClassicDB 1.12.1):
--   - conditions.condition_entry : 60001..60005
--       IMPORTANT: MUST stay <= 65535 because LootStoreItem::conditionId and
--       LootItem::conditionId in LootMgr.h are uint16 : 16 bitfields!
--   - creature.guid              : 3003028 (Warmaster Garrick, Map 30)
--
-- Idempotent: safe to apply repeatedly with zero errors.
-- =============================================================================

USE `classicmangos`;

-- -----------------------------------------------------------------------------
-- 1. Allocate unused uint16-safe AV Phase 0 conditions (60001..60005)
--    (Also cleans up legacy 90001..90005 rows if previously applied.)
--    - 60001/60002: Swapped corpse/dead-player team checks (CONDITION_TEAM = 6,
--                   flags = 2 CONDITION_FLAG_SWAP_TARGETS) for insignia loot.
--    - 60003/60004: CONDITION_PVP_SCRIPT (type = 38, value1 = 2597 AV zone,
--                   value2 = AV_COND_IRONDEEP_MINE_OWNER(1) /
--                            AV_COND_COLDTOOTH_MINE_OWNER(2)) for mine crates.
--    - 60005:       Always-false placeholder (CONDITION_NONE = 0, flags = 1
--                   CONDITION_FLAG_REVERSE_RESULT) safely silencing the 8
--                   racial trophies (whose corrupted ClassicDB conditions
--                   293..300 otherwise drop Human Bone Chips & Orc Teeth at 75%
--                   off every corpse) until Phase 4 adds Corpse* race support.
-- -----------------------------------------------------------------------------
DELETE FROM `conditions`
WHERE `condition_entry` BETWEEN 90001 AND 90005;

DELETE FROM `conditions`
WHERE `condition_entry` BETWEEN 60001 AND 60005;

INSERT INTO `conditions`
    (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`, `comments`)
VALUES
    (60001,  6,  469, 0, 0, 0, 2, 'AV Insignia: Looted corpse/player is Alliance (drops 17306 Stormpike Soldier''s Blood)'),
    (60002,  6,   67, 0, 0, 0, 2, 'AV Insignia: Looted corpse/player is Horde (drops 17423 Storm Crystal)'),
    (60003, 38, 2597, 1, 0, 0, 0, 'AV Mine Crate: Looter team owns Irondeep Mine (AV_COND_IRONDEEP_MINE_OWNER)'),
    (60004, 38, 2597, 2, 0, 0, 0, 'AV Mine Crate: Looter team owns Coldtooth Mine (AV_COND_COLDTOOTH_MINE_OWNER)'),
    (60005,  0,    0, 0, 0, 0, 1, 'AV Phase 0: Disabled placeholder (always false) for 8 racial trophies until Phase 4');

-- -----------------------------------------------------------------------------
-- 2. Fix Player Insignia Skinning Loot (reference_loot_template entry = 1)
--    - 17306 Stormpike Soldier's Blood: -100 / cond 4 -> +80 / cond 60001
--    - 17423 Storm Crystal:             -100 / cond 3 -> +80 / cond 60002
--    - 18142..18147, 18206, 18207 (8 racial trophies): corrupted conds 293..300
--      -> silenced via cond 60005 until Phase 4 corpse-race support.
-- -----------------------------------------------------------------------------
UPDATE `reference_loot_template`
SET `ChanceOrQuestChance` = 80,
    `condition_id` = 60001
WHERE `entry` = 1
  AND `item` = 17306;

UPDATE `reference_loot_template`
SET `ChanceOrQuestChance` = 80,
    `condition_id` = 60002
WHERE `entry` = 1
  AND `item` = 17423;

UPDATE `reference_loot_template`
SET `condition_id` = 60005
WHERE `entry` = 1
  AND `item` IN (18142, 18143, 18144, 18145, 18146, 18147, 18206, 18207)
  AND `condition_id` NOT BETWEEN 60021 AND 60028;

-- -----------------------------------------------------------------------------
-- 3. Fix AV Creature Loot for 17306 (Stormpike Soldier's Blood) & faction-gate
--    17423 (Storm Crystal).
--    - All 126 creature_loot_template rows for 17306 are AV NPCs currently set
--      to negative quest chances (-100, -31, -25, -20, -8) with condition_id=0.
--      Flip to +80% (matching 17423's +80%) and bind existing ClassicDB
--      condition_id = 3 (Horde looter) so Alliance kills don't loot Horde blood.
--    - Bind existing ClassicDB condition_id = 4 (Alliance looter) on 17423 rows
--      where condition_id = 0 so Horde kills don't loot Alliance Storm Crystals.
-- -----------------------------------------------------------------------------
UPDATE `creature_loot_template`
SET `ChanceOrQuestChance` = 80,
    `condition_id` = 3
WHERE `item` = 17306;

UPDATE `creature_loot_template`
SET `condition_id` = 4
WHERE `item` = 17423
  AND `condition_id` = 0;

-- -----------------------------------------------------------------------------
-- 4. Mine Supply Crates (gameobject_loot_template 15760 Irondeep / 15804 Coldtooth)
--    - Flip ChanceOrQuestChance from -100 to +100 and bind CONDITION_PVP_SCRIPT
--      (60003 / 60004). Positive chance is mandatory because LootMgr.cpp treats
--      negative chances as LOOTITEM_TYPE_QUEST (skipping condition_id entirely)
--      and requiring repeatable quests 5892/6982/5893/6985 active in quest log.
-- -----------------------------------------------------------------------------
UPDATE `gameobject_loot_template`
SET `ChanceOrQuestChance` = 100,
    `condition_id` = 60003
WHERE `entry` = 15760
  AND `item` = 17522;

UPDATE `gameobject_loot_template`
SET `ChanceOrQuestChance` = 100,
    `condition_id` = 60004
WHERE `entry` = 15804
  AND `item` = 17542;

-- -----------------------------------------------------------------------------
-- 5. Add missing UNIT_NPC_FLAG_GOSSIP (bit 1) on 8 AV NPCs
--    13179 Guse, 13180 Jeztor, 13181 Mulverick, 13236 Thurloga,
--    13441 FW Wolf Rider Cmdr, 13446 Teravaine, 13449 Garrick, 12097 FW QM
-- -----------------------------------------------------------------------------
UPDATE `creature_template`
SET `NpcFlags` = `NpcFlags` | 1
WHERE `Entry` IN (13179, 13180, 13181, 13236, 13441, 13446, 13449, 12097);

-- -----------------------------------------------------------------------------
-- 6. Warmaster Garrick (13449): Fix Faction (85 Orgrimmar -> 1214 Frostwolf Clan)
--    and spawn on Map 30 outside Iceblood Garrison courtyard (mirroring Field
--    Marshal Teravaine 13446 at guid 3003027).
--    Coords (-499.532, -204.606, 57.4507, o=6.10) verified flat walkable ground
--    just south of Lt. Vol'talar (-498.93, -195.04, 57.55) outside Iceblood
--    Garrison entrance.
-- -----------------------------------------------------------------------------
UPDATE `creature_template`
SET `Faction` = 1214
WHERE `Entry` = 13449;

DELETE FROM `creature`
WHERE `guid` = 3003028
  AND `id` = 13449;

INSERT INTO `creature`
    (`guid`, `id`, `map`, `spawnMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecsmin`, `spawntimesecsmax`, `spawndist`, `MovementType`)
VALUES
    (3003028, 13449, 30, 1, -499.532000, -204.606000, 57.450700, 6.100000, 600, 600, 0, 0);
