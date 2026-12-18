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

#include "Entities/Player.h"
#include "BattleGround.h"
#include "BattleGroundAV.h"
#include "BattleGroundMgr.h"
#include "Entities/Creature.h"
#include "Entities/GameObject.h"
#include "Tools/Language.h"
#include "Server/WorldPacket.h"
#include "Globals/ObjectMgr.h"
#include "World/World.h"
#include "Log/Log.h"
#include "AI/BaseAI/UnitAI.h"
#include "AI/ScriptDevAI/include/sc_grid_searchers.h"

#include <algorithm>
#include <cmath>

namespace
{
    struct AvElemPos
    {
        float x, y, z, o;
    };

    // Verified ClassicDB Map 30 home spawns for Arch Druid Renferal (13442) & Primalist Thurloga (13236)
    static AvElemPos const s_elemHomePos[PVP_TEAM_COUNT] =
    {
        {   729.20f,  -78.81f, 51.63f, 3.98f },  // TEAM_INDEX_ALLIANCE (Renferal)
        { -1319.56f, -342.68f, 60.34f, 1.20f },  // TEAM_INDEX_HORDE (Thurloga)
    };

    // Verified ClassicDB Map 30 home spawns for 3x Druid of the Grove (13443) & 3x Frostwolf Shaman (13284)
    static AvElemPos const s_elemAcolyteHomePos[PVP_TEAM_COUNT][BG_AV_MAX_ELEM_ACOLYTES] =
    {
        {
            { 724.77f, -84.16f, 51.63f, 3.98f },
            { 725.55f, -79.50f, 51.63f, 3.98f },
            { 729.12f, -82.87f, 51.63f, 3.98f },
        },
        {
            { -1317.61f, -342.85f, 60.37f, 1.20f },
            { -1319.31f, -344.48f, 60.38f, 1.20f },
            { -1321.64f, -343.73f, 60.48f, 1.20f },
        }
    };

    // Verified flat open Field of Strife summoning circles (~157y apart so both rituals can run simultaneously)
    static AvElemPos const s_elemRitualPos[PVP_TEAM_COUNT] =
    {
        { -206.645f, -264.661f, 6.668f, 3.50f }, // TEAM_INDEX_ALLIANCE (Circle of Calling 178670 -> Ivus)
        { -360.257f, -299.908f, 9.757f, 0.40f }, // TEAM_INDEX_HORDE (Altar of Summoning 178465 -> Lokholar)
    };

    // Verified Phase 3 Wing Commander prison coordinates (ClassicDB Map 30)
    static AvElemPos const s_wcPrisonPos[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS] =
    {
        {
            {  -768.86f, -360.93f, 68.63f, 1.50f }, // Alliance 0: Slidore (Tower Point)
            { -1219.25f, -353.17f, 57.75f, 1.50f }, // Alliance 1: Vipore (Frostwolf Village)
            { -1303.38f, -267.99f, 91.95f, 4.70f }, // Alliance 2: Ichman (West FW Tower)
        },
        {
            {   210.88f, -357.36f, 56.46f, 3.10f }, // Horde 0: Guse (Icewing Bunker)
            {   320.49f, -502.65f, 71.23f, 1.50f }, // Horde 1: Jeztor (Stormpike Lumber Mill)
            {   674.47f, -144.53f, 63.74f, 3.10f }, // Horde 2: Mulverick (DB North Bunker)
        }
    };

    // Verified Phase 3 Wing Commander home-base standing coordinates (near Murgot / Regzar)
    static AvElemPos const s_wcHomePos[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS] =
    {
        {
            {   641.50f,  -54.00f, 42.30f, 3.80f }, // Alliance 0: Slidore
            {   644.50f,  -49.50f, 42.80f, 3.80f }, // Alliance 1: Vipore
            {   638.50f,  -49.00f, 42.60f, 3.80f }, // Alliance 2: Ichman
        },
        {
            { -1244.00f, -323.00f, 61.50f, 0.80f }, // Horde 0: Guse
            { -1247.50f, -320.00f, 62.00f, 0.80f }, // Horde 1: Jeztor
            { -1242.00f, -327.00f, 60.80f, 0.80f }, // Horde 2: Mulverick
        }
    };

    // Verified Phase 3 Spell Focus GO positions (100% verified BattleBotPath walkable Field of Strife / Snowfall points)
    static AvElemPos const s_beaconFocusPos[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS] =
    {
        {
            { -244.919f, -272.520f,  6.668f, 0.0f }, // Alliance 0: Slidore (178728, focus 1184)
            { -273.738f, -342.925f,  6.669f, 0.0f }, // Alliance 1: Vipore (178727, focus 1185)
            { -205.464f, -114.337f, 78.617f, 0.0f }, // Alliance 2: Ichman (178729, focus 1183, Snowfall)
        },
        {
            { -294.669f, -283.616f,  6.668f, 0.0f }, // Horde 0: Guse (178546, focus 1143)
            { -307.056f, -315.782f,  6.668f, 0.0f }, // Horde 1: Jeztor (178548, focus 1144)
            { -196.784f, -127.119f, 78.107f, 0.0f }, // Horde 2: Mulverick (178550, focus 1145, Snowfall)
        }
    };

    // Aerial launch home coordinates (elevated +13y above home base)
    static AvElemPos const s_aerialLaunchPos[PVP_TEAM_COUNT] =
    {
        {   645.00f,  -50.00f, 56.00f, 3.14f }, // Alliance Gryphon launch (Dun Baldar)
        { -1250.00f, -320.00f, 75.00f, 0.00f }, // Horde War Rider launch (Frostwolf Keep)
    };

    // Cavalry Commander / Stables & Corral coordinates
    static AvElemPos const s_cavalryLaunchPos[PVP_TEAM_COUNT] =
    {
        {   600.03f,   -2.92f, 42.08f, 4.70f }, // Alliance Ram Rider Commander (13577)
        { -1248.79f, -636.02f, 52.63f, 1.50f }, // Horde Wolf Rider Commander (13441)
    };

    static AvElemPos const s_stableMasterPos[PVP_TEAM_COUNT] =
    {
        {   610.24f,  -21.85f, 43.27f, 3.10f }, // Alliance Stormpike Stable Master (13617)
        { -1244.96f, -638.00f, 52.64f, 1.50f }, // Horde Frostwolf Stable Master (13616)
    };

    // Ground Assault Marshal spawn anchors (Teravaine / Garrick)
    static AvElemPos const s_gaLaunchPos[PVP_TEAM_COUNT] =
    {
        { -256.50f, -415.49f, 17.63f, 3.20f }, // Alliance Field Marshal Teravaine (13446)
        { -499.53f, -204.61f, 57.45f, 0.40f }, // Horde Warmaster Garrick (13449)
    };

    // Phase 4 Patch 1.5 verified spawn anchors (updated dynamically from spawned DB creatures in HandleCreatureCreate)
    static AvElemPos const s_korrakDefaultPos     = { -207.50f, -120.50f, 78.65f, 5.40f };
    static AvElemPos const s_zinfizzlexDefaultPos = { -154.95f, -220.11f, 16.62f, 4.20f };

    static uint32 const s_wcNpcEntry[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS] =
    {
        { BG_AV_NPC_WC_SLIDORE, BG_AV_NPC_WC_VIPORE, BG_AV_NPC_WC_ICHMAN },
        { BG_AV_NPC_WC_GUSE,    BG_AV_NPC_WC_JEZTOR, BG_AV_NPC_WC_MULVERICK },
    };

    static uint32 const s_wcTriggerEntry[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS] =
    {
        { BG_AV_NPC_TRIGGER_SLIDORE, BG_AV_NPC_TRIGGER_VIPORE, BG_AV_NPC_TRIGGER_ICHMAN },
        { BG_AV_NPC_TRIGGER_GUSE,    BG_AV_NPC_TRIGGER_JEZTOR, BG_AV_NPC_TRIGGER_MULVERICK },
    };

    static uint32 const s_wcFocusGoEntry[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS] =
    {
        { BG_AV_GO_FOCUS_SLIDORE, BG_AV_GO_FOCUS_VIPORE, BG_AV_GO_FOCUS_ICHMAN },
        { BG_AV_GO_FOCUS_GUSE,    BG_AV_GO_FOCUS_JEZTOR, BG_AV_GO_FOCUS_MULVERICK },
    };

    static uint32 const s_wcBeaconGoEntry[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS] =
    {
        { BG_AV_GO_BEACON_SLIDORE, BG_AV_GO_BEACON_VIPORE, BG_AV_GO_BEACON_ICHMAN },
        { BG_AV_GO_BEACON_GUSE,    BG_AV_GO_BEACON_JEZTOR, BG_AV_GO_BEACON_MULVERICK },
    };

    static uint32 const s_wcBeaconItemId[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS] =
    {
        { BG_AV_ITEM_BEACON_SLIDORE, BG_AV_ITEM_BEACON_VIPORE, BG_AV_ITEM_BEACON_ICHMAN },
        { BG_AV_ITEM_BEACON_GUSE,    BG_AV_ITEM_BEACON_JEZTOR, BG_AV_ITEM_BEACON_MULVERICK },
    };

    static uint32 const s_wcConjureSpellId[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS] =
    {
        { BG_AV_SPELL_CONJURE_BEACON_SLIDORE, BG_AV_SPELL_CONJURE_BEACON_VIPORE, BG_AV_SPELL_CONJURE_BEACON_ICHMAN },
        { BG_AV_SPELL_CONJURE_BEACON_GUSE,    BG_AV_SPELL_CONJURE_BEACON_JEZTOR, BG_AV_SPELL_CONJURE_BEACON_MULVERICK },
    };

    static uint32 const s_wcAerialEntry[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS] =
    {
        { BG_AV_NPC_GRYPHON_SLIDORE, BG_AV_NPC_GRYPHON_VIPORE, BG_AV_NPC_GRYPHON_ICHMAN },
        { BG_AV_NPC_WAR_RIDER_GUSE,  BG_AV_NPC_WAR_RIDER_JEZTOR, BG_AV_NPC_WAR_RIDER_MULVERICK },
    };

    static int32 const s_wcReadyBct[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS] =
    {
        { BCT_WC_READY_SLIDORE, BCT_WC_READY_VIPORE, BCT_WC_READY_ICHMAN },
        { BCT_WC_READY_HORDE,   BCT_WC_READY_HORDE,  BCT_WC_READY_HORDE },
    };

    static int32 const s_wcLaunchBct[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS] =
    {
        { BCT_WC_LAUNCH_SLIDORE, BCT_WC_LAUNCH_VIPORE, BCT_WC_LAUNCH_SLIDORE },
        { BCT_WC_LAUNCH_JEZTOR,  BCT_WC_LAUNCH_JEZTOR, BCT_WC_LAUNCH_MULVERICK },
    };

    static char const* s_wcNames[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS] =
    {
        { "Slidore", "Vipore", "Ichman" },
        { "Guse",    "Jeztor", "Mulverick" },
    };

    static float ResolveAvGroundZ(Map const* map, float x, float y, float fallbackZ)
    {
        if (!map)
            return fallbackZ;
        float const h = map->GetHeight(x, y, fallbackZ + 5.0f);
        if (h > INVALID_HEIGHT && std::fabs(h - fallbackZ) < 15.0f)
            return h;
        return fallbackZ;
    }
}

BattleGroundAV::BattleGroundAV()
    : m_mineYellTimer(BG_AV_MINE_YELL),
      m_honorMapComplete(0),
      m_repTowerDestruction(0),
      m_repCaptain(0),
      m_repBoss(0),
      m_repOwnedGrave(0),
      m_repOwnedMine(0),
      m_repSurviveCaptain(0),
      m_repSurviveTower(0),
      m_cfgClassicMode(0),
      m_cfgReinforcements(true),
      m_cfgCapTimeMs(BG_AV_CAPTIME),
      m_cfgWarMachine(false),
      m_cfgKorrak(false),
      m_cfgLandmines(false),
      m_cfgShredders(false),
      m_cfgSyndicate(false),
      m_cfgRacialTrophies(false),
      m_cfgNpcStrengthMult(1.0f),
      m_cfgQuotaScale(100),
      m_cfgSwellOfSoulsMode(1),
      m_cfgMinMatchTimeBeforeRushSec(0),
      m_captainBuffTimer(0),
      m_elemPosSyncTimer(BG_AV_ELEM_POS_SYNC_INTERVAL),
      m_spellFocusSpawned(false),
      m_korrakDbGuid(0),
      m_snowfallEverCaptured(false),
      m_phase4SyncTimer(BG_AV_PHASE4_SYNC_INTERVAL),
      m_matchElapsedMs(0),
      m_bossRoomCheckTimer(BG_AV_BOSS_ROOM_CHECK_INTERVAL)
{
    m_startMessageIds[BG_STARTING_EVENT_FIRST]  = 0;
    m_startMessageIds[BG_STARTING_EVENT_SECOND] = LANG_BG_AV_START_ONE_MINUTE;
    m_startMessageIds[BG_STARTING_EVENT_THIRD]  = LANG_BG_AV_START_HALF_MINUTE;
    m_startMessageIds[BG_STARTING_EVENT_FOURTH] = LANG_BG_AV_HAS_BEGUN;

    m_korrakPos[0] = s_korrakDefaultPos.x;
    m_korrakPos[1] = s_korrakDefaultPos.y;
    m_korrakPos[2] = s_korrakDefaultPos.z;
    m_zinfizzlexPos[0] = s_zinfizzlexDefaultPos.x;
    m_zinfizzlexPos[1] = s_zinfizzlexDefaultPos.y;
    m_zinfizzlexPos[2] = s_zinfizzlexDefaultPos.z;

    for (uint8 i = 0; i < PVP_TEAM_COUNT; ++i)
    {
        for (uint8 j = 0; j < 9; ++j)
            m_teamQuestStatus[i][j] = 0;

        m_homeTowersControlled[i] = BG_AV_MAX_TOWERS_PER_TEAM;
        m_enemyTowersDestroyed[i] = 0;
        m_wasInformedNearLose[i] = false;
        m_captainAlive[i] = true;
        m_generalAlive[i] = true;
        m_armorScrapTier[i] = 0;
        m_elemQuotaReached[i] = false;
        m_groundAssaultQuotaReached[i] = false;
        m_cavalryQuotaReached[i] = false;
        m_elemState[i] = ELEM_COLLECTING;
        m_elemSummonerDbGuid[i] = 0;
        m_elemAutoStartTimer[i] = 0;
        m_elemEscortTimeoutTimer[i] = 0;
        m_elemRitualTimer[i] = 0;
        m_elemResetTimer[i] = 0;
        m_elemStagingTimer[i] = 0;
        m_elemSummonerPos[i][0] = s_elemHomePos[i].x;
        m_elemSummonerPos[i][1] = s_elemHomePos[i].y;
        m_elemSummonerPos[i][2] = s_elemHomePos[i].z;
        m_elemBossPos[i][0] = s_elemRitualPos[i].x;
        m_elemBossPos[i][1] = s_elemRitualPos[i].y;
        m_elemBossPos[i][2] = s_elemRitualPos[i].z;
        m_cavalryState[i] = CAV_COLLECTING;
        m_cavalryAutoStartTimer[i] = 0;
        m_cavalryWaveTimer[i] = 0;
        m_cavalryCooldownTimer[i] = 0;
        m_stabledMountCount[i] = 0;
        m_cavalryPos[i][0] = s_cavalryLaunchPos[i].x;
        m_cavalryPos[i][1] = s_cavalryLaunchPos[i].y;
        m_cavalryPos[i][2] = s_cavalryLaunchPos[i].z;

        m_groundAssaultState[i] = GA_COLLECTING;
        m_gaAutoStartTimer[i] = 0;
        m_gaWaveTimer[i] = 0;
        m_gaCooldownTimer[i] = 0;
        m_groundAssaultPos[i][0] = s_gaLaunchPos[i].x;
        m_groundAssaultPos[i][1] = s_gaLaunchPos[i].y;
        m_groundAssaultPos[i][2] = s_gaLaunchPos[i].z;

        for (uint8 a = 0; a < BG_AV_MAX_ELEM_ACOLYTES; ++a)
            m_elemAcolyteDbGuids[i][a] = 0;

        for (uint8 w = 0; w < BG_AV_MAX_WING_COMMANDERS; ++w)
        {
            m_fleetQuotaReached[i][w] = false;
            m_wingCmdrState[i][w] = WC_CAPTIVE;
            m_wingCmdrDbGuid[i][w] = 0;
            m_wingCmdrEscortTimer[i][w] = 0;
            m_wingCmdrRespawnTimer[i][w] = 0;
            m_wingCmdrRespawnAtHome[i][w] = false;
            m_wingCmdrBeaconTimer[i][w] = 0;
            m_wingCmdrPos[i][w][0] = s_wcPrisonPos[i][w].x;
            m_wingCmdrPos[i][w][1] = s_wcPrisonPos[i][w].y;
            m_wingCmdrPos[i][w][2] = s_wcPrisonPos[i][w].z;
            m_activeBeaconPos[i][w][0] = s_beaconFocusPos[i][w].x;
            m_activeBeaconPos[i][w][1] = s_beaconFocusPos[i][w].y;
            m_activeBeaconPos[i][w][2] = s_beaconFocusPos[i][w].z;
        }

        m_landmineCount[i] = 0;
        for (uint8 m = 0; m < BG_AV_MAX_LANDMINES_PER_TEAM; ++m)
        {
            m_landminePos[i][m][0] = 0.0f;
            m_landminePos[i][m][1] = 0.0f;
            m_landminePos[i][m][2] = 0.0f;
        }
        m_shredderState[i] = SHREDDER_DISABLED;
        m_shredderTimer[i] = 0;
        m_shredderPos[i][0] = s_zinfizzlexDefaultPos.x;
        m_shredderPos[i][1] = s_zinfizzlexDefaultPos.y;
        m_shredderPos[i][2] = s_zinfizzlexDefaultPos.z;
        m_rysonEyeDurationTimer[i] = 0;
        m_rysonEyeCooldownTimer[i] = 0;
        m_tacticalNudgeType[i] = NUDGE_NONE;
        m_tacticalNudgeTimerMs[i] = 0;
        m_tacticalNudgeLastSetTime[i] = 0;
    }

    for (uint8 i = 0; i < BG_AV_MAX_MINES; ++i)
    {
        m_mineOwner[i] = TEAM_INDEX_NEUTRAL;
        m_mineTimer[i] = BG_AV_MINE_TICK_TIMER;
        m_mineReclaimTimer[i] = BG_AV_MINE_RECLAIM_TIMER;
    }
}

uint32 BattleGroundAV::ScaledQuota(uint32 baseQuota) const
{
    uint32 const scale = m_cfgQuotaScale ? m_cfgQuotaScale : 100;
    uint32 const scaled = (baseQuota * scale + 50) / 100;
    return std::max<uint32>(1, scaled);
}

bool BattleGroundAV::IsLieutenantOrCommander(uint32 entry)
{
    switch (entry)
    {
        case 13137: case 13138: case 13139: case 13140:
        case 13143: case 13144: case 13145: case 13146: case 13147:
        case 13152: case 13153: case 13154:
        case 13296: case 13297: case 13298: case 13299: case 13300:
        case 13318: case 13319: case 13320:
            return true;
        default:
            return false;
    }
}

bool BattleGroundAV::IsScalableNpc(uint32 entry)
{
    if (IsLieutenantOrCommander(entry))
        return true;

    switch (entry)
    {
        case BG_AV_NPC_STORMPIKE_BOWMAN:
        case BG_AV_NPC_FROSTWOLF_BOWMAN:
        case BG_AV_NPC_NORTH_MARSHAL:
        case BG_AV_NPC_SOUTH_MARSHAL:
        case BG_AV_NPC_ICEWING_MARSHAL:
        case BG_AV_NPC_STONEHEARTH_MARSHAL:
        case BG_AV_NPC_EAST_WARMASTER:
        case BG_AV_NPC_ICEBLOOD_WARMASTER:
        case BG_AV_NPC_TOWERPOINT_WARMASTER:
        case BG_AV_NPC_WEST_WARMASTER:
        case BG_AV_NPC_CAPTAIN_STONEHEARTH:
        case BG_AV_NPC_CAPTAIN_GALVANGAR:
        case BG_AV_NPC_VANNDAR_STORMPIKE:
        case BG_AV_NPC_DREKTHAR:
            return true;
        default:
            return false;
    }
}

void BattleGroundAV::HandleKillPlayer(Player* player, Player* killer)
{
    if (GetStatus() != STATUS_IN_PROGRESS)
        return;

    BattleGround::HandleKillPlayer(player, killer);
    UpdateScore(GetTeamIndexByTeamId(player->GetTeam()), -1);
}

// Handle creature kill
void BattleGroundAV::HandleKillUnit(Creature* creature, Player* killer)
{
    if (GetStatus() != STATUS_IN_PROGRESS || !creature)
        return;

    DEBUG_LOG("BattleGroundAV: Handle creature entry %u kill by team %u.", creature->GetEntry(), killer ? uint32(killer->GetTeam()) : 0u);

    switch (creature->GetEntry())
    {
        case BG_AV_NPC_VANNDAR_STORMPIKE:
        {
            m_generalAlive[TEAM_INDEX_ALLIANCE] = false;

            // cast quest complete spells
            CastSpellOnTeam(BG_AV_SPELL_COMPLETE_AV_QUEST, HORDE);

            RewardReputationToTeam(BG_AV_FACTION_ID_FROSTWOLF, m_repBoss, HORDE);
            RewardHonorToTeam(GetBonusHonorFromKill(BG_AV_KILL_BOSS), HORDE);

            DoSendYellToTeam(TEAM_INDEX_ALLIANCE, LANG_BG_AV_A_GENERAL_DEAD, 0);

            EndBattleGround(HORDE);
            break;
        }
        case BG_AV_NPC_DREKTHAR:
        {
            m_generalAlive[TEAM_INDEX_HORDE] = false;

            // cast quest complete spells
            CastSpellOnTeam(BG_AV_SPELL_COMPLETE_AV_QUEST, ALLIANCE);

            RewardReputationToTeam(BG_AV_FACTION_ID_STORMPIKE, m_repBoss, ALLIANCE);
            RewardHonorToTeam(GetBonusHonorFromKill(BG_AV_KILL_BOSS), ALLIANCE);

            DoSendYellToTeam(TEAM_INDEX_HORDE, LANG_BG_AV_H_GENERAL_DEAD, 0);

            EndBattleGround(ALLIANCE);
            break;
        }
        case BG_AV_NPC_CAPTAIN_STONEHEARTH:
        {
            m_captainAlive[TEAM_INDEX_ALLIANCE] = false;

            RewardReputationToTeam(BG_AV_FACTION_ID_FROSTWOLF, m_repCaptain, HORDE);
            RewardHonorToTeam(GetBonusHonorFromKill(BG_AV_KILL_CAPTAIN), HORDE);

            UpdateScore(TEAM_INDEX_ALLIANCE, (-1) * BG_AV_RES_CAPTAIN);

            // spawn fire objects
            SpawnEvent(BG_AV_NODE_CAPTAIN_DEAD_A, 0, true);
            break;
        }
        case BG_AV_NPC_CAPTAIN_GALVANGAR:
        {
            m_captainAlive[TEAM_INDEX_HORDE] = false;

            RewardReputationToTeam(BG_AV_FACTION_ID_STORMPIKE, m_repCaptain, ALLIANCE);
            RewardHonorToTeam(GetBonusHonorFromKill(BG_AV_KILL_CAPTAIN), ALLIANCE);

            UpdateScore(TEAM_INDEX_HORDE, (-1) * BG_AV_RES_CAPTAIN);

            // spawn fire objects
            SpawnEvent(BG_AV_NODE_CAPTAIN_DEAD_H, 0, true);
            break;
        }
        case BG_AV_NPC_MORLOCH:
        case BG_AV_NPC_UMI_THORSON:
        case BG_AV_NPC_KEETAR:
            if (killer)
                ChangeMineOwner(BG_AV_IRONDEEP_MINE_ID, GetTeamIndexByTeamId(killer->GetTeam()));
            break;
        case BG_AV_NPC_TASKMASTER_SNIVVLE:
        case BG_AV_NPC_AGGI_RUMBLESTOMP:
        case BG_AV_NPC_MASHA_SWIFTCUT:
            if (killer)
                ChangeMineOwner(BG_AV_COLDTOOTH_MINE_ID, GetTeamIndexByTeamId(killer->GetTeam()));
            break;
        case BG_AV_NPC_KORRAK_THE_BLOODRAGER:
            OnKorrakDied(creature);
            break;
        case BG_AV_NPC_STORMPIKE_SHREDDER:
            if (creature->GetObjectGuid() == m_shredderGuid[TEAM_INDEX_ALLIANCE])
                OnShredderDied(TEAM_INDEX_ALLIANCE);
            break;
        case BG_AV_NPC_FROSTWOLF_SHREDDER:
            if (creature->GetObjectGuid() == m_shredderGuid[TEAM_INDEX_HORDE])
                OnShredderDied(TEAM_INDEX_HORDE);
            break;
        case BG_AV_NPC_ARCH_DRUID_RENFERAL:
            OnElementalSummonerDied(TEAM_INDEX_ALLIANCE);
            break;
        case BG_AV_NPC_PRIMALIST_THURLOGA:
            OnElementalSummonerDied(TEAM_INDEX_HORDE);
            break;
        case BG_AV_NPC_IVUS_FOREST_LORD:
            OnElementalBossDied(TEAM_INDEX_ALLIANCE);
            break;
        case BG_AV_NPC_LOKHOLAR_ICE_LORD:
            OnElementalBossDied(TEAM_INDEX_HORDE);
            break;
        case BG_AV_NPC_WC_SLIDORE:
        case BG_AV_NPC_WC_VIPORE:
        case BG_AV_NPC_WC_ICHMAN:
        case BG_AV_NPC_WC_GUSE:
        case BG_AV_NPC_WC_JEZTOR:
        case BG_AV_NPC_WC_MULVERICK:
        {
            PvpTeamIndex wcTeam = TEAM_INDEX_ALLIANCE;
            uint8 wcIdx = 0;
            if (GetWingCommanderTeamIdx(creature->GetEntry(), wcTeam, wcIdx))
                OnWingCommanderDied(wcTeam, wcIdx);
            break;
        }
        case BG_AV_NPC_GRYPHON_SLIDORE:
        case BG_AV_NPC_GRYPHON_VIPORE:
        case BG_AV_NPC_GRYPHON_ICHMAN:
        case BG_AV_NPC_WAR_RIDER_GUSE:
        case BG_AV_NPC_WAR_RIDER_JEZTOR:
        case BG_AV_NPC_WAR_RIDER_MULVERICK:
        {
            PvpTeamIndex airTeam = TEAM_INDEX_ALLIANCE;
            uint8 airIdx = 0;
            if (GetAerialTeamIdx(creature->GetEntry(), airTeam, airIdx))
                OnAerialUnitDied(airTeam, airIdx);
            break;
        }
        default:
        {
            if (killer && (m_cfgWarMachine || m_cfgClassicMode >= 1) && IsLieutenantOrCommander(creature->GetEntry()))
            {
                Team killerTeam = killer->GetTeam();
                PvpTeamIndex killerTeamIdx = GetTeamIndexByTeamId(killerTeam);
                if (killerTeamIdx < PVP_TEAM_COUNT)
                {
                    RewardHonorToTeam(GetBonusHonorFromKill(BG_AV_KILL_LIEUTENANT), killerTeam);
                    RewardReputationToTeam(avTeamFactions[killerTeamIdx], m_repTowerDestruction, killerTeam);

                    BattleGroundScoreMap::iterator itr = m_playerScores.find(killer->GetObjectGuid());
                    if (itr != m_playerScores.end())
                        ++static_cast<BattleGroundAVScore*>(itr->second)->lieutnantCount;

                    sLog.outDetail("BattleGroundAV: Lieutenant/Commander %u slain by %s (team %u) -> awarded 1x BHU honor + %u rep.",
                        creature->GetEntry(), killer->GetName(), uint32(killerTeam), m_repTowerDestruction);
                }
            }
            break;
        }
    }
}

