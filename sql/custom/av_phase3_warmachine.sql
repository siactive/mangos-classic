-- =============================================================================
-- Alterac Valley — Phase 3 War-Machine (Wing Commanders & Air Strikes,
-- Cavalry Charges, Ground Assaults)
-- Target database: classicmangos
-- Paired with ScriptDevAI battleground_av.cpp and BattleGroundAV Phase 3
-- war-machine state machines.
--
-- Allocated IDs (verified unused against ClassicDB 1.12.1):
--   - gameobject_template.entry  : 178547 (Jeztor's Beacon), 178549 (Mulverick's Beacon)
--   - conditions.condition_entry : 60007..60009 (uint16-safe <= 65535)
--   - gossip_menu.entry          : 60101..60107
--   - npc_text.ID                : 60101..60104, 60106, 60107 (60105 reuses 6718)
--   - scripted_event_id.id       : 7143, 7150, 7158, 7319, 7323, 7327
--
-- Locked ScriptNames:
--   - 'npc_av_wing_commander'        : 13438, 13439, 13437, 13179, 13180, 13181
--   - 'npc_av_aerial_unit'           : 14946, 14948, 14947, 14943, 14944, 14945
--   - 'npc_av_cavalry_commander'     : 13577, 13441
--   - 'npc_av_tameable_mount'        : 10990, 10981
--   - 'npc_av_war_assault_unit'      : 13576, 13440, 13516..13531
--   - 'npc_av_quartermaster'         : 12096, 12097
--   - 'npc_av_ground_assault_marshal': 13446, 13449
--   - 'go_av_airstrike_beacon'       : 178725, 178724, 178726, 178545, 178547, 178549
--   - 'event_av_beacon_plant'        : 7143, 7150, 7158, 7319, 7323, 7327
--
-- Idempotent: safe to apply repeatedly with zero errors.
-- =============================================================================

USE `classicmangos`;

-- -----------------------------------------------------------------------------
-- 1. Insert missing Horde Air Strike Beacon GO templates (178547 Jeztor's
--    Beacon, 178549 Mulverick's Beacon, mirroring 178545 Guse's Beacon) and
--    bind 'go_av_airstrike_beacon' on all 6 Beacon GOs.
--    Note: Clear data0 (lockId=99 -> 0) on 178725/178726 to match 178724/178545
--    so CMSG_GAMEOBJ_USE disarms all 6 Beacons cleanly without spell-lock errors.
-- -----------------------------------------------------------------------------
DELETE FROM `gameobject_template`
WHERE `entry` IN (178547, 178549);

INSERT INTO `gameobject_template`
    (`entry`, `type`, `displayId`, `name`, `IconName`, `faction`, `flags`, `ExtraFlags`, `size`,
     `data0`, `data1`, `data2`, `data3`, `data4`, `data5`, `ScriptName`)
VALUES
    (178547, 10, 5311, 'Jeztor''s Beacon',    '', 0, 0, 2, 1, 0, 0, 7151, 196608, 0, 1, 'go_av_airstrike_beacon'),
    (178549, 10, 5311, 'Mulverick''s Beacon', '', 0, 0, 2, 1, 0, 0, 7159, 196608, 0, 1, 'go_av_airstrike_beacon');

UPDATE `gameobject_template`
SET `ScriptName` = 'go_av_airstrike_beacon',
    `data0` = 0
WHERE `entry` IN (178725, 178724, 178726, 178545, 178547, 178549);

-- -----------------------------------------------------------------------------
-- 2. Bind ScriptDevAI ScriptNames, clear AIName = '', and remove superseded
--    creature_ai_scripts rows on all 36 scripted Phase 3 creatures so C++ AI
--    owns rescue/airstrike/taming/assault behavior with 0 CreatureEventAI errors.
--    Also set InhabitType = 7 (Ground|Water|Air, matching 14947) on all 6
--    Aerial Units so levitate flying splines work cleanly.
-- -----------------------------------------------------------------------------
UPDATE `creature_template`
SET `AIName` = '',
    `ScriptName` = 'npc_av_wing_commander'
WHERE `Entry` IN (13438, 13439, 13437, 13179, 13180, 13181);

