-- =============================================================================
-- R3 Graveyard Fallbacks, Mount Hyjal Graveyard & Deadmines Defias Overseer Fix
-- Target database: classicmangos
--
-- Changes:
--   1. Persist map-level fallback graveyards (link_kind = 1) for Eastern
--      Kingdoms (Map 0) and Kalimdor (Map 1) plus Zone 616 (Mount Hyjal)
--      graveyard link (511 = Winterspring, Everlook, TEAM_BOTH_ALLOWED) in
--      `game_graveyard_zone` to eliminate missing graveyard DBErrors.log spam.
--   2. Set `creature_template.MovementType = 0` for `entry = 634` (Defias
--      Overseer) so temporary spawns from `dbscripts_on_event` id 619
--      (`datalong3 = 0`) do not attempt to load nonexistent template `PathId = 0`
--      while preserving `creature` `guid = 3600200` (`MovementType = 2`, 26
--      `creature_movement` points) and `dbscripts_on_go_template_use` id 17155
--      (`datalong3 = 1` via `Object.cpp` `settings.pathId != 0` handling).
--
-- Idempotent: safe to apply repeatedly with zero errors.
-- =============================================================================

USE `classicmangos`;

-- -----------------------------------------------------------------------------
-- 1. Map-level fallback graveyards (link_kind = 1) & Mount Hyjal (Zone 616)
-- -----------------------------------------------------------------------------
INSERT IGNORE INTO `game_graveyard_zone` (`id`, `ghost_loc`, `link_kind`, `faction`) VALUES
(4,   0,   1, 469), -- Westfall, Sentinel Hill (Map 0, Alliance)
(96,  0,   1, 67),  -- Tirisfal Glades, Undercity (Map 0, Horde)
(35,  1,   1, 469), -- Darkshore, Auberdine (Map 1, Alliance)
(10,  1,   1, 67),  -- The Barrens, The Crossroads (Map 1, Horde)
(511, 616, 0, 0);   -- Winterspring, Everlook -> Mount Hyjal (Zone 616, both factions)

-- -----------------------------------------------------------------------------
-- 2. Defias Overseer (entry 634) template MovementType fix
--    `creature_movement_template` for entry 634 only defines PathId = 1 (used
--    by dbscripts_on_go_template_use 17155, datalong3 = 1). Temporary spawns
--    from dbscripts_on_event 619 (datalong3 = 0) fail looking for PathId = 0
--    when creature_template.MovementType = 2. Spawned creature guid 3600200
--    retains its own per-guid MovementType = 2 and 26 creature_movement rows.
-- -----------------------------------------------------------------------------
UPDATE `creature_template`
SET `MovementType` = 0
WHERE `entry` = 634
  AND `MovementType` <> 0;