void BattleGroundAV::HandleCreatureCreate(Creature* creature)
{
    if (!creature)
        return;

    uint32 const entry = creature->GetEntry();

    switch (entry)
    {
        case BG_AV_NPC_VANNDAR_STORMPIKE:
        case BG_AV_NPC_DREKTHAR:
        case BG_AV_NPC_DRAKAN:
        case BG_AV_NPC_DUROS:
        case BG_AV_NPC_ICEWING_MARSHAL:
        case BG_AV_NPC_STONEHEARTH_MARSHAL:
        case BG_AV_NPC_NORTH_MARSHAL:
        case BG_AV_NPC_SOUTH_MARSHAL:
        case BG_AV_NPC_CAPTAIN_STONEHEARTH:
        case BG_AV_NPC_EAST_WARMASTER:
        case BG_AV_NPC_ICEBLOOD_WARMASTER:
        case BG_AV_NPC_TOWERPOINT_WARMASTER:
        case BG_AV_NPC_WEST_WARMASTER:
        case BG_AV_NPC_CAPTAIN_GALVANGAR:
        case BG_AV_NPC_STORMPIKE_HERALD:
        case BG_AV_NPC_FROSTWOLF_HERALD:
        case BG_AV_NPC_HERALD:
        case BG_AV_NPC_MORLOCH:
        case BG_AV_NPC_TASKMASTER_SNIVVLE:
        case BG_AV_NPC_FIELD_MARSHAL_TERAVAINE:
        case BG_AV_NPC_WARMASTER_GARRICK:
        case BG_AV_NPC_RAM_RIDER_COMMANDER:
        case BG_AV_NPC_WOLF_RIDER_COMMANDER:
        case BG_AV_NPC_STORMPIKE_STABLE_MASTER:
        case BG_AV_NPC_FROSTWOLF_STABLE_MASTER:
        case BG_AV_NPC_STORMPIKE_QUARTERMASTER:
        case BG_AV_NPC_FROSTWOLF_QUARTERMASTER:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            break;
        case BG_AV_NPC_ARCH_DRUID_RENFERAL:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_elemSummonerGuid[TEAM_INDEX_ALLIANCE] = creature->GetObjectGuid();
            if (creature->GetDbGuid())
                m_elemSummonerDbGuid[TEAM_INDEX_ALLIANCE] = creature->GetDbGuid();
            break;
        case BG_AV_NPC_PRIMALIST_THURLOGA:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_elemSummonerGuid[TEAM_INDEX_HORDE] = creature->GetObjectGuid();
            if (creature->GetDbGuid())
                m_elemSummonerDbGuid[TEAM_INDEX_HORDE] = creature->GetDbGuid();
            break;
        case BG_AV_NPC_DRUID_OF_THE_GROVE:
        case BG_AV_NPC_FROSTWOLF_SHAMAN:
        {
            PvpTeamIndex const acTeam = (entry == BG_AV_NPC_DRUID_OF_THE_GROVE) ? TEAM_INDEX_ALLIANCE : TEAM_INDEX_HORDE;
            uint32 const dbGuid = creature->GetDbGuid();
            int8 freeSlot = -1;
            for (uint8 a = 0; a < BG_AV_MAX_ELEM_ACOLYTES; ++a)
            {
                if (dbGuid && m_elemAcolyteDbGuids[acTeam][a] == dbGuid)
                {
                    m_elemAcolyteGuids[acTeam][a] = creature->GetObjectGuid();
                    freeSlot = -1;
                    break;
                }
                if (freeSlot < 0 && m_elemAcolyteGuids[acTeam][a].IsEmpty())
                    freeSlot = int8(a);
            }
            if (freeSlot >= 0)
            {
                m_elemAcolyteGuids[acTeam][freeSlot] = creature->GetObjectGuid();
                if (dbGuid)
                    m_elemAcolyteDbGuids[acTeam][freeSlot] = dbGuid;
            }
            break;
        }
        case BG_AV_NPC_IVUS_FOREST_LORD:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_elemBossGuid[TEAM_INDEX_ALLIANCE] = creature->GetObjectGuid();
            break;
        case BG_AV_NPC_LOKHOLAR_ICE_LORD:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_elemBossGuid[TEAM_INDEX_HORDE] = creature->GetObjectGuid();
            break;
        case BG_AV_NPC_WC_SLIDORE:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_wingCmdrGuid[TEAM_INDEX_ALLIANCE][0] = creature->GetObjectGuid();
            if (creature->GetDbGuid())
                m_wingCmdrDbGuid[TEAM_INDEX_ALLIANCE][0] = creature->GetDbGuid();
            break;
        case BG_AV_NPC_WC_VIPORE:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_wingCmdrGuid[TEAM_INDEX_ALLIANCE][1] = creature->GetObjectGuid();
            if (creature->GetDbGuid())
                m_wingCmdrDbGuid[TEAM_INDEX_ALLIANCE][1] = creature->GetDbGuid();
            break;
        case BG_AV_NPC_WC_ICHMAN:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_wingCmdrGuid[TEAM_INDEX_ALLIANCE][2] = creature->GetObjectGuid();
            if (creature->GetDbGuid())
                m_wingCmdrDbGuid[TEAM_INDEX_ALLIANCE][2] = creature->GetDbGuid();
            break;
        case BG_AV_NPC_WC_GUSE:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_wingCmdrGuid[TEAM_INDEX_HORDE][0] = creature->GetObjectGuid();
            if (creature->GetDbGuid())
                m_wingCmdrDbGuid[TEAM_INDEX_HORDE][0] = creature->GetDbGuid();
            break;
        case BG_AV_NPC_WC_JEZTOR:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_wingCmdrGuid[TEAM_INDEX_HORDE][1] = creature->GetObjectGuid();
            if (creature->GetDbGuid())
                m_wingCmdrDbGuid[TEAM_INDEX_HORDE][1] = creature->GetDbGuid();
            break;
        case BG_AV_NPC_WC_MULVERICK:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_wingCmdrGuid[TEAM_INDEX_HORDE][2] = creature->GetObjectGuid();
            if (creature->GetDbGuid())
                m_wingCmdrDbGuid[TEAM_INDEX_HORDE][2] = creature->GetDbGuid();
            break;
        case BG_AV_NPC_KORRAK_THE_BLOODRAGER:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            if (creature->GetDbGuid())
                m_korrakDbGuid = creature->GetDbGuid();
            if (m_cfgKorrak)
            {
                if (m_snowfallEverCaptured)
                {
                    creature->SetRespawnDelay(RESPAWN_ONE_DAY);
                    creature->ForcedDespawn();
                    m_korrakGuid.Clear();
                }
                else
                {
                    m_korrakGuid = creature->GetObjectGuid();
                    m_korrakPos[0] = creature->GetPositionX();
                    m_korrakPos[1] = creature->GetPositionY();
                    m_korrakPos[2] = creature->GetPositionZ();
                    sLog.outBasic("[EpicAV] Korrak the Bloodrager (12159, dbGuid %u) spawned at Snowfall GY (%.1f, %.1f, %.1f).",
                        m_korrakDbGuid, m_korrakPos[0], m_korrakPos[1], m_korrakPos[2]);
                }
            }
            break;
        case BG_AV_NPC_ZINFIZZLEX:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            if (m_cfgShredders)
            {
                m_zinfizzlexPos[0] = creature->GetPositionX();
                m_zinfizzlexPos[1] = creature->GetPositionY();
                m_zinfizzlexPos[2] = creature->GetPositionZ();
                sLog.outBasic("[EpicAV] Master Engineer Zinfizzlex (13377) spawned at (%.1f, %.1f, %.1f).",
                    m_zinfizzlexPos[0], m_zinfizzlexPos[1], m_zinfizzlexPos[2]);
            }
            break;
        case BG_AV_NPC_SYNDICATE_MASTER_RYSON:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            if (m_cfgSyndicate)
                sLog.outBasic("[EpicAV] Syndicate Master Ryson (13151) spawned at (%.1f, %.1f, %.1f).",
                    creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ());
            break;
    }

    if (std::fabs(m_cfgNpcStrengthMult - 1.0f) > 0.001f && IsScalableNpc(entry))
    {
        uint32 const scaledCreateHp = uint32(std::round(std::max(1.0f, float(creature->GetCreateHealth()) * m_cfgNpcStrengthMult)));
        creature->SetCreateHealth(scaledCreateHp);
        creature->UpdateMaxHealth();
        creature->SetHealth(creature->GetMaxHealth());

        for (uint8 attType = BASE_ATTACK; attType < MAX_ATTACK; ++attType)
        {
            WeaponAttackType wt = WeaponAttackType(attType);
            creature->SetBaseWeaponDamage(wt, MINDAMAGE, creature->GetBaseWeaponDamage(wt, MINDAMAGE) * m_cfgNpcStrengthMult);
            creature->SetBaseWeaponDamage(wt, MAXDAMAGE, creature->GetBaseWeaponDamage(wt, MAXDAMAGE) * m_cfgNpcStrengthMult);
            creature->UpdateDamagePhysical(wt);
        }

        DEBUG_LOG("BattleGroundAV: Scaled NPC %u by %.2fx (MaxHP=%u).", entry, m_cfgNpcStrengthMult, creature->GetMaxHealth());
    }
}

void BattleGroundAV::HandleGameObjectCreate(GameObject* go)
{
    switch (go->GetEntry())
    {
        case BG_AV_GO_IRONDEEP_SUPPLIES:
        case BG_AV_GO_COLDTOOTH_SUPPLIES:
        case BG_AV_GO_FROSTWOLF_BANNER:
        case BG_AV_GO_STORMPIKE_BANNER:
            m_goEntryGuidStore[go->GetEntry()] = go->GetObjectGuid();
            break;
    }
}

// Handle quest completion for player
void BattleGroundAV::HandleQuestComplete(uint32 questid, Player* player)
{
    if (GetStatus() != STATUS_IN_PROGRESS || !player)
        return;

    PvpTeamIndex teamIdx = GetTeamIndexByTeamId(player->GetTeam());
    if (teamIdx >= PVP_TEAM_COUNT)
        return;

    char const* teamName = (teamIdx == TEAM_INDEX_ALLIANCE) ? "Alliance" : "Horde";
    uint32 reputation = 0;                                  // reputation for the whole team (other reputation must be done in db)

    switch (questid)
    {
        case BG_AV_QUEST_ARMOR_SCRAPS_A:
        case BG_AV_QUEST_ARMOR_SCRAPS_A_REPEAT:
        case BG_AV_QUEST_ARMOR_SCRAPS_H:
        case BG_AV_QUEST_ARMOR_SCRAPS_H_REPEAT:
        {
            m_teamQuestStatus[teamIdx][0] += 20;
            reputation = 1;

            uint8 newTier = 0;
            if (m_teamQuestStatus[teamIdx][0] >= ScaledQuota(1500))
                newTier = 3;
            else if (m_teamQuestStatus[teamIdx][0] >= ScaledQuota(1000))
                newTier = 2;
            else if (m_teamQuestStatus[teamIdx][0] >= ScaledQuota(500))
                newTier = 1;

            sLog.outDetail("BattleGroundAV: %s turned in Armor Scraps (quest %u) -> %u/%u (tier %u).",
                teamName, questid, m_teamQuestStatus[teamIdx][0], ScaledQuota(1500), uint32(newTier));

            if (newTier > m_armorScrapTier[teamIdx])
            {
                m_armorScrapTier[teamIdx] = newTier;
                sLog.outBasic("BattleGroundAV: %s reached Armor Scrap Tier %u (%u/%u scraps) - upgrading graveyard defenders.",
                    teamName, uint32(newTier), m_teamQuestStatus[teamIdx][0], ScaledQuota(1500));

                for (uint8 i = BG_AV_NODES_FIRSTAID_STATION; i <= BG_AV_NODES_FROSTWOLF_HUT; ++i)
                    if (m_nodes[i].owner == teamIdx && m_nodes[i].state == POINT_CONTROLLED)
                        PopulateNode(AVNodeIds(i));
            }
            break;
        }
        case BG_AV_QUEST_SLIDORES_FLEET:
        case BG_AV_QUEST_GUSES_FLEET:
        {
            m_teamQuestStatus[teamIdx][1]++;
            reputation = 1;
            uint32 const quota = ScaledQuota(120);
            sLog.outDetail("BattleGroundAV: %s turned in Fleet 0 (quest %u) -> %u/%u.", teamName, questid, m_teamQuestStatus[teamIdx][1], quota);
            if (!m_fleetQuotaReached[teamIdx][0] && m_teamQuestStatus[teamIdx][1] >= quota)
            {
                m_fleetQuotaReached[teamIdx][0] = true;
                if (m_cfgWarMachine && m_wingCmdrState[teamIdx][0] == WC_AT_BASE)
                {
                    m_wingCmdrState[teamIdx][0] = WC_AIRSTRIKE_READY;
                    if (Creature* wc = GetBgMap() ? GetBgMap()->GetCreature(m_wingCmdrGuid[teamIdx][0]) : nullptr)
                        SendBcdToAll(s_wcReadyBct[teamIdx][0], CHAT_MSG_MONSTER_YELL, wc);
                    PlaySoundToAll(teamIdx == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);
                    sLog.outBasic("[EpicAV] %s Wing Commander %s (idx 0): WC_AT_BASE -> WC_AIRSTRIKE_READY (%u/%u).",
                        teamName, s_wcNames[teamIdx][0], m_teamQuestStatus[teamIdx][1], quota);
                }
                else
                {
                    sLog.outBasic("BattleGroundAV: %s reached Wing Commander 0 (Slidore/Guse) fleet quota (%u/%u).",
                        teamName, m_teamQuestStatus[teamIdx][1], quota);
                }
            }
            break;
        }
        case BG_AV_QUEST_VIPORES_FLEET:
        case BG_AV_QUEST_JEZTORS_FLEET:
        {
            m_teamQuestStatus[teamIdx][2]++;
            reputation = 2;
            uint32 const quota = ScaledQuota(60);
            sLog.outDetail("BattleGroundAV: %s turned in Fleet 1 (quest %u) -> %u/%u.", teamName, questid, m_teamQuestStatus[teamIdx][2], quota);
            if (!m_fleetQuotaReached[teamIdx][1] && m_teamQuestStatus[teamIdx][2] >= quota)
            {
                m_fleetQuotaReached[teamIdx][1] = true;
                if (m_cfgWarMachine && m_wingCmdrState[teamIdx][1] == WC_AT_BASE)
                {
                    m_wingCmdrState[teamIdx][1] = WC_AIRSTRIKE_READY;
                    if (Creature* wc = GetBgMap() ? GetBgMap()->GetCreature(m_wingCmdrGuid[teamIdx][1]) : nullptr)
                        SendBcdToAll(s_wcReadyBct[teamIdx][1], CHAT_MSG_MONSTER_YELL, wc);
                    PlaySoundToAll(teamIdx == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);
                    sLog.outBasic("[EpicAV] %s Wing Commander %s (idx 1): WC_AT_BASE -> WC_AIRSTRIKE_READY (%u/%u).",
                        teamName, s_wcNames[teamIdx][1], m_teamQuestStatus[teamIdx][2], quota);
                }
                else
                {
                    sLog.outBasic("BattleGroundAV: %s reached Wing Commander 1 (Vipore/Jeztor) fleet quota (%u/%u).",
                        teamName, m_teamQuestStatus[teamIdx][2], quota);
                }
            }
            break;
        }
        case BG_AV_QUEST_ICHMANS_FLEET:
        case BG_AV_QUEST_MULVERICKS_FLEET:
        {
            m_teamQuestStatus[teamIdx][3]++;
            reputation = 5;
            uint32 const quota = ScaledQuota(30);
            sLog.outDetail("BattleGroundAV: %s turned in Fleet 2 (quest %u) -> %u/%u.", teamName, questid, m_teamQuestStatus[teamIdx][3], quota);
            if (!m_fleetQuotaReached[teamIdx][2] && m_teamQuestStatus[teamIdx][3] >= quota)
            {
                m_fleetQuotaReached[teamIdx][2] = true;
                if (m_cfgWarMachine && m_wingCmdrState[teamIdx][2] == WC_AT_BASE)
                {
                    m_wingCmdrState[teamIdx][2] = WC_AIRSTRIKE_READY;
                    if (Creature* wc = GetBgMap() ? GetBgMap()->GetCreature(m_wingCmdrGuid[teamIdx][2]) : nullptr)
                        SendBcdToAll(s_wcReadyBct[teamIdx][2], CHAT_MSG_MONSTER_YELL, wc);
                    PlaySoundToAll(teamIdx == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);
                    sLog.outBasic("[EpicAV] %s Wing Commander %s (idx 2): WC_AT_BASE -> WC_AIRSTRIKE_READY (%u/%u).",
                        teamName, s_wcNames[teamIdx][2], m_teamQuestStatus[teamIdx][3], quota);
                }
                else
                {
                    sLog.outBasic("BattleGroundAV: %s reached Wing Commander 2 (Ichman/Mulverick) fleet quota (%u/%u).",
                        teamName, m_teamQuestStatus[teamIdx][3], quota);
                }
            }
            break;
        }
        case BG_AV_QUEST_CRYSTAL_CLUSTER:
        case BG_AV_QUEST_GALLON_OF_BLOOD:
        case BG_AV_QUEST_IVUS_FOREST_LORD:
        case BG_AV_QUEST_LOKHOLAR_ICE_LORD:
        {
            bool const isCluster = (questid == BG_AV_QUEST_CRYSTAL_CLUSTER || questid == BG_AV_QUEST_GALLON_OF_BLOOD);
            m_teamQuestStatus[teamIdx][4] += isCluster ? 5 : 1;
            reputation = isCluster ? 5 : 1;
            uint32 const quota = ScaledQuota(200);
            sLog.outDetail("BattleGroundAV: %s turned in Elemental supplies (quest %u) -> %u/%u.",
                teamName, questid, m_teamQuestStatus[teamIdx][4], quota);
            if (!m_elemQuotaReached[teamIdx] && m_teamQuestStatus[teamIdx][4] >= quota)
            {
                m_elemQuotaReached[teamIdx] = true;
                if (m_cfgWarMachine && m_elemState[teamIdx] == ELEM_COLLECTING)
                {
                    m_elemState[teamIdx] = ELEM_ESCORT_READY;
                    m_elemAutoStartTimer[teamIdx] = BG_AV_ELEM_AUTO_START_TIMER;
                    PlaySoundToAll(teamIdx == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);
                    sLog.outBasic("[EpicAV] %s Elemental state: ELEM_COLLECTING -> ELEM_ESCORT_READY (%u/%u, auto-start in 90s).",
                        teamName, m_teamQuestStatus[teamIdx][4], quota);
                }
                else
                {
                    sLog.outBasic("BattleGroundAV: %s reached Elemental Boss quota (%u/%u).",
                        teamName, m_teamQuestStatus[teamIdx][4], quota);
                }
            }
            break;
        }
        case BG_AV_QUEST_IRONDEEP_SUPPLIES_A:
        case BG_AV_QUEST_COLDTOOTH_SUPPLIES_H:
        case BG_AV_QUEST_COLDTOOTH_SUPPLIES_A:
        case BG_AV_QUEST_IRONDEEP_SUPPLIES_H:
        {
            bool const isHomeMine = (questid == BG_AV_QUEST_IRONDEEP_SUPPLIES_A || questid == BG_AV_QUEST_COLDTOOTH_SUPPLIES_H);
            if (isHomeMine)
            {
                m_teamQuestStatus[teamIdx][5]++;
                reputation = 2;
            }
            else
            {
                m_teamQuestStatus[teamIdx][6]++;
                reputation = 3;
            }

            uint32 const homeQuota = ScaledQuota(28);
            uint32 const enemyQuota = ScaledQuota(7);
            sLog.outDetail("BattleGroundAV: %s turned in Mine Supplies (quest %u) -> home %u/%u, enemy %u/%u.",
                teamName, questid, m_teamQuestStatus[teamIdx][5], homeQuota, m_teamQuestStatus[teamIdx][6], enemyQuota);

            if (!m_groundAssaultQuotaReached[teamIdx] &&
                (m_teamQuestStatus[teamIdx][5] >= homeQuota || m_teamQuestStatus[teamIdx][6] >= enemyQuota))
            {
                m_groundAssaultQuotaReached[teamIdx] = true;
                if (m_cfgWarMachine && m_groundAssaultState[teamIdx] == GA_COLLECTING)
                {
                    m_groundAssaultState[teamIdx] = GA_READY;
                    m_gaAutoStartTimer[teamIdx] = BG_AV_GA_AUTO_LAUNCH_TIMER;
                    PlaySoundToAll(teamIdx == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);
                    sLog.outBasic("[EpicAV] %s Ground Assault state: GA_COLLECTING -> GA_READY (home %u/%u, enemy %u/%u, auto-launch in 90s).",
                        teamName, m_teamQuestStatus[teamIdx][5], homeQuota, m_teamQuestStatus[teamIdx][6], enemyQuota);
                }
                else
                {
                    sLog.outBasic("BattleGroundAV: %s reached Ground Assault supply quota (home %u/%u, enemy %u/%u) -> GA_READY.",
                        teamName, m_teamQuestStatus[teamIdx][5], homeQuota, m_teamQuestStatus[teamIdx][6], enemyQuota);
                }
            }
            break;
        }
        case BG_AV_QUEST_BEGIN_ATTACK_A:
        case BG_AV_QUEST_LAUNCH_ATTACK_H:
        {
            if (m_cfgWarMachine && m_groundAssaultState[teamIdx] == GA_READY)
                StartGroundAssault(teamIdx);
            break;
        }
        case BG_AV_QUEST_RAM_RIDING:
        case BG_AV_QUEST_RAM_HIDE:
        case BG_AV_QUEST_EMPTY_STABLES_A:
        case BG_AV_QUEST_EMPTY_STABLES_H:
        {
            bool const isHide = (questid == BG_AV_QUEST_RAM_RIDING || questid == BG_AV_QUEST_RAM_HIDE);
            if (isHide)
                m_teamQuestStatus[teamIdx][7]++;
            else
                m_teamQuestStatus[teamIdx][8]++;
            reputation = 1;

            uint32 const quota = ScaledQuota(25);
            sLog.outDetail("BattleGroundAV: %s turned in Cavalry %s (quest %u) -> hides %u/%u, mounts %u/%u.",
                teamName, isHide ? "hides" : "mounts", questid, m_teamQuestStatus[teamIdx][7], quota, m_teamQuestStatus[teamIdx][8], quota);

            if (!m_cavalryQuotaReached[teamIdx] &&
                m_teamQuestStatus[teamIdx][7] >= quota &&
                m_teamQuestStatus[teamIdx][8] >= quota)
            {
                m_cavalryQuotaReached[teamIdx] = true;
                if (m_cfgWarMachine && m_cavalryState[teamIdx] == CAV_COLLECTING)
                {
                    m_cavalryState[teamIdx] = CAV_READY;
                    m_cavalryAutoStartTimer[teamIdx] = BG_AV_CAV_AUTO_LAUNCH_TIMER;
                    Creature* cmdr = GetSingleCreatureFromStorage(teamIdx == TEAM_INDEX_ALLIANCE ? BG_AV_NPC_RAM_RIDER_COMMANDER : BG_AV_NPC_WOLF_RIDER_COMMANDER, true);
                    if (cmdr && cmdr->IsAlive())
                        SendBcdToAll(teamIdx == TEAM_INDEX_ALLIANCE ? BCT_CAV_READY_ALLIANCE : BCT_CAV_READY_HORDE, CHAT_MSG_MONSTER_YELL, cmdr);
                    PlaySoundToAll(teamIdx == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);
                    sLog.outBasic("[EpicAV] %s Cavalry state: CAV_COLLECTING -> CAV_READY (hides %u/%u, mounts %u/%u, auto-launch in 90s).",
                        teamName, m_teamQuestStatus[teamIdx][7], quota, m_teamQuestStatus[teamIdx][8], quota);
                }
                else
                {
                    sLog.outBasic("BattleGroundAV: %s reached Cavalry Charge quota (hides %u/%u, mounts %u/%u) -> CAV_READY.",
                        teamName, m_teamQuestStatus[teamIdx][7], quota, m_teamQuestStatus[teamIdx][8], quota);
                }
            }
            break;
        }
        default:
            DEBUG_LOG("BattleGroundAV: Quest %u completed but is not interesting for us", questid);
            return;
    }

    if (reputation)
        RewardReputationToTeam((player->GetTeam() == ALLIANCE) ? BG_AV_FACTION_ID_STORMPIKE : BG_AV_FACTION_ID_FROSTWOLF, reputation, player->GetTeam());
}

