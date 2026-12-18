-- =============================================================================
-- Alterac Valley — Phase 5 Polish & Production-Readiness Fixes
-- Target database: classicmangos
-- Paired with BattleGroundAV Phase 5 (boss-room 45y leash + split-pull guard,
-- real-player /bg tactical nudges, per-instance Map 30 profiling, match-end
-- entity cleanup).
--
-- Changes:
--   1. Fix AC #10460 Marshal / Warmaster / Wolf split-pull exploit on Map 30:
--      Add FLAG_TO_AGGRO_ON_AGGRO (0x0002) to all 10 creature_linking_template
--      rows for master_entry 11946 (Drek'Thar: 12121, 12122, 14772, 14773,
--      14776, 14777) and 11948 (Vanndar: 14762..14765), turning 16385 -> 16387
--      and 16389 -> 16391 so pulling ANY Marshal, Warmaster, or Wolf solo
--      immediately pulls the General and cascades to every live sibling.
--   2. Fix Horde Empty Stables (quest 7001) reputation parity with Alliance
--      Empty Stables (quest 7027: Ironforge +10): award Orgrimmar (76) +10 rep.
--
-- Idempotent: safe to apply repeatedly with zero errors.
-- =============================================================================

USE `classicmangos`;

-- -----------------------------------------------------------------------------
-- 1. Close Marshal / Warmaster / Wolf Split-Pull Exploit (Map 30)
--    Stock ClassicDB sets flag = 16385 (0x4001 = FLAG_EVADE_ON_EVADE |
--    FLAG_AGGRO_ON_AGGRO) on Marshals/Warmasters and 16389 (0x4005) on
--    Draka/Duros, omitting FLAG_TO_AGGRO_ON_AGGRO (0x0002).
-- -----------------------------------------------------------------------------
UPDATE `creature_linking_template`
SET `flag` = `flag` | 2
WHERE `map` = 30
  AND `master_entry` IN (11946, 11948);

-- -----------------------------------------------------------------------------
-- 2. Horde Empty Stables (7001) Reputation Parity with Alliance 7027
-- -----------------------------------------------------------------------------
UPDATE `quest_template`
SET `RewRepFaction1` = 76,
    `RewRepValue1` = 10
WHERE `entry` = 7001
  AND `RewRepFaction1` = 0;
