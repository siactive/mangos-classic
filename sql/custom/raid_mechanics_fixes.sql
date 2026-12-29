-- =============================================================================
-- Part 6 Raid Mechanics World DB Fixes (AQ40)
-- Target database: classicmangos
--
-- Changes:
--   1. Set `gameobject_template.data0 = 0` on `GO_TWINS_ENTER_DOOR` (180634) so
--      the Twin Emperors entrance gate defaults to closed (`GO_STATE_READY`)
--      until Huhuran (`TYPE_HUHURAN == DONE`) opens it, matching 180635/180636.
--   2. Fix `creature_spell_list` `1572600` (`15726 Eye Tentacle`) `Position = 0`
--      `SpellId` from `26141` (Hamstring) to `26143` (Mind Flay).
--
-- Idempotent: safe to apply multiple times against `classicmangos` with 0 errors.
-- =============================================================================

UPDATE `gameobject_template`
SET `data0` = 0
WHERE `entry` = 180634
  AND `data0` <> 0;

UPDATE `creature_spell_list`
SET `SpellId` = 26143
WHERE `Id` = 1572600
  AND `Position` = 0
  AND `SpellId` <> 26143;