// Method that updates team score
void BattleGroundAV::UpdateScore(PvpTeamIndex teamIdx, int32 points)
{
    if (!m_cfgReinforcements)
        return;

    int32 worldStateId = teamIdx == TEAM_INDEX_ALLIANCE ? BG_AV_STATE_SCORE_A : BG_AV_STATE_SCORE_H;

    // note: to remove reinforcements points must be negative, for adding reinforcements points must be positive
    int32 newVal = std::max(GetBgMap()->GetVariableManager().GetVariable(worldStateId) + points, 0);
    GetBgMap()->GetVariableManager().SetVariable(worldStateId, newVal);

    if (points < 0)
    {
        // end battleground and set the winner
        if (newVal < 1)
        {
            // other team will win:
            EndBattleGround((teamIdx == TEAM_INDEX_ALLIANCE) ? HORDE : ALLIANCE);
        }
        // inform the players about getting close to losing
        else if (!m_wasInformedNearLose[teamIdx] && newVal < BG_AV_SCORE_NEAR_LOSE)
        {
            SendMessageToAll((teamIdx == TEAM_INDEX_HORDE) ? LANG_BG_AV_H_NEAR_LOSE : LANG_BG_AV_A_NEAR_LOSE, CHAT_MSG_BG_SYSTEM_NEUTRAL);

            PlaySoundToAll(BG_AV_SOUND_NEAR_LOSE);
            m_wasInformedNearLose[teamIdx] = true;
        }
    }
}