UPDATE `creature_template`
SET `AIName` = '',
    `ScriptName` = 'npc_av_aerial_unit',
    `InhabitType` = 7
WHERE `Entry` IN (14946, 14948, 14947, 14943, 14944, 14945);

UPDATE `creature_template`
SET `AIName` = '',
    `ScriptName` = 'npc_av_cavalry_commander'
WHERE `Entry` IN (13577, 13441);

UPDATE `creature_template`
SET `AIName` = '',
    `ScriptName` = 'npc_av_tameable_mount'
WHERE `Entry` IN (10990, 10981);

UPDATE `creature_template`
SET `AIName` = '',
    `ScriptName` = 'npc_av_war_assault_unit'
WHERE `Entry` IN (
    13576, 13440,
    13524, 13525, 13526, 13527,
    13520, 13521, 13522, 13523,
    13528, 13529, 13530, 13531,
    13516, 13517, 13518, 13519
);

UPDATE `creature_template`
SET `AIName` = '',
    `ScriptName` = 'npc_av_quartermaster'
WHERE `Entry` IN (12096, 12097);

UPDATE `creature_template`
SET `AIName` = '',
    `ScriptName` = 'npc_av_ground_assault_marshal'
WHERE `Entry` IN (13446, 13449);

DELETE FROM `creature_ai_scripts`
WHERE `creature_id` IN (
    13438, 13439, 13437, 13179, 13180, 13181,
    14946, 14948, 14947, 14943, 14944, 14945,
    13577, 13441,
    10990, 10981,
    13576, 13440,
    13524, 13525, 13526, 13527,
    13520, 13521, 13522, 13523,
    13528, 13529, 13530, 13531,
    13516, 13517, 13518, 13519,
    12096, 12097,
    13446, 13449
);

-- -----------------------------------------------------------------------------
-- 3. Register all 6 Air Strike Beacon plant events in scripted_event_id:
--    - Alliance: 7323 (Slidore 21729), 7327 (Vipore 21730), 7319 (Ichman 21728)
--    - Horde:    7143 (Guse 21355),    7150 (Jeztor 21370), 7158 (Mulverick 21371)
-- -----------------------------------------------------------------------------
DELETE FROM `scripted_event_id`
WHERE `id` IN (7143, 7150, 7158, 7319, 7323, 7327);

INSERT INTO `scripted_event_id` (`id`, `ScriptName`)
VALUES
    (7143, 'event_av_beacon_plant'),
    (7150, 'event_av_beacon_plant'),
    (7158, 'event_av_beacon_plant'),
    (7319, 'event_av_beacon_plant'),
    (7323, 'event_av_beacon_plant'),
    (7327, 'event_av_beacon_plant');

-- -----------------------------------------------------------------------------
-- 4. Allocate uint16-safe conditions 60007..60009 (AV_COND_WC0..2_AT_BASE_COLLECT)
--    and bind to Fleet turn-in quests so each Wing Commander's Flesh/Medal
--    quest only appears once that Commander is rescued at home base & < quota.
-- -----------------------------------------------------------------------------
DELETE FROM `conditions`
WHERE `condition_entry` BETWEEN 60007 AND 60009;

INSERT INTO `conditions`
    (`condition_entry`, `type`, `value1`, `value2`, `value3`, `value4`, `flags`, `comments`)
VALUES
    (60007, 38, 2597, 10, 0, 0, 0, 'AV WingCmdr 0 (Slidore/Guse): Rescued at base and collecting Flesh/Medals (AV_COND_WC0_AT_BASE_COLLECT)'),
    (60008, 38, 2597, 11, 0, 0, 0, 'AV WingCmdr 1 (Vipore/Jeztor): Rescued at base and collecting Flesh/Medals (AV_COND_WC1_AT_BASE_COLLECT)'),
    (60009, 38, 2597, 12, 0, 0, 0, 'AV WingCmdr 2 (Ichman/Mulverick): Rescued at base and collecting Flesh/Medals (AV_COND_WC2_AT_BASE_COLLECT)');

