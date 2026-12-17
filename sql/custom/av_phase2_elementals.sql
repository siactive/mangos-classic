-- =============================================================================
-- Alterac Valley — Phase 2 Elemental Lords (Ivus & Lokholar)
-- Target database: classicmangos
-- Paired with ScriptDevAI battleground_av.cpp and BattleGroundAV elemental
-- state machine (ELEM_COLLECTING .. ELEM_FINISHED).
--
-- Allocated IDs (verified unused against ClassicDB 1.12.1):
--   - conditions.condition_entry : 60006 (uint16-safe <= 65535)
--   - gossip_menu.entry          : 60100 (Primalist Thurloga -> npc_text 6100)
--   - scripted_event_id.id       : 7060 (Lokholar), 7268 (Ivus)
--
-- Locked ScriptNames:
--   - 'boss_av_elemental_lord'    : 13419 (Ivus), 13256 (Lokholar)
--   - 'npc_av_elemental_summoner' : 13442 (Renferal), 13236 (Thurloga)
--   - 'event_av_summon_elemental' : scripted_event_id 7060 & 7268
--
-- Idempotent: safe to apply repeatedly with zero errors.
-- =============================================================================

USE `classicmangos`;

-- -----------------------------------------------------------------------------
-- 1. Bind ScriptDevAI ScriptNames, clear AIName, and remove superseded
--    creature_ai_scripts rows on Elemental Bosses & Summoners so C++ AI owns
--    combat/escort/gossip cleanly with zero CreatureEventAI startup errors.
--    (Acolytes 13443 Druid of the Grove & 13284 Frostwolf Shaman keep their
--    existing EventAI scripts intact.)
-- -----------------------------------------------------------------------------
UPDATE `creature_template`
SET `AIName` = '',
    `ScriptName` = 'boss_av_elemental_lord'
WHERE `Entry` IN (13419, 13256);

UPDATE `creature_template`
SET `AIName` = '',
    `ScriptName` = 'npc_av_elemental_summoner'
WHERE `Entry` IN (13442, 13236);

DELETE FROM `creature_ai_scripts`
WHERE `creature_id` IN (13419, 13256, 13442, 13236);

-- -----------------------------------------------------------------------------
-- 2. Register ritual completion events in scripted_event_id:
--    - 7060: Fired by spell 21249 (Call of the Nether) on GO 178465 (Altar of Summoning)
--    - 7268: Fired by spell 21648 (Call to Ivus) on GO 178670 (Circle of Calling)
-- -----------------------------------------------------------------------------
DELETE FROM `scripted_event_id`
WHERE `id` IN (7060, 7268);

INSERT INTO `scripted_event_id` (`id`, `ScriptName`)
VALUES
    (7060, 'event_av_summon_elemental'),
    (7268, 'event_av_summon_elemental');

-- -----------------------------------------------------------------------------
-- 3. Allocate uint16-safe condition 60006 (AV_COND_ELEM_COLLECTING) and bind
--    to Elemental turn-in quests (6881/7386 Alliance, 6801/7385 Horde) so
--    turn-ins hide cleanly once a team reaches ScaledQuota(200) and transitions
--    out of ELEM_COLLECTING. (In ClassicMode=0 state stays ELEM_COLLECTING so
--    stock turn-ins remain available.)
-- -----------------------------------------------------------------------------
DELETE FROM `conditions`
WHERE `condition_entry` = 60006;

INSERT INTO `conditions`
    (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`, `comments`)
VALUES
    (60006, 38, 2597, 20, 0, 0, 0, 'AV Elemental: Team is still collecting Crystals/Blood (AV_COND_ELEM_COLLECTING)');

UPDATE `quest_template`
SET `RequiredCondition` = 60006
WHERE `entry` IN (6881, 7386, 6801, 7385);

-- -----------------------------------------------------------------------------
-- 4. Link Primalist Thurloga (13236) to existing authentic ClassicDB npc_text
--    6100 ("I have made contact, $N. It is Lokholar the Ice Lord...") via
--    unused gossip_menu entry 60100.
-- -----------------------------------------------------------------------------
DELETE FROM `gossip_menu`
WHERE `entry` = 60100;

INSERT INTO `gossip_menu` (`entry`, `text_id`, `script_id`, `condition_id`)
VALUES
    (60100, 6100, 0, 0);

UPDATE `creature_template`
SET `GossipMenuId` = 60100
WHERE `Entry` = 13236;