void BattleGroundAV::Update(uint32 diff)
{
    BattleGround::Update(diff);

    if (m_mineYellTimer)
    {
        if (m_mineYellTimer <= diff)
        {
            if (Creature* morloch = GetSingleCreatureFromStorage(BG_AV_NPC_MORLOCH))
                SendBcdToTeam(YELL_MORLOCH_MINE, CHAT_MSG_MONSTER_YELL, morloch, ALLIANCE);
            if (Creature* snivvle = GetSingleCreatureFromStorage(BG_AV_NPC_TASKMASTER_SNIVVLE))
                SendBcdToTeam(YELL_SNIVVLE_MINE, CHAT_MSG_MONSTER_YELL, snivvle, HORDE);
            m_mineYellTimer = 0;
        }
        else
            m_mineYellTimer -= diff;
    }

    if (GetStatus() != STATUS_IN_PROGRESS)
        return;

    m_matchElapsedMs += diff;

    // Expire real-player /bg tactical nudges cleanly on Map Update
    for (uint8 t = 0; t < PVP_TEAM_COUNT; ++t)
    {
        if (m_tacticalNudgeType[t] != NUDGE_NONE)
        {
            if (m_tacticalNudgeTimerMs[t] <= diff)
            {
                sLog.outBasic("[EpicAV] %s tactical nudge expired: %s (inst=%u).",
                    t == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde",
                    GetTacticalNudgeName(m_tacticalNudgeType[t]), GetInstanceId());
                m_tacticalNudgeType[t] = NUDGE_NONE;
                m_tacticalNudgeTimerMs[t] = 0;
                m_tacticalNudgeRequester[t].Clear();
            }
            else
                m_tacticalNudgeTimerMs[t] -= diff;
        }
    }

    // add points from mine owning, and look if the neutral team can reclaim the mine
    for (uint8 mine = 0; mine < BG_AV_MAX_MINES; ++mine)
    {
        if (m_mineOwner[mine] != TEAM_INDEX_NEUTRAL)
        {
            if (m_cfgReinforcements)
            {
                if (m_mineTimer[mine] < diff)
                {
                    UpdateScore(PvpTeamIndex(m_mineOwner[mine]), 1);
                    m_mineTimer[mine] = BG_AV_MINE_TICK_TIMER;
                }
                else
                    m_mineTimer[mine] -= diff;
            }

            if (m_mineReclaimTimer[mine] > diff)
                m_mineReclaimTimer[mine] -= diff;
            else
                ChangeMineOwner(AVMineIds(mine), TEAM_INDEX_NEUTRAL);
        }
    }

    // periodic Captain & General buffs (first tick 180s after doors open, then every 120s)
    if (m_cfgWarMachine && m_captainBuffTimer)
    {
        if (m_captainBuffTimer <= diff)
        {
            m_captainBuffTimer = BG_AV_CAPTAIN_BUFF_INTERVAL;

            Creature* balinda = GetSingleCreatureFromStorage(BG_AV_NPC_CAPTAIN_STONEHEARTH, true);
            bool const balindaAlive = balinda ? balinda->IsAlive() : m_captainAlive[TEAM_INDEX_ALLIANCE];
            if (balindaAlive)
            {
                CastSpellOnTeam(BG_AV_SPELL_STORMPIKE_SALVATION, ALLIANCE);
                PlaySoundToAll(BG_AV_SOUND_ALLIANCE_CAPTAIN);
                sLog.outBasic("BattleGroundAV: Captain Balinda cast Stormpike's Salvation (23693) on Alliance.");
            }

            Creature* galvangar = GetSingleCreatureFromStorage(BG_AV_NPC_CAPTAIN_GALVANGAR, true);
            bool const galvangarAlive = galvangar ? galvangar->IsAlive() : m_captainAlive[TEAM_INDEX_HORDE];
            if (galvangarAlive)
            {
                CastSpellOnTeam(BG_AV_SPELL_FURY_OF_FROSTWOLF, HORDE);
                PlaySoundToAll(BG_AV_SOUND_HORDE_CAPTAIN);
                sLog.outBasic("BattleGroundAV: Captain Galvangar cast Fury of the Frostwolf (22751) on Horde.");
            }

            static uint32 const warcrySpells[3] = { BG_AV_SPELL_GENERALS_WARCRY_1, BG_AV_SPELL_GENERALS_WARCRY_2, BG_AV_SPELL_GENERALS_WARCRY_3 };
            static uint32 const generalEntries[PVP_TEAM_COUNT] = { BG_AV_NPC_VANNDAR_STORMPIKE, BG_AV_NPC_DREKTHAR };
            for (uint8 t = 0; t < PVP_TEAM_COUNT; ++t)
            {
                if (m_armorScrapTier[t] >= 1 && m_armorScrapTier[t] <= 3)
                {
                    Creature* general = GetSingleCreatureFromStorage(generalEntries[t], true);
                    bool const generalAlive = general ? general->IsAlive() : m_generalAlive[t];
                    if (generalAlive)
                    {
                        Team team = GetTeamIdByTeamIndex(PvpTeamIndex(t));
                        uint32 const spellId = warcrySpells[m_armorScrapTier[t] - 1];
                        CastSpellOnTeam(spellId, team);
                        sLog.outBasic("BattleGroundAV: General %u cast Warcry (%u, Armor Tier %u) on %s.",
                            generalEntries[t], spellId, uint32(m_armorScrapTier[t]), t == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde");
                    }
                }
            }
        }
        else
            m_captainBuffTimer -= diff;
    }

    // looks for all timers of the nodes and destroy the building (for graveyards the building wont get destroyed, it goes just to the other team
    for (uint8 i = 0; i < BG_AV_MAX_NODES; ++i)
    {
        if (m_nodes[i].state == POINT_ASSAULTED)
        {
            if (m_nodes[i].timer > diff)
                m_nodes[i].timer -= diff;
            else
                ProcessPlayerDestroyedPoint(AVNodeIds(i));
        }
    }

    if (m_cfgWarMachine)
    {
        UpdateElementalState(diff);
        UpdateWarMachineState(diff);
    }

    if (m_cfgKorrak || m_cfgLandmines || m_cfgShredders || m_cfgSyndicate)
        UpdatePhase4State(diff);

    // Phase 5: Boss-room 45y leash & Marshal/Warmaster/Wolf split-pull sync (preserves ClassicDB EventAI)
    if (m_cfgClassicMode >= 1 || m_cfgWarMachine)
    {
        if (m_bossRoomCheckTimer <= diff)
        {
            m_bossRoomCheckTimer = BG_AV_BOSS_ROOM_CHECK_INTERVAL;
            UpdateBossRoomGuards();
        }
        else
            m_bossRoomCheckTimer -= diff;
    }
}

void BattleGroundAV::StartingEventOpenDoors()
{
    m_matchElapsedMs = 0;
    m_bossRoomCheckTimer = BG_AV_BOSS_ROOM_CHECK_INTERVAL;
    if (m_cfgReinforcements)
    {
        GetBgMap()->GetVariableManager().SetVariable(BG_AV_STATE_SCORE_SHOW_H, WORLD_STATE_ADD);
        GetBgMap()->GetVariableManager().SetVariable(BG_AV_STATE_SCORE_SHOW_A, WORLD_STATE_ADD);
    }

    if (m_cfgWarMachine)
    {
        m_captainBuffTimer = BG_AV_CAPTAIN_BUFF_FIRST_TIMER;
        SpawnBeaconSpellFocuses();
    }

    if (Map* map = GetBgMap())
    {
        if (m_cfgKorrak)
            map->LoadGrid(s_korrakDefaultPos.x, s_korrakDefaultPos.y);
        if (m_cfgShredders)
            map->LoadGrid(m_zinfizzlexPos[0], m_zinfizzlexPos[1]);
    }

    OpenDoorEvent(BG_EVENT_DOOR);
}

void BattleGroundAV::AddPlayer(Player* player)
{
    BattleGround::AddPlayer(player);
    // create score and add it to map, default values are set in constructor
    BattleGroundAVScore* sc = new BattleGroundAVScore;
    m_playerScores[player->GetObjectGuid()] = sc;
}

void BattleGroundAV::EndBattleGround(Team winner)
{
    // calculate bonuskills for both teams:
    uint32 gravesOwned[PVP_TEAM_COUNT]    = {0, 0};
    uint32 minesOwned[PVP_TEAM_COUNT]     = {0, 0};

    // graves all controlled
    for (uint8 i = 0; i < BG_AV_MAX_NODES; ++i)
        if (m_nodes[i].state == POINT_CONTROLLED && m_nodes[i].owner != TEAM_INDEX_NEUTRAL)
            ++gravesOwned[m_nodes[i].owner];

    for (auto& i : m_mineOwner)
        if (i != TEAM_INDEX_NEUTRAL)
            ++minesOwned[i];

    for (uint8 i = 0; i < PVP_TEAM_COUNT; ++i)
    {
        Team team = GetTeamIdByTeamIndex(PvpTeamIndex(i));

        uint32 bonusHonor = GetBonusHonorFromKill(m_homeTowersControlled[i] * BG_AV_KILL_SURVIVING_TOWER);
        uint32 bonusReputation = m_homeTowersControlled[i] * m_repSurviveTower;

        // bonus tower reputation and honor
        if (bonusReputation)
            RewardReputationToTeam(avTeamFactions[i], m_homeTowersControlled[i] * m_repSurviveTower, team);
        if (bonusHonor)
            RewardHonorToTeam(bonusHonor, team);

        DEBUG_LOG("BattleGroundAV: Team %u wins the battleground. Controlled towers: %u bonus towers honor: %u bonus towers reputation: %u", i, m_homeTowersControlled[i], bonusHonor, bonusReputation);

        // bonus graveyards and mines reputation
        if (gravesOwned[i])
            RewardReputationToTeam(avTeamFactions[i], gravesOwned[i] * m_repOwnedGrave, team);
        if (minesOwned[i])
            RewardReputationToTeam(avTeamFactions[i], minesOwned[i] * m_repOwnedMine, team);

        // captain survived; bonus reputation and honor
        Creature* captain = GetSingleCreatureFromStorage(avTeamCaptains[i]);
        if (captain && captain->IsAlive())
        {
            RewardReputationToTeam(avTeamFactions[i], m_repSurviveCaptain, team);
            RewardHonorToTeam(GetBonusHonorFromKill(BG_AV_KILL_SURVIVING_CAPTAIN), team);
        }
    }

    // both teams get honor for completing the BG
    if (m_honorMapComplete)
    {
        RewardHonorToTeam(GetBonusHonorFromKill(m_honorMapComplete), ALLIANCE);
        RewardHonorToTeam(GetBonusHonorFromKill(m_honorMapComplete), HORDE);
    }

    BattleGround::EndBattleGround(winner);

    if (Creature* herald = GetSingleCreatureFromStorage(BG_AV_NPC_HERALD))
    {
        if (winner == ALLIANCE)
        {
            SendBcdToAll(YELL_FROSTWOLF_DEAD, CHAT_MSG_MONSTER_YELL, herald);
            SendBcdToAll(YELL_ALLIANCE_WINS, CHAT_MSG_MONSTER_YELL, herald);
        }
        else
        {
            SendBcdToAll(YELL_STORMPIKE_DEAD, CHAT_MSG_MONSTER_YELL, herald);
            SendBcdToAll(YELL_HORDE_WINS, CHAT_MSG_MONSTER_YELL, herald);
        }
    }

    CleanupAllWarMachineEntities();
}

bool BattleGroundAV::HandleAreaTrigger(Player* source, uint32 trigger)
{
    // this is wrong way to implement these things. On official it done by gameobject spell cast.
    switch (trigger)
    {
        case BG_AV_AT_ENTRANCE_ALLIANCE1:
        case BG_AV_AT_ENTRANCE_ALLIANCE2:
            if (source->GetTeam() != ALLIANCE)
                source->GetSession()->SendNotification(LANG_BATTLEGROUND_ONLY_ALLIANCE_USE);
            else
                source->LeaveBattleground();
            break;
        case BG_AV_AT_ENTRANCE_HORDE:
            if (source->GetTeam() != HORDE)
                source->GetSession()->SendNotification(LANG_BATTLEGROUND_ONLY_HORDE_USE);
            else
                source->LeaveBattleground();
            break;
        default:
            return false;
    }
    return true;
}

void BattleGroundAV::UpdatePlayerScore(Player* source, uint32 type, uint32 value)
{
    BattleGroundScoreMap::iterator itr = m_playerScores.find(source->GetObjectGuid());
    if (itr == m_playerScores.end())                        // player not found...
        return;

    switch (type)
    {
        case SCORE_GRAVEYARDS_ASSAULTED:
            ((BattleGroundAVScore*)itr->second)->graveyardsAssaulted += value;
            break;
        case SCORE_GRAVEYARDS_DEFENDED:
            ((BattleGroundAVScore*)itr->second)->graveyardsDefended += value;
            break;
        case SCORE_TOWERS_ASSAULTED:
            ((BattleGroundAVScore*)itr->second)->towersAssaulted += value;
            break;
        case SCORE_TOWERS_DEFENDED:
            ((BattleGroundAVScore*)itr->second)->towersDefended += value;
            break;
        case SCORE_SECONDARY_OBJECTIVES:
            ((BattleGroundAVScore*)itr->second)->secondaryObjectives += value;
            break;
        default:
            BattleGround::UpdatePlayerScore(source, type, value);
            break;
    }
}

// Process the destruction of a battleground node
void BattleGroundAV::ProcessPlayerDestroyedPoint(AVNodeIds node)
{
    DEBUG_LOG("BattleGroundAV: Node %i was destroyed", node);

    PvpTeamIndex ownerTeamIdx = PvpTeamIndex(m_nodes[node].owner);
    PvpTeamIndex otherTeamIdx = GetOtherTeamIndex(ownerTeamIdx);
    Team ownerTeam = GetTeamIdByTeamIndex(ownerTeamIdx);

    bool isTower = m_nodes[node].graveyardId == 0;
    uint32 newState = ownerTeam == ALLIANCE ? avNodeWorldStates[node].worldStateAlly : avNodeWorldStates[node].worldStateHorde;

    // despawn banner
    DestroyNode(node);
    PopulateNode(node);
    UpdateNodeWorldState(node, newState);

    if (isTower)
    {
        uint8 tmp = node - BG_AV_NODES_DUNBALDAR_SOUTH;

        // despawn marshal (one of those guys protecting the boss)
        SpawnEvent(BG_AV_MARSHAL_A_SOUTH + tmp, 0, false);

        UpdateScore(GetOtherTeamIndex(ownerTeamIdx), (-1) * BG_AV_RES_TOWER);
        RewardReputationToTeam((ownerTeam == ALLIANCE) ? BG_AV_FACTION_ID_STORMPIKE : BG_AV_FACTION_ID_FROSTWOLF, m_repTowerDestruction, ownerTeam);
        RewardHonorToTeam(GetBonusHonorFromKill(BG_AV_KILL_TOWER), ownerTeam);

        DoSendYellToTeam(ownerTeamIdx, LANG_BG_AV_TOWER_TAKEN, node);

        // update tower counters
        ++m_enemyTowersDestroyed[ownerTeamIdx];
        --m_homeTowersControlled[otherTeamIdx];
    }
    else
    {
        DoSendYellToTeam(ownerTeamIdx, LANG_BG_AV_GRAVE_TAKEN, node);

        // setup graveyard to new team
        GetBgMap()->GetGraveyardManager().SetGraveYardLinkTeam(avNodeDefaults[node].graveyardId, BG_AV_ZONE_MAIN, GetTeamIdByTeamIndex(ownerTeamIdx));

        // Phase 4: once Snowfall GY is captured by either faction, Korrak never respawns for the rest of the match
        if (node == BG_AV_NODES_SNOWFALL_GRAVE && !m_snowfallEverCaptured)
        {
            m_snowfallEverCaptured = true;
            if (m_cfgKorrak)
            {
                if (Map* map = GetBgMap())
                {
                    if (!m_korrakGuid.IsEmpty())
                    {
                        if (Creature* korrak = map->GetCreature(m_korrakGuid))
                            korrak->SetRespawnDelay(RESPAWN_ONE_DAY);
                    }
                    if (m_korrakDbGuid)
                        map->GetSpawnManager().RespawnCreature(m_korrakDbGuid, RESPAWN_ONE_DAY);
                }
                sLog.outBasic("[EpicAV] Snowfall GY captured by %s -> Korrak respawn locked out for remainder of match.",
                    ownerTeam == ALLIANCE ? "Alliance" : "Horde");
            }
        }
    }
}

// Process mine owner change; mineId = 0 => Irondeep Mine; mineId = 1 => Coldtooth Mine;
void BattleGroundAV::ChangeMineOwner(AVMineIds mineId, PvpTeamIndex newOwnerTeamIdx)
{
    // TODO changing the owner should result in setting respawntime to infinite for current creatures (they should fight the new ones), spawning new mine owners creatures and changing the chest - objects so that the current owning team can use them
    if (m_mineOwner[mineId] == newOwnerTeamIdx)
        return;

    DEBUG_LOG("BattleGroundAV: Mine id %i was claimed by team index %u", mineId, newOwnerTeamIdx);

    // update world states
    GetBgMap()->GetVariableManager().SetVariable(avMineWorldStates[mineId][m_mineOwner[mineId]], WORLD_STATE_REMOVE);
    m_mineOwner[mineId] = newOwnerTeamIdx;
    GetBgMap()->GetVariableManager().SetVariable(avMineWorldStates[mineId][m_mineOwner[mineId]], WORLD_STATE_ADD);

    SpawnEvent(static_cast<uint8>(BG_AV_MINE_EVENT) + static_cast<uint8>(mineId), newOwnerTeamIdx, true);
    SpawnEvent(static_cast<uint8>(BG_AV_MINE_BOSSES) + static_cast<uint8>(mineId), newOwnerTeamIdx, true);

    if (newOwnerTeamIdx == TEAM_INDEX_NEUTRAL)
        return;

    m_mineReclaimTimer[mineId] = BG_AV_MINE_RECLAIM_TIMER;
    m_mineTimer[mineId] = BG_AV_MINE_TICK_TIMER;

    DoSendYellToTeam(newOwnerTeamIdx, LANG_BG_AV_MINE_TAKEN, 0, true, (mineId == BG_AV_IRONDEEP_MINE_ID) ? LANG_BG_AV_MINE_NORTH : LANG_BG_AV_MINE_SOUTH);
    PlaySoundToAll((newOwnerTeamIdx == TEAM_INDEX_ALLIANCE) ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);

    Team team = GetTeamIdByTeamIndex(newOwnerTeamIdx);

    // quest kill credit
    for (auto& m_player : m_players)
    {
        if (!m_player.first)
            continue;

        Player* player = sObjectMgr.GetPlayer(m_player.first);
        if (player && player->GetTeam() == team)
            player->KilledMonsterCredit(BG_AV_NPC_PVP_MINE_CREDIT);
    }
}

// Check if player is allowed to proceed with the mine quest
bool BattleGroundAV::CanPlayerDoMineQuest(uint32 goEntry, Team team) const
{
    if (goEntry == BG_AV_GO_IRONDEEP_SUPPLIES)
        return (m_mineOwner[BG_AV_IRONDEEP_MINE_ID] == GetTeamIndexByTeamId(team));
    else if (goEntry == BG_AV_GO_COLDTOOTH_SUPPLIES)
        return (m_mineOwner[BG_AV_COLDTOOTH_MINE_ID] == GetTeamIndexByTeamId(team));

    return true;                                            // cause it's no mine'object it is ok if this is true
}

/// will spawn and despawn creatures around a node
/// more a wrapper around spawnevent cause graveyards are special
void BattleGroundAV::PopulateNode(AVNodeIds node)
{
    PvpTeamIndex teamIdx = m_nodes[node].owner;
    bool isTower = !m_nodes[node].graveyardId;

    if (!isTower && teamIdx != TEAM_INDEX_NEUTRAL)
    {
        uint8 const graveEvent = static_cast<uint8>(BG_AV_MAX_NODES) + static_cast<uint8>(node);
        if (m_nodes[node].state == POINT_CONTROLLED) // we can spawn the current owner event
        {
            uint8 const graveDefenderType = GetArmorScrapTier(teamIdx);
            SpawnEvent(graveEvent, static_cast<uint8>(teamIdx) * static_cast<uint8>(BG_AV_MAX_GRAVETYPES) + graveDefenderType, true);
        }
        else // we despawn the active defender event from the prevowner
        {
            auto activeItr = m_activeEvents.find(graveEvent);
            if (activeItr != m_activeEvents.end() && activeItr->second != BG_EVENT_NONE)
                SpawnEvent(graveEvent, activeItr->second, false);
        }
    }
    SpawnEvent(node, (static_cast<uint8>(teamIdx) * static_cast<uint8>(BG_AV_MAX_STATES)) + static_cast<uint8>(m_nodes[node].state), true);
}

// Handle banner click
void BattleGroundAV::HandlePlayerClickedOnFlag(Player* player, GameObject* go)
{
    if (GetStatus() != STATUS_IN_PROGRESS)
        return;

    DEBUG_LOG("BattleGroundAV: Player from team %u clicked on gameobject entry %u", player->GetTeam(), go->GetEntry());

    uint8 event = (GetBgMap()->GetMapDataContainer().GetGameObjectEventIndex(go->GetDbGuid())).event1;
    if (event >= BG_AV_MAX_NODES)                           // not a node
        return;
    AVNodeIds node = AVNodeIds(event);

    switch ((GetBgMap()->GetMapDataContainer().GetGameObjectEventIndex(go->GetDbGuid())).event2 % BG_AV_MAX_STATES)
    {
        case POINT_CONTROLLED:
            ProcessPlayerAssaultsPoint(player, node);
            break;
        case POINT_ASSAULTED:
            ProcessPlayerDefendsPoint(player, node);
            break;
        default:
            break;
    }
}

// Handle node defend
void BattleGroundAV::ProcessPlayerDefendsPoint(Player* player, AVNodeIds node)
{
    if (GetStatus() != STATUS_IN_PROGRESS)
        return;

    PvpTeamIndex teamIdx = GetTeamIndexByTeamId(player->GetTeam());

    if (m_nodes[node].owner == teamIdx || m_nodes[node].state != POINT_ASSAULTED)
        return;

    // ToDo: improve this part; The middle graveyard should be handled directly as an assault
    if (m_nodes[node].totalOwner == TEAM_INDEX_NEUTRAL && node == BG_AV_NODES_SNOWFALL_GRAVE)     // initial snowfall capture
    {
        ProcessPlayerAssaultsPoint(player, node);
        return;
    }

    DEBUG_LOG("BattleGroundAV: Team %u defends node id %i", player->GetTeam(), node);

    if (m_nodes[node].prevOwner != teamIdx)
    {
        sLog.outError("BattleGroundAV: player defends point which doesn't belong to his team %i", node);
        return;
    }

    bool isTower = !m_nodes[node].graveyardId;

    uint32 newState  = teamIdx == TEAM_INDEX_ALLIANCE ? avNodeWorldStates[node].worldStateAlly : avNodeWorldStates[node].worldStateHorde;

    uint32 scoreType = isTower ? SCORE_TOWERS_DEFENDED : SCORE_GRAVEYARDS_DEFENDED;
    int32 yellId     = isTower ? LANG_BG_AV_TOWER_DEFENDED : LANG_BG_AV_GRAVE_DEFENDED;
    uint32 soundId   = isTower ? BG_AV_SOUND_BOTH_TOWER_DEFEND : (teamIdx == TEAM_INDEX_ALLIANCE) ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD;

    // process world state

    // send yell and sound
    DoSendYellToTeam(teamIdx, yellId, node);
    PlaySoundToAll(soundId);

    // update score
    UpdatePlayerScore(player, scoreType, 1);

    // process node events
    DefendNode(node, teamIdx);                              // set the right variables for nodeinfo
    PopulateNode(node);                                     // spawn node-creatures (defender for example)
    UpdateNodeWorldState(node, newState);                   // send new mapicon to the player
}

// Handle node assault
void BattleGroundAV::ProcessPlayerAssaultsPoint(Player* player, AVNodeIds node)
{
    DEBUG_LOG("BattleGroundAV: Team %u assaults node id %i", player->GetTeam(), node);

    PvpTeamIndex teamIdx  = GetTeamIndexByTeamId(player->GetTeam());

    if (m_nodes[node].owner == teamIdx || teamIdx == m_nodes[node].totalOwner)
        return;

    bool isTower = !m_nodes[node].graveyardId;

    uint32 newState     = teamIdx == TEAM_INDEX_ALLIANCE ? avNodeWorldStates[node].worldStateAllyGrey : avNodeWorldStates[node].worldStateHordeGrey;
    uint32 scoreType    = isTower ? SCORE_TOWERS_ASSAULTED : SCORE_GRAVEYARDS_ASSAULTED;
    uint32 kreditMarker = isTower ? BG_AV_NPC_PVP_TOWER_CREDIT : BG_AV_NPC_PVP_GRAVEYARD_CREDIT;
    int32 yellId        = isTower ? LANG_BG_AV_TOWER_ASSAULTED : LANG_BG_AV_GRAVE_ASSAULTED;

    // process new world state
    if (!isTower)
    {
        // before despawn of GY spirit healer - need to TP players - must be after AssaultNode; opposite team of current player
        if (Creature* spiritHealer = GetClosestCreatureWithEntry(player, teamIdx == TEAM_INDEX_ALLIANCE ? BG_NPC_SPIRIT_GUIDE_HORDE : BG_NPC_SPIRIT_GUIDE_ALLIANCE, 100.f))
            spiritHealer->AI()->SendAIEvent(AI_EVENT_CUSTOM_A, spiritHealer, spiritHealer);

        // make graveyard invalid
        GetBgMap()->GetGraveyardManager().SetGraveYardLinkTeam(avNodeDefaults[node].graveyardId, BG_AV_ZONE_MAIN, TEAM_INVALID);
    }

    // send yell and sound
    DoSendYellToTeam(teamIdx, yellId, node);
    PlaySoundToAll((teamIdx == TEAM_INDEX_ALLIANCE) ? BG_AV_SOUND_ALLIANCE_ASSAULTS : BG_AV_SOUND_HORDE_ASSAULTS);

    // update score
    UpdatePlayerScore(player, scoreType, 1);

    // send reward
    player->RewardPlayerAndGroupAtEventCredit(kreditMarker, player);

    // process node events
    AssaultNode(node, teamIdx);                             // update nodeinfo variables
    UpdateNodeWorldState(node, newState);                   // send mapicon
    PopulateNode(node);
}

// Update node world state
void BattleGroundAV::UpdateNodeWorldState(AVNodeIds node, uint32 newState)
{
    if (m_nodes[node].prevOwner == TEAM_INDEX_NEUTRAL)      // currently only snowfall is supported as neutral node
        GetBgMap()->GetVariableManager().SetVariable(BG_AV_STATE_GY_SNOWFALL_N, WORLD_STATE_REMOVE);
    else
        GetBgMap()->GetVariableManager().SetVariable(m_nodes[node].worldState, WORLD_STATE_REMOVE);

    m_nodes[node].worldState = newState;
    GetBgMap()->GetVariableManager().SetVariable(m_nodes[node].worldState, WORLD_STATE_ADD);
}

// Get text message id for each node
int32 BattleGroundAV::GetNodeMessageId(AVNodeIds node) const
{
    switch (node)
    {
        case BG_AV_NODES_FIRSTAID_STATION:  return LANG_BG_AV_NODE_GRAVE_STORM_AID;
        case BG_AV_NODES_DUNBALDAR_SOUTH:   return LANG_BG_AV_NODE_TOWER_DUN_S;
        case BG_AV_NODES_DUNBALDAR_NORTH:   return LANG_BG_AV_NODE_TOWER_DUN_N;
        case BG_AV_NODES_STORMPIKE_GRAVE:   return LANG_BG_AV_NODE_GRAVE_STORMPIKE;
        case BG_AV_NODES_ICEWING_BUNKER:    return LANG_BG_AV_NODE_TOWER_ICEWING;
        case BG_AV_NODES_STONEHEART_GRAVE:  return LANG_BG_AV_NODE_GRAVE_STONE;
        case BG_AV_NODES_STONEHEART_BUNKER: return LANG_BG_AV_NODE_TOWER_STONE;
        case BG_AV_NODES_SNOWFALL_GRAVE:    return LANG_BG_AV_NODE_GRAVE_SNOW;
        case BG_AV_NODES_ICEBLOOD_TOWER:    return LANG_BG_AV_NODE_TOWER_ICE;
        case BG_AV_NODES_ICEBLOOD_GRAVE:    return LANG_BG_AV_NODE_GRAVE_ICE;
        case BG_AV_NODES_TOWER_POINT:       return LANG_BG_AV_NODE_TOWER_POINT;
        case BG_AV_NODES_FROSTWOLF_GRAVE:   return LANG_BG_AV_NODE_GRAVE_FROST;
        case BG_AV_NODES_FROSTWOLF_ETOWER:  return LANG_BG_AV_NODE_TOWER_FROST_E;
        case BG_AV_NODES_FROSTWOLF_WTOWER:  return LANG_BG_AV_NODE_TOWER_FROST_W;
        case BG_AV_NODES_FROSTWOLF_HUT:     return LANG_BG_AV_NODE_GRAVE_FROST_HUT;
    }

    return 0;
}

void BattleGroundAV::AssaultNode(AVNodeIds node, PvpTeamIndex teamIdx)
{
    MANGOS_ASSERT(m_nodes[node].totalOwner != teamIdx);
    MANGOS_ASSERT(m_nodes[node].owner != teamIdx);
    // only assault an assaulted node if no totalowner exists:
    MANGOS_ASSERT(m_nodes[node].state != POINT_ASSAULTED || m_nodes[node].totalOwner == TEAM_INDEX_NEUTRAL);

    // the timer gets another time, if the previous owner was Neutral (keep Snowfall first cap >= m_cfgCapTimeMs)
    uint32 const firstCapTime = std::max<uint32>(m_cfgCapTimeMs, BG_AV_SNOWFALL_FIRSTCAP);
    m_nodes[node].timer      = (m_nodes[node].prevOwner != TEAM_INDEX_NEUTRAL) ? m_cfgCapTimeMs : firstCapTime;
    m_nodes[node].prevOwner  = m_nodes[node].owner;
    m_nodes[node].owner      = teamIdx;
    m_nodes[node].prevState  = m_nodes[node].state;
    m_nodes[node].state      = POINT_ASSAULTED;
}

void BattleGroundAV::DestroyNode(AVNodeIds node)
{
    MANGOS_ASSERT(m_nodes[node].state == POINT_ASSAULTED);

    m_nodes[node].totalOwner = m_nodes[node].owner;
    m_nodes[node].prevOwner  = m_nodes[node].owner;
    m_nodes[node].prevState  = m_nodes[node].state;
    m_nodes[node].state      = POINT_CONTROLLED;
    m_nodes[node].timer      = 0;
}

// Initialize each battleground node
void BattleGroundAV::InitializeNode(AVNodeIds node)
{
    m_nodes[node].totalOwner = avNodeDefaults[node].initialOwner;
    m_nodes[node].owner      = avNodeDefaults[node].initialOwner;
    m_nodes[node].prevOwner  = avNodeDefaults[node].initialOwner;
    m_nodes[node].state      = POINT_CONTROLLED;
    m_nodes[node].prevState  = m_nodes[node].state;
    m_nodes[node].state      = POINT_CONTROLLED;
    m_nodes[node].timer      = 0;
    m_nodes[node].graveyardId = avNodeDefaults[node].graveyardId;
    m_nodes[node].worldState = avNodeDefaults[node].defaultWorldState;
    GetBgMap()->GetVariableManager().SetVariable(m_nodes[node].worldState, WORLD_STATE_ADD);
    m_activeEvents[node] = avNodeDefaults[node].initialOwner * BG_AV_MAX_STATES + m_nodes[node].state;

    if (avNodeDefaults[node].graveyardId)                                      // grave-creatures are special cause of a quest
    {
        m_activeEvents[node + BG_AV_MAX_NODES] = static_cast<uint8>(avNodeDefaults[node].initialOwner) * static_cast<uint8>(BG_AV_MAX_GRAVETYPES);

        // initialize graveyards
        Team team = TEAM_INVALID;
        if (avNodeDefaults[node].initialOwner != TEAM_INDEX_NEUTRAL)
            team = GetTeamIdByTeamIndex(avNodeDefaults[node].initialOwner);

        // initalize graveyard
        GetBgMap()->GetGraveyardManager().SetGraveYardLinkTeam(avNodeDefaults[node].graveyardId, BG_AV_ZONE_MAIN, team);
    }
}

void BattleGroundAV::DefendNode(AVNodeIds node, PvpTeamIndex teamIdx)
{
    MANGOS_ASSERT(m_nodes[node].totalOwner == teamIdx);
    MANGOS_ASSERT(m_nodes[node].owner != teamIdx);
    MANGOS_ASSERT(m_nodes[node].state != POINT_CONTROLLED);

    m_nodes[node].prevOwner  = m_nodes[node].owner;
    m_nodes[node].owner      = teamIdx;
    m_nodes[node].prevState  = m_nodes[node].state;
    m_nodes[node].state      = POINT_CONTROLLED;
    m_nodes[node].timer      = 0;
}

void BattleGroundAV::Reset()
{
    BattleGround::Reset();

    // Snapshot resolved AV config into per-instance fields so .reload config applies cleanly to the next match
    auto resolveTriState = [](int32 val, bool defaultVal) -> bool { return val < 0 ? defaultVal : (val != 0); };

    m_cfgClassicMode               = sWorld.getConfig(CONFIG_UINT32_BG_AV_CLASSIC_MODE);
    m_cfgReinforcements            = resolveTriState(sWorld.getConfig(CONFIG_INT32_BG_AV_ENABLE_REINFORCEMENTS), m_cfgClassicMode < 2);
    uint32 const capSec            = sWorld.getConfig(CONFIG_UINT32_BG_AV_CAPTURE_TIMER_SECONDS);
    m_cfgCapTimeMs                 = capSec > 0 ? capSec * IN_MILLISECONDS : (m_cfgClassicMode >= 2 ? 5 * MINUTE * IN_MILLISECONDS : uint32(BG_AV_CAPTIME));
    m_cfgWarMachine                = resolveTriState(sWorld.getConfig(CONFIG_INT32_BG_AV_ENABLE_WAR_MACHINE), m_cfgClassicMode >= 1);
    m_cfgKorrak                    = resolveTriState(sWorld.getConfig(CONFIG_INT32_BG_AV_ENABLE_KORRAK), m_cfgClassicMode >= 2);
    m_cfgLandmines                 = resolveTriState(sWorld.getConfig(CONFIG_INT32_BG_AV_ENABLE_LANDMINES), m_cfgClassicMode >= 2);
    m_cfgShredders                 = resolveTriState(sWorld.getConfig(CONFIG_INT32_BG_AV_ENABLE_SHREDDERS), m_cfgClassicMode >= 2);
    m_cfgSyndicate                 = resolveTriState(sWorld.getConfig(CONFIG_INT32_BG_AV_ENABLE_SYNDICATE), m_cfgClassicMode >= 2);
    m_cfgRacialTrophies            = resolveTriState(sWorld.getConfig(CONFIG_INT32_BG_AV_ENABLE_RACIAL_TROPHIES), m_cfgClassicMode >= 2);
    float const npcMult            = sWorld.getConfig(CONFIG_FLOAT_BG_AV_NPC_STRENGTH_MULT);
    m_cfgNpcStrengthMult           = npcMult > 0.0f ? npcMult : (m_cfgClassicMode >= 2 ? 1.35f : 1.0f);
    m_cfgQuotaScale                = sWorld.getConfig(CONFIG_UINT32_BG_AV_QUOTA_SCALE_PERCENT);
    if (m_cfgQuotaScale == 0)
        m_cfgQuotaScale = 100;
    m_cfgSwellOfSoulsMode          = sWorld.getConfig(CONFIG_UINT32_BG_AV_SWELL_OF_SOULS_MODE);
    m_cfgMinMatchTimeBeforeRushSec = sWorld.getConfig(CONFIG_UINT32_BG_AV_MIN_MATCH_TIME_BEFORE_RUSH_SEC);

    m_captainBuffTimer = 0;
    m_elemPosSyncTimer = BG_AV_ELEM_POS_SYNC_INTERVAL;
    m_spellFocusSpawned = false;
    m_korrakGuid.Clear();
    m_korrakDbGuid = 0;
    m_korrakPos[0] = s_korrakDefaultPos.x;
    m_korrakPos[1] = s_korrakDefaultPos.y;
    m_korrakPos[2] = s_korrakDefaultPos.z;
    m_snowfallEverCaptured = false;
    m_zinfizzlexPos[0] = s_zinfizzlexDefaultPos.x;
    m_zinfizzlexPos[1] = s_zinfizzlexDefaultPos.y;
    m_zinfizzlexPos[2] = s_zinfizzlexDefaultPos.z;
    m_phase4SyncTimer = BG_AV_PHASE4_SYNC_INTERVAL;
    m_matchElapsedMs = 0;
    m_bossRoomCheckTimer = BG_AV_BOSS_ROOM_CHECK_INTERVAL;

    // set the reputation and honor variables:
    bool isBgWeekend = BattleGroundMgr::IsBgWeekend(GetTypeId());

    m_honorMapComplete    = (isBgWeekend) ? BG_AV_KILL_MAP_COMPLETE_HOLIDAY : BG_AV_KILL_MAP_COMPLETE;
    m_repTowerDestruction = (isBgWeekend) ? BG_AV_REP_TOWER_HOLIDAY         : BG_AV_REP_TOWER;
    m_repCaptain          = (isBgWeekend) ? BG_AV_REP_CAPTAIN_HOLIDAY       : BG_AV_REP_CAPTAIN;
    m_repBoss             = (isBgWeekend) ? BG_AV_REP_BOSS_HOLIDAY          : BG_AV_REP_BOSS;
    m_repOwnedGrave       = (isBgWeekend) ? BG_AV_REP_OWNED_GRAVE_HOLIDAY   : BG_AV_REP_OWNED_GRAVE;
    m_repSurviveCaptain   = (isBgWeekend) ? BG_AV_REP_SURVIVING_CAPTAIN_HOLIDAY : BG_AV_REP_SURVIVING_CAPTAIN;
    m_repSurviveTower     = (isBgWeekend) ? BG_AV_REP_SURVIVING_TOWER_HOLIDAY : BG_AV_REP_SURVIVING_TOWER;
    m_repOwnedMine        = (isBgWeekend) ? BG_AV_REP_OWNED_MINE_HOLIDAY    : BG_AV_REP_OWNED_MINE;

    // vanilla
    for (uint32 i = 0; i < BG_AV_MAX_MINES; ++i)
        for (uint32 k = 0; k < BG_AV_TEAMS_COUNT; ++k)
            GetBgMap()->GetVariableManager().SetVariableData(avMineWorldStates[i][k], true, 0, 0);

    for (auto& data : avNodeWorldStates)
    {
        GetBgMap()->GetVariableManager().SetVariableData(data.worldStateAlly, true, 0, 0);
        GetBgMap()->GetVariableManager().SetVariableData(data.worldStateHorde, true, 0, 0);
        GetBgMap()->GetVariableManager().SetVariableData(data.worldStateAllyGrey, true, 0, 0);
        GetBgMap()->GetVariableManager().SetVariableData(data.worldStateHordeGrey, true, 0, 0);
    }

    // tbc
    GetBgMap()->GetVariableManager().SetVariableData(BG_AV_STATE_SCORE_A, true, 0, 0);
    GetBgMap()->GetVariableManager().SetVariableData(BG_AV_STATE_SCORE_H, true, 0, 0);
    GetBgMap()->GetVariableManager().SetVariableData(BG_AV_STATE_SCORE_SHOW_H, true, 0, 0);
    GetBgMap()->GetVariableManager().SetVariableData(BG_AV_STATE_SCORE_SHOW_A, true, 0, 0);

    GetBgMap()->GetVariableManager().SetVariable(BG_AV_STATE_SCORE_A, BG_AV_SCORE_INITIAL_POINTS);
    GetBgMap()->GetVariableManager().SetVariable(BG_AV_STATE_SCORE_H, BG_AV_SCORE_INITIAL_POINTS);

    // initialize team variables
    for (uint8 i = 0; i < PVP_TEAM_COUNT; ++i)
    {
        for (uint8 j = 0; j < 9; ++j)                       // 9 quests getting tracked
            m_teamQuestStatus[i][j] = 0;

        m_wasInformedNearLose[i] = false;

        m_enemyTowersDestroyed[i] = 0;
        m_homeTowersControlled[i] = BG_AV_MAX_TOWERS_PER_TEAM;
        m_activeEvents[BG_AV_NODE_CAPTAIN_DEAD_A + i] = BG_EVENT_NONE;

        m_captainAlive[i] = true;
        m_generalAlive[i] = true;
        m_armorScrapTier[i] = 0;
        m_elemQuotaReached[i] = false;
        m_groundAssaultQuotaReached[i] = false;
        m_cavalryQuotaReached[i] = false;
        m_elemState[i] = ELEM_COLLECTING;
        m_elemSummonerGuid[i].Clear();
        m_elemSummonerDbGuid[i] = 0;
        for (uint8 a = 0; a < BG_AV_MAX_ELEM_ACOLYTES; ++a)
        {
            m_elemAcolyteGuids[i][a].Clear();
            m_elemAcolyteDbGuids[i][a] = 0;
        }
        m_elemAltarGuid[i].Clear();
        m_elemBossGuid[i].Clear();
        m_elemAutoStartTimer[i] = 0;
        m_elemEscortTimeoutTimer[i] = 0;
        m_elemRitualTimer[i] = 0;
        m_elemResetTimer[i] = 0;
        m_elemStagingTimer[i] = 0;
        m_elemSummonerPos[i][0] = s_elemHomePos[i].x;
        m_elemSummonerPos[i][1] = s_elemHomePos[i].y;
        m_elemSummonerPos[i][2] = s_elemHomePos[i].z;
        m_elemBossPos[i][0] = s_elemRitualPos[i].x;
        m_elemBossPos[i][1] = s_elemRitualPos[i].y;
        m_elemBossPos[i][2] = s_elemRitualPos[i].z;
        m_cavalryState[i] = CAV_COLLECTING;
        m_cavalryAutoStartTimer[i] = 0;
        m_cavalryWaveTimer[i] = 0;
        m_cavalryCooldownTimer[i] = 0;
        m_stabledMountCount[i] = 0;
        for (uint8 s = 0; s < BG_AV_MAX_STABLED_VISUALS; ++s)
            m_stabledMountGuids[i][s].Clear();
        for (uint8 c = 0; c < BG_AV_MAX_CAVALRY_UNITS; ++c)
            m_cavalryUnitGuids[i][c].Clear();
        m_cavalryPos[i][0] = s_cavalryLaunchPos[i].x;
        m_cavalryPos[i][1] = s_cavalryLaunchPos[i].y;
        m_cavalryPos[i][2] = s_cavalryLaunchPos[i].z;

        m_groundAssaultState[i] = GA_COLLECTING;
        m_gaAutoStartTimer[i] = 0;
        m_gaWaveTimer[i] = 0;
        m_gaCooldownTimer[i] = 0;
        for (uint8 g = 0; g < BG_AV_MAX_GROUND_ASSAULT_UNITS; ++g)
            m_gaUnitGuids[i][g].Clear();
        m_groundAssaultPos[i][0] = s_gaLaunchPos[i].x;
        m_groundAssaultPos[i][1] = s_gaLaunchPos[i].y;
        m_groundAssaultPos[i][2] = s_gaLaunchPos[i].z;

        for (uint8 w = 0; w < BG_AV_MAX_WING_COMMANDERS; ++w)
        {
            m_fleetQuotaReached[i][w] = false;
            m_wingCmdrState[i][w] = WC_CAPTIVE;
            m_wingCmdrGuid[i][w].Clear();
            m_wingCmdrDbGuid[i][w] = 0;
            m_activeBeaconGuid[i][w].Clear();
            m_aerialUnitGuid[i][w].Clear();
            m_beaconFocusGuid[i][w].Clear();
            m_wingCmdrEscortTimer[i][w] = 0;
            m_wingCmdrRespawnTimer[i][w] = 0;
            m_wingCmdrRespawnAtHome[i][w] = false;
            m_wingCmdrBeaconTimer[i][w] = 0;
            m_wingCmdrPos[i][w][0] = s_wcPrisonPos[i][w].x;
            m_wingCmdrPos[i][w][1] = s_wcPrisonPos[i][w].y;
            m_wingCmdrPos[i][w][2] = s_wcPrisonPos[i][w].z;
            m_activeBeaconPos[i][w][0] = s_beaconFocusPos[i][w].x;
            m_activeBeaconPos[i][w][1] = s_beaconFocusPos[i][w].y;
            m_activeBeaconPos[i][w][2] = s_beaconFocusPos[i][w].z;
        }

        m_landmineCount[i] = 0;
        for (uint8 m = 0; m < BG_AV_MAX_LANDMINES_PER_TEAM; ++m)
        {
            m_landmineGuids[i][m].Clear();
            m_landminePos[i][m][0] = 0.0f;
            m_landminePos[i][m][1] = 0.0f;
            m_landminePos[i][m][2] = 0.0f;
        }
        m_shredderState[i] = m_cfgShredders ? SHREDDER_READY : SHREDDER_DISABLED;
        m_shredderGuid[i].Clear();
        m_shredderTimer[i] = 0;
        m_shredderPos[i][0] = s_zinfizzlexDefaultPos.x;
        m_shredderPos[i][1] = s_zinfizzlexDefaultPos.y;
        m_shredderPos[i][2] = s_zinfizzlexDefaultPos.z;
        m_rysonEyeGuid[i].Clear();
        m_rysonEyeDurationTimer[i] = 0;
        m_rysonEyeCooldownTimer[i] = 0;
        m_tacticalNudgeType[i] = NUDGE_NONE;
        m_tacticalNudgeTimerMs[i] = 0;
        m_tacticalNudgeRequester[i].Clear();
        m_tacticalNudgeLastSetTime[i] = 0;
    }

    // initialize mine variables and active events
    for (uint8 i = 0; i < BG_AV_MAX_MINES; ++i)
    {
        m_mineOwner[i] = TEAM_INDEX_NEUTRAL;
        GetBgMap()->GetVariableManager().SetVariable(avMineWorldStates[i][TEAM_INDEX_NEUTRAL], WORLD_STATE_ADD);
        m_mineTimer[i] = BG_AV_MINE_TICK_TIMER;

        m_activeEvents[BG_AV_MINE_BOSSES + i] = TEAM_INDEX_NEUTRAL;
        m_activeEvents[BG_AV_MINE_EVENT + i] = TEAM_INDEX_NEUTRAL;
    }

    m_activeEvents[BG_AV_CAPTAIN_A] = 0;
    m_activeEvents[BG_AV_CAPTAIN_H] = 0;
    m_activeEvents[BG_AV_HERALD] = 0;
    m_activeEvents[BG_AV_BOSS_A] = 0;
    m_activeEvents[BG_AV_BOSS_H] = 0;

    for (uint8 i = BG_AV_NODES_DUNBALDAR_SOUTH; i < BG_AV_MAX_NODES; ++i)  // towers
        m_activeEvents[BG_AV_MARSHAL_A_SOUTH + i - BG_AV_NODES_DUNBALDAR_SOUTH] = 0;

    // Phase 4 Patch 1.5 config-gated battleground_events buckets (explicitly initialized before DB load)
    m_activeEvents[BG_AV_EVENT_KORRAK]        = m_cfgKorrak ? 0 : BG_EVENT_NONE;
    m_activeEvents[BG_AV_EVENT_LANDMINES]     = m_cfgLandmines ? 0 : BG_EVENT_NONE;
    m_activeEvents[BG_AV_EVENT_SHREDDERS]     = m_cfgShredders ? 0 : BG_EVENT_NONE;
    m_activeEvents[BG_AV_EVENT_SYNDICATE]     = m_cfgSyndicate ? 0 : BG_EVENT_NONE;
    m_activeEvents[BG_AV_EVENT_DENSE_PATROLS] = (m_cfgClassicMode >= 2) ? 0 : BG_EVENT_NONE;

    // initialize all nodes
    for (uint8 i = 0; i < BG_AV_MAX_NODES; ++i)
        InitializeNode(AVNodeIds(i));

    // setup graveyards
    GetBgMap()->GetGraveyardManager().SetGraveYardLinkTeam(BG_AV_GRAVE_MAIN_ALLIANCE, BG_AV_ZONE_MAIN, ALLIANCE);
    GetBgMap()->GetGraveyardManager().SetGraveYardLinkTeam(BG_AV_GRAVE_MAIN_HORDE, BG_AV_ZONE_MAIN, HORDE);

    m_mineYellTimer = BG_AV_MINE_YELL;

    sLog.outBasic("BattleGroundAV::Reset: ClassicMode=%u Reinforcements=%u CapTime=%us WarMachine=%u Korrak=%u Landmines=%u Shredders=%u Syndicate=%u Trophies=%u NpcMult=%.2f QuotaScale=%u%% SwellMode=%u",
        m_cfgClassicMode, uint32(m_cfgReinforcements), m_cfgCapTimeMs / IN_MILLISECONDS,
        uint32(m_cfgWarMachine), uint32(m_cfgKorrak), uint32(m_cfgLandmines), uint32(m_cfgShredders),
        uint32(m_cfgSyndicate), uint32(m_cfgRacialTrophies), m_cfgNpcStrengthMult, m_cfgQuotaScale, m_cfgSwellOfSoulsMode);
}

// Handle battleground yells
void BattleGroundAV::DoSendYellToTeam(PvpTeamIndex teamIdx, int32 textId, uint8 nodeId, bool useNode /*= true*/, int32 mineLangId /*= 0*/)
{
    // Get the specific herald for each team
    Creature* pHerald = GetSingleCreatureFromStorage(teamIdx == TEAM_INDEX_ALLIANCE ? BG_AV_NPC_STORMPIKE_HERALD : BG_AV_NPC_FROSTWOLF_HERALD);
    if (!pHerald)
        return;

    // different types of yells, depending on parameters
    if (useNode)
    {
        if (mineLangId)
            SendYell2ToAll(textId, LANG_UNIVERSAL, pHerald, (teamIdx == TEAM_INDEX_ALLIANCE) ? LANG_BG_ALLY : LANG_BG_HORDE, mineLangId);
        else
            SendYell2ToAll(textId, LANG_UNIVERSAL, pHerald, GetNodeMessageId(AVNodeIds(nodeId)), (teamIdx == TEAM_INDEX_ALLIANCE) ? LANG_BG_ALLY : LANG_BG_HORDE);
    }
    else
        SendYellToAll(textId, LANG_UNIVERSAL, pHerald);
}

Team BattleGroundAV::GetPrematureWinner()
{
    int32 hordeScore = GetBgMap()->GetVariableManager().GetVariable(BG_AV_STATE_SCORE_H);
    int32 allianceScore = GetBgMap()->GetVariableManager().GetVariable(BG_AV_STATE_SCORE_A);

    if (hordeScore > allianceScore)
        return HORDE;
    if (allianceScore > hordeScore)
        return ALLIANCE;

    // If the values are equal, fall back to number of players on each team
    return BattleGround::GetPrematureWinner();
}

bool BattleGroundAV::IsConditionFulfilled(Player const* source, uint32 conditionId, WorldObject const* /*conditionSource*/, uint32 /*conditionSourceType*/)
{
    if (!source)
        return false;

    PvpTeamIndex teamIdx = GetTeamIndexByTeamId(source->GetTeam());
    if (teamIdx >= PVP_TEAM_COUNT)
        return false;

    switch (conditionId)
    {
        case AV_COND_IRONDEEP_MINE_OWNER:
            return CanPlayerDoMineQuest(BG_AV_GO_IRONDEEP_SUPPLIES, source->GetTeam());
        case AV_COND_COLDTOOTH_MINE_OWNER:
            return CanPlayerDoMineQuest(BG_AV_GO_COLDTOOTH_SUPPLIES, source->GetTeam());
        case AV_COND_WC0_AT_BASE_COLLECT:
            return !m_cfgWarMachine || (m_wingCmdrState[teamIdx][0] == WC_AT_BASE && m_teamQuestStatus[teamIdx][1] < ScaledQuota(120));
        case AV_COND_WC1_AT_BASE_COLLECT:
            return !m_cfgWarMachine || (m_wingCmdrState[teamIdx][1] == WC_AT_BASE && m_teamQuestStatus[teamIdx][2] < ScaledQuota(60));
        case AV_COND_WC2_AT_BASE_COLLECT:
            return !m_cfgWarMachine || (m_wingCmdrState[teamIdx][2] == WC_AT_BASE && m_teamQuestStatus[teamIdx][3] < ScaledQuota(30));
        case AV_COND_WC0_BEACON_READY:
            return m_wingCmdrState[teamIdx][0] == WC_AIRSTRIKE_READY;
        case AV_COND_WC1_BEACON_READY:
            return m_wingCmdrState[teamIdx][1] == WC_AIRSTRIKE_READY;
        case AV_COND_WC2_BEACON_READY:
            return m_wingCmdrState[teamIdx][2] == WC_AIRSTRIKE_READY;
        case AV_COND_ELEM_COLLECTING:
            return m_elemState[teamIdx] == ELEM_COLLECTING;
        case AV_COND_CAVALRY_READY:
            return m_cavalryState[teamIdx] == CAV_READY;
        case AV_COND_GROUND_ASSAULT_READY:
            return m_groundAssaultState[teamIdx] == GA_READY;
        case AV_COND_RACIAL_TROPHIES_ENABLED:
            return m_cfgRacialTrophies;
        default:
            return false;
    }
}

bool BattleGroundAV::IsEpicAvMode() const
{
    return m_cfgClassicMode >= 1 || m_cfgWarMachine;
}

uint32 BattleGroundAV::GetTeamQuestProgress(PvpTeamIndex team, uint8 slot) const
{
    if (team >= PVP_TEAM_COUNT || slot >= 9)
        return 0;
    return m_teamQuestStatus[team][slot];
}

uint32 BattleGroundAV::GetTeamQuestQuota(uint8 slot) const
{
    static uint32 const baseQuotas[9] = { 1500, 120, 60, 30, 200, 28, 7, 25, 25 };
    if (slot >= 9)
        return 0;
    return ScaledQuota(baseQuotas[slot]);
}

uint8 BattleGroundAV::GetArmorScrapTier(PvpTeamIndex team) const
{
    if (team >= PVP_TEAM_COUNT)
        return 0;
    return m_armorScrapTier[team];
}

AVElementalState BattleGroundAV::GetElementalState(PvpTeamIndex team) const
{
    if (team >= PVP_TEAM_COUNT)
        return ELEM_COLLECTING;
    return m_elemState[team];
}

ObjectGuid BattleGroundAV::GetElementalSummonerGuid(PvpTeamIndex team) const
{
    if (team >= PVP_TEAM_COUNT)
        return ObjectGuid();
    return m_elemSummonerGuid[team];
}

ObjectGuid BattleGroundAV::GetElementalAltarGuid(PvpTeamIndex team) const
{
    if (team >= PVP_TEAM_COUNT)
        return ObjectGuid();
    return m_elemAltarGuid[team];
}

ObjectGuid BattleGroundAV::GetElementalBossGuid(PvpTeamIndex team) const
{
    if (team >= PVP_TEAM_COUNT)
        return ObjectGuid();
    return m_elemBossGuid[team];
}

void BattleGroundAV::GetElementalRitualPos(PvpTeamIndex team, float& x, float& y, float& z) const
{
    if (team >= PVP_TEAM_COUNT)
    {
        x = y = z = 0.0f;
        return;
    }
    x = s_elemRitualPos[team].x;
    y = s_elemRitualPos[team].y;
    z = s_elemRitualPos[team].z;
}

void BattleGroundAV::GetElementalSummonerPos(PvpTeamIndex team, float& x, float& y, float& z) const
{
    if (team >= PVP_TEAM_COUNT)
    {
        x = y = z = 0.0f;
        return;
    }
    x = m_elemSummonerPos[team][0];
    y = m_elemSummonerPos[team][1];
    z = m_elemSummonerPos[team][2];
}

void BattleGroundAV::GetElementalBossPos(PvpTeamIndex team, float& x, float& y, float& z) const
{
    if (team >= PVP_TEAM_COUNT)
    {
        x = y = z = 0.0f;
        return;
    }
    x = m_elemBossPos[team][0];
    y = m_elemBossPos[team][1];
    z = m_elemBossPos[team][2];
}

void BattleGroundAV::DespawnElementalAltar(PvpTeamIndex team)
{
    if (team >= PVP_TEAM_COUNT || m_elemAltarGuid[team].IsEmpty())
        return;

    if (Map* map = GetBgMap())
    {
        if (GameObject* altar = map->GetGameObject(m_elemAltarGuid[team]))
        {
            altar->SetActiveObjectState(false);
            altar->SetRespawnTime(0);
            altar->SetLootState(GO_JUST_DEACTIVATED);
        }
    }
    m_elemAltarGuid[team].Clear();
}

void BattleGroundAV::ResetElementalTeamToHome(PvpTeamIndex team, bool respawnDead)
{
    if (team >= PVP_TEAM_COUNT)
        return;

    Map* map = GetBgMap();
    if (!map)
        return;

    AvElemPos const& home = s_elemHomePos[team];
    map->LoadGrid(home.x, home.y);

    uint32 const leaderEntry = (team == TEAM_INDEX_ALLIANCE) ? BG_AV_NPC_ARCH_DRUID_RENFERAL : BG_AV_NPC_PRIMALIST_THURLOGA;
    Creature* leader = map->GetCreature(m_elemSummonerGuid[team]);
    if (!leader)
        leader = GetSingleCreatureFromStorage(leaderEntry, true);

    if (!leader && respawnDead && m_elemSummonerDbGuid[team])
    {
        ChangeBgCreatureSpawnState(m_elemSummonerDbGuid[team], RESPAWN_IMMEDIATELY);
        leader = map->GetCreature(m_elemSummonerGuid[team]);
        if (!leader)
            leader = GetSingleCreatureFromStorage(leaderEntry, true);
    }

    if (leader)
    {
        if (!leader->IsAlive() && respawnDead)
            leader->Respawn();

        if (leader->IsAlive())
        {
            leader->CombatStopWithPets(true);
            leader->getThreatManager().clearReferences();
            leader->RemoveAllAurasOnEvade();
            leader->InterruptSpell(CURRENT_CHANNELED_SPELL);
            leader->SetActiveObjectState(false);
            leader->NearTeleportTo(home.x, home.y, home.z, home.o);
            leader->GetMotionMaster()->Clear(false, true);
            leader->GetMotionMaster()->MoveIdle();
            if (leader->AI())
                leader->AI()->SendAIEvent(AI_EVENT_CUSTOM_B, leader, leader);
        }
    }

    for (uint8 a = 0; a < BG_AV_MAX_ELEM_ACOLYTES; ++a)
    {
        Creature* acolyte = map->GetCreature(m_elemAcolyteGuids[team][a]);
        if (!acolyte && respawnDead && m_elemAcolyteDbGuids[team][a])
        {
            ChangeBgCreatureSpawnState(m_elemAcolyteDbGuids[team][a], RESPAWN_IMMEDIATELY);
            acolyte = map->GetCreature(m_elemAcolyteGuids[team][a]);
        }

        if (acolyte)
        {
            if (!acolyte->IsAlive() && respawnDead)
                acolyte->Respawn();

            if (acolyte->IsAlive())
            {
                AvElemPos const& acHome = s_elemAcolyteHomePos[team][a];
                acolyte->CombatStopWithPets(true);
                acolyte->getThreatManager().clearReferences();
                acolyte->RemoveAllAurasOnEvade();
                acolyte->SetActiveObjectState(false);
                acolyte->NearTeleportTo(acHome.x, acHome.y, acHome.z, acHome.o);
                acolyte->GetMotionMaster()->Clear(false, true);
                acolyte->GetMotionMaster()->MoveIdle();
            }
        }
    }

    m_elemSummonerPos[team][0] = home.x;
    m_elemSummonerPos[team][1] = home.y;
    m_elemSummonerPos[team][2] = home.z;
}

bool BattleGroundAV::StartElementalEscort(PvpTeamIndex team)
{
    if (team >= PVP_TEAM_COUNT || !m_cfgWarMachine || m_elemState[team] != ELEM_ESCORT_READY)
        return false;

    Map* map = GetBgMap();
    if (!map)
        return false;

    AvElemPos const& home = s_elemHomePos[team];
    map->LoadGrid(home.x, home.y);

    uint32 const leaderEntry = (team == TEAM_INDEX_ALLIANCE) ? BG_AV_NPC_ARCH_DRUID_RENFERAL : BG_AV_NPC_PRIMALIST_THURLOGA;
    uint32 const acolyteEntry = (team == TEAM_INDEX_ALLIANCE) ? BG_AV_NPC_DRUID_OF_THE_GROVE : BG_AV_NPC_FROSTWOLF_SHAMAN;
    char const* teamName = (team == TEAM_INDEX_ALLIANCE) ? "Alliance" : "Horde";

    Creature* leader = map->GetCreature(m_elemSummonerGuid[team]);
    if (!leader)
        leader = GetSingleCreatureFromStorage(leaderEntry, true);

    if (!leader && m_elemSummonerDbGuid[team])
    {
        ChangeBgCreatureSpawnState(m_elemSummonerDbGuid[team], RESPAWN_IMMEDIATELY);
        leader = map->GetCreature(m_elemSummonerGuid[team]);
        if (!leader)
            leader = GetSingleCreatureFromStorage(leaderEntry, true);
    }

    if (!leader)
    {
        sLog.outError("[EpicAV] %s StartElementalEscort: summoner %u not found on Map 30.", teamName, leaderEntry);
        return false;
    }

    if (!leader->IsAlive())
        leader->Respawn();

    m_elemSummonerGuid[team] = leader->GetObjectGuid();
    leader->SetActiveObjectState(true);
    leader->SetWalk(false);

    // Gather up to 3 nearby acolytes (or previously tracked acolytes) into formation follow
    CreatureList acolytes;
    GetCreatureListWithEntryInGrid(acolytes, leader, acolyteEntry, 45.0f);

    static float const followAngles[BG_AV_MAX_ELEM_ACOLYTES] = { M_PI_F * 0.75f, M_PI_F, M_PI_F * 1.25f };
    uint8 acCount = 0;

    for (Creature* acolyte : acolytes)
    {
        if (!acolyte || acCount >= BG_AV_MAX_ELEM_ACOLYTES)
            break;

        if (!acolyte->IsAlive())
            acolyte->Respawn();

        m_elemAcolyteGuids[team][acCount] = acolyte->GetObjectGuid();
        if (acolyte->GetDbGuid())
            m_elemAcolyteDbGuids[team][acCount] = acolyte->GetDbGuid();

        acolyte->SetActiveObjectState(true);
        acolyte->SetWalk(false);
        acolyte->GetMotionMaster()->Clear(false, true);
        acolyte->GetMotionMaster()->MoveFollow(leader, 3.0f, followAngles[acCount], true);
        ++acCount;
    }

    m_elemState[team] = ELEM_ESCORTING;
    m_elemAutoStartTimer[team] = 0;
    m_elemEscortTimeoutTimer[team] = BG_AV_ELEM_ESCORT_MAX_TIME;
    m_elemSummonerPos[team][0] = leader->GetPositionX();
    m_elemSummonerPos[team][1] = leader->GetPositionY();
    m_elemSummonerPos[team][2] = leader->GetPositionZ();

    if (leader->AI())
        leader->AI()->SendAIEvent(AI_EVENT_CUSTOM_A, leader, leader);

    sLog.outBasic("[EpicAV] %s Elemental state: ELEM_ESCORT_READY -> ELEM_ESCORTING (leader=%s, acolytes=%u).",
        teamName, leader->GetGuidStr().c_str(), uint32(acCount));
    return true;
}

void BattleGroundAV::OnElementalSummonerArrived(PvpTeamIndex team)
{
    if (team >= PVP_TEAM_COUNT || m_elemState[team] != ELEM_ESCORTING)
        return;

    Map* map = GetBgMap();
    if (!map)
        return;

    char const* teamName = (team == TEAM_INDEX_ALLIANCE) ? "Alliance" : "Horde";
    Creature* leader = map->GetCreature(m_elemSummonerGuid[team]);
    if (!leader || !leader->IsAlive())
    {
        OnElementalSummonerDied(team);
        return;
    }

    DespawnElementalAltar(team);

    AvElemPos const& circle = s_elemRitualPos[team];
    float const rx = circle.x;
    float const ry = circle.y;
    float const rz = ResolveAvGroundZ(map, rx, ry, circle.z);
    uint32 const goEntry = (team == TEAM_INDEX_ALLIANCE) ? BG_AV_GO_CIRCLE_OF_CALLING : BG_AV_GO_ALTAR_OF_SUMMONING;

    GameObject* altar = new GameObject;
    uint32 const lowGuid = map->GenerateLocalLowGuid(HIGHGUID_GAMEOBJECT, goEntry);
    if (!altar->Create(0, lowGuid, goEntry, map, rx, ry, rz, circle.o))
    {
        delete altar;
        sLog.outError("[EpicAV] %s OnElementalSummonerArrived: failed to create ritual GO %u.", teamName, goEntry);
        OnElementalSummonerDied(team);
        return;
    }

    altar->SetRespawnTime(0);
    altar->SetOwnerGuid(leader->GetObjectGuid());
    altar->SetSpawnerGuid(leader->GetObjectGuid());
    altar->SetLootState(GO_READY);
    altar->SetActiveObjectState(true);
    map->Add(altar);
    altar->AIM_Initialize();

    m_elemAltarGuid[team] = altar->GetObjectGuid();
    m_elemState[team] = ELEM_RITUAL_READY;
    m_elemEscortTimeoutTimer[team] = 0;
    m_elemRitualTimer[team] = BG_AV_ELEM_RITUAL_TIMEOUT;
    m_elemSummonerPos[team][0] = rx;
    m_elemSummonerPos[team][1] = ry;
    m_elemSummonerPos[team][2] = rz;

    // Anchor acolytes around the circle perimeter facing the altar
    static float const ringAngles[BG_AV_MAX_ELEM_ACOLYTES] = { 0.0f, 2.094f, 4.189f };
    for (uint8 a = 0; a < BG_AV_MAX_ELEM_ACOLYTES; ++a)
    {
        if (Creature* acolyte = map->GetCreature(m_elemAcolyteGuids[team][a]))
        {
            if (acolyte->IsAlive())
            {
                float const ax = rx + std::cos(ringAngles[a]) * 5.0f;
                float const ay = ry + std::sin(ringAngles[a]) * 5.0f;
                float const az = ResolveAvGroundZ(map, ax, ay, rz);
                acolyte->GetMotionMaster()->Clear(false, true);
                acolyte->GetMotionMaster()->MovePoint(0, ax, ay, az, FORCED_MOVEMENT_RUN, true);
            }
        }
    }

    SendBcdToAll(team == TEAM_INDEX_ALLIANCE ? BCT_RENFERAL_RITUAL_ARRIVE : BCT_THURLOGA_RITUAL_ARRIVE, CHAT_MSG_MONSTER_YELL, leader);
    PlaySoundToAll(team == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);

    sLog.outBasic("[EpicAV] %s Elemental state: ELEM_ESCORTING -> ELEM_RITUAL_READY (altar=%u guid=%s at %.1f, %.1f, %.1f; 15m timeout).",
        teamName, goEntry, altar->GetGuidStr().c_str(), rx, ry, rz);
}

void BattleGroundAV::OnElementalSummonerDied(PvpTeamIndex team)
{
    if (team >= PVP_TEAM_COUNT)
        return;

    if (m_elemState[team] != ELEM_ESCORTING && m_elemState[team] != ELEM_RITUAL_READY)
        return;

    char const* teamName = (team == TEAM_INDEX_ALLIANCE) ? "Alliance" : "Horde";
    AVElementalState const prevState = m_elemState[team];

    DespawnElementalAltar(team);

    // Despawn surviving acolytes cleanly so they respawn with the summoner at home base
    if (Map* map = GetBgMap())
    {
        if (Creature* leader = map->GetCreature(m_elemSummonerGuid[team]))
            leader->SetActiveObjectState(false);

        for (uint8 a = 0; a < BG_AV_MAX_ELEM_ACOLYTES; ++a)
        {
            if (Creature* acolyte = map->GetCreature(m_elemAcolyteGuids[team][a]))
            {
                acolyte->SetActiveObjectState(false);
                if (acolyte->IsAlive())
                    acolyte->ForcedDespawn();
            }
        }
    }

    m_elemState[team] = ELEM_ESCORT_RESET;
    m_elemEscortTimeoutTimer[team] = 0;
    m_elemRitualTimer[team] = 0;
    m_elemResetTimer[team] = BG_AV_ELEM_ESCORT_RESET_TIMER;
    m_elemSummonerPos[team][0] = s_elemHomePos[team].x;
    m_elemSummonerPos[team][1] = s_elemHomePos[team].y;
    m_elemSummonerPos[team][2] = s_elemHomePos[team].z;

    sLog.outBasic("[EpicAV] %s Elemental state: %u -> ELEM_ESCORT_RESET (180s recovery; %u turn-ins preserved).",
        teamName, uint32(prevState), m_teamQuestStatus[team][4]);
}

void BattleGroundAV::OnElementalRitualComplete(PvpTeamIndex team)
{
    if (team >= PVP_TEAM_COUNT || m_elemState[team] != ELEM_RITUAL_READY)
        return;

    Map* map = GetBgMap();
    if (!map)
        return;

    char const* teamName = (team == TEAM_INDEX_ALLIANCE) ? "Alliance" : "Horde";
    char const* bossName = (team == TEAM_INDEX_ALLIANCE) ? "Ivus the Forest Lord" : "Lokholar the Ice Lord";

    DespawnElementalAltar(team);
    m_elemRitualTimer[team] = 0;

    AvElemPos const& circle = s_elemRitualPos[team];
    float const bx = circle.x;
    float const by = circle.y;
    float const bz = ResolveAvGroundZ(map, bx, by, circle.z);
    uint32 const bossEntry = (team == TEAM_INDEX_ALLIANCE) ? BG_AV_NPC_IVUS_FOREST_LORD : BG_AV_NPC_LOKHOLAR_ICE_LORD;

    Creature* leader = map->GetCreature(m_elemSummonerGuid[team]);
    Creature* boss = nullptr;
    if (leader)
    {
        boss = leader->SummonCreature(bossEntry, bx, by, bz, circle.o, TEMPSPAWN_DEAD_DESPAWN, 0, true);
    }
    else
    {
        TempSpawnSettings settings(nullptr, bossEntry, bx, by, bz, circle.o, TEMPSPAWN_DEAD_DESPAWN, 0, true);
        boss = WorldObject::SummonCreature(settings, map);
    }

    if (!boss)
    {
        sLog.outError("[EpicAV] %s OnElementalRitualComplete: failed to summon boss %u!", teamName, bossEntry);
        OnElementalSummonerDied(team);
        return;
    }

    boss->SetActiveObjectState(true);
    m_elemBossGuid[team] = boss->GetObjectGuid();
    m_elemBossPos[team][0] = bx;
    m_elemBossPos[team][1] = by;
    m_elemBossPos[team][2] = bz;

    // Safe visual cast (do NOT cast 21287 which summons a duplicate Lokholar!)
    if (team == TEAM_INDEX_ALLIANCE)
    {
        boss->CastSpell(boss, BG_AV_SPELL_IVUS_TELEPORT_VISUAL, TRIGGERED_OLD_TRIGGERED);
        SendBcdToAll(BCT_IVUS_SPAWN, CHAT_MSG_MONSTER_YELL, boss);
    }
    else
    {
        boss->CastSpell(boss, BG_AV_SPELL_LOKHOLAR_ICE_BLAST, TRIGGERED_OLD_TRIGGERED);
        if (leader && leader->IsAlive())
            SendBcdToAll(BCT_THURLOGA_LOKHOLAR_ARRIVED, CHAT_MSG_MONSTER_YELL, leader);
        SendBcdToAll(BCT_LOKHOLAR_SUMMON_YELL, CHAT_MSG_MONSTER_YELL, boss);
    }

    // Team-wide 1x BHU honor + 50 rep reward
    Team const teamId = GetTeamIdByTeamIndex(team);
    RewardHonorToTeam(GetBonusHonorFromKill(BG_AV_KILL_ELEMENTAL_SUMMON), teamId);
    RewardReputationToTeam(avTeamFactions[team], BG_AV_REP_ELEMENTAL_SUMMON, teamId);
    PlaySoundToAll(team == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);

    // Return Renferal/Thurloga + acolytes cleanly back to home base
    ResetElementalTeamToHome(team, false);

    uint32 const stagingMs = std::max<uint32>(120000u, (uint32(BG_AV_ELEM_STAGING_BASE_TIME) * m_cfgQuotaScale) / 100u);
    m_elemState[team] = ELEM_SUMMONED_STAGING;
    m_elemStagingTimer[team] = stagingMs;

    sLog.outBasic("[EpicAV] %s Elemental state: ELEM_RITUAL_READY -> ELEM_SUMMONED_STAGING (%s guid=%s spawned at %.1f, %.1f, %.1f; staging %us).",
        teamName, bossName, boss->GetGuidStr().c_str(), bx, by, bz, stagingMs / IN_MILLISECONDS);
}

void BattleGroundAV::OnElementalBossDied(PvpTeamIndex team)
{
    if (team >= PVP_TEAM_COUNT)
        return;

    if (m_elemState[team] != ELEM_SUMMONED_STAGING && m_elemState[team] != ELEM_MARCHING)
        return;

    char const* teamName = (team == TEAM_INDEX_ALLIANCE) ? "Alliance" : "Horde";
    char const* bossName = (team == TEAM_INDEX_ALLIANCE) ? "Ivus the Forest Lord" : "Lokholar the Ice Lord";

    m_elemBossGuid[team].Clear();
    m_elemStagingTimer[team] = 0;
    m_elemState[team] = ELEM_FINISHED;

    sLog.outBasic("[EpicAV] %s Elemental state: -> ELEM_FINISHED (%s slain).", teamName, bossName);
}

void BattleGroundAV::SyncElementalPositions()
{
    Map* map = GetBgMap();
    if (!map)
        return;

    for (uint8 t = 0; t < PVP_TEAM_COUNT; ++t)
    {
        if (m_elemState[t] == ELEM_ESCORTING || m_elemState[t] == ELEM_RITUAL_READY)
        {
            if (Creature* summoner = map->GetCreature(m_elemSummonerGuid[t]))
            {
                m_elemSummonerPos[t][0] = summoner->GetPositionX();
                m_elemSummonerPos[t][1] = summoner->GetPositionY();
                m_elemSummonerPos[t][2] = summoner->GetPositionZ();
            }
        }
        else
        {
            m_elemSummonerPos[t][0] = s_elemHomePos[t].x;
            m_elemSummonerPos[t][1] = s_elemHomePos[t].y;
            m_elemSummonerPos[t][2] = s_elemHomePos[t].z;
        }

        if (m_elemState[t] == ELEM_SUMMONED_STAGING || m_elemState[t] == ELEM_MARCHING)
        {
            if (Creature* boss = map->GetCreature(m_elemBossGuid[t]))
            {
                m_elemBossPos[t][0] = boss->GetPositionX();
                m_elemBossPos[t][1] = boss->GetPositionY();
                m_elemBossPos[t][2] = boss->GetPositionZ();
            }
        }
    }
}

void BattleGroundAV::UpdateElementalState(uint32 diff)
{
    Map* map = GetBgMap();
    if (!map)
        return;

    for (uint8 t = 0; t < PVP_TEAM_COUNT; ++t)
    {
        PvpTeamIndex const team = PvpTeamIndex(t);
        char const* teamName = (team == TEAM_INDEX_ALLIANCE) ? "Alliance" : "Horde";

        switch (m_elemState[t])
        {
            case ELEM_ESCORT_READY:
            {
                if (m_elemAutoStartTimer[t])
                {
                    if (m_elemAutoStartTimer[t] <= diff)
                    {
                        m_elemAutoStartTimer[t] = 0;
                        if (!StartElementalEscort(team))
                            m_elemAutoStartTimer[t] = 15 * IN_MILLISECONDS; // retry if grid/NPC not ready
                    }
                    else
                        m_elemAutoStartTimer[t] -= diff;
                }
                break;
            }
            case ELEM_ESCORTING:
            {
                if (Creature* summoner = map->GetCreature(m_elemSummonerGuid[t]))
                {
                    if (!summoner->IsAlive())
                    {
                        OnElementalSummonerDied(team);
                        break;
                    }
                }
                if (m_elemEscortTimeoutTimer[t])
                {
                    if (m_elemEscortTimeoutTimer[t] <= diff)
                    {
                        sLog.outBasic("[EpicAV] %s Elemental escort timed out (20m) -> resetting.", teamName);
                        OnElementalSummonerDied(team);
                    }
                    else
                        m_elemEscortTimeoutTimer[t] -= diff;
                }
                break;
            }
            case ELEM_RITUAL_READY:
            {
                if (Creature* summoner = map->GetCreature(m_elemSummonerGuid[t]))
                {
                    if (!summoner->IsAlive())
                    {
                        OnElementalSummonerDied(team);
                        break;
                    }
                }
                if (m_elemRitualTimer[t])
                {
                    if (m_elemRitualTimer[t] <= diff)
                    {
                        sLog.outBasic("[EpicAV] %s Elemental ritual timed out (15m) -> resetting.", teamName);
                        OnElementalSummonerDied(team);
                    }
                    else
                        m_elemRitualTimer[t] -= diff;
                }
                break;
            }
            case ELEM_ESCORT_RESET:
            {
                if (m_elemResetTimer[t] <= diff)
                {
                    m_elemResetTimer[t] = 0;
                    ResetElementalTeamToHome(team, true);
                    m_elemState[t] = ELEM_ESCORT_READY;
                    m_elemAutoStartTimer[t] = BG_AV_ELEM_AUTO_START_TIMER;
                    sLog.outBasic("[EpicAV] %s Elemental state: ELEM_ESCORT_RESET -> ELEM_ESCORT_READY (summoner respawned; %u turn-ins preserved; auto-start in 90s).",
                        teamName, m_teamQuestStatus[t][4]);
                }
                else
                    m_elemResetTimer[t] -= diff;
                break;
            }
            case ELEM_SUMMONED_STAGING:
            {
                Creature* boss = map->GetCreature(m_elemBossGuid[t]);
                if (!boss || !boss->IsAlive())
                {
                    OnElementalBossDied(team);
                    break;
                }
                if (m_elemStagingTimer[t] <= diff)
                {
                    m_elemStagingTimer[t] = 0;
                    m_elemState[t] = ELEM_MARCHING;
                    SendBcdToAll(team == TEAM_INDEX_ALLIANCE ? BCT_IVUS_MARCH : BCT_LOKHOLAR_MARCH, CHAT_MSG_MONSTER_YELL, boss);
                    if (boss->AI())
                        boss->AI()->SendAIEvent(AI_EVENT_CUSTOM_A, boss, boss);
                    sLog.outBasic("[EpicAV] %s Elemental state: ELEM_SUMMONED_STAGING -> ELEM_MARCHING (%s marching on enemy base!).",
                        teamName, team == TEAM_INDEX_ALLIANCE ? "Ivus the Forest Lord" : "Lokholar the Ice Lord");
                }
                else
                    m_elemStagingTimer[t] -= diff;
                break;
            }
            case ELEM_MARCHING:
            {
                Creature* boss = map->GetCreature(m_elemBossGuid[t]);
                if (!boss || !boss->IsAlive())
                    OnElementalBossDied(team);
                break;
            }
            default:
                break;
        }
    }

    if (m_elemPosSyncTimer <= diff)
    {
        m_elemPosSyncTimer = BG_AV_ELEM_POS_SYNC_INTERVAL;
        SyncElementalPositions();
        SyncWarMachinePositions();
    }
    else
        m_elemPosSyncTimer -= diff;
}

bool BattleGroundAV::GetWingCommanderTeamIdx(uint32 npcEntry, PvpTeamIndex& team, uint8& idx)
{
    for (uint8 t = 0; t < PVP_TEAM_COUNT; ++t)
        for (uint8 w = 0; w < BG_AV_MAX_WING_COMMANDERS; ++w)
            if (s_wcNpcEntry[t][w] == npcEntry)
            {
                team = PvpTeamIndex(t);
                idx = w;
                return true;
            }
    return false;
}

bool BattleGroundAV::GetBeaconTeamIdxFromGo(uint32 goEntry, PvpTeamIndex& team, uint8& idx)
{
    for (uint8 t = 0; t < PVP_TEAM_COUNT; ++t)
        for (uint8 w = 0; w < BG_AV_MAX_WING_COMMANDERS; ++w)
            if (s_wcBeaconGoEntry[t][w] == goEntry)
            {
                team = PvpTeamIndex(t);
                idx = w;
                return true;
            }
    return false;
}

bool BattleGroundAV::GetBeaconTeamIdxFromEvent(uint32 eventId, PvpTeamIndex& team, uint8& idx)
{
    switch (eventId)
    {
        case BG_AV_EVENT_BEACON_SLIDORE:   team = TEAM_INDEX_ALLIANCE; idx = 0; return true;
        case BG_AV_EVENT_BEACON_VIPORE:    team = TEAM_INDEX_ALLIANCE; idx = 1; return true;
        case BG_AV_EVENT_BEACON_ICHMAN:    team = TEAM_INDEX_ALLIANCE; idx = 2; return true;
        case BG_AV_EVENT_BEACON_GUSE:      team = TEAM_INDEX_HORDE;    idx = 0; return true;
        case BG_AV_EVENT_BEACON_JEZTOR:    team = TEAM_INDEX_HORDE;    idx = 1; return true;
        case BG_AV_EVENT_BEACON_MULVERICK: team = TEAM_INDEX_HORDE;    idx = 2; return true;
        default: return false;
    }
}

bool BattleGroundAV::GetAerialTeamIdx(uint32 npcEntry, PvpTeamIndex& team, uint8& idx)
{
    for (uint8 t = 0; t < PVP_TEAM_COUNT; ++t)
        for (uint8 w = 0; w < BG_AV_MAX_WING_COMMANDERS; ++w)
            if (s_wcAerialEntry[t][w] == npcEntry)
            {
                team = PvpTeamIndex(t);
                idx = w;
                return true;
            }
    return false;
}

bool BattleGroundAV::CanPlayerDisarmBeacon(uint32 gameobjectEntry, Team team) const
{
    PvpTeamIndex beaconTeam = TEAM_INDEX_ALLIANCE;
    uint8 idx = 0;
    if (!GetBeaconTeamIdxFromGo(gameobjectEntry, beaconTeam, idx))
        return true; // not an AV air strike beacon GO

    PvpTeamIndex const playerTeam = GetTeamIndexByTeamId(team);
    if (playerTeam >= PVP_TEAM_COUNT)
        return false;

    return playerTeam != beaconTeam && m_wingCmdrState[beaconTeam][idx] == WC_BEACON_ARMING;
}

uint32 BattleGroundAV::GetBeaconItemId(PvpTeamIndex team, uint8 idx) const
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS)
        return 0;
    return s_wcBeaconItemId[team][idx];
}