UPDATE `quest_template` SET `RequiredCondition` = 60007 WHERE `entry` IN (6942, 6825);
UPDATE `quest_template` SET `RequiredCondition` = 60008 WHERE `entry` IN (6941, 6826);
UPDATE `quest_template` SET `RequiredCondition` = 60009 WHERE `entry` IN (6943, 6827);

-- -----------------------------------------------------------------------------
-- 5. Add missing gossip_menu (60101..60107) and npc_text entries for the 7
--    Phase 3 NPCs that currently have GossipMenuId = 0 (13179..13181, 13441,
--    12097, 13446, 13449).
-- -----------------------------------------------------------------------------
DELETE FROM `npc_text`
WHERE `ID` IN (60101, 60102, 60103, 60104, 60106, 60107);

INSERT INTO `npc_text` (`ID`, `text0_0`, `text0_1`, `prob0`)
VALUES
    (60101,
     'I am Wing Commander Guse of the Frostwolf aerial fleet. Help me get back to Frostwolf Keep and bring Stormpike Soldier''s Flesh so my War Riders can strike!',
     'I am Wing Commander Guse of the Frostwolf aerial fleet. Help me get back to Frostwolf Keep and bring Stormpike Soldier''s Flesh so my War Riders can strike!',
     1),
    (60102,
     'Jeztor here! Get me clear of these Stormpike dogs and back to Frostwolf Keep, then bring Lieutenant''s Flesh so my War Riders can rain fire from above!',
     'Jeztor here! Get me clear of these Stormpike dogs and back to Frostwolf Keep, then bring Lieutenant''s Flesh so my War Riders can rain fire from above!',
     1),
    (60103,
     'Mulverick''s grounded behind enemy lines! Clear a path back to Frostwolf Keep and bring Commander''s Flesh so we can light up the Alliance base!',
     'Mulverick''s grounded behind enemy lines! Clear a path back to Frostwolf Keep and bring Commander''s Flesh so we can light up the Alliance base!',
     1),
    (60104,
     'The Frostwolf Wolf Riders stand ready to thunder through Frost Dagger Pass. Bring us tamed Frostwolves and Alterac Ram Hides to outfit our cavalry!',
     'The Frostwolf Wolf Riders stand ready to thunder through Frost Dagger Pass. Bring us tamed Frostwolves and Alterac Ram Hides to outfit our cavalry!',
     1),
    (60106,
     'Field Marshal Teravaine at the ready! Bring me Stormpike Assault Orders from our Quartermaster once mine supplies are full, and my Commandos will march!',
     'Field Marshal Teravaine at the ready! Bring me Stormpike Assault Orders from our Quartermaster once mine supplies are full, and my Commandos will march!',
     1),
    (60107,
     'Warmaster Garrick stands ready! Deliver Frostwolf Assault Orders from our Quartermaster once mine supplies are full, and my Reavers will crush the Stormpike!',
     'Warmaster Garrick stands ready! Deliver Frostwolf Assault Orders from our Quartermaster once mine supplies are full, and my Reavers will crush the Stormpike!',
     1);

DELETE FROM `gossip_menu`
WHERE `entry` BETWEEN 60101 AND 60107;

INSERT INTO `gossip_menu` (`entry`, `text_id`, `script_id`, `condition_id`)
VALUES
    (60101, 60101, 0, 0),
    (60102, 60102, 0, 0),
    (60103, 60103, 0, 0),
    (60104, 60104, 0, 0),
    (60105,  6718, 0, 0),
    (60106, 60106, 0, 0),
    (60107, 60107, 0, 0);

UPDATE `creature_template` SET `GossipMenuId` = 60101 WHERE `Entry` = 13179;
UPDATE `creature_template` SET `GossipMenuId` = 60102 WHERE `Entry` = 13180;
UPDATE `creature_template` SET `GossipMenuId` = 60103 WHERE `Entry` = 13181;
UPDATE `creature_template` SET `GossipMenuId` = 60104 WHERE `Entry` = 13441;
UPDATE `creature_template` SET `GossipMenuId` = 60105 WHERE `Entry` = 12097;
UPDATE `creature_template` SET `GossipMenuId` = 60106 WHERE `Entry` = 13446;
UPDATE `creature_template` SET `GossipMenuId` = 60107 WHERE `Entry` = 13449;
