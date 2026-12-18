/*
 * This file is part of the CMaNGOS Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#ifndef __BATTLEGROUNDAV_H
#define __BATTLEGROUNDAV_H

#include "Common.h"
#include "BattleGround.h"

enum AVTimers
{
    BG_AV_MINE_YELL                     = 25 * IN_MILLISECONDS,
    BG_AV_MINE_TICK_TIMER               = 45 * IN_MILLISECONDS,
    BG_AV_MINE_RECLAIM_TIMER            = 20 * MINUTE * IN_MILLISECONDS,         // TODO: get the right value.. this is currently 20 minutes

    BG_AV_CAPTIME                       = 4 * MINUTE * IN_MILLISECONDS,          // 4 minutes
    BG_AV_SNOWFALL_FIRSTCAP             = 5 * MINUTE * IN_MILLISECONDS,          // 5 minutes but i also have seen 4:05

    BG_AV_CAPTAIN_BUFF_FIRST_TIMER      = 180 * IN_MILLISECONDS,                 // 3 minutes after doors open
    BG_AV_CAPTAIN_BUFF_INTERVAL         = 120 * IN_MILLISECONDS,                 // every 2 minutes thereafter

    BG_AV_ELEM_AUTO_START_TIMER         = 90 * IN_MILLISECONDS,                  // anti-stall escort auto-start after 200 turn-ins
    BG_AV_ELEM_RITUAL_TIMEOUT           = 15 * MINUTE * IN_MILLISECONDS,         // max wait at summoning circle before reset
    BG_AV_ELEM_ESCORT_RESET_TIMER       = 180 * IN_MILLISECONDS,                 // summoner respawn/retry cooldown after death or timeout
    BG_AV_ELEM_ESCORT_MAX_TIME          = 20 * MINUTE * IN_MILLISECONDS,         // hard anti-deadlock cap on escort march
    BG_AV_ELEM_STAGING_BASE_TIME        = 10 * MINUTE * IN_MILLISECONDS,         // base Field of Strife staging duration (scaled by QuotaScalePercent, floor 120s)
    BG_AV_ELEM_POS_SYNC_INTERVAL        = 500,                                   // ms between POD position snapshot updates

    // Phase 3 War-Machine timers (Wing Commanders, Cavalry, Ground Assaults)
    BG_AV_WC_RESPAWN_TIMER              = 120 * IN_MILLISECONDS,                 // 120s prison respawn if slain during escape
    BG_AV_WC_ESCORT_MAX_TIME            = 15 * MINUTE * IN_MILLISECONDS,         // hard anti-deadlock cap on rescue run
    BG_AV_WC_BEACON_ARM_TIMER           = 60 * IN_MILLISECONDS,                  // 60s Beacon survival before flyer launches
    BG_AV_CAV_AUTO_LAUNCH_TIMER         = 90 * IN_MILLISECONDS,                  // 90s anti-stall Cavalry Charge auto-launch
    BG_AV_CAV_WAVE_MAX_TIME             = 10 * MINUTE * IN_MILLISECONDS,         // max lifetime for active Cavalry wave
    BG_AV_CAV_COOLDOWN_TIMER            = 15 * MINUTE * IN_MILLISECONDS,         // cooldown before Cavalry can be rebuilt
    BG_AV_GA_AUTO_LAUNCH_TIMER          = 90 * IN_MILLISECONDS,                  // 90s anti-stall Ground Assault auto-launch
    BG_AV_GA_WAVE_MAX_TIME              = 10 * MINUTE * IN_MILLISECONDS,         // max lifetime for active Ground Assault wave
    BG_AV_GA_COOLDOWN_TIMER             = 15 * MINUTE * IN_MILLISECONDS,         // cooldown before Ground Assault can be rebuilt

    // Phase 4 Patch 1.5 timers (Shredders, Ryson's Eye, POD state sync)
    BG_AV_SHREDDER_MAX_TIME             = 10 * MINUTE * IN_MILLISECONDS,         // max lifetime for autonomous Shredder
    BG_AV_SHREDDER_COOLDOWN_TIMER       = 10 * MINUTE * IN_MILLISECONDS,         // cooldown before next autonomous Shredder
    BG_AV_RYSON_EYE_DURATION_TIMER      = 5 * MINUTE * IN_MILLISECONDS,          // 5m Eye in the Sky stealth-reveal duration
    BG_AV_RYSON_EYE_COOLDOWN_TIMER      = 5 * MINUTE * IN_MILLISECONDS,          // 5m cooldown between Ryson Eye activations
    BG_AV_PHASE4_SYNC_INTERVAL          = 1000,                                  // 1s Map::Update throttle for Phase 4 POD snapshots
    BG_AV_BOSS_ROOM_CHECK_INTERVAL      = 1000,                                  // 1s throttle for Vanndar/Drek'Thar room leash & aggro sync
    BG_AV_TACTICAL_NUDGE_DEFAULT_MS     = 120 * IN_MILLISECONDS,                 // default 120s real-player /bg tactical nudge window
    BG_AV_TACTICAL_NUDGE_DEDUPE_MS      = 10 * IN_MILLISECONDS,                  // 10s same-team/same-type dedupe window
};

enum AVGenericVariables
{
    BG_AV_MAX_MINES                     = 2,
    BG_AV_MAX_GRAVETYPES                = 4,
    BG_AV_MAX_GRAVEYARDS                = 9,
    BG_AV_MAX_STATES                    = 2,
    BG_AV_MAX_NODES                     = 15,
    BG_AV_MAX_TOWERS_PER_TEAM           = 4,
    BG_AV_MAX_WING_COMMANDERS           = 3,
    BG_AV_MAX_ELEM_ACOLYTES             = 3,
    BG_AV_MAX_STABLED_VISUALS           = 10,
    BG_AV_MAX_CAVALRY_UNITS             = 8,
    BG_AV_MAX_GROUND_ASSAULT_UNITS      = 8,
    BG_AV_MAX_LANDMINES_PER_TEAM        = 8,
    BG_AV_LANDMINE_LIFETIME_SEC         = 10 * MINUTE,
    BG_AV_TEAMS_COUNT                   = PVP_TEAM_COUNT + 1,

    BG_AV_MAX_NODE_DISTANCE             = 25,              // distance in which players are still counted in range of a banner (for alliance towers this is calculated from the center of the tower)

    BG_AV_SCORE_INITIAL_POINTS          = 600,
    BG_AV_SCORE_NEAR_LOSE               = 120,

    // description: KILL = bonushonor kill one kill is 21honor worth at 0
    // REP reputation, RES = ressources a team will lose
    BG_AV_KILL_BOSS                     = 4,
    BG_AV_REP_BOSS                      = 350,
    BG_AV_REP_BOSS_HOLIDAY              = 525,

    BG_AV_KILL_CAPTAIN                  = 3,
    BG_AV_REP_CAPTAIN                   = 125,
    BG_AV_REP_CAPTAIN_HOLIDAY           = 185,
    BG_AV_RES_CAPTAIN                   = 100,

    BG_AV_KILL_TOWER                    = 3,
    BG_AV_REP_TOWER                     = 12,
    BG_AV_REP_TOWER_HOLIDAY             = 18,
    BG_AV_RES_TOWER                     = 75,

    BG_AV_KILL_GET_COMMANDER            = 1,               // 1x BHU for safely returned Wing Commander
    BG_AV_REP_GET_COMMANDER             = 25,              // 25 faction rep for safely returned Wing Commander
    BG_AV_KILL_LIEUTENANT               = 1,               // 1x BHU for Lieutenant / Commander kill
    BG_AV_KILL_ELEMENTAL_SUMMON         = 1,               // 1x BHU for completing Ivus/Lokholar summoning ritual
    BG_AV_REP_ELEMENTAL_SUMMON          = 50,              // faction rep for summoning Ivus/Lokholar

    BG_AV_EVENT_SUMMON_IVUS             = 7268,            // Event fired by spell 21648 on Circle of Calling (178670)
    BG_AV_EVENT_SUMMON_LOKHOLAR         = 7060,            // Event fired by spell 21249 on Altar of Summoning (178465)

    // Phase 3 Beacon plant events (fired by 5s Beacon plant spells)
    BG_AV_EVENT_BEACON_SLIDORE          = 7323,
    BG_AV_EVENT_BEACON_VIPORE           = 7327,
    BG_AV_EVENT_BEACON_ICHMAN           = 7319,
    BG_AV_EVENT_BEACON_GUSE             = 7143,
    BG_AV_EVENT_BEACON_JEZTOR           = 7150,
    BG_AV_EVENT_BEACON_MULVERICK        = 7158,

    // Phase 4 Ryson's Eye events (7216 A plant, 7218 beacon use, 7219 H plant)
    BG_AV_EVENT_RYSON_EYE_A             = 7216,
    BG_AV_EVENT_RYSON_BEACON_USE        = 7218,
    BG_AV_EVENT_RYSON_EYE_H             = 7219,

    // bonushonor at the end
    BG_AV_KILL_SURVIVING_TOWER          = 2,
    BG_AV_REP_SURVIVING_TOWER           = 12,
    BG_AV_REP_SURVIVING_TOWER_HOLIDAY   = 18,

    BG_AV_KILL_SURVIVING_CAPTAIN        = 2,
    BG_AV_REP_SURVIVING_CAPTAIN         = 125,
    BG_AV_REP_SURVIVING_CAPTAIN_HOLIDAY = 175,

    BG_AV_KILL_MAP_COMPLETE             = 0,
    BG_AV_KILL_MAP_COMPLETE_HOLIDAY     = 4,

    BG_AV_REP_OWNED_GRAVE               = 12,
    BG_AV_REP_OWNED_GRAVE_HOLIDAY       = 18,

    BG_AV_REP_OWNED_MINE                = 24,
    BG_AV_REP_OWNED_MINE_HOLIDAY        = 36,

    BG_AV_AREA_ID_FIELD_OF_STRIFE       = 3057,             // area check for achievs
};

enum AVSpells
{
    BG_AV_SPELL_COMPLETE_AV_QUEST       = 23658,            // complete quests 7141 and 7142; cast individually per team, because spell completes both quests at once

    BG_AV_SPELL_MARK_HONOR_LOSER        = 24954,
    BG_AV_SPELL_MARK_HONOR_WINNER       = 24955,

    BG_AV_SPELL_MINE_CAPTURE            = 43941,

    BG_AV_SPELL_STORMPIKE_SALVATION     = 23693,            // Balinda Stonehearth +20% HP buff (2m)
    BG_AV_SPELL_FURY_OF_FROSTWOLF       = 22751,            // Captain Galvangar +20% HP buff (2m)
    BG_AV_SPELL_GENERALS_WARCRY_1       = 28418,            // Armor Scrap Tier 1 (+10% dmg, 2m)
    BG_AV_SPELL_GENERALS_WARCRY_2       = 28419,            // Armor Scrap Tier 2 (+20% dmg, 2m)
    BG_AV_SPELL_GENERALS_WARCRY_3       = 28420,            // Armor Scrap Tier 3 (+30% dmg, 2m)

    BG_AV_SPELL_RITUAL_CHANNEL          = 11206,            // Summoning ritual channel animation
    BG_AV_SPELL_IVUS_TELEPORT_VISUAL    = 21649,            // Ivus Teleport Visual DND (safe dummy visual)
    BG_AV_SPELL_LOKHOLAR_ICE_BLAST      = 15876,            // Lokholar spawn visual (do NOT cast 21287 which summons duplicate 13256)
    BG_AV_SPELL_SWELL_OF_SOULS          = 21307,            // +20% scale, +75 AP, +10% speed, max 10 stacks on player kill

    // Phase 3 Wing Commander Beacon conjure & Aerial combat spells
    BG_AV_SPELL_CONJURE_BEACON_SLIDORE  = 21732,            // creates 17507
    BG_AV_SPELL_CONJURE_BEACON_VIPORE   = 21734,            // creates 17506
    BG_AV_SPELL_CONJURE_BEACON_ICHMAN   = 21731,            // creates 17505
    BG_AV_SPELL_CONJURE_BEACON_GUSE     = 21356,            // creates 17324
    BG_AV_SPELL_CONJURE_BEACON_JEZTOR   = 21368,            // creates 17325
    BG_AV_SPELL_CONJURE_BEACON_MULVERICK = 21372,           // creates 17323

    BG_AV_SPELL_AERIAL_SPEED_BUFF       = 21190,            // Aerie Gryphon Speed Buff (+150%)
    BG_AV_SPELL_AERIAL_FIREBALL_VOLLEY  = 15285,
    BG_AV_SPELL_AERIAL_STUN_BOMB        = 21188,
    BG_AV_SPELL_AERIAL_LIQUID_FIRE      = 23969,

    // Phase 3 Cavalry taming & Ground Assault Attack Order spells
    BG_AV_SPELL_TAME_RAM_COLLAR         = 21866,
    BG_AV_SPELL_TAME_RAM_AURA           = 21863,            // Alterac Ram Aura DND (SPELL_AURA_DUMMY, 600s)
    BG_AV_SPELL_TAME_RAM_DESPAWN        = 21865,
    BG_AV_SPELL_TAME_WOLF_MUZZLE        = 21794,
    BG_AV_SPELL_TAME_WOLF_AURA          = 21827,            // Frostwolf Aura DND (SPELL_AURA_DUMMY, 600s)
    BG_AV_SPELL_TAME_WOLF_DESPAWN       = 21830,
    BG_AV_SPELL_ATTACK_ORDERS_A         = 21398,            // creates 17353
    BG_AV_SPELL_ATTACK_ORDERS_H         = 21654,            // creates 17442

    // Phase 4 Patch 1.5 spells (Korrak, Landmines, Shredders, Ryson)
    BG_AV_SPELL_KORRAK_REQUIEM          = 23964,            // Bloodrager's Requiem (+10% melee/spell crit, +10% haste, 60s)
    BG_AV_SPELL_LANDMINE_IMPACT         = 22498,            // Land Mine Impact (~1388-1612 fire AoE)
    BG_AV_SPELL_SHREDDER_ARMOR_MELT     = 21559,            // Shredder Armor Melt (740 cone + durability dmg)
    BG_AV_SPELL_RYSON_BEACON_H          = 21464,            // creates 17362
    BG_AV_SPELL_RYSON_BEACON_A          = 21465,            // creates 17363
    BG_AV_SPELL_RYSON_ALL_SEEING_EYE    = 21403,            // Track Stealthed + stealth detection buff
};

enum AVAreaTriggers
{
    BG_AV_AT_ENTRANCE_ALLIANCE1         = 95,
    BG_AV_AT_ENTRANCE_ALLIANCE2         = 2608,
    BG_AV_AT_ENTRANCE_HORDE             = 2606,
};

enum AVFactions
{
    // factions ids used only to reward reputation;
    BG_AV_FACTION_ID_STORMPIKE          = 730,
    BG_AV_FACTION_ID_FROSTWOLF          = 729,
};

enum AVSounds
{
    BG_AV_SOUND_NEAR_LOSE               = 8456,             // not confirmed yet

    BG_AV_SOUND_ALLIANCE_ASSAULTS       = 8212,             // tower,grave + enemy boss if someone tries to attack him
    BG_AV_SOUND_HORDE_ASSAULTS          = 8174,
    BG_AV_SOUND_ALLIANCE_GOOD           = 8173,             // if something good happens for the team:  wins(maybe only through killing the boss), captures mine or grave, destroys tower and defends grave
    BG_AV_SOUND_HORDE_GOOD              = 8213,
    BG_AV_SOUND_BOTH_TOWER_DEFEND       = 8192,

    BG_AV_SOUND_ALLIANCE_CAPTAIN        = 8232,             // gets called when someone attacks them and at the beginning after 3min + rand(x) * 10sec (maybe buff)
    BG_AV_SOUND_HORDE_CAPTAIN           = 8333,
};

enum AVGameObjects
{
    // chests
    BG_AV_GO_IRONDEEP_SUPPLIES          = 178785,           // object type 3
    BG_AV_GO_COLDTOOTH_SUPPLIES         = 178784,
    BG_AV_GO_FROSTWOLF_BANNER           = 179025,
    BG_AV_GO_STORMPIKE_BANNER           = 179024,

    BG_AV_GO_ALTERAC_GATES              = 180424,

    // tower banners
    BG_AV_GO_BANNER_ALLIANCE            = 178925,           // control flags
    BG_AV_GO_BANNER_HORDE               = 178943,
    BG_AV_GO_BANNER_ALLIANCE_CONT       = 178940,           // contested flags
    BG_AV_GO_BANNER_HORDE_CONT          = 179435,
    // the tower visual banners are triggered automatically
    // object entries: alliance: 178927; horde contested: 179436
    // object entries: horde: 178955; alliance contested: 179446

    // graveyard banners
    BG_AV_GO_GY_BANNER_ALLIANCE         = 178365,           // control flags
    BG_AV_GO_GY_BANNER_HORDE            = 178364,
    BG_AV_GO_GY_BANNER_ALLIANCE_CONT    = 179286,           // contested flags
    BG_AV_GO_GY_BANNER_HORDE_CONT       = 179287,

    // middle graveyard banner; object type 10
    BG_AV_GO_GY_BANNER_SNOWFALL         = 180418,           // triggers spell 24677
    // the middle graveyard banners are triggered automatically
    // object entries: alliance: 179044; alliance contested: 179424
    // object entries: horde: 179064; horde contested: 179425

    BG_AV_GO_ROARING_FLAME              = 179065,           // fire trap which appears when a tower is destroyed

    // elemental summoning rituals (GAMEOBJECT_TYPE_SUMMONING_RITUAL, data0=10)
    BG_AV_GO_CIRCLE_OF_CALLING          = 178670,           // Alliance (Ivus, data1=21648 -> event 7268)
    BG_AV_GO_ALTAR_OF_SUMMONING         = 178465,           // Horde (Lokholar, data1=21249 -> event 7060)

    // Phase 3 Wing Commander Spell Focus GOs (type=8, r=15y) & Beacon GOs (type=10)
    BG_AV_GO_FOCUS_SLIDORE              = 178728,           // focus 1184
    BG_AV_GO_FOCUS_VIPORE               = 178727,           // focus 1185
    BG_AV_GO_FOCUS_ICHMAN               = 178729,           // focus 1183
    BG_AV_GO_FOCUS_GUSE                 = 178546,           // focus 1143
    BG_AV_GO_FOCUS_JEZTOR               = 178548,           // focus 1144
    BG_AV_GO_FOCUS_MULVERICK            = 178550,           // focus 1145

    BG_AV_GO_BEACON_SLIDORE             = 178725,
    BG_AV_GO_BEACON_VIPORE              = 178724,
    BG_AV_GO_BEACON_ICHMAN              = 178726,
    BG_AV_GO_BEACON_GUSE                = 178545,
    BG_AV_GO_BEACON_JEZTOR              = 178547,           // added in av_phase3_warmachine.sql
    BG_AV_GO_BEACON_MULVERICK           = 178549,           // added in av_phase3_warmachine.sql

    // Phase 4 Patch 1.5 GOs (Landmines & Syndicate/Ryson)
    BG_AV_GO_FROSTWOLF_LANDMINE         = 179324,
    BG_AV_GO_STORMPIKE_LANDMINE         = 179325,
    BG_AV_GO_RYSON_EYE_CHEST            = 178584,
    BG_AV_GO_RYSON_BEACON               = 178605,
};

enum AVCreatures
{
    // alliance bosses
    BG_AV_NPC_VANNDAR_STORMPIKE         = 11948,            // main boss and the marshals
    BG_AV_NPC_ICEWING_MARSHAL           = 14764,
    BG_AV_NPC_STONEHEARTH_MARSHAL       = 14765,
    BG_AV_NPC_NORTH_MARSHAL             = 14762,
    BG_AV_NPC_SOUTH_MARSHAL             = 14763,

    BG_AV_NPC_CAPTAIN_STONEHEARTH       = 11949,            // middle alliance boss

    // horde bosses
    BG_AV_NPC_DREKTHAR                  = 11946,            // main boss with the 2 wolf pets and the warmasters
    BG_AV_NPC_DRAKAN                    = 12121,
    BG_AV_NPC_DUROS                     = 12122,
    BG_AV_NPC_EAST_WARMASTER            = 14772,
    BG_AV_NPC_ICEBLOOD_WARMASTER        = 14773,
    BG_AV_NPC_TOWERPOINT_WARMASTER      = 14776,
    BG_AV_NPC_WEST_WARMASTER            = 14777,

    BG_AV_NPC_CAPTAIN_GALVANGAR         = 11947,            // middle horde boss

    // mine creatures north - irondeep
    BG_AV_NPC_MORLOCH                   = 11657,            // neutral mine leader
    BG_AV_NPC_UMI_THORSON               = 13078,            // alliance mine leader
    BG_AV_NPC_KEETAR                    = 13079,            // horde mine leader

    // mine creatures south - coldtooth
    BG_AV_NPC_TASKMASTER_SNIVVLE        = 11677,            // neutral leader
    BG_AV_NPC_AGGI_RUMBLESTOMP          = 13086,            // alliance mine leader
    BG_AV_NPC_MASHA_SWIFTCUT            = 13088,            // horde mine leader

    // creatures used to yell on the map
    BG_AV_NPC_STORMPIKE_HERALD          = 11997,
    BG_AV_NPC_FROSTWOLF_HERALD          = 11998,
    BG_AV_NPC_HERALD                    = 14848,

    // war-machine & epic AV NPCs
    BG_AV_NPC_ARCH_DRUID_RENFERAL       = 13442,
    BG_AV_NPC_DRUID_OF_THE_GROVE        = 13443,
    BG_AV_NPC_PRIMALIST_THURLOGA        = 13236,
    BG_AV_NPC_FROSTWOLF_SHAMAN          = 13284,
    BG_AV_NPC_IVUS_FOREST_LORD          = 13419,
    BG_AV_NPC_LOKHOLAR_ICE_LORD         = 13256,

    BG_AV_NPC_WC_SLIDORE                = 13438,
    BG_AV_NPC_WC_VIPORE                 = 13439,
    BG_AV_NPC_WC_ICHMAN                 = 13437,
    BG_AV_NPC_WC_GUSE                   = 13179,
    BG_AV_NPC_WC_JEZTOR                 = 13180,
    BG_AV_NPC_WC_MULVERICK              = 13181,

    // Phase 3 Wing Commander rescue credit triggers (7301/7302 Fallen Sky Lords)
    BG_AV_NPC_TRIGGER_SLIDORE           = 14030,
    BG_AV_NPC_TRIGGER_VIPORE            = 14031,
    BG_AV_NPC_TRIGGER_ICHMAN            = 14029,
    BG_AV_NPC_TRIGGER_GUSE              = 14026,
    BG_AV_NPC_TRIGGER_JEZTOR            = 14028,
    BG_AV_NPC_TRIGGER_MULVERICK         = 14027,

    // Phase 3 Aerial Units
    BG_AV_NPC_GRYPHON_SLIDORE           = 14946,
    BG_AV_NPC_GRYPHON_VIPORE            = 14948,
    BG_AV_NPC_GRYPHON_ICHMAN            = 14947,
    BG_AV_NPC_WAR_RIDER_GUSE            = 14943,
    BG_AV_NPC_WAR_RIDER_JEZTOR          = 14944,
    BG_AV_NPC_WAR_RIDER_MULVERICK       = 14945,

    // Phase 3 Cavalry & Ground Assault NPCs
    BG_AV_NPC_RAM_RIDER_COMMANDER       = 13577,
    BG_AV_NPC_WOLF_RIDER_COMMANDER      = 13441,
    BG_AV_NPC_STORMPIKE_STABLE_MASTER   = 13617,
    BG_AV_NPC_FROSTWOLF_STABLE_MASTER   = 13616,
    BG_AV_NPC_ALTERAC_RAM               = 10990,
    BG_AV_NPC_FROSTWOLF_MOUNT           = 10981,
    BG_AV_NPC_STABLED_ALTERAC_RAM       = 13676,
    BG_AV_NPC_STABLED_FROSTWOLF         = 13618,
    BG_AV_NPC_STORMPIKE_RAM_RIDER       = 13576,
    BG_AV_NPC_FROSTWOLF_WOLF_RIDER      = 13440,

    BG_AV_NPC_STORMPIKE_QUARTERMASTER   = 12096,
    BG_AV_NPC_FROSTWOLF_QUARTERMASTER   = 12097,
    BG_AV_NPC_FIELD_MARSHAL_TERAVAINE   = 13446,
    BG_AV_NPC_WARMASTER_GARRICK         = 13449,
    BG_AV_NPC_KORRAK_THE_BLOODRAGER     = 12159,

    // Phase 4 Patch 1.5 NPCs (Winterax, Mine Layers, Zinfizzlex/Shredders, Syndicate)
    BG_AV_NPC_WINTERAX_BERSERKER        = 10984,
    BG_AV_NPC_WINTERAX_WITCH_DOCTOR     = 11679,
    BG_AV_NPC_WINTERAX_AXE_THROWER      = 12156,
    BG_AV_NPC_WINTERAX_SHADOW_HUNTER    = 12157,
    BG_AV_NPC_WINTERAX_MYSTIC           = 13956,
    BG_AV_NPC_WINTERAX_WARRIOR          = 13957,
    BG_AV_NPC_STORMPIKE_MINE_LAYER      = 13356,
    BG_AV_NPC_FROSTWOLF_MINE_LAYER      = 13357,
    BG_AV_NPC_FROSTWOLF_EXPLOSIVES      = 13597,
    BG_AV_NPC_STORMPIKE_EXPLOSIVES      = 13598,
    BG_AV_NPC_ZINFIZZLEX                = 13377,
    BG_AV_NPC_FROSTWOLF_SHREDDER        = 13378,
    BG_AV_NPC_STORMPIKE_SHREDDER        = 13416,
    BG_AV_NPC_SYNDICATE_BRIGAND         = 13149,
    BG_AV_NPC_SYNDICATE_AGENT           = 13150,
    BG_AV_NPC_SYNDICATE_MASTER_RYSON    = 13151,
    BG_AV_NPC_RYSON_EYE_IN_THE_SKY      = 13221,

    // Ground Assault tier 0..3 base entries
    BG_AV_NPC_STORMPIKE_COMMANDO_BASE   = 13524,            // 13524..13527
    BG_AV_NPC_STORMPIKE_RANGER_BASE     = 13520,            // 13520..13523
    BG_AV_NPC_FROSTWOLF_REAVER_BASE     = 13528,            // 13528..13531
    BG_AV_NPC_FROSTWOLF_OUTRUNNER_BASE  = 13516,            // 13516..13519

    // tower bowmen
    BG_AV_NPC_STORMPIKE_BOWMAN          = 13358,
    BG_AV_NPC_FROSTWOLF_BOWMAN          = 13359,
};

enum AVScriptCondition : uint32
{
    AV_COND_IRONDEEP_MINE_OWNER  = 1,  // source team owns Irondeep Mine
    AV_COND_COLDTOOTH_MINE_OWNER = 2,  // source team owns Coldtooth Mine
    AV_COND_WC0_AT_BASE_COLLECT  = 10,
    AV_COND_WC1_AT_BASE_COLLECT  = 11,
    AV_COND_WC2_AT_BASE_COLLECT  = 12,
    AV_COND_WC0_BEACON_READY     = 13,
    AV_COND_WC1_BEACON_READY     = 14,
    AV_COND_WC2_BEACON_READY     = 15,
    AV_COND_ELEM_COLLECTING         = 20,
    AV_COND_CAVALRY_READY           = 21,
    AV_COND_GROUND_ASSAULT_READY    = 22,
    AV_COND_RACIAL_TROPHIES_ENABLED = 23,
};

enum AVElementalState : uint8
{
    ELEM_COLLECTING = 0,
    ELEM_ESCORT_READY,
    ELEM_ESCORTING,
    ELEM_RITUAL_READY,
    ELEM_SUMMONED_STAGING,
    ELEM_MARCHING,
    ELEM_ESCORT_RESET,
    ELEM_FINISHED
};

enum AVWingCmdrState : uint8
{
    WC_CAPTIVE = 0,
    WC_ESCORTING,
    WC_AT_BASE,
    WC_AIRSTRIKE_READY,
    WC_BEACON_ARMING,
    WC_AIRBORNE,
    WC_DEFEATED
};

enum AVCavalryState : uint8
{
    CAV_COLLECTING = 0,
    CAV_READY,
    CAV_CHARGING,
    CAV_COOLDOWN
};

enum AVAssaultState : uint8
{
    GA_COLLECTING = 0,
    GA_READY,
    GA_MARCHING,
    GA_COOLDOWN
};

enum AVShredderState : uint8
{
    SHREDDER_DISABLED = 0,
    SHREDDER_READY,
    SHREDDER_ACTIVE,
    SHREDDER_COOLDOWN
};

enum AVTacticalNudgeType : uint8
{
    NUDGE_NONE = 0,
    NUDGE_DEFEND_BASE,
    NUDGE_TRINKET_RECALL,
    NUDGE_SNOWFALL_KORRAK,
    NUDGE_ELEMENTAL,
    NUDGE_CAVALRY,
    NUDGE_MINES,
    NUDGE_SHREDDER,
    NUDGE_PUSH_OFFENSE
};

enum AVKillCredits
{
    BG_AV_NPC_PVP_MINE_CREDIT           = 13796,
    BG_AV_NPC_PVP_GRAVEYARD_CREDIT      = 13756,
    BG_AV_NPC_PVP_TOWER_CREDIT          = 13778,
};

enum AVNodeIds
{
    BG_AV_NODES_FIRSTAID_STATION        = 0,
    BG_AV_NODES_STORMPIKE_GRAVE         = 1,
    BG_AV_NODES_STONEHEART_GRAVE        = 2,

    BG_AV_NODES_SNOWFALL_GRAVE          = 3,

    BG_AV_NODES_ICEBLOOD_GRAVE          = 4,
    BG_AV_NODES_FROSTWOLF_GRAVE         = 5,
    BG_AV_NODES_FROSTWOLF_HUT           = 6,

    BG_AV_NODES_DUNBALDAR_SOUTH         = 7,
    BG_AV_NODES_DUNBALDAR_NORTH         = 8,
    BG_AV_NODES_ICEWING_BUNKER          = 9,
    BG_AV_NODES_STONEHEART_BUNKER       = 10,

    BG_AV_NODES_ICEBLOOD_TOWER          = 11,
    BG_AV_NODES_TOWER_POINT             = 12,
    BG_AV_NODES_FROSTWOLF_ETOWER        = 13,
    BG_AV_NODES_FROSTWOLF_WTOWER        = 14,
};

// for nodeevents we will use event1=node
// event2 is related to BG_AV_States
// 0 = alliance assaulted
// 1 = alliance control
// 2 = horde assaulted
// 3 = horde control
// 4 = neutral assaulted
// 5 = neutral control
enum AVNodeStatus
{
    BG_AV_NODE_STATUS_ALLY_CONTESTED    = 0,                // values to be used for event2 in SpawnEventfunction
    BG_AV_NODE_STATUS_ALLY_OCCUPIED     = 1,
    BG_AV_NODE_STATUS_HORDE_CONTESTED   = 2,
    BG_AV_NODE_STATUS_HORDE_OCCUPIED    = 3,
    BG_AV_NODE_STATUS_NEUTRAL_CONTESTED = 4,
    BG_AV_NODE_STATUS_NEUTRAL_OCCUPIED  = 5,
};

// virtual ids for the north (0) and south (1) mines
enum AVMineIds
{
    BG_AV_IRONDEEP_MINE_ID              = 0,
    BG_AV_COLDTOOTH_MINE_ID             = 1,
};

// graves have special creatures - their defenders can be in 4 different states
// through some quests with armor scraps
// so i use event1=BG_AV_NODES_MAX+node (15-21)
// and event2=type
enum AVEventTypes
{
    BG_AV_MINE_BOSSES                   = 46,               // + mineid will be exact event
    BG_AV_MINE_BOSSES_NORTH             = 46,
    BG_AV_MINE_BOSSES_SOUTH             = 47,
    BG_AV_CAPTAIN_A                     = 48,
    BG_AV_CAPTAIN_H                     = 49,
    BG_AV_MINE_EVENT                    = 50,               // + mineid will be exact event
    BG_AV_MINE_EVENT_NORTH              = 50,
    BG_AV_MINE_EVENT_SOUTH              = 51,

    BG_AV_MARSHAL_A_SOUTH               = 52,
    BG_AV_MARSHAL_A_NORTH               = 53,
    BG_AV_MARSHAL_A_ICE                 = 54,
    BG_AV_MARSHAL_A_STONE               = 55,
    BG_AV_MARSHAL_H_ICE                 = 56,
    BG_AV_MARSHAL_H_TOWER               = 57,
    BG_AV_MARSHAL_H_ETOWER              = 58,
    BG_AV_MARSHAL_H_WTOWER              = 59,

    BG_AV_HERALD                        = 60,
    BG_AV_BOSS_A                        = 61,
    BG_AV_BOSS_H                        = 62,
    BG_AV_NODE_CAPTAIN_DEAD_A           = 63,
    BG_AV_NODE_CAPTAIN_DEAD_H           = 64,

    // Phase 4 Patch 1.5 config-gated battleground_events buckets (event2 = 0)
    BG_AV_EVENT_KORRAK                  = 70,
    BG_AV_EVENT_LANDMINES               = 71,
    BG_AV_EVENT_SHREDDERS               = 72,
    BG_AV_EVENT_SYNDICATE               = 73,
    BG_AV_EVENT_DENSE_PATROLS           = 74,
};

enum AVGraveyards
{
    BG_AV_GRAVE_STORM_AID               = 751,
    BG_AV_GRAVE_STORM_GRAVE             = 689,
    BG_AV_GRAVE_STONE_GRAVE             = 729,

    BG_AV_GRAVE_SNOWFALL                = 169,

    BG_AV_GRAVE_ICE_GRAVE               = 749,
    BG_AV_GRAVE_FROSTWOLF               = 690,
    BG_AV_GRAVE_FROST_HUT               = 750,

    BG_AV_GRAVE_MAIN_ALLIANCE           = 611,
    BG_AV_GRAVE_MAIN_HORDE              = 610,

    BG_AV_ZONE_MAIN                     = 2597,
};

enum AVStates
{
    POINT_ASSAULTED                     = 0,
    POINT_CONTROLLED                    = 1
};

enum AVWorldStates
{
    // main world states
    BG_AV_STATE_SCORE_A                 = 3127,
    BG_AV_STATE_SCORE_H                 = 3128,
    BG_AV_STATE_SCORE_SHOW_H            = 3133,
    BG_AV_STATE_SCORE_SHOW_A            = 3134,

    BG_AV_STATE_GY_SNOWFALL_N           = 1966,
    BG_AV_STATE_GY_SNOWFALL_A           = 1341,
    BG_AV_STATE_GY_SNOWFALL_A_GREY      = 1343,
    BG_AV_STATE_GY_SNOWFALL_H           = 1342,
    BG_AV_STATE_GY_SNOWFALL_H_GREY      = 1344,

    // mine world states
    BG_AV_STATE_IRONDEEP_MINE_A         = 1358,
    BG_AV_STATE_IRONDEEP_MINE_H         = 1359,
    BG_AV_STATE_IRONDEEP_MINE_N         = 1360,

    BG_AV_STATE_COLDTOOTH_MINE_A        = 1355,
    BG_AV_STATE_COLDTOOTH_MINE_H        = 1356,
    BG_AV_STATE_COLDTOOTH_MINE_N        = 1357,

    // graveyard world states
    BG_AV_STATE_GY_DUN_BALDAR_A_GREY    = 1326,
    BG_AV_STATE_GY_DUN_BALDAR_A         = 1325,
    BG_AV_STATE_GY_DUN_BALDAR_H_GREY    = 1328,
    BG_AV_STATE_GY_DUN_BALDAR_H         = 1327,

    BG_AV_STATE_GY_STORMPIKE_A_GREY     = 1335,
    BG_AV_STATE_GY_STORMPIKE_A          = 1333,
    BG_AV_STATE_GY_STORMPIKE_H_GREY     = 1336,
    BG_AV_STATE_GY_STORMPIKE_H          = 1334,

    BG_AV_STATE_GY_STONEHEARTH_A_GREY   = 1304,
    BG_AV_STATE_GY_STONEHEARTH_A        = 1302,
    BG_AV_STATE_GY_STONEHEARTH_H_GREY   = 1303,
    BG_AV_STATE_GY_STONEHEARTH_H        = 1301,

    BG_AV_STATE_GY_ICEBLOOD_A_GREY      = 1348,
    BG_AV_STATE_GY_ICEBLOOD_A           = 1346,
    BG_AV_STATE_GY_ICEBLOOD_H_GREY      = 1349,
    BG_AV_STATE_GY_ICEBLOOD_H           = 1347,

    BG_AV_STATE_GY_FROSTWOLF_A_GREY     = 1339,
    BG_AV_STATE_GY_FROSTWOLF_A          = 1337,
    BG_AV_STATE_GY_FROSTWOLF_H_GREY     = 1340,
    BG_AV_STATE_GY_FROSTWOLF_H          = 1338,

    BG_AV_STATE_GY_FROST_KEEP_A_GREY    = 1331,
    BG_AV_STATE_GY_FROST_KEEP_A         = 1329,
    BG_AV_STATE_GY_FROST_KEEP_H_GREY    = 1332,
    BG_AV_STATE_GY_FROST_KEEP_H         = 1330,

    // tower world states
    BG_AV_STATE_SOUTH_BUNKER_A_GREY     = 1375,
    BG_AV_STATE_SOUTH_BUNKER_A          = 1361,
    BG_AV_STATE_SOUTH_BUNKER_H_GREY     = 1378,
    BG_AV_STATE_SOUTH_BUNKER_H          = 1370,

    BG_AV_STATE_NORTH_BUNKER_A_GREY     = 1374,
    BG_AV_STATE_NORTH_BUNKER_A          = 1362,
    BG_AV_STATE_NORTH_BUNKER_H_GREY     = 1379,
    BG_AV_STATE_NORTH_BUNKER_H          = 1371,

    BG_AV_STATE_ICEWING_BUNKER_A_GREY   = 1376,
    BG_AV_STATE_ICEWING_BUNKER_A        = 1363,
    BG_AV_STATE_ICEWING_BUNKER_H_GREY   = 1380,
    BG_AV_STATE_ICEWING_BUNKER_H        = 1372,

    BG_AV_STATE_STONE_BUNKER_A_GREY     = 1377,
    BG_AV_STATE_STONE_BUNKER_A          = 1364,
    BG_AV_STATE_STONE_BUNKER_H_GREY     = 1381,
    BG_AV_STATE_STONE_BUNKER_H          = 1373,

    BG_AV_STATE_ICEBLOOD_TOWER_A_GREY   = 1390,
    BG_AV_STATE_ICEBLOOD_TOWER_A        = 1368,
    BG_AV_STATE_ICEBLOOD_TOWER_H_GREY   = 1395,
    BG_AV_STATE_ICEBLOOD_TOWER_H        = 1385,

    BG_AV_STATE_TOWER_POINT_A_GREY      = 1389,
    BG_AV_STATE_TOWER_POINT_A           = 1367,
    BG_AV_STATE_TOWER_POINT_H_GREY      = 1394,
    BG_AV_STATE_TOWER_POINT_H           = 1384,

    BG_AV_STATE_FROSTWOLF_EAST_A_GREY   = 1388,
    BG_AV_STATE_FROSTWOLF_EAST_A        = 1366,
    BG_AV_STATE_FROSTWOLF_EAST_H_GREY   = 1393,
    BG_AV_STATE_FROSTWOLF_EAST_H        = 1383,

    BG_AV_STATE_FROSTWOLF_WEST_A_GREY   = 1387,
    BG_AV_STATE_FROSTWOLF_WEST_A        = 1365,
    BG_AV_STATE_FROSTWOLF_WEST_H_GREY   = 1392,
    BG_AV_STATE_FROSTWOLF_WEST_H        = 1382,
};

enum AVQuestIds
{
    BG_AV_QUEST_CAPTURE_MINE_A          = 7122,
    BG_AV_QUEST_CAPTURE_MINE_H          = 7124,

    BG_AV_QUEST_ARMOR_SCRAPS_A          = 7223,             // first quest
    BG_AV_QUEST_ARMOR_SCRAPS_A_REPEAT   = 6781,             // repeatable

    BG_AV_QUEST_ARMOR_SCRAPS_H          = 7224,
    BG_AV_QUEST_ARMOR_SCRAPS_H_REPEAT   = 6741,

    BG_AV_QUEST_SLIDORES_FLEET          = 6942,             // alliance version
    BG_AV_QUEST_VIPORES_FLEET           = 6941,
    BG_AV_QUEST_ICHMANS_FLEET           = 6943,

    BG_AV_QUEST_GUSES_FLEET             = 6825,             // horde version
    BG_AV_QUEST_JEZTORS_FLEET           = 6826,
    BG_AV_QUEST_MULVERICKS_FLEET        = 6827,

    BG_AV_QUEST_CRYSTAL_CLUSTER         = 7386,             // alliance; 5 cristal/blood
    BG_AV_QUEST_GALLON_OF_BLOOD         = 7385,             // horde

    BG_AV_QUEST_IVUS_FOREST_LORD        = 6881,             // alliance
    BG_AV_QUEST_LOKHOLAR_ICE_LORD       = 6801,             // horde

    BG_AV_QUEST_IRONDEEP_SUPPLIES_A     = 5892,             // the mine near start location of team
    BG_AV_QUEST_COLDTOOTH_SUPPLIES_H    = 5893,

    BG_AV_QUEST_COLDTOOTH_SUPPLIES_A    = 6982,             // opposite faction mine
    BG_AV_QUEST_IRONDEEP_SUPPLIES_H     = 6985,

    BG_AV_QUEST_RAM_RIDING              = 7026,             // alliance
    BG_AV_QUEST_RAM_HIDE                = 7002,             // horde

    BG_AV_QUEST_EMPTY_STABLES_A         = 7027,
    BG_AV_QUEST_EMPTY_STABLES_H         = 7001,

    BG_AV_QUEST_BEGIN_ATTACK_A          = 6846,
    BG_AV_QUEST_LAUNCH_ATTACK_H         = 6901,

    BG_AV_QUEST_RYSON_EYE_H             = 6847,
    BG_AV_QUEST_RYSON_EYE_A             = 6848,
};

enum AVItems
{
    BG_AV_ITEM_BEACON_SLIDORE           = 17507,
    BG_AV_ITEM_BEACON_VIPORE            = 17506,
    BG_AV_ITEM_BEACON_ICHMAN            = 17505,
    BG_AV_ITEM_BEACON_GUSE              = 17324,
    BG_AV_ITEM_BEACON_JEZTOR            = 17325,
    BG_AV_ITEM_BEACON_MULVERICK         = 17323,

    BG_AV_ITEM_ATTACK_ORDERS_A          = 17353,
    BG_AV_ITEM_ATTACK_ORDERS_H          = 17442,

    BG_AV_ITEM_ARMOR_SCRAPS             = 17422,
    BG_AV_ITEM_IRONDEEP_SUPPLIES        = 17522,
    BG_AV_ITEM_COLDTOOTH_SUPPLIES       = 17542,
    BG_AV_ITEM_RYSON_BEACON_H           = 17362,
    BG_AV_ITEM_RYSON_BEACON_A           = 17363,
};

const uint32 avGraveyardEntries[BG_AV_MAX_GRAVEYARDS] =
{
    BG_AV_GRAVE_STORM_AID,
    BG_AV_GRAVE_STORM_GRAVE,
    BG_AV_GRAVE_STONE_GRAVE,
    BG_AV_GRAVE_SNOWFALL,
    BG_AV_GRAVE_ICE_GRAVE,
    BG_AV_GRAVE_FROSTWOLF,
    BG_AV_GRAVE_FROST_HUT,
    BG_AV_GRAVE_MAIN_ALLIANCE,
    BG_AV_GRAVE_MAIN_HORDE
};

enum AVEndYells
{
    YELL_STORMPIKE_DEAD = 7297,
    YELL_FROSTWOLF_DEAD = 7296,
    YELL_ALLIANCE_WINS  = 7335,
    YELL_HORDE_WINS     = 7336,

    YELL_SNIVVLE_MINE   = 10025,
    YELL_MORLOCH_MINE   = 10024,

    // Verified broadcast_text IDs for Elemental Lords & Summoners
    BCT_RENFERAL_ESCORT_START           = 8731,
    BCT_RENFERAL_RITUAL_ARRIVE          = 8732,
    BCT_RENFERAL_CHANNELING             = 8735,
    BCT_IVUS_SPAWN                      = 8736,
    BCT_IVUS_MARCH                      = 8737,
    BCT_IVUS_BASE_ASSAULT               = 8739,

    BCT_THURLOGA_ESCORT_START           = 8613,
    BCT_THURLOGA_RITUAL_ARRIVE          = 8625,
    BCT_THURLOGA_LOKHOLAR_ARRIVED       = 8626,
    BCT_LOKHOLAR_SUMMON_YELL            = 8616,
    BCT_LOKHOLAR_MARCH                  = 8617,
    BCT_LOKHOLAR_KILL                   = 8618,

    // Verified Phase 3 broadcast_text IDs (Wing Commanders, Cavalry, Ground Assaults)
    BCT_WC_RESCUE_SLIDORE               = 8770,
    BCT_WC_RESCUE_VIPORE                = 8772,
    BCT_WC_RESCUE_ICHMAN                = 8769,
    BCT_WC_RESCUE_GUSE                  = 8636,
    BCT_WC_RESCUE_JEZTOR                = 8638,
    BCT_WC_RESCUE_MULVERICK             = 8609,

    BCT_WC_READY_SLIDORE                = 8794,
    BCT_WC_READY_VIPORE                 = 8797,
    BCT_WC_READY_ICHMAN                 = 8791,
    BCT_WC_READY_HORDE                  = 8672,
    BCT_WC_BEACON_DESTROYED             = 8790,

    BCT_WC_LAUNCH_SLIDORE               = 10356,
    BCT_WC_LAUNCH_VIPORE                = 10357,
    BCT_WC_LAUNCH_JEZTOR                = 10342,
    BCT_WC_LAUNCH_MULVERICK             = 10347,

    BCT_CAV_READY_ALLIANCE              = 9042,
    BCT_CAV_READY_HORDE                 = 9044,
    BCT_CAV_LAUNCH_ALLIANCE             = 8905,
    BCT_CAV_LAUNCH_HORDE                = 8887,

    BCT_GA_LAUNCH_ALLIANCE              = 9428,
    BCT_GA_LAUNCH_HORDE                 = 8913,

    // Verified Phase 4 broadcast_text IDs (Korrak & Zinfizzlex)
    BCT_KORRAK_AGGRO                    = 9038,
    BCT_ZINFIZZLEX_SHREDDER             = 8726,
};

// alliance_control horde_control neutral_control
const uint32 avMineWorldStates[BG_AV_MAX_MINES][BG_AV_TEAMS_COUNT] =
{
    {BG_AV_STATE_IRONDEEP_MINE_A, BG_AV_STATE_IRONDEEP_MINE_H, BG_AV_STATE_IRONDEEP_MINE_N},
    {BG_AV_STATE_COLDTOOTH_MINE_A, BG_AV_STATE_COLDTOOTH_MINE_H, BG_AV_STATE_COLDTOOTH_MINE_N}
};

struct AlteracNodeStates
{
    uint32 worldStateAlly, worldStateAllyGrey, worldStateHorde, worldStateHordeGrey;
};

// alliance; alliance_grey; horde; horde_grey
const AlteracNodeStates avNodeWorldStates[BG_AV_MAX_NODES] =
{
    // Alliance graveyards
    {BG_AV_STATE_GY_DUN_BALDAR_A,  BG_AV_STATE_GY_DUN_BALDAR_A_GREY,  BG_AV_STATE_GY_DUN_BALDAR_H,  BG_AV_STATE_GY_DUN_BALDAR_H_GREY},
    {BG_AV_STATE_GY_STORMPIKE_A,   BG_AV_STATE_GY_STORMPIKE_A_GREY,   BG_AV_STATE_GY_STORMPIKE_H,   BG_AV_STATE_GY_STORMPIKE_H_GREY},
    {BG_AV_STATE_GY_STONEHEARTH_A, BG_AV_STATE_GY_STONEHEARTH_A_GREY, BG_AV_STATE_GY_STONEHEARTH_H, BG_AV_STATE_GY_STONEHEARTH_H_GREY},

    // Center graveyard
    {BG_AV_STATE_GY_SNOWFALL_A,    BG_AV_STATE_GY_SNOWFALL_A_GREY,    BG_AV_STATE_GY_SNOWFALL_H,    BG_AV_STATE_GY_SNOWFALL_H_GREY},

    // Horde graveyards
    {BG_AV_STATE_GY_ICEBLOOD_A,    BG_AV_STATE_GY_ICEBLOOD_A_GREY,    BG_AV_STATE_GY_ICEBLOOD_H,    BG_AV_STATE_GY_ICEBLOOD_H_GREY},
    {BG_AV_STATE_GY_FROSTWOLF_A,   BG_AV_STATE_GY_FROSTWOLF_A_GREY,   BG_AV_STATE_GY_FROSTWOLF_H,   BG_AV_STATE_GY_FROSTWOLF_H_GREY},
    {BG_AV_STATE_GY_FROST_KEEP_A,  BG_AV_STATE_GY_FROST_KEEP_A_GREY,  BG_AV_STATE_GY_FROST_KEEP_H,  BG_AV_STATE_GY_FROST_KEEP_H_GREY},

    // Alliance towers
    {BG_AV_STATE_SOUTH_BUNKER_A,   BG_AV_STATE_SOUTH_BUNKER_A_GREY,   BG_AV_STATE_SOUTH_BUNKER_H,   BG_AV_STATE_SOUTH_BUNKER_H_GREY},
    {BG_AV_STATE_NORTH_BUNKER_A,   BG_AV_STATE_NORTH_BUNKER_A_GREY,   BG_AV_STATE_NORTH_BUNKER_H,   BG_AV_STATE_NORTH_BUNKER_H_GREY},
    {BG_AV_STATE_ICEWING_BUNKER_A, BG_AV_STATE_ICEWING_BUNKER_A_GREY, BG_AV_STATE_ICEWING_BUNKER_H, BG_AV_STATE_ICEWING_BUNKER_H_GREY},
    {BG_AV_STATE_STONE_BUNKER_A,   BG_AV_STATE_STONE_BUNKER_A_GREY,   BG_AV_STATE_STONE_BUNKER_H,   BG_AV_STATE_STONE_BUNKER_H_GREY},

    // Horde towers
    {BG_AV_STATE_ICEBLOOD_TOWER_A, BG_AV_STATE_ICEBLOOD_TOWER_A_GREY, BG_AV_STATE_ICEBLOOD_TOWER_H, BG_AV_STATE_ICEBLOOD_TOWER_H_GREY},
    {BG_AV_STATE_TOWER_POINT_A,    BG_AV_STATE_TOWER_POINT_A_GREY,    BG_AV_STATE_TOWER_POINT_H,    BG_AV_STATE_TOWER_POINT_H_GREY},
    {BG_AV_STATE_FROSTWOLF_EAST_A, BG_AV_STATE_FROSTWOLF_EAST_A_GREY, BG_AV_STATE_FROSTWOLF_EAST_H, BG_AV_STATE_FROSTWOLF_EAST_H_GREY},
    {BG_AV_STATE_FROSTWOLF_WEST_A, BG_AV_STATE_FROSTWOLF_WEST_A_GREY, BG_AV_STATE_FROSTWOLF_WEST_H, BG_AV_STATE_FROSTWOLF_WEST_H_GREY},
};

// *** Battleground factions *** //
const uint32 avTeamFactions[PVP_TEAM_COUNT] = { BG_AV_FACTION_ID_STORMPIKE, BG_AV_FACTION_ID_FROSTWOLF };

// *** Battleground factions *** //
const uint32 avTeamCaptains[PVP_TEAM_COUNT] = { BG_AV_NPC_CAPTAIN_STONEHEARTH, BG_AV_NPC_CAPTAIN_GALVANGAR };

struct AlteracNodeData
{
    uint32 defaultWorldState;
    PvpTeamIndex initialOwner;
    uint32 graveyardId;
};

const AlteracNodeData avNodeDefaults[BG_AV_MAX_NODES] =
{
    {BG_AV_STATE_GY_DUN_BALDAR_A,  TEAM_INDEX_ALLIANCE, BG_AV_GRAVE_STORM_AID},
    {BG_AV_STATE_GY_STORMPIKE_A,   TEAM_INDEX_ALLIANCE, BG_AV_GRAVE_STORM_GRAVE},
    {BG_AV_STATE_GY_STONEHEARTH_A, TEAM_INDEX_ALLIANCE, BG_AV_GRAVE_STONE_GRAVE},

    {BG_AV_STATE_GY_SNOWFALL_N,    TEAM_INDEX_NEUTRAL, BG_AV_GRAVE_SNOWFALL},

    {BG_AV_STATE_GY_ICEBLOOD_H,    TEAM_INDEX_HORDE, BG_AV_GRAVE_ICE_GRAVE},
    {BG_AV_STATE_GY_FROSTWOLF_H,   TEAM_INDEX_HORDE, BG_AV_GRAVE_FROSTWOLF},
    {BG_AV_STATE_GY_FROST_KEEP_H,  TEAM_INDEX_HORDE, BG_AV_GRAVE_FROST_HUT},

    {BG_AV_STATE_SOUTH_BUNKER_A,   TEAM_INDEX_ALLIANCE, 0},
    {BG_AV_STATE_NORTH_BUNKER_A,   TEAM_INDEX_ALLIANCE, 0},
    {BG_AV_STATE_ICEWING_BUNKER_A, TEAM_INDEX_ALLIANCE, 0},
    {BG_AV_STATE_STONE_BUNKER_A,   TEAM_INDEX_ALLIANCE, 0},

    {BG_AV_STATE_ICEBLOOD_TOWER_H, TEAM_INDEX_HORDE, 0},
    {BG_AV_STATE_TOWER_POINT_H,    TEAM_INDEX_HORDE, 0},
    {BG_AV_STATE_FROSTWOLF_EAST_H, TEAM_INDEX_HORDE, 0},
    {BG_AV_STATE_FROSTWOLF_WEST_H, TEAM_INDEX_HORDE, 0},
};

struct AVNodeInfo
{
    PvpTeamIndex totalOwner;
    PvpTeamIndex owner;
    PvpTeamIndex prevOwner;

    AVStates state;
    AVStates prevState;

    uint32 worldState;
    uint32 timer;
    uint32 graveyardId;
};

class BattleGroundAVScore : public BattleGroundScore
{
    public:
        BattleGroundAVScore() : graveyardsAssaulted(0), graveyardsDefended(0), towersAssaulted(0), towersDefended(0), secondaryObjectives(0), lieutnantCount(0), secondaryNPC(0) {};

        uint32 GetAttr1() const override { return graveyardsAssaulted; }
        uint32 GetAttr2() const override { return graveyardsDefended; }
        uint32 GetAttr3() const override { return towersAssaulted; }
        uint32 GetAttr4() const override { return towersDefended; }
        uint32 GetAttr5() const override { return secondaryObjectives; }

        uint32 graveyardsAssaulted;
        uint32 graveyardsDefended;
        uint32 towersAssaulted;
        uint32 towersDefended;
        uint32 secondaryObjectives;
        uint32 lieutnantCount;
        uint32 secondaryNPC;
};

class BattleGroundAV : public BattleGround
{
        friend class BattleGroundMgr;

    public:
        BattleGroundAV();
        void Reset() override;
        void Update(uint32 diff) override;

        // Main battleground functions
        void AddPlayer(Player* player) override;
        void StartingEventOpenDoors() override;
        void EndBattleGround(Team winner) override;

        // General functions
        void UpdatePlayerScore(Player* source, uint32 type, uint32 value) override;
        Team GetPrematureWinner() override;

        // Battleground event handlers
        void HandleCreatureCreate(Creature* /*creature*/) override;
        void HandleGameObjectCreate(GameObject* /*go*/) override;
        bool HandleAreaTrigger(Player* source, uint32 trigger) override;
        void HandlePlayerClickedOnFlag(Player* source, GameObject* target_obj) override;
        void HandleKillPlayer(Player* player, Player* killer) override;
        void HandleKillUnit(Creature* creature, Player* killer) override;
        void HandleQuestComplete(uint32 questid, Player* player) override;

        // Conditions & mine/beacon gating
        bool IsConditionFulfilled(Player const* source, uint32 conditionId, WorldObject const* conditionSource, uint32 conditionSourceType) override;
        bool CanPlayerDoMineQuest(uint32 gameobjectEntry, Team team) const;
        bool CanPlayerDisarmBeacon(uint32 gameobjectEntry, Team team) const;

        // Phase 2 Elemental Boss State Machine hooks (called by battleground_av.cpp ScriptDevAI)
        bool   StartElementalEscort(PvpTeamIndex team);
        void   OnElementalSummonerArrived(PvpTeamIndex team);
        void   OnElementalSummonerDied(PvpTeamIndex team);
        void   OnElementalRitualComplete(PvpTeamIndex team);
        void   OnElementalBossDied(PvpTeamIndex team);
        uint32 GetSwellOfSoulsMode() const { return m_cfgSwellOfSoulsMode; }
        bool   IsWarMachineEnabled() const { return m_cfgWarMachine; }

        // Phase 3 War-Machine hooks (Wing Commanders, Air Strikes, Cavalry, Ground Assaults)
        bool   StartWingCommanderEscort(PvpTeamIndex team, uint8 idx);
        void   OnWingCommanderArrivedHome(PvpTeamIndex team, uint8 idx);
        void   OnWingCommanderDied(PvpTeamIndex team, uint8 idx);
        bool   OnBeaconPlanted(PvpTeamIndex team, uint8 idx, Player* caster);
        bool   OnBeaconDisarmed(PvpTeamIndex beaconTeam, uint8 idx, Player* disarmer);
        void   OnAerialUnitDied(PvpTeamIndex team, uint8 idx);
        void   OnMountStabled(PvpTeamIndex team, Player* tamer);
        bool   StartCavalryCharge(PvpTeamIndex team);
        bool   StartGroundAssault(PvpTeamIndex team);
        uint32 GetBeaconConjureSpellId(PvpTeamIndex team, uint8 idx) const;

        static bool GetWingCommanderTeamIdx(uint32 npcEntry, PvpTeamIndex& team, uint8& idx);
        static bool GetBeaconTeamIdxFromGo(uint32 goEntry, PvpTeamIndex& team, uint8& idx);
        static bool GetBeaconTeamIdxFromEvent(uint32 eventId, PvpTeamIndex& team, uint8& idx);
        static bool GetAerialTeamIdx(uint32 npcEntry, PvpTeamIndex& team, uint8& idx);

        // Phase 4 Patch 1.5 hooks (Korrak, Landmines, Shredders, Syndicate/Ryson)
        void   OnKorrakDied(Creature* korrak = nullptr);
        bool   PlantAvLandmine(PvpTeamIndex team, float x, float y, float z);
        bool   SpawnAssaultShredder(PvpTeamIndex team, Player* summoner);
        void   OnShredderDied(PvpTeamIndex team);
        bool   OnRysonEyeActivated(PvpTeamIndex team, WorldObject* source);

        // Phase 5 Real-Player /bg Tactical Nudge write API (World / Map Apply thread ONLY)
        bool   SetTeamTacticalNudge(PvpTeamIndex team, AVTacticalNudgeType type, uint32 durationMs, ObjectGuid requesterGuid);
        static char const* GetTacticalNudgeName(AVTacticalNudgeType type);

        // Read-only SenseThreads-safe query API (POD/ObjectGuid snapshots updated on Map Update)
        bool             IsEpicAvMode() const;
        uint32           GetTeamQuestProgress(PvpTeamIndex team, uint8 slot) const;
        uint32           GetTeamQuestQuota(uint8 slot) const;
        uint8            GetArmorScrapTier(PvpTeamIndex team) const;
        AVElementalState GetElementalState(PvpTeamIndex team) const;
        ObjectGuid       GetElementalSummonerGuid(PvpTeamIndex team) const;
        ObjectGuid       GetElementalAltarGuid(PvpTeamIndex team) const;
        ObjectGuid       GetElementalBossGuid(PvpTeamIndex team) const;
        void             GetElementalRitualPos(PvpTeamIndex team, float& x, float& y, float& z) const;
        void             GetElementalSummonerPos(PvpTeamIndex team, float& x, float& y, float& z) const;
        void             GetElementalBossPos(PvpTeamIndex team, float& x, float& y, float& z) const;
        AVWingCmdrState  GetWingCommanderState(PvpTeamIndex team, uint8 idx) const;
        ObjectGuid       GetWingCommanderGuid(PvpTeamIndex team, uint8 idx) const;
        ObjectGuid       GetActiveBeaconGuid(PvpTeamIndex team, uint8 idx) const;
        void             GetWingCommanderPos(PvpTeamIndex team, uint8 idx, float& x, float& y, float& z) const;
        void             GetBeaconFocusPos(PvpTeamIndex team, uint8 idx, float& x, float& y, float& z) const;
        void             GetActiveBeaconPos(PvpTeamIndex team, uint8 idx, float& x, float& y, float& z) const;
        void             GetCavalryPos(PvpTeamIndex team, float& x, float& y, float& z) const;
        void             GetGroundAssaultPos(PvpTeamIndex team, float& x, float& y, float& z) const;
        uint32           GetBeaconItemId(PvpTeamIndex team, uint8 idx) const;
        AVCavalryState   GetCavalryState(PvpTeamIndex team) const;
        AVAssaultState   GetGroundAssaultState(PvpTeamIndex team) const;
        PvpTeamIndex     GetMineOwner(AVMineIds mine) const;
        ObjectGuid       GetKorrakGuid() const;
        void             GetKorrakPos(float& x, float& y, float& z) const;
        bool             IsKorrakEnabled() const;
        bool             IsLandminesEnabled() const;
        bool             IsShreddersEnabled() const;
        bool             IsSyndicateEnabled() const;
        bool             IsRacialTrophiesEnabled() const;
        uint8            GetActiveLandmineCount(PvpTeamIndex ownerTeam) const;
        bool             GetActiveLandminePos(PvpTeamIndex ownerTeam, uint8 idx, float& x, float& y, float& z) const;
        AVShredderState  GetShredderState(PvpTeamIndex team) const;
        ObjectGuid       GetShredderGuid(PvpTeamIndex team) const;
        void             GetShredderPos(PvpTeamIndex team, float& x, float& y, float& z) const;
        void             GetZinfizzlexPos(float& x, float& y, float& z) const;
        AVTacticalNudgeType GetTeamTacticalNudge(PvpTeamIndex team, uint32* outRemainingMs = nullptr) const;
        ObjectGuid       GetTeamTacticalNudgeRequester(PvpTeamIndex team) const;
        uint32           GetMatchElapsedSec() const;
        bool             IsEarlyRushProtected() const;
        PvpTeamIndex     GetNodeOwner(AVNodeIds node) const;
        AVStates         GetNodeState(AVNodeIds node) const;

    private:
        // Score and quest functions
        void UpdateScore(PvpTeamIndex teamIdx, int32 points);
        uint32 ScaledQuota(uint32 baseQuota) const;
        static bool IsLieutenantOrCommander(uint32 entry);
        static bool IsScalableNpc(uint32 entry);

        // Battleground node functions
        void ProcessPlayerAssaultsPoint(Player* player, AVNodeIds node);
        void ProcessPlayerDefendsPoint(Player* player, AVNodeIds node);
        void ProcessPlayerDestroyedPoint(AVNodeIds node);

        void InitializeNode(AVNodeIds node);
        void AssaultNode(AVNodeIds node, PvpTeamIndex teamIdx);
        void DestroyNode(AVNodeIds node);
        void DefendNode(AVNodeIds node, PvpTeamIndex teamIdx);

        void PopulateNode(AVNodeIds node);
        int32 GetNodeMessageId(AVNodeIds node) const;

        // Mine related functions
        void ChangeMineOwner(AVMineIds mineId, PvpTeamIndex newOwnerTeamIdx);

        // World state helpers
        uint8 GetWorldStateType(uint8 state, PvpTeamIndex teamIdx) const { return static_cast<uint8>(teamIdx) * static_cast<uint8>(BG_AV_MAX_STATES) + state; }
        void UpdateNodeWorldState(AVNodeIds node, uint32 newState);

        // Herald announcements
        void DoSendYellToTeam(PvpTeamIndex teamIdx, int32 textId, uint8 nodeId, bool useNode = true, int32 mineLangId = 0);

        // Elemental Boss state helpers
        void UpdateElementalState(uint32 diff);
        void DespawnElementalAltar(PvpTeamIndex team);
        void ResetElementalTeamToHome(PvpTeamIndex team, bool respawnDead);
        void SyncElementalPositions();

        // Phase 3 War-Machine helpers (Wing Commanders, Air Strikes, Cavalry, Ground Assaults)
        void SpawnBeaconSpellFocuses();
        void UpdateWarMachineState(uint32 diff);
        void DespawnActiveBeacon(PvpTeamIndex team, uint8 idx);
        void OnBeaconArmed(PvpTeamIndex team, uint8 idx);
        void RespawnWingCommander(PvpTeamIndex team, uint8 idx, bool atHome);
        void DespawnStabledMounts(PvpTeamIndex team);
        void CleanupCavalryWave(PvpTeamIndex team, bool enterCooldown);
        void CleanupGroundAssaultWave(PvpTeamIndex team, bool enterCooldown);
        void SyncWarMachinePositions();

        // Phase 4 Patch 1.5 helpers (Korrak, Landmines, Shredders, Ryson's Eye)
        void UpdatePhase4State(uint32 diff);
        void SyncPhase4State();
        void CleanupShredder(PvpTeamIndex team, bool enterCooldown);

        // Phase 5 Polish helpers (Boss-room leash/aggro sync, match-end entity cleanup)
        void UpdateBossRoomGuards();
        void CleanupAllWarMachineEntities();

        uint32 m_teamQuestStatus[PVP_TEAM_COUNT][9];       // [x][y] x=team y=questcounter

        AVNodeInfo m_nodes[BG_AV_MAX_NODES];

        // mine variables
        PvpTeamIndex m_mineOwner[BG_AV_MAX_MINES];
        uint32 m_mineTimer[BG_AV_MAX_MINES];
        uint32 m_mineReclaimTimer[BG_AV_MAX_MINES];
        uint32 m_mineYellTimer;

        uint8 m_homeTowersControlled[PVP_TEAM_COUNT];
        uint8 m_enemyTowersDestroyed[PVP_TEAM_COUNT];

        bool m_wasInformedNearLose[PVP_TEAM_COUNT];

        uint32 m_honorMapComplete;
        uint32 m_repTowerDestruction;
        uint32 m_repCaptain;
        uint32 m_repBoss;
        uint32 m_repOwnedGrave;
        uint32 m_repOwnedMine;
        uint32 m_repSurviveCaptain;
        uint32 m_repSurviveTower;

        // Per-instance config snapshot (resolved in Reset() so .reload config never mutates active matches)
        uint32 m_cfgClassicMode;
        bool   m_cfgReinforcements;
        uint32 m_cfgCapTimeMs;
        bool   m_cfgWarMachine;
        bool   m_cfgKorrak;
        bool   m_cfgLandmines;
        bool   m_cfgShredders;
        bool   m_cfgSyndicate;
        bool   m_cfgRacialTrophies;
        float  m_cfgNpcStrengthMult;
        uint32 m_cfgQuotaScale;
        uint32 m_cfgSwellOfSoulsMode;
        uint32 m_cfgMinMatchTimeBeforeRushSec;

        // Periodic Captain / General buff tracking
        uint32 m_captainBuffTimer;
        bool   m_captainAlive[PVP_TEAM_COUNT];
        bool   m_generalAlive[PVP_TEAM_COUNT];

        // Latched quota thresholds & SenseThreads-safe war-machine snapshots
        uint8            m_armorScrapTier[PVP_TEAM_COUNT];
        bool             m_fleetQuotaReached[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS];
        bool             m_elemQuotaReached[PVP_TEAM_COUNT];
        bool             m_groundAssaultQuotaReached[PVP_TEAM_COUNT];
        bool             m_cavalryQuotaReached[PVP_TEAM_COUNT];

        AVElementalState m_elemState[PVP_TEAM_COUNT];
        ObjectGuid       m_elemSummonerGuid[PVP_TEAM_COUNT];
        uint32           m_elemSummonerDbGuid[PVP_TEAM_COUNT];
        ObjectGuid       m_elemAcolyteGuids[PVP_TEAM_COUNT][BG_AV_MAX_ELEM_ACOLYTES];
        uint32           m_elemAcolyteDbGuids[PVP_TEAM_COUNT][BG_AV_MAX_ELEM_ACOLYTES];
        ObjectGuid       m_elemAltarGuid[PVP_TEAM_COUNT];
        ObjectGuid       m_elemBossGuid[PVP_TEAM_COUNT];
        uint32           m_elemAutoStartTimer[PVP_TEAM_COUNT];
        uint32           m_elemEscortTimeoutTimer[PVP_TEAM_COUNT];
        uint32           m_elemRitualTimer[PVP_TEAM_COUNT];
        uint32           m_elemResetTimer[PVP_TEAM_COUNT];
        uint32           m_elemStagingTimer[PVP_TEAM_COUNT];
        uint32           m_elemPosSyncTimer;
        float            m_elemSummonerPos[PVP_TEAM_COUNT][3];
        float            m_elemBossPos[PVP_TEAM_COUNT][3];

        AVWingCmdrState  m_wingCmdrState[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS];
        ObjectGuid       m_wingCmdrGuid[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS];
        uint32           m_wingCmdrDbGuid[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS];
        ObjectGuid       m_activeBeaconGuid[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS];
        ObjectGuid       m_aerialUnitGuid[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS];
        ObjectGuid       m_beaconFocusGuid[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS];
        uint32           m_wingCmdrEscortTimer[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS];
        uint32           m_wingCmdrRespawnTimer[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS];
        bool             m_wingCmdrRespawnAtHome[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS];
        uint32           m_wingCmdrBeaconTimer[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS];
        float            m_wingCmdrPos[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS][3];
        float            m_activeBeaconPos[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS][3];
        bool             m_spellFocusSpawned;

        AVCavalryState   m_cavalryState[PVP_TEAM_COUNT];
        uint32           m_cavalryAutoStartTimer[PVP_TEAM_COUNT];
        uint32           m_cavalryWaveTimer[PVP_TEAM_COUNT];
        uint32           m_cavalryCooldownTimer[PVP_TEAM_COUNT];
        ObjectGuid       m_stabledMountGuids[PVP_TEAM_COUNT][BG_AV_MAX_STABLED_VISUALS];
        uint8            m_stabledMountCount[PVP_TEAM_COUNT];
        ObjectGuid       m_cavalryUnitGuids[PVP_TEAM_COUNT][BG_AV_MAX_CAVALRY_UNITS];
        float            m_cavalryPos[PVP_TEAM_COUNT][3];

        AVAssaultState   m_groundAssaultState[PVP_TEAM_COUNT];
        uint32           m_gaAutoStartTimer[PVP_TEAM_COUNT];
        uint32           m_gaWaveTimer[PVP_TEAM_COUNT];
        uint32           m_gaCooldownTimer[PVP_TEAM_COUNT];
        ObjectGuid       m_gaUnitGuids[PVP_TEAM_COUNT][BG_AV_MAX_GROUND_ASSAULT_UNITS];
        float            m_groundAssaultPos[PVP_TEAM_COUNT][3];

        ObjectGuid       m_korrakGuid;
        uint32           m_korrakDbGuid;
        float            m_korrakPos[3];
        bool             m_snowfallEverCaptured;

        ObjectGuid       m_landmineGuids[PVP_TEAM_COUNT][BG_AV_MAX_LANDMINES_PER_TEAM];
        float            m_landminePos[PVP_TEAM_COUNT][BG_AV_MAX_LANDMINES_PER_TEAM][3];
        uint8            m_landmineCount[PVP_TEAM_COUNT];

        AVShredderState  m_shredderState[PVP_TEAM_COUNT];
        ObjectGuid       m_shredderGuid[PVP_TEAM_COUNT];
        uint32           m_shredderTimer[PVP_TEAM_COUNT];
        float            m_shredderPos[PVP_TEAM_COUNT][3];
        float            m_zinfizzlexPos[3];

        ObjectGuid       m_rysonEyeGuid[PVP_TEAM_COUNT];
        uint32           m_rysonEyeDurationTimer[PVP_TEAM_COUNT];
        uint32           m_rysonEyeCooldownTimer[PVP_TEAM_COUNT];
        uint32           m_phase4SyncTimer;

        // Phase 5 Boss-room guard timer, match elapsed time & real-player /bg tactical nudges
        uint32              m_matchElapsedMs;
        uint32              m_bossRoomCheckTimer;
        AVTacticalNudgeType m_tacticalNudgeType[PVP_TEAM_COUNT];
        uint32              m_tacticalNudgeTimerMs[PVP_TEAM_COUNT];
        ObjectGuid          m_tacticalNudgeRequester[PVP_TEAM_COUNT];
        uint32              m_tacticalNudgeLastSetTime[PVP_TEAM_COUNT];
};

#endif