uint32 BattleGroundAV::GetBeaconConjureSpellId(PvpTeamIndex team, uint8 idx) const
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS)
        return 0;
    return s_wcConjureSpellId[team][idx];
}

void BattleGroundAV::GetWingCommanderPos(PvpTeamIndex team, uint8 idx, float& x, float& y, float& z) const
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS)
    {
        x = y = z = 0.0f;
        return;
    }
    x = m_wingCmdrPos[team][idx][0];
    y = m_wingCmdrPos[team][idx][1];
    z = m_wingCmdrPos[team][idx][2];
}

void BattleGroundAV::GetBeaconFocusPos(PvpTeamIndex team, uint8 idx, float& x, float& y, float& z) const
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS)
    {
        x = y = z = 0.0f;
        return;
    }
    x = s_beaconFocusPos[team][idx].x;
    y = s_beaconFocusPos[team][idx].y;
    z = s_beaconFocusPos[team][idx].z;
}

void BattleGroundAV::GetActiveBeaconPos(PvpTeamIndex team, uint8 idx, float& x, float& y, float& z) const
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS)
    {
        x = y = z = 0.0f;
        return;
    }
    x = m_activeBeaconPos[team][idx][0];
    y = m_activeBeaconPos[team][idx][1];
    z = m_activeBeaconPos[team][idx][2];
}

void BattleGroundAV::GetCavalryPos(PvpTeamIndex team, float& x, float& y, float& z) const
{
    if (team >= PVP_TEAM_COUNT)
    {
        x = y = z = 0.0f;
        return;
    }
    x = m_cavalryPos[team][0];
    y = m_cavalryPos[team][1];
    z = m_cavalryPos[team][2];
}

void BattleGroundAV::GetGroundAssaultPos(PvpTeamIndex team, float& x, float& y, float& z) const
{
    if (team >= PVP_TEAM_COUNT)
    {
        x = y = z = 0.0f;
        return;
    }
    x = m_groundAssaultPos[team][0];
    y = m_groundAssaultPos[team][1];
    z = m_groundAssaultPos[team][2];
}

void BattleGroundAV::SpawnBeaconSpellFocuses()
{
    if (m_spellFocusSpawned || !m_cfgWarMachine)
        return;

    Map* map = GetBgMap();
    if (!map)
        return;

    m_spellFocusSpawned = true;
    uint32 spawned = 0;

    for (uint8 t = 0; t < PVP_TEAM_COUNT; ++t)
    {
        for (uint8 w = 0; w < BG_AV_MAX_WING_COMMANDERS; ++w)
        {
            AvElemPos const& pos = s_beaconFocusPos[t][w];
            map->LoadGrid(pos.x, pos.y);
            float const z = ResolveAvGroundZ(map, pos.x, pos.y, pos.z);
            uint32 const goEntry = s_wcFocusGoEntry[t][w];

            GameObject* focusGo = new GameObject;
            uint32 const lowGuid = map->GenerateLocalLowGuid(HIGHGUID_GAMEOBJECT, goEntry);
            if (!focusGo->Create(0, lowGuid, goEntry, map, pos.x, pos.y, z, pos.o))
            {
                delete focusGo;
                sLog.outError("[EpicAV] SpawnBeaconSpellFocuses: failed to create Spell Focus GO %u.", goEntry);
                continue;
            }

            focusGo->SetRespawnTime(0);
            focusGo->SetLootState(GO_READY);
            focusGo->SetActiveObjectState(true);
            map->Add(focusGo);
            focusGo->AIM_Initialize();

            m_beaconFocusGuid[t][w] = focusGo->GetObjectGuid();
            ++spawned;
        }
    }

    sLog.outBasic("[EpicAV] Spawned %u/6 Air Strike Beacon Spell Focus GOs across Field of Strife & Snowfall.", spawned);
}

void BattleGroundAV::DespawnActiveBeacon(PvpTeamIndex team, uint8 idx)
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS || m_activeBeaconGuid[team][idx].IsEmpty())
        return;

    if (Map* map = GetBgMap())
    {
        if (GameObject* go = map->GetGameObject(m_activeBeaconGuid[team][idx]))
        {
            go->SetActiveObjectState(false);
            go->SetForcedDespawn();
            go->SetRespawnTime(0);
            go->SetLootState(GO_JUST_DEACTIVATED);
        }
    }
    m_activeBeaconGuid[team][idx].Clear();
}

void BattleGroundAV::RespawnWingCommander(PvpTeamIndex team, uint8 idx, bool atHome)
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS)
        return;

    Map* map = GetBgMap();
    if (!map)
        return;

    AvElemPos const& target = atHome ? s_wcHomePos[team][idx] : s_wcPrisonPos[team][idx];
    map->LoadGrid(target.x, target.y);
    float const z = ResolveAvGroundZ(map, target.x, target.y, target.z);

    Creature* wc = map->GetCreature(m_wingCmdrGuid[team][idx]);
    if (!wc)
        wc = GetSingleCreatureFromStorage(s_wcNpcEntry[team][idx], true);
    if (!wc && m_wingCmdrDbGuid[team][idx])
    {
        ChangeBgCreatureSpawnState(m_wingCmdrDbGuid[team][idx], RESPAWN_IMMEDIATELY);
        wc = map->GetCreature(m_wingCmdrGuid[team][idx]);
        if (!wc)
            wc = GetSingleCreatureFromStorage(s_wcNpcEntry[team][idx], true);
    }

    if (wc)
    {
        if (!wc->IsAlive())
            wc->Respawn();

        wc->CombatStopWithPets(true);
        wc->getThreatManager().clearReferences();
        wc->RemoveAllAurasOnEvade();
        wc->SetActiveObjectState(false);
        wc->SetRespawnCoord(target.x, target.y, z, target.o);
        wc->NearTeleportTo(target.x, target.y, z, target.o);
        wc->GetMotionMaster()->Clear(false, true);
        wc->GetMotionMaster()->MoveIdle();
        if (wc->AI())
            wc->AI()->SendAIEvent(AI_EVENT_CUSTOM_B, wc, wc);
    }

    m_wingCmdrPos[team][idx][0] = target.x;
    m_wingCmdrPos[team][idx][1] = target.y;
    m_wingCmdrPos[team][idx][2] = z;
}

bool BattleGroundAV::StartWingCommanderEscort(PvpTeamIndex team, uint8 idx)
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS || !m_cfgWarMachine)
        return false;

    if (m_wingCmdrState[team][idx] != WC_CAPTIVE)
        return false;

    Map* map = GetBgMap();
    if (!map)
        return false;

    Creature* wc = map->GetCreature(m_wingCmdrGuid[team][idx]);
    if (!wc)
        wc = GetSingleCreatureFromStorage(s_wcNpcEntry[team][idx], true);
    if (!wc || !wc->IsAlive())
        return false;

    m_wingCmdrGuid[team][idx] = wc->GetObjectGuid();
    m_wingCmdrState[team][idx] = WC_ESCORTING;
    m_wingCmdrEscortTimer[team][idx] = BG_AV_WC_ESCORT_MAX_TIME;
    m_wingCmdrRespawnTimer[team][idx] = 0;

    wc->SetActiveObjectState(true);
    wc->SetWalk(false);

    m_wingCmdrPos[team][idx][0] = wc->GetPositionX();
    m_wingCmdrPos[team][idx][1] = wc->GetPositionY();
    m_wingCmdrPos[team][idx][2] = wc->GetPositionZ();

    if (wc->AI())
        wc->AI()->SendAIEvent(AI_EVENT_CUSTOM_A, wc, wc);

    sLog.outBasic("[EpicAV] %s Wing Commander %s (idx %u): WC_CAPTIVE -> WC_ESCORTING (guid=%s).",
        team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", s_wcNames[team][idx], uint32(idx), wc->GetGuidStr().c_str());
    return true;
}

void BattleGroundAV::OnWingCommanderArrivedHome(PvpTeamIndex team, uint8 idx)
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS)
        return;

    if (m_wingCmdrState[team][idx] != WC_ESCORTING)
        return;

    Map* map = GetBgMap();
    if (!map)
        return;

    AvElemPos const& home = s_wcHomePos[team][idx];
    float const hz = ResolveAvGroundZ(map, home.x, home.y, home.z);

    Creature* wc = map->GetCreature(m_wingCmdrGuid[team][idx]);
    if (wc && wc->IsAlive())
    {
        wc->CombatStopWithPets(true);
        wc->getThreatManager().clearReferences();
        wc->SetActiveObjectState(false);
        wc->SetRespawnCoord(home.x, home.y, hz, home.o);
        if (wc->GetDistance2d(home.x, home.y) > 4.0f)
            wc->NearTeleportTo(home.x, home.y, hz, home.o);
        wc->SetFacingTo(home.o);
        wc->GetMotionMaster()->Clear(false, true);
        wc->GetMotionMaster()->MoveIdle();
    }

    m_wingCmdrEscortTimer[team][idx] = 0;
    m_wingCmdrState[team][idx] = m_fleetQuotaReached[team][idx] ? WC_AIRSTRIKE_READY : WC_AT_BASE;
    m_wingCmdrPos[team][idx][0] = home.x;
    m_wingCmdrPos[team][idx][1] = home.y;
    m_wingCmdrPos[team][idx][2] = hz;

    Team const teamId = GetTeamIdByTeamIndex(team);
    RewardHonorToTeam(GetBonusHonorFromKill(BG_AV_KILL_GET_COMMANDER), teamId);
    RewardReputationToTeam(avTeamFactions[team], BG_AV_REP_GET_COMMANDER, teamId);
    PlaySoundToAll(team == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);

    // Credit Fallen Sky Lords (7301 Alliance / 7302 Horde) to alive friendly teammates
    uint32 const triggerEntry = s_wcTriggerEntry[team][idx];
    for (auto const& kv : GetPlayers())
    {
        if (Player* plr = map->GetPlayer(kv.first))
            if (plr->GetTeam() == teamId && plr->IsAlive())
                plr->KilledMonsterCredit(triggerEntry);
    }

    if (m_wingCmdrState[team][idx] == WC_AIRSTRIKE_READY && wc && wc->IsAlive())
        SendBcdToAll(s_wcReadyBct[team][idx], CHAT_MSG_MONSTER_YELL, wc);

    sLog.outBasic("[EpicAV] %s Wing Commander %s (idx %u): WC_ESCORTING -> %s (1x BHU + 25 rep + Fallen Sky Lords credit %u).",
        team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", s_wcNames[team][idx], uint32(idx),
        m_wingCmdrState[team][idx] == WC_AIRSTRIKE_READY ? "WC_AIRSTRIKE_READY" : "WC_AT_BASE", triggerEntry);
}

void BattleGroundAV::OnWingCommanderDied(PvpTeamIndex team, uint8 idx)
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS)
        return;

    if (m_wingCmdrState[team][idx] == WC_ESCORTING)
    {
        m_wingCmdrState[team][idx] = WC_CAPTIVE;
        m_wingCmdrEscortTimer[team][idx] = 0;
        m_wingCmdrRespawnTimer[team][idx] = BG_AV_WC_RESPAWN_TIMER;
        m_wingCmdrRespawnAtHome[team][idx] = false;
        m_wingCmdrPos[team][idx][0] = s_wcPrisonPos[team][idx].x;
        m_wingCmdrPos[team][idx][1] = s_wcPrisonPos[team][idx].y;
        m_wingCmdrPos[team][idx][2] = s_wcPrisonPos[team][idx].z;

        if (Map* map = GetBgMap())
            if (Creature* wc = map->GetCreature(m_wingCmdrGuid[team][idx]))
                wc->SetActiveObjectState(false);

        sLog.outBasic("[EpicAV] %s Wing Commander %s (idx %u) slain during escape -> WC_CAPTIVE (prison respawn in 120s).",
            team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", s_wcNames[team][idx], uint32(idx));
    }
    else if (m_wingCmdrState[team][idx] == WC_AT_BASE || m_wingCmdrState[team][idx] == WC_AIRSTRIKE_READY)
    {
        m_wingCmdrRespawnTimer[team][idx] = BG_AV_WC_RESPAWN_TIMER;
        m_wingCmdrRespawnAtHome[team][idx] = true;
        sLog.outBasic("[EpicAV] %s Wing Commander %s (idx %u) slain at home base -> respawning at base in 120s.",
            team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", s_wcNames[team][idx], uint32(idx));
    }
}

bool BattleGroundAV::OnBeaconPlanted(PvpTeamIndex team, uint8 idx, Player* caster)
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS || !m_cfgWarMachine)
        return false;

    if (m_wingCmdrState[team][idx] != WC_AIRSTRIKE_READY)
        return false;

    Map* map = GetBgMap();
    if (!map)
        return false;

    DespawnActiveBeacon(team, idx);

    AvElemPos const& focus = s_beaconFocusPos[team][idx];
    float const bx = caster ? caster->GetPositionX() : focus.x;
    float const by = caster ? caster->GetPositionY() : focus.y;
    float const bz = ResolveAvGroundZ(map, bx, by, caster ? caster->GetPositionZ() : focus.z);
    uint32 const goEntry = s_wcBeaconGoEntry[team][idx];

    GameObject* beacon = new GameObject;
    uint32 const lowGuid = map->GenerateLocalLowGuid(HIGHGUID_GAMEOBJECT, goEntry);
    if (!beacon->Create(0, lowGuid, goEntry, map, bx, by, bz, caster ? caster->GetOrientation() : 0.0f))
    {
        delete beacon;
        sLog.outError("[EpicAV] OnBeaconPlanted: failed to create Beacon GO %u.", goEntry);
        return false;
    }

    beacon->SetRespawnTime(0);
    beacon->SetLootState(GO_READY);
    beacon->SetActiveObjectState(true);
    map->Add(beacon);
    beacon->AIM_Initialize();

    m_activeBeaconGuid[team][idx] = beacon->GetObjectGuid();
    m_activeBeaconPos[team][idx][0] = bx;
    m_activeBeaconPos[team][idx][1] = by;
    m_activeBeaconPos[team][idx][2] = bz;
    m_wingCmdrState[team][idx] = WC_BEACON_ARMING;
    m_wingCmdrBeaconTimer[team][idx] = BG_AV_WC_BEACON_ARM_TIMER;

    if (Creature* wc = map->GetCreature(m_wingCmdrGuid[team][idx]))
        SendBcdToAll(s_wcReadyBct[team][idx], CHAT_MSG_MONSTER_YELL, wc);
    PlaySoundToAll(team == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_ASSAULTS : BG_AV_SOUND_HORDE_ASSAULTS);

    sLog.outBasic("[EpicAV] %s Wing Commander %s (idx %u): WC_AIRSTRIKE_READY -> WC_BEACON_ARMING (GO %u planted by %s at %.1f, %.1f, %.1f; 60s arm timer).",
        team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", s_wcNames[team][idx], uint32(idx),
        goEntry, caster ? caster->GetName() : "unknown", bx, by, bz);
    return true;
}

bool BattleGroundAV::OnBeaconDisarmed(PvpTeamIndex beaconTeam, uint8 idx, Player* disarmer)
{
    if (beaconTeam >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS)
        return false;

    if (m_wingCmdrState[beaconTeam][idx] != WC_BEACON_ARMING)
        return false;

    if (disarmer && GetTeamIndexByTeamId(disarmer->GetTeam()) == beaconTeam)
        return false;

    DespawnActiveBeacon(beaconTeam, idx);
    m_wingCmdrBeaconTimer[beaconTeam][idx] = 0;
    m_wingCmdrState[beaconTeam][idx] = WC_AIRSTRIKE_READY;

    if (Map* map = GetBgMap())
        if (Creature* wc = map->GetCreature(m_wingCmdrGuid[beaconTeam][idx]))
            SendBcdToAll(BCT_WC_BEACON_DESTROYED, CHAT_MSG_MONSTER_YELL, wc);

    PlaySoundToAll(beaconTeam == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_HORDE_GOOD : BG_AV_SOUND_ALLIANCE_GOOD);

    sLog.outBasic("[EpicAV] %s Wing Commander %s (idx %u): WC_BEACON_ARMING -> WC_AIRSTRIKE_READY (Beacon disarmed by %s!).",
        beaconTeam == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", s_wcNames[beaconTeam][idx], uint32(idx),
        disarmer ? disarmer->GetName() : "enemy");
    return true;
}

void BattleGroundAV::OnBeaconArmed(PvpTeamIndex team, uint8 idx)
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS)
        return;

    if (m_wingCmdrState[team][idx] != WC_BEACON_ARMING)
        return;

    Map* map = GetBgMap();
    if (!map)
        return;

    DespawnActiveBeacon(team, idx);
    m_wingCmdrBeaconTimer[team][idx] = 0;

    AvElemPos const& launch = s_aerialLaunchPos[team];
    map->LoadGrid(launch.x, launch.y);
    uint32 const flyerEntry = s_wcAerialEntry[team][idx];

    TempSpawnSettings settings(nullptr, flyerEntry, launch.x, launch.y, launch.z, launch.o, TEMPSPAWN_DEAD_DESPAWN, 0, true);
    Creature* flyer = WorldObject::SummonCreature(settings, map);
    if (!flyer)
    {
        sLog.outError("[EpicAV] OnBeaconArmed: failed to summon Aerial Unit %u!", flyerEntry);
        m_wingCmdrState[team][idx] = WC_AIRSTRIKE_READY;
        return;
    }

    flyer->SetActiveObjectState(true);
    flyer->SetLevitate(true);
    flyer->SetCanFly(true);
    flyer->CastSpell(flyer, BG_AV_SPELL_AERIAL_SPEED_BUFF, TRIGGERED_OLD_TRIGGERED);

    m_aerialUnitGuid[team][idx] = flyer->GetObjectGuid();
    m_wingCmdrState[team][idx] = WC_AIRBORNE;

    SendBcdToAll(s_wcLaunchBct[team][idx], CHAT_MSG_MONSTER_YELL, flyer);
    PlaySoundToAll(team == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);

    sLog.outBasic("[EpicAV] %s Wing Commander %s (idx %u): WC_BEACON_ARMING -> WC_AIRBORNE (spawned Aerial Unit %u guid=%s).",
        team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", s_wcNames[team][idx], uint32(idx),
        flyerEntry, flyer->GetGuidStr().c_str());
}

void BattleGroundAV::OnAerialUnitDied(PvpTeamIndex team, uint8 idx)
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS)
        return;

    if (m_wingCmdrState[team][idx] != WC_AIRBORNE)
        return;

    m_aerialUnitGuid[team][idx].Clear();
    m_wingCmdrState[team][idx] = WC_DEFEATED;

    sLog.outBasic("[EpicAV] %s Wing Commander %s (idx %u): WC_AIRBORNE -> WC_DEFEATED (Aerial Unit shot down).",
        team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", s_wcNames[team][idx], uint32(idx));
}

void BattleGroundAV::DespawnStabledMounts(PvpTeamIndex team)
{
    if (team >= PVP_TEAM_COUNT)
        return;

    Map* map = GetBgMap();
    for (uint8 s = 0; s < BG_AV_MAX_STABLED_VISUALS; ++s)
    {
        if (!m_stabledMountGuids[team][s].IsEmpty())
        {
            if (map)
                if (Creature* mount = map->GetCreature(m_stabledMountGuids[team][s]))
                    mount->ForcedDespawn();
            m_stabledMountGuids[team][s].Clear();
        }
    }
    m_stabledMountCount[team] = 0;
}

void BattleGroundAV::OnMountStabled(PvpTeamIndex team, Player* tamer)
{
    if (team >= PVP_TEAM_COUNT || !m_cfgWarMachine)
        return;

    Map* map = GetBgMap();
    if (!map)
        return;

    // Spawn stabled visual mount in corral (strictly capped at 10 visuals per team)
    if (m_stabledMountCount[team] < BG_AV_MAX_STABLED_VISUALS)
    {
        AvElemPos const& stable = s_stableMasterPos[team];
        uint8 const slot = m_stabledMountCount[team];
        float const angle = (2.0f * M_PI_F * float(slot)) / float(BG_AV_MAX_STABLED_VISUALS);
        float const radius = 5.0f + float(slot % 2) * 2.5f;
        float const mx = stable.x + std::cos(angle) * radius;
        float const my = stable.y + std::sin(angle) * radius;
        float const mz = ResolveAvGroundZ(map, mx, my, stable.z);
        uint32 const visualEntry = (team == TEAM_INDEX_ALLIANCE) ? BG_AV_NPC_STABLED_ALTERAC_RAM : BG_AV_NPC_STABLED_FROSTWOLF;

        TempSpawnSettings settings(nullptr, visualEntry, mx, my, mz, stable.o, TEMPSPAWN_MANUAL_DESPAWN, 0, false);
        if (Creature* visual = WorldObject::SummonCreature(settings, map))
        {
            m_stabledMountGuids[team][slot] = visual->GetObjectGuid();
            ++m_stabledMountCount[team];
        }
    }

    sLog.outBasic("[EpicAV] %s mount tamed & delivered to stables by %s (stabled visuals=%u/%u; quest [8]=%u/%u).",
        team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", tamer ? tamer->GetName() : "unknown",
        uint32(m_stabledMountCount[team]), uint32(BG_AV_MAX_STABLED_VISUALS),
        m_teamQuestStatus[team][8], ScaledQuota(25));
}

void BattleGroundAV::CleanupCavalryWave(PvpTeamIndex team, bool enterCooldown)
{
    if (team >= PVP_TEAM_COUNT)
        return;

    Map* map = GetBgMap();
    for (uint8 i = 0; i < BG_AV_MAX_CAVALRY_UNITS; ++i)
    {
        if (!m_cavalryUnitGuids[team][i].IsEmpty())
        {
            if (map)
                if (Creature* rider = map->GetCreature(m_cavalryUnitGuids[team][i]))
                {
                    rider->SetActiveObjectState(false);
                    if (rider->IsAlive())
                        rider->ForcedDespawn();
                }
            m_cavalryUnitGuids[team][i].Clear();
        }
    }

    m_cavalryWaveTimer[team] = 0;
    m_cavalryPos[team][0] = s_cavalryLaunchPos[team].x;
    m_cavalryPos[team][1] = s_cavalryLaunchPos[team].y;
    m_cavalryPos[team][2] = s_cavalryLaunchPos[team].z;

    if (enterCooldown)
    {
        m_cavalryState[team] = CAV_COOLDOWN;
        m_cavalryCooldownTimer[team] = BG_AV_CAV_COOLDOWN_TIMER;
        sLog.outBasic("[EpicAV] %s Cavalry state: CAV_CHARGING -> CAV_COOLDOWN (15m).",
            team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde");
    }
}

bool BattleGroundAV::StartCavalryCharge(PvpTeamIndex team)
{
    if (team >= PVP_TEAM_COUNT || !m_cfgWarMachine || m_cavalryState[team] != CAV_READY)
        return false;

    Map* map = GetBgMap();
    if (!map)
        return false;

    DespawnStabledMounts(team);

    AvElemPos const& base = s_cavalryLaunchPos[team];
    map->LoadGrid(base.x, base.y);
    uint32 const riderEntry = (team == TEAM_INDEX_ALLIANCE) ? BG_AV_NPC_STORMPIKE_RAM_RIDER : BG_AV_NPC_FROSTWOLF_WOLF_RIDER;
    float const tierScale = 1.0f + 0.15f * float(std::min<uint8>(m_armorScrapTier[team], 3));

    Creature* cmdr = GetSingleCreatureFromStorage(team == TEAM_INDEX_ALLIANCE ? BG_AV_NPC_RAM_RIDER_COMMANDER : BG_AV_NPC_WOLF_RIDER_COMMANDER, true);
    if (cmdr && cmdr->IsAlive())
        SendBcdToAll(team == TEAM_INDEX_ALLIANCE ? BCT_CAV_LAUNCH_ALLIANCE : BCT_CAV_LAUNCH_HORDE, CHAT_MSG_MONSTER_YELL, cmdr);

    uint8 spawned = 0;
    for (uint8 i = 0; i < BG_AV_MAX_CAVALRY_UNITS; ++i)
    {
        // 2-column formation (4 rows x 2 cols)
        float const colOffset = (i % 2 == 0) ? -2.5f : 2.5f;
        float const rowOffset = -3.5f * float(i / 2);
        float const rx = base.x + rowOffset;
        float const ry = base.y + colOffset;
        float const rz = ResolveAvGroundZ(map, rx, ry, base.z);

        TempSpawnSettings settings(nullptr, riderEntry, rx, ry, rz, base.o, TEMPSPAWN_DEAD_DESPAWN, 0, true);
        if (Creature* rider = WorldObject::SummonCreature(settings, map))
        {
            rider->SetActiveObjectState(true);
            rider->SetWalk(false);
            rider->SetSpeedRate(MOVE_RUN, 2.0f);

            if (tierScale > 1.001f)
            {
                uint32 const hp = uint32(std::round(float(rider->GetCreateHealth()) * tierScale));
                rider->SetCreateHealth(hp);
                rider->UpdateMaxHealth();
                rider->SetHealth(rider->GetMaxHealth());
                for (uint8 att = BASE_ATTACK; att < MAX_ATTACK; ++att)
                {
                    WeaponAttackType wt = WeaponAttackType(att);
                    rider->SetBaseWeaponDamage(wt, MINDAMAGE, rider->GetBaseWeaponDamage(wt, MINDAMAGE) * tierScale);
                    rider->SetBaseWeaponDamage(wt, MAXDAMAGE, rider->GetBaseWeaponDamage(wt, MAXDAMAGE) * tierScale);
                    rider->UpdateDamagePhysical(wt);
                }
            }

            m_cavalryUnitGuids[team][i] = rider->GetObjectGuid();
            ++spawned;
        }
    }

    if (!spawned)
        return false;

    m_cavalryState[team] = CAV_CHARGING;
    m_cavalryAutoStartTimer[team] = 0;
    m_cavalryWaveTimer[team] = BG_AV_CAV_WAVE_MAX_TIME;
    m_cavalryPos[team][0] = base.x;
    m_cavalryPos[team][1] = base.y;
    m_cavalryPos[team][2] = base.z;

    PlaySoundToAll(team == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);

    sLog.outBasic("[EpicAV] %s Cavalry state: CAV_READY -> CAV_CHARGING (spawned %u/%u entry %u, ArmorTier=%u, scale=%.2fx).",
        team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", uint32(spawned), uint32(BG_AV_MAX_CAVALRY_UNITS),
        riderEntry, uint32(m_armorScrapTier[team]), tierScale);
    return true;
}

void BattleGroundAV::CleanupGroundAssaultWave(PvpTeamIndex team, bool enterCooldown)
{
    if (team >= PVP_TEAM_COUNT)
        return;

    Map* map = GetBgMap();
    for (uint8 i = 0; i < BG_AV_MAX_GROUND_ASSAULT_UNITS; ++i)
    {
        if (!m_gaUnitGuids[team][i].IsEmpty())
        {
            if (map)
                if (Creature* unit = map->GetCreature(m_gaUnitGuids[team][i]))
                {
                    unit->SetActiveObjectState(false);
                    if (unit->IsAlive())
                        unit->ForcedDespawn();
                }
            m_gaUnitGuids[team][i].Clear();
        }
    }

    m_gaWaveTimer[team] = 0;
    m_groundAssaultPos[team][0] = s_gaLaunchPos[team].x;
    m_groundAssaultPos[team][1] = s_gaLaunchPos[team].y;
    m_groundAssaultPos[team][2] = s_gaLaunchPos[team].z;

    if (enterCooldown)
    {
        m_groundAssaultState[team] = GA_COOLDOWN;
        m_gaCooldownTimer[team] = BG_AV_GA_COOLDOWN_TIMER;
        sLog.outBasic("[EpicAV] %s Ground Assault state: GA_MARCHING -> GA_COOLDOWN (15m).",
            team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde");
    }
}

bool BattleGroundAV::StartGroundAssault(PvpTeamIndex team)
{
    if (team >= PVP_TEAM_COUNT || !m_cfgWarMachine || m_groundAssaultState[team] != GA_READY)
        return false;

    Map* map = GetBgMap();
    if (!map)
        return false;

    AvElemPos const& base = s_gaLaunchPos[team];
    map->LoadGrid(base.x, base.y);

    uint8 const tier = std::min<uint8>(m_armorScrapTier[team], 3);
    uint32 const meleeEntry = (team == TEAM_INDEX_ALLIANCE)
        ? (BG_AV_NPC_STORMPIKE_COMMANDO_BASE + tier)
        : (BG_AV_NPC_FROSTWOLF_REAVER_BASE + tier);
    uint32 const rangedEntry = (team == TEAM_INDEX_ALLIANCE)
        ? (BG_AV_NPC_STORMPIKE_RANGER_BASE + tier)
        : (BG_AV_NPC_FROSTWOLF_OUTRUNNER_BASE + tier);

    Creature* marshal = GetSingleCreatureFromStorage(team == TEAM_INDEX_ALLIANCE ? BG_AV_NPC_FIELD_MARSHAL_TERAVAINE : BG_AV_NPC_WARMASTER_GARRICK, true);
    if (marshal && marshal->IsAlive())
        SendBcdToAll(team == TEAM_INDEX_ALLIANCE ? BCT_GA_LAUNCH_ALLIANCE : BCT_GA_LAUNCH_HORDE, CHAT_MSG_MONSTER_YELL, marshal);

    uint8 spawned = 0;
    for (uint8 i = 0; i < BG_AV_MAX_GROUND_ASSAULT_UNITS; ++i)
    {
        // 6x melee Commandos/Reavers + 2x ranged Rangers/Outrunners
        uint32 const entry = (i < 6) ? meleeEntry : rangedEntry;
        float const colOffset = (i % 2 == 0) ? -2.0f : 2.0f;
        float const rowOffset = -2.5f * float(i / 2);
        float const ux = base.x + rowOffset;
        float const uy = base.y + colOffset;
        float const uz = ResolveAvGroundZ(map, ux, uy, base.z);

        TempSpawnSettings settings(nullptr, entry, ux, uy, uz, base.o, TEMPSPAWN_DEAD_DESPAWN, 0, true);
        if (Creature* unit = WorldObject::SummonCreature(settings, map))
        {
            unit->SetActiveObjectState(true);
            unit->SetWalk(false);
            m_gaUnitGuids[team][i] = unit->GetObjectGuid();
            ++spawned;
        }
    }

    if (!spawned)
        return false;

    m_groundAssaultState[team] = GA_MARCHING;
    m_gaAutoStartTimer[team] = 0;
    m_gaWaveTimer[team] = BG_AV_GA_WAVE_MAX_TIME;
    m_groundAssaultPos[team][0] = base.x;
    m_groundAssaultPos[team][1] = base.y;
    m_groundAssaultPos[team][2] = base.z;

    PlaySoundToAll(team == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);

    sLog.outBasic("[EpicAV] %s Ground Assault state: GA_READY -> GA_MARCHING (spawned %u/%u: 6x %u + 2x %u, ArmorTier=%u).",
        team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", uint32(spawned), uint32(BG_AV_MAX_GROUND_ASSAULT_UNITS),
        meleeEntry, rangedEntry, uint32(tier));
    return true;
}

void BattleGroundAV::SyncWarMachinePositions()
{
    Map* map = GetBgMap();
    if (!map)
        return;

    for (uint8 t = 0; t < PVP_TEAM_COUNT; ++t)
    {
        for (uint8 w = 0; w < BG_AV_MAX_WING_COMMANDERS; ++w)
        {
            if (m_wingCmdrState[t][w] == WC_ESCORTING)
            {
                if (Creature* wc = map->GetCreature(m_wingCmdrGuid[t][w]))
                {
                    m_wingCmdrPos[t][w][0] = wc->GetPositionX();
                    m_wingCmdrPos[t][w][1] = wc->GetPositionY();
                    m_wingCmdrPos[t][w][2] = wc->GetPositionZ();
                }
            }
            else if (m_wingCmdrState[t][w] == WC_CAPTIVE)
            {
                m_wingCmdrPos[t][w][0] = s_wcPrisonPos[t][w].x;
                m_wingCmdrPos[t][w][1] = s_wcPrisonPos[t][w].y;
                m_wingCmdrPos[t][w][2] = s_wcPrisonPos[t][w].z;
            }
            else
            {
                m_wingCmdrPos[t][w][0] = s_wcHomePos[t][w].x;
                m_wingCmdrPos[t][w][1] = s_wcHomePos[t][w].y;
                m_wingCmdrPos[t][w][2] = s_wcHomePos[t][w].z;
            }
        }

        if (m_cavalryState[t] == CAV_CHARGING)
        {
            for (uint8 i = 0; i < BG_AV_MAX_CAVALRY_UNITS; ++i)
            {
                if (Creature* rider = map->GetCreature(m_cavalryUnitGuids[t][i]))
                {
                    if (rider->IsAlive())
                    {
                        m_cavalryPos[t][0] = rider->GetPositionX();
                        m_cavalryPos[t][1] = rider->GetPositionY();
                        m_cavalryPos[t][2] = rider->GetPositionZ();
                        break;
                    }
                }
            }
        }

        if (m_groundAssaultState[t] == GA_MARCHING)
        {
            for (uint8 i = 0; i < BG_AV_MAX_GROUND_ASSAULT_UNITS; ++i)
            {
                if (Creature* unit = map->GetCreature(m_gaUnitGuids[t][i]))
                {
                    if (unit->IsAlive())
                    {
                        m_groundAssaultPos[t][0] = unit->GetPositionX();
                        m_groundAssaultPos[t][1] = unit->GetPositionY();
                        m_groundAssaultPos[t][2] = unit->GetPositionZ();
                        break;
                    }
                }
            }
        }
    }
}

void BattleGroundAV::UpdateWarMachineState(uint32 diff)
{
    Map* map = GetBgMap();
    if (!map)
        return;

    for (uint8 t = 0; t < PVP_TEAM_COUNT; ++t)
    {
        PvpTeamIndex const team = PvpTeamIndex(t);

        // 1. Wing Commanders & Air Strikes
        for (uint8 w = 0; w < BG_AV_MAX_WING_COMMANDERS; ++w)
        {
            if (m_wingCmdrRespawnTimer[t][w])
            {
                if (m_wingCmdrRespawnTimer[t][w] <= diff)
                {
                    m_wingCmdrRespawnTimer[t][w] = 0;
                    RespawnWingCommander(team, w, m_wingCmdrRespawnAtHome[t][w]);
                    sLog.outBasic("[EpicAV] %s Wing Commander %s (idx %u) respawned at %s.",
                        t == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", s_wcNames[t][w], uint32(w),
                        m_wingCmdrRespawnAtHome[t][w] ? "home base" : "prison");
                }
                else
                    m_wingCmdrRespawnTimer[t][w] -= diff;
            }

            switch (m_wingCmdrState[t][w])
            {
                case WC_ESCORTING:
                {
                    if (Creature* wc = map->GetCreature(m_wingCmdrGuid[t][w]))
                    {
                        if (!wc->IsAlive())
                        {
                            OnWingCommanderDied(team, w);
                            break;
                        }
                    }
                    if (m_wingCmdrEscortTimer[t][w])
                    {
                        if (m_wingCmdrEscortTimer[t][w] <= diff)
                        {
                            sLog.outBasic("[EpicAV] %s Wing Commander %s escort hit 15m cap -> completing arrival at base.",
                                t == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", s_wcNames[t][w]);
                            OnWingCommanderArrivedHome(team, w);
                        }
                        else
                            m_wingCmdrEscortTimer[t][w] -= diff;
                    }
                    break;
                }
                case WC_BEACON_ARMING:
                {
                    if (m_wingCmdrBeaconTimer[t][w] <= diff)
                        OnBeaconArmed(team, w);
                    else
                        m_wingCmdrBeaconTimer[t][w] -= diff;
                    break;
                }
                case WC_AIRBORNE:
                {
                    Creature* flyer = map->GetCreature(m_aerialUnitGuid[t][w]);
                    if (!flyer || !flyer->IsAlive())
                        OnAerialUnitDied(team, w);
                    break;
                }
                default:
                    break;
            }
        }

        // 2. Cavalry Charge state machine
        switch (m_cavalryState[t])
        {
            case CAV_READY:
            {
                if (m_cavalryAutoStartTimer[t])
                {
                    if (m_cavalryAutoStartTimer[t] <= diff)
                    {
                        m_cavalryAutoStartTimer[t] = 0;
                        if (!StartCavalryCharge(team))
                            m_cavalryAutoStartTimer[t] = 15 * IN_MILLISECONDS;
                    }
                    else
                        m_cavalryAutoStartTimer[t] -= diff;
                }
                break;
            }
            case CAV_CHARGING:
            {
                uint8 aliveCount = 0;
                for (uint8 i = 0; i < BG_AV_MAX_CAVALRY_UNITS; ++i)
                    if (Creature* r = map->GetCreature(m_cavalryUnitGuids[t][i]))
                        if (r->IsAlive())
                            ++aliveCount;

                if (aliveCount == 0 || m_cavalryWaveTimer[t] <= diff)
                    CleanupCavalryWave(team, true);
                else
                    m_cavalryWaveTimer[t] -= diff;
                break;
            }
            case CAV_COOLDOWN:
            {
                if (m_cavalryCooldownTimer[t] <= diff)
                {
                    m_cavalryCooldownTimer[t] = 0;
                    m_cavalryState[t] = CAV_COLLECTING;
                    m_cavalryQuotaReached[t] = false;
                    m_teamQuestStatus[t][7] = 0;
                    m_teamQuestStatus[t][8] = 0;
                    sLog.outBasic("[EpicAV] %s Cavalry cooldown finished -> CAV_COLLECTING.",
                        t == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde");
                }
                else
                    m_cavalryCooldownTimer[t] -= diff;
                break;
            }
            default:
                break;
        }

        // 3. Ground Assault state machine
        switch (m_groundAssaultState[t])
        {
            case GA_READY:
            {
                if (m_gaAutoStartTimer[t])
                {
                    if (m_gaAutoStartTimer[t] <= diff)
                    {
                        m_gaAutoStartTimer[t] = 0;
                        if (!StartGroundAssault(team))
                            m_gaAutoStartTimer[t] = 15 * IN_MILLISECONDS;
                    }
                    else
                        m_gaAutoStartTimer[t] -= diff;
                }
                break;
            }
            case GA_MARCHING:
            {
                uint8 aliveCount = 0;
                for (uint8 i = 0; i < BG_AV_MAX_GROUND_ASSAULT_UNITS; ++i)
                    if (Creature* u = map->GetCreature(m_gaUnitGuids[t][i]))
                        if (u->IsAlive())
                            ++aliveCount;

                if (aliveCount == 0 || m_gaWaveTimer[t] <= diff)
                    CleanupGroundAssaultWave(team, true);
                else
                    m_gaWaveTimer[t] -= diff;
                break;
            }
            case GA_COOLDOWN:
            {
                if (m_gaCooldownTimer[t] <= diff)
                {
                    m_gaCooldownTimer[t] = 0;
                    m_groundAssaultState[t] = GA_COLLECTING;
                    m_groundAssaultQuotaReached[t] = false;
                    m_teamQuestStatus[t][5] = 0;
                    m_teamQuestStatus[t][6] = 0;
                    sLog.outBasic("[EpicAV] %s Ground Assault cooldown finished -> GA_COLLECTING.",
                        t == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde");
                }
                else
                    m_gaCooldownTimer[t] -= diff;
                break;
            }
            default:
                break;
        }
    }
}

AVWingCmdrState BattleGroundAV::GetWingCommanderState(PvpTeamIndex team, uint8 idx) const
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS)
        return WC_CAPTIVE;
    return m_wingCmdrState[team][idx];
}

ObjectGuid BattleGroundAV::GetWingCommanderGuid(PvpTeamIndex team, uint8 idx) const
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS)
        return ObjectGuid();
    return m_wingCmdrGuid[team][idx];
}

ObjectGuid BattleGroundAV::GetActiveBeaconGuid(PvpTeamIndex team, uint8 idx) const
{
    if (team >= PVP_TEAM_COUNT || idx >= BG_AV_MAX_WING_COMMANDERS)
        return ObjectGuid();
    return m_activeBeaconGuid[team][idx];
}

AVCavalryState BattleGroundAV::GetCavalryState(PvpTeamIndex team) const
{
    if (team >= PVP_TEAM_COUNT)
        return CAV_COLLECTING;
    return m_cavalryState[team];
}

AVAssaultState BattleGroundAV::GetGroundAssaultState(PvpTeamIndex team) const
{
    if (team >= PVP_TEAM_COUNT)
        return GA_COLLECTING;
    return m_groundAssaultState[team];
}

PvpTeamIndex BattleGroundAV::GetMineOwner(AVMineIds mine) const
{
    if (mine >= BG_AV_MAX_MINES)
        return TEAM_INDEX_NEUTRAL;
    return m_mineOwner[mine];
}

ObjectGuid BattleGroundAV::GetKorrakGuid() const
{
    return m_korrakGuid;
}

void BattleGroundAV::GetKorrakPos(float& x, float& y, float& z) const
{
    x = m_korrakPos[0];
    y = m_korrakPos[1];
    z = m_korrakPos[2];
}

bool BattleGroundAV::IsKorrakEnabled() const
{
    return m_cfgKorrak;
}

bool BattleGroundAV::IsLandminesEnabled() const
{
    return m_cfgLandmines;
}

bool BattleGroundAV::IsShreddersEnabled() const
{
    return m_cfgShredders;
}

bool BattleGroundAV::IsSyndicateEnabled() const
{
    return m_cfgSyndicate;
}

bool BattleGroundAV::IsRacialTrophiesEnabled() const
{
    return m_cfgRacialTrophies;
}

uint8 BattleGroundAV::GetActiveLandmineCount(PvpTeamIndex ownerTeam) const
{
    if (ownerTeam >= PVP_TEAM_COUNT)
        return 0;
    return m_landmineCount[ownerTeam];
}

bool BattleGroundAV::GetActiveLandminePos(PvpTeamIndex ownerTeam, uint8 idx, float& x, float& y, float& z) const
{
    if (ownerTeam >= PVP_TEAM_COUNT || idx >= m_landmineCount[ownerTeam] || idx >= BG_AV_MAX_LANDMINES_PER_TEAM)
    {
        x = y = z = 0.0f;
        return false;
    }
    x = m_landminePos[ownerTeam][idx][0];
    y = m_landminePos[ownerTeam][idx][1];
    z = m_landminePos[ownerTeam][idx][2];
    return true;
}

AVShredderState BattleGroundAV::GetShredderState(PvpTeamIndex team) const
{
    if (team >= PVP_TEAM_COUNT)
        return SHREDDER_DISABLED;
    return m_shredderState[team];
}

ObjectGuid BattleGroundAV::GetShredderGuid(PvpTeamIndex team) const
{
    if (team >= PVP_TEAM_COUNT)
        return ObjectGuid();
    return m_shredderGuid[team];
}

void BattleGroundAV::GetShredderPos(PvpTeamIndex team, float& x, float& y, float& z) const
{
    if (team >= PVP_TEAM_COUNT)
    {
        x = y = z = 0.0f;
        return;
    }
    x = m_shredderPos[team][0];
    y = m_shredderPos[team][1];
    z = m_shredderPos[team][2];
}

void BattleGroundAV::GetZinfizzlexPos(float& x, float& y, float& z) const
{
    x = m_zinfizzlexPos[0];
    y = m_zinfizzlexPos[1];
    z = m_zinfizzlexPos[2];
}

void BattleGroundAV::OnKorrakDied(Creature* korrak)
{
    bool const firstNotify = !m_korrakGuid.IsEmpty();
    m_korrakGuid.Clear();

    bool const snowfallClaimed = m_snowfallEverCaptured ||
        m_nodes[BG_AV_NODES_SNOWFALL_GRAVE].totalOwner != TEAM_INDEX_NEUTRAL;

    if (snowfallClaimed)
    {
        if (korrak)
        {
            korrak->SetRespawnDelay(RESPAWN_ONE_DAY);
            korrak->SetRespawnTime(RESPAWN_ONE_DAY);
        }
        if (m_korrakDbGuid && GetBgMap())
            GetBgMap()->GetSpawnManager().RespawnCreature(m_korrakDbGuid, RESPAWN_ONE_DAY);
    }

    if (firstNotify)
    {
        sLog.outBasic("[EpicAV] Korrak the Bloodrager (12159) slain (SnowfallClaimed=%u -> %s).",
            uint32(snowfallClaimed), snowfallClaimed ? "respawn locked out" : "25m neutral respawn active");
    }
}

bool BattleGroundAV::PlantAvLandmine(PvpTeamIndex team, float x, float y, float z)
{
    if (team >= PVP_TEAM_COUNT || !m_cfgLandmines || GetStatus() != STATUS_IN_PROGRESS)
        return false;

    Map* map = GetBgMap();
    if (!map)
        return false;

    // Compact expired/detonated mines first so the 8/side cap is exact
    uint8 writeIdx = 0;
    for (uint8 i = 0; i < m_landmineCount[team] && i < BG_AV_MAX_LANDMINES_PER_TEAM; ++i)
    {
        GameObject* existing = map->GetGameObject(m_landmineGuids[team][i]);
        if (existing && existing->IsInWorld() && existing->IsSpawned() && existing->GetLootState() != GO_JUST_DEACTIVATED)
        {
            if (writeIdx != i)
            {
                m_landmineGuids[team][writeIdx] = m_landmineGuids[team][i];
                m_landminePos[team][writeIdx][0] = m_landminePos[team][i][0];
                m_landminePos[team][writeIdx][1] = m_landminePos[team][i][1];
                m_landminePos[team][writeIdx][2] = m_landminePos[team][i][2];
            }
            ++writeIdx;
        }
    }
    for (uint8 i = writeIdx; i < BG_AV_MAX_LANDMINES_PER_TEAM; ++i)
        m_landmineGuids[team][i].Clear();
    m_landmineCount[team] = writeIdx;

    if (m_landmineCount[team] >= BG_AV_MAX_LANDMINES_PER_TEAM)
    {
        sLog.outDetail("[EpicAV] %s Landmine plant skipped: at cap (%u/%u).",
            team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", uint32(m_landmineCount[team]), uint32(BG_AV_MAX_LANDMINES_PER_TEAM));
        return false;
    }

    // Enforce >= 12y spacing between same-team mines so they don't stack
    for (uint8 i = 0; i < m_landmineCount[team]; ++i)
    {
        float const dx = x - m_landminePos[team][i][0];
        float const dy = y - m_landminePos[team][i][1];
        if (dx * dx + dy * dy < 12.0f * 12.0f)
            return false;
    }

    uint32 const goEntry = (team == TEAM_INDEX_ALLIANCE) ? BG_AV_GO_STORMPIKE_LANDMINE : BG_AV_GO_FROSTWOLF_LANDMINE;
    uint32 const faction = (team == TEAM_INDEX_ALLIANCE) ? 1216 : 1214;
    float const groundZ = ResolveAvGroundZ(map, x, y, z);

    GameObject* mine = new GameObject;
    uint32 const lowGuid = map->GenerateLocalLowGuid(HIGHGUID_GAMEOBJECT, goEntry);
    if (!mine->Create(0, lowGuid, goEntry, map, x, y, groundZ, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, GO_ANIMPROGRESS_DEFAULT, GO_STATE_READY))
    {
        delete mine;
        sLog.outError("[EpicAV] PlantAvLandmine: failed to create GO %u.", goEntry);
        return false;
    }

    // Unowned + explicit team faction + SetSpellId(0) (sets m_spawnedByDefault=false):
    // persists across Mine Layer death, hides from enemies, auto-deletes on 1 charge or 10m expiry, zero friendly fire.
    mine->SetFaction(faction);
    mine->SetSpellId(0);
    mine->SetRespawnTime(BG_AV_LANDMINE_LIFETIME_SEC);
    mine->SetLootState(GO_READY);
    map->Add(mine);
    mine->AIM_Initialize();

    uint8 const slot = m_landmineCount[team]++;
    m_landmineGuids[team][slot] = mine->GetObjectGuid();
    m_landminePos[team][slot][0] = x;
    m_landminePos[team][slot][1] = y;
    m_landminePos[team][slot][2] = groundZ;

    sLog.outBasic("[EpicAV] %s Landmine (%u) planted at (%.1f, %.1f, %.1f) -> active %u/%u.",
        team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", goEntry, x, y, groundZ,
        uint32(m_landmineCount[team]), uint32(BG_AV_MAX_LANDMINES_PER_TEAM));
    return true;
}

bool BattleGroundAV::SpawnAssaultShredder(PvpTeamIndex team, Player* summoner)
{
    if (team >= PVP_TEAM_COUNT || !m_cfgShredders || GetStatus() != STATUS_IN_PROGRESS || m_shredderState[team] != SHREDDER_READY)
        return false;

    Map* map = GetBgMap();
    if (!map)
        return false;

    uint32 const entry = (team == TEAM_INDEX_ALLIANCE) ? BG_AV_NPC_STORMPIKE_SHREDDER : BG_AV_NPC_FROSTWOLF_SHREDDER;
    uint32 const faction = (team == TEAM_INDEX_ALLIANCE) ? 1216 : 1214;
    float const sx = m_zinfizzlexPos[0] + (team == TEAM_INDEX_ALLIANCE ? -3.0f : 3.0f);
    float const sy = m_zinfizzlexPos[1] - 3.0f;
    float const sz = ResolveAvGroundZ(map, sx, sy, m_zinfizzlexPos[2]);
    float const orient = (team == TEAM_INDEX_ALLIANCE) ? 3.14f : 0.0f;

    map->LoadGrid(sx, sy);

    TempSpawnSettings settings(nullptr, entry, sx, sy, sz, orient, TEMPSPAWN_DEAD_DESPAWN, 0, true);
    Creature* shredder = WorldObject::SummonCreature(settings, map);
    if (!shredder)
    {
        sLog.outError("[EpicAV] SpawnAssaultShredder: failed to summon entry %u.", entry);
        return false;
    }

    shredder->SetFactionTemporary(faction, TEMPFACTION_NONE);
    shredder->SetActiveObjectState(true);
    shredder->SetWalk(false);

    m_shredderGuid[team] = shredder->GetObjectGuid();
    m_shredderState[team] = SHREDDER_ACTIVE;
    m_shredderTimer[team] = BG_AV_SHREDDER_MAX_TIME;
    m_shredderPos[team][0] = sx;
    m_shredderPos[team][1] = sy;
    m_shredderPos[team][2] = sz;

    if (Creature* zin = GetSingleCreatureFromStorage(BG_AV_NPC_ZINFIZZLEX, true))
        if (zin->IsAlive())
            SendBcdToAll(BCT_ZINFIZZLEX_SHREDDER, CHAT_MSG_MONSTER_SAY, zin);

    PlaySoundToAll(team == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);

    sLog.outBasic("[EpicAV] %s Shredder (%u) deployed by %s at (%.1f, %.1f, %.1f) -> SHREDDER_ACTIVE (10m max).",
        team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", entry, summoner ? summoner->GetName() : "unknown", sx, sy, sz);
    return true;
}

void BattleGroundAV::CleanupShredder(PvpTeamIndex team, bool enterCooldown)
{
    if (team >= PVP_TEAM_COUNT)
        return;

    if (!m_shredderGuid[team].IsEmpty())
    {
        if (Map* map = GetBgMap())
        {
            if (Creature* shredder = map->GetCreature(m_shredderGuid[team]))
            {
                shredder->SetActiveObjectState(false);
                if (shredder->IsAlive())
                    shredder->ForcedDespawn();
            }
        }
        m_shredderGuid[team].Clear();
    }

    m_shredderPos[team][0] = m_zinfizzlexPos[0];
    m_shredderPos[team][1] = m_zinfizzlexPos[1];
    m_shredderPos[team][2] = m_zinfizzlexPos[2];

    if (enterCooldown && m_cfgShredders)
    {
        m_shredderState[team] = SHREDDER_COOLDOWN;
        m_shredderTimer[team] = BG_AV_SHREDDER_COOLDOWN_TIMER;
        sLog.outBasic("[EpicAV] %s Shredder state: SHREDDER_ACTIVE -> SHREDDER_COOLDOWN (10m).",
            team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde");
    }
    else
    {
        m_shredderState[team] = m_cfgShredders ? SHREDDER_READY : SHREDDER_DISABLED;
        m_shredderTimer[team] = 0;
    }
}

void BattleGroundAV::OnShredderDied(PvpTeamIndex team)
{
    if (team >= PVP_TEAM_COUNT || m_shredderState[team] != SHREDDER_ACTIVE)
        return;

    sLog.outBasic("[EpicAV] %s Shredder destroyed in combat.", team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde");
    CleanupShredder(team, true);
}

bool BattleGroundAV::OnRysonEyeActivated(PvpTeamIndex team, WorldObject* source)
{
    if (team >= PVP_TEAM_COUNT || !m_cfgSyndicate || GetStatus() != STATUS_IN_PROGRESS)
        return false;

    if (m_rysonEyeCooldownTimer[team] > 0)
        return false;

    Map* map = GetBgMap();
    if (!map)
        return false;

    // Despawn any previous Eye visual for this team
    if (!m_rysonEyeGuid[team].IsEmpty())
    {
        if (Creature* oldEye = map->GetCreature(m_rysonEyeGuid[team]))
        {
            oldEye->SetActiveObjectState(false);
            oldEye->ForcedDespawn();
        }
        m_rysonEyeGuid[team].Clear();
    }

    float const ex = source ? source->GetPositionX() : s_korrakDefaultPos.x;
    float const ey = source ? source->GetPositionY() : s_korrakDefaultPos.y;
    float const ez = (source ? source->GetPositionZ() : s_korrakDefaultPos.z) + 12.0f;

    TempSpawnSettings settings(nullptr, BG_AV_NPC_RYSON_EYE_IN_THE_SKY, ex, ey, ez, 0.0f, TEMPSPAWN_TIMED_DESPAWN, BG_AV_RYSON_EYE_DURATION_TIMER, true);
    if (Creature* eye = WorldObject::SummonCreature(settings, map))
    {
        eye->SetLevitate(true);
        eye->SetActiveObjectState(true);
        m_rysonEyeGuid[team] = eye->GetObjectGuid();
    }

    Team const teamId = GetTeamIdByTeamIndex(team);
    CastSpellOnTeam(BG_AV_SPELL_RYSON_ALL_SEEING_EYE, teamId);
    PlaySoundToAll(team == TEAM_INDEX_ALLIANCE ? BG_AV_SOUND_ALLIANCE_GOOD : BG_AV_SOUND_HORDE_GOOD);

    m_rysonEyeDurationTimer[team] = BG_AV_RYSON_EYE_DURATION_TIMER;
    m_rysonEyeCooldownTimer[team] = BG_AV_RYSON_EYE_COOLDOWN_TIMER;

    sLog.outBasic("[EpicAV] %s activated Ryson's All Seeing Eye (13221 at %.1f, %.1f, %.1f + spell 21403, 5m duration, 5m CD).",
        team == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", ex, ey, ez);
    return true;
}

void BattleGroundAV::SyncPhase4State()
{
    Map* map = GetBgMap();
    if (!map)
        return;

    if (m_cfgKorrak && !m_korrakGuid.IsEmpty())
    {
        Creature* korrak = map->GetCreature(m_korrakGuid);
        if (korrak && korrak->IsInWorld() && korrak->IsAlive())
        {
            m_korrakPos[0] = korrak->GetPositionX();
            m_korrakPos[1] = korrak->GetPositionY();
            m_korrakPos[2] = korrak->GetPositionZ();
        }
        else
        {
            m_korrakGuid.Clear();
        }
    }

    for (uint8 t = 0; t < PVP_TEAM_COUNT; ++t)
    {
        if (m_cfgLandmines && m_landmineCount[t] > 0)
        {
            uint8 writeIdx = 0;
            for (uint8 i = 0; i < m_landmineCount[t] && i < BG_AV_MAX_LANDMINES_PER_TEAM; ++i)
            {
                GameObject* mine = map->GetGameObject(m_landmineGuids[t][i]);
                if (mine && mine->IsInWorld() && mine->IsSpawned() && mine->GetLootState() != GO_JUST_DEACTIVATED)
                {
                    if (writeIdx != i)
                    {
                        m_landmineGuids[t][writeIdx] = m_landmineGuids[t][i];
                        m_landminePos[t][writeIdx][0] = m_landminePos[t][i][0];
                        m_landminePos[t][writeIdx][1] = m_landminePos[t][i][1];
                        m_landminePos[t][writeIdx][2] = m_landminePos[t][i][2];
                    }
                    ++writeIdx;
                }
            }
            for (uint8 i = writeIdx; i < BG_AV_MAX_LANDMINES_PER_TEAM; ++i)
                m_landmineGuids[t][i].Clear();
            m_landmineCount[t] = writeIdx;
        }

        if (m_cfgShredders && m_shredderState[t] == SHREDDER_ACTIVE)
        {
            if (Creature* shredder = map->GetCreature(m_shredderGuid[t]))
            {
                if (shredder->IsAlive())
                {
                    m_shredderPos[t][0] = shredder->GetPositionX();
                    m_shredderPos[t][1] = shredder->GetPositionY();
                    m_shredderPos[t][2] = shredder->GetPositionZ();
                }
            }
        }
    }
}

void BattleGroundAV::UpdatePhase4State(uint32 diff)
{
    Map* map = GetBgMap();
    if (!map)
        return;

    for (uint8 t = 0; t < PVP_TEAM_COUNT; ++t)
    {
        PvpTeamIndex const team = PvpTeamIndex(t);

        if (m_cfgShredders)
        {
            if (m_shredderState[t] == SHREDDER_ACTIVE)
            {
                Creature* shredder = map->GetCreature(m_shredderGuid[t]);
                if (!shredder || !shredder->IsAlive())
                {
                    CleanupShredder(team, true);
                }
                else if (m_shredderTimer[t] <= diff)
                {
                    sLog.outBasic("[EpicAV] %s Shredder hit 10m max lifetime -> despawning.",
                        t == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde");
                    CleanupShredder(team, true);
                }
                else
                    m_shredderTimer[t] -= diff;
            }
            else if (m_shredderState[t] == SHREDDER_COOLDOWN)
            {
                if (m_shredderTimer[t] <= diff)
                {
                    m_shredderTimer[t] = 0;
                    m_shredderState[t] = SHREDDER_READY;
                    sLog.outBasic("[EpicAV] %s Shredder cooldown finished -> SHREDDER_READY.",
                        t == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde");
                }
                else
                    m_shredderTimer[t] -= diff;
            }
        }

        if (m_cfgSyndicate)
        {
            if (m_rysonEyeDurationTimer[t])
            {
                if (m_rysonEyeDurationTimer[t] <= diff)
                {
                    m_rysonEyeDurationTimer[t] = 0;
                    if (!m_rysonEyeGuid[t].IsEmpty())
                    {
                        if (Creature* eye = map->GetCreature(m_rysonEyeGuid[t]))
                        {
                            eye->SetActiveObjectState(false);
                            eye->ForcedDespawn();
                        }
                        m_rysonEyeGuid[t].Clear();
                    }
                }
                else
                    m_rysonEyeDurationTimer[t] -= diff;
            }

            if (m_rysonEyeCooldownTimer[t])
            {
                if (m_rysonEyeCooldownTimer[t] <= diff)
                    m_rysonEyeCooldownTimer[t] = 0;
                else
                    m_rysonEyeCooldownTimer[t] -= diff;
            }
        }
    }

    if (m_phase4SyncTimer <= diff)
    {
        m_phase4SyncTimer = BG_AV_PHASE4_SYNC_INTERVAL;
        SyncPhase4State();
    }
    else
        m_phase4SyncTimer -= diff;
}

char const* BattleGroundAV::GetTacticalNudgeName(AVTacticalNudgeType type)
{
    switch (type)
    {
        case NUDGE_DEFEND_BASE:     return "defend";
        case NUDGE_TRINKET_RECALL:  return "trinket";
        case NUDGE_SNOWFALL_KORRAK: return "korrak";
        case NUDGE_ELEMENTAL:       return "elemental";
        case NUDGE_CAVALRY:         return "cavalry";
        case NUDGE_MINES:           return "mines";
        case NUDGE_SHREDDER:        return "shredder";
        case NUDGE_PUSH_OFFENSE:    return "push";
        default:                    return "none";
    }
}

bool BattleGroundAV::SetTeamTacticalNudge(PvpTeamIndex team, AVTacticalNudgeType type, uint32 durationMs, ObjectGuid requesterGuid)
{
    if (team >= PVP_TEAM_COUNT || GetStatus() != STATUS_IN_PROGRESS)
        return false;

    char const* teamName = (team == TEAM_INDEX_ALLIANCE) ? "Alliance" : "Horde";

    if (type == NUDGE_NONE)
    {
        if (m_tacticalNudgeType[team] == NUDGE_NONE)
            return false;

        m_tacticalNudgeType[team] = NUDGE_NONE;
        m_tacticalNudgeTimerMs[team] = 0;
        m_tacticalNudgeRequester[team].Clear();
        m_tacticalNudgeLastSetTime[team] = 0;
        sLog.outBasic("[EpicAV] %s tactical nudge cleared (inst=%u).", teamName, GetInstanceId());
        return true;
    }

    uint32 const now = WorldTimer::getMSTime();
    if (m_tacticalNudgeType[team] == type &&
        m_tacticalNudgeTimerMs[team] > 0 &&
        WorldTimer::getMSTimeDiff(m_tacticalNudgeLastSetTime[team], now) < BG_AV_TACTICAL_NUDGE_DEDUPE_MS)
    {
        return false;
    }

    uint32 const effectiveMs = durationMs ? durationMs : uint32(BG_AV_TACTICAL_NUDGE_DEFAULT_MS);
    m_tacticalNudgeType[team] = type;
    m_tacticalNudgeTimerMs[team] = effectiveMs;
    m_tacticalNudgeRequester[team] = requesterGuid;
    m_tacticalNudgeLastSetTime[team] = now;

    sLog.outBasic("[EpicAV] %s tactical nudge set: %s (%us, inst=%u, requester=%s).",
        teamName, GetTacticalNudgeName(type), effectiveMs / IN_MILLISECONDS, GetInstanceId(),
        requesterGuid.IsEmpty() ? "console/SOAP" : requesterGuid.GetString().c_str());
    return true;
}

AVTacticalNudgeType BattleGroundAV::GetTeamTacticalNudge(PvpTeamIndex team, uint32* outRemainingMs) const
{
    if (team >= PVP_TEAM_COUNT || m_tacticalNudgeType[team] == NUDGE_NONE || m_tacticalNudgeTimerMs[team] == 0)
    {
        if (outRemainingMs)
            *outRemainingMs = 0;
        return NUDGE_NONE;
    }

    if (outRemainingMs)
        *outRemainingMs = m_tacticalNudgeTimerMs[team];
    return m_tacticalNudgeType[team];
}

ObjectGuid BattleGroundAV::GetTeamTacticalNudgeRequester(PvpTeamIndex team) const
{
    if (team >= PVP_TEAM_COUNT || m_tacticalNudgeType[team] == NUDGE_NONE)
        return ObjectGuid();
    return m_tacticalNudgeRequester[team];
}

uint32 BattleGroundAV::GetMatchElapsedSec() const
{
    return m_matchElapsedMs / IN_MILLISECONDS;
}

bool BattleGroundAV::IsEarlyRushProtected() const
{
    return m_cfgMinMatchTimeBeforeRushSec > 0 && GetMatchElapsedSec() < m_cfgMinMatchTimeBeforeRushSec;
}

void BattleGroundAV::UpdateBossRoomGuards()
{
    static uint32 const s_allyGuards[] =
    {
        BG_AV_NPC_NORTH_MARSHAL,
        BG_AV_NPC_SOUTH_MARSHAL,
        BG_AV_NPC_ICEWING_MARSHAL,
        BG_AV_NPC_STONEHEARTH_MARSHAL,
    };

    static uint32 const s_hordeGuards[] =
    {
        BG_AV_NPC_DRAKAN,
        BG_AV_NPC_DUROS,
        BG_AV_NPC_EAST_WARMASTER,
        BG_AV_NPC_ICEBLOOD_WARMASTER,
        BG_AV_NPC_TOWERPOINT_WARMASTER,
        BG_AV_NPC_WEST_WARMASTER,
    };

    for (uint8 t = 0; t < PVP_TEAM_COUNT; ++t)
    {
        uint32 const bossEntry = (t == TEAM_INDEX_ALLIANCE) ? BG_AV_NPC_VANNDAR_STORMPIKE : BG_AV_NPC_DREKTHAR;
        Creature* boss = GetSingleCreatureFromStorage(bossEntry, true);
        if (!boss || !boss->IsInWorld() || !boss->IsAlive())
            continue;

        float homeX = 0.0f, homeY = 0.0f, homeZ = 0.0f;
        boss->GetRespawnCoord(homeX, homeY, homeZ);

        uint32 const* guardEntries = (t == TEAM_INDEX_ALLIANCE) ? s_allyGuards : s_hordeGuards;
        size_t const guardCount = (t == TEAM_INDEX_ALLIANCE)
            ? (sizeof(s_allyGuards) / sizeof(s_allyGuards[0]))
            : (sizeof(s_hordeGuards) / sizeof(s_hordeGuards[0]));

        Creature* roomMembers[8];
        size_t memberCount = 0;
        roomMembers[memberCount++] = boss;

        for (size_t i = 0; i < guardCount && memberCount < 8; ++i)
        {
            if (Creature* guard = GetSingleCreatureFromStorage(guardEntries[i], true))
                if (guard->IsInWorld() && guard->IsAlive())
                    roomMembers[memberCount++] = guard;
        }

        // 1. 45y Boss-Room Leash: if General or any live room guard is kited > 45y from General home, evade the room
        uint32 leashedEntry = 0;
        for (size_t i = 0; i < memberCount; ++i)
        {
            Creature* member = roomMembers[i];
            if (member->IsInCombat() && member->GetDistance(homeX, homeY, homeZ) > 45.0f)
            {
                leashedEntry = member->GetEntry();
                break;
            }
        }

        if (leashedEntry)
        {
            for (size_t i = 0; i < memberCount; ++i)
            {
                Creature* member = roomMembers[i];
                if (member->IsInCombat() && member->AI())
                    member->AI()->EnterEvadeMode();
            }
            sLog.outBasic("[EpicAV] %s boss-room leash triggered (entry %u pulled > 45y from General home, inst=%u) -> evading room.",
                t == TEAM_INDEX_ALLIANCE ? "Alliance" : "Horde", leashedEntry, GetInstanceId());
            continue;
        }

        // 2. Split-Pull Belt-and-Suspenders: if General or any live room guard is engaged inside room, pull all idle siblings
        Unit* roomVictim = nullptr;
        for (size_t i = 0; i < memberCount; ++i)
        {
            Creature* member = roomMembers[i];
            Unit* victim = member->GetVictim();
            if (member->IsInCombat() && victim && victim->IsAlive() && victim->IsInWorld() &&
                member->GetDistance(homeX, homeY, homeZ) <= 45.0f)
            {
                roomVictim = victim;
                break;
            }
        }

        if (roomVictim)
        {
            for (size_t i = 0; i < memberCount; ++i)
            {
                Creature* member = roomMembers[i];
                if (!member->IsInCombat() && !member->GetVictim() && member->AI() &&
                    member->GetDistance(homeX, homeY, homeZ) <= 45.0f)
                {
                    member->AI()->AttackStart(roomVictim);
                }
            }
        }
    }
}

void BattleGroundAV::CleanupAllWarMachineEntities()
{
    Map* map = GetBgMap();

    for (uint8 t = 0; t < PVP_TEAM_COUNT; ++t)
    {
        PvpTeamIndex const team = PvpTeamIndex(t);

        // Phase 2 Elemental Boss, Altar, Summoner & Acolytes
        DespawnElementalAltar(team);
        if (!m_elemBossGuid[t].IsEmpty())
        {
            if (map)
                if (Creature* boss = map->GetCreature(m_elemBossGuid[t]))
                {
                    boss->SetActiveObjectState(false);
                    if (boss->IsAlive())
                        boss->ForcedDespawn();
                }
            m_elemBossGuid[t].Clear();
        }
        if (map)
        {
            if (!m_elemSummonerGuid[t].IsEmpty())
                if (Creature* sum = map->GetCreature(m_elemSummonerGuid[t]))
                    sum->SetActiveObjectState(false);
            for (uint8 a = 0; a < BG_AV_MAX_ELEM_ACOLYTES; ++a)
                if (!m_elemAcolyteGuids[t][a].IsEmpty())
                    if (Creature* ac = map->GetCreature(m_elemAcolyteGuids[t][a]))
                        ac->SetActiveObjectState(false);
        }

        // Phase 3 Wing Commanders, Beacons, Aerial Units, Spell Focuses, Cavalry & Ground Assaults
        for (uint8 w = 0; w < BG_AV_MAX_WING_COMMANDERS; ++w)
        {
            DespawnActiveBeacon(team, w);
            if (!m_aerialUnitGuid[t][w].IsEmpty())
            {
                if (map)
                    if (Creature* flyer = map->GetCreature(m_aerialUnitGuid[t][w]))
                    {
                        flyer->SetActiveObjectState(false);
                        if (flyer->IsAlive())
                            flyer->ForcedDespawn();
                    }
                m_aerialUnitGuid[t][w].Clear();
            }
            if (!m_beaconFocusGuid[t][w].IsEmpty())
            {
                if (map)
                    if (GameObject* focus = map->GetGameObject(m_beaconFocusGuid[t][w]))
                    {
                        focus->SetActiveObjectState(false);
                        focus->SetForcedDespawn();
                        focus->SetRespawnTime(0);
                        focus->SetLootState(GO_JUST_DEACTIVATED);
                    }
                m_beaconFocusGuid[t][w].Clear();
            }
            if (map && !m_wingCmdrGuid[t][w].IsEmpty())
                if (Creature* wc = map->GetCreature(m_wingCmdrGuid[t][w]))
                    wc->SetActiveObjectState(false);
        }

        DespawnStabledMounts(team);
        CleanupCavalryWave(team, false);
        CleanupGroundAssaultWave(team, false);

        // Phase 4 Landmines, Shredders & Ryson's Eye
        for (uint8 m = 0; m < BG_AV_MAX_LANDMINES_PER_TEAM; ++m)
        {
            if (!m_landmineGuids[t][m].IsEmpty())
            {
                if (map)
                    if (GameObject* mine = map->GetGameObject(m_landmineGuids[t][m]))
                    {
                        mine->SetForcedDespawn();
                        mine->SetRespawnTime(0);
                        mine->SetLootState(GO_JUST_DEACTIVATED);
                    }
                m_landmineGuids[t][m].Clear();
            }
            m_landminePos[t][m][0] = 0.0f;
            m_landminePos[t][m][1] = 0.0f;
            m_landminePos[t][m][2] = 0.0f;
        }
        m_landmineCount[t] = 0;

        CleanupShredder(team, false);

        if (!m_rysonEyeGuid[t].IsEmpty())
        {
            if (map)
                if (Creature* eye = map->GetCreature(m_rysonEyeGuid[t]))
                {
                    eye->SetActiveObjectState(false);
                    if (eye->IsAlive())
                        eye->ForcedDespawn();
                }
            m_rysonEyeGuid[t].Clear();
        }
        m_rysonEyeDurationTimer[t] = 0;
        m_rysonEyeCooldownTimer[t] = 0;

        // Phase 5 Tactical Nudges
        m_tacticalNudgeType[t] = NUDGE_NONE;
        m_tacticalNudgeTimerMs[t] = 0;
        m_tacticalNudgeRequester[t].Clear();
        m_tacticalNudgeLastSetTime[t] = 0;
    }

    sLog.outBasic("[EpicAV] Match-end cleanup completed for AV inst=%u (despawned temporary Phase 2-4 entities & cleared nudges).", GetInstanceId());
}

PvpTeamIndex BattleGroundAV::GetNodeOwner(AVNodeIds node) const
{
    if (node >= BG_AV_MAX_NODES)
        return TEAM_INDEX_NEUTRAL;
    return m_nodes[node].owner;
}

AVStates BattleGroundAV::GetNodeState(AVNodeIds node) const
{
    if (node >= BG_AV_MAX_NODES)
        return POINT_CONTROLLED;
    return m_nodes[node].state;
}
