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
      m_elemPosSyncTimer(BG_AV_ELEM_POS_SYNC_INTERVAL)
{
    m_startMessageIds[BG_STARTING_EVENT_FIRST]  = 0;
    m_startMessageIds[BG_STARTING_EVENT_SECOND] = LANG_BG_AV_START_ONE_MINUTE;
    m_startMessageIds[BG_STARTING_EVENT_THIRD]  = LANG_BG_AV_START_HALF_MINUTE;
    m_startMessageIds[BG_STARTING_EVENT_FOURTH] = LANG_BG_AV_HAS_BEGUN;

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
        m_groundAssaultState[i] = GA_COLLECTING;

        for (uint8 a = 0; a < BG_AV_MAX_ELEM_ACOLYTES; ++a)
            m_elemAcolyteDbGuids[i][a] = 0;

        for (uint8 w = 0; w < BG_AV_MAX_WING_COMMANDERS; ++w)
        {
            m_fleetQuotaReached[i][w] = false;
            m_wingCmdrState[i][w] = WC_CAPTIVE;
        }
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
            m_korrakGuid.Clear();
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
            break;
        case BG_AV_NPC_WC_VIPORE:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_wingCmdrGuid[TEAM_INDEX_ALLIANCE][1] = creature->GetObjectGuid();
            break;
        case BG_AV_NPC_WC_ICHMAN:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_wingCmdrGuid[TEAM_INDEX_ALLIANCE][2] = creature->GetObjectGuid();
            break;
        case BG_AV_NPC_WC_GUSE:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_wingCmdrGuid[TEAM_INDEX_HORDE][0] = creature->GetObjectGuid();
            break;
        case BG_AV_NPC_WC_JEZTOR:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_wingCmdrGuid[TEAM_INDEX_HORDE][1] = creature->GetObjectGuid();
            break;
        case BG_AV_NPC_WC_MULVERICK:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_wingCmdrGuid[TEAM_INDEX_HORDE][2] = creature->GetObjectGuid();
            break;
        case BG_AV_NPC_KORRAK_THE_BLOODRAGER:
            m_npcEntryGuidStore[entry] = creature->GetObjectGuid();
            m_korrakGuid = creature->GetObjectGuid();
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
                    m_wingCmdrState[teamIdx][0] = WC_AIRSTRIKE_READY;
                sLog.outBasic("BattleGroundAV: %s reached Wing Commander 0 (Slidore/Guse) fleet quota (%u/%u).",
                    teamName, m_teamQuestStatus[teamIdx][1], quota);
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
                    m_wingCmdrState[teamIdx][1] = WC_AIRSTRIKE_READY;
                sLog.outBasic("BattleGroundAV: %s reached Wing Commander 1 (Vipore/Jeztor) fleet quota (%u/%u).",
                    teamName, m_teamQuestStatus[teamIdx][2], quota);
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
                    m_wingCmdrState[teamIdx][2] = WC_AIRSTRIKE_READY;
                sLog.outBasic("BattleGroundAV: %s reached Wing Commander 2 (Ichman/Mulverick) fleet quota (%u/%u).",
                    teamName, m_teamQuestStatus[teamIdx][3], quota);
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
                    m_groundAssaultState[teamIdx] = GA_READY;
                sLog.outBasic("BattleGroundAV: %s reached Ground Assault supply quota (home %u/%u, enemy %u/%u) -> GA_READY.",
                    teamName, m_teamQuestStatus[teamIdx][5], homeQuota, m_teamQuestStatus[teamIdx][6], enemyQuota);
            }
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
                    m_cavalryState[teamIdx] = CAV_READY;
                sLog.outBasic("BattleGroundAV: %s reached Cavalry Charge quota (hides %u/%u, mounts %u/%u) -> CAV_READY.",
                    teamName, m_teamQuestStatus[teamIdx][7], quota, m_teamQuestStatus[teamIdx][8], quota);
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
        UpdateElementalState(diff);
}

void BattleGroundAV::StartingEventOpenDoors()
{
    if (m_cfgReinforcements)
    {
        GetBgMap()->GetVariableManager().SetVariable(BG_AV_STATE_SCORE_SHOW_H, WORLD_STATE_ADD);
        GetBgMap()->GetVariableManager().SetVariable(BG_AV_STATE_SCORE_SHOW_A, WORLD_STATE_ADD);
    }

    if (m_cfgWarMachine)
        m_captainBuffTimer = BG_AV_CAPTAIN_BUFF_FIRST_TIMER;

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
    m_korrakGuid.Clear();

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
        m_groundAssaultState[i] = GA_COLLECTING;

        for (uint8 w = 0; w < BG_AV_MAX_WING_COMMANDERS; ++w)
        {
            m_fleetQuotaReached[i][w] = false;
            m_wingCmdrState[i][w] = WC_CAPTIVE;
            m_wingCmdrGuid[i][w].Clear();
            m_activeBeaconGuid[i][w].Clear();
        }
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

    // initialize all nodes
    for (uint8 i = 0; i < BG_AV_MAX_NODES; ++i)
        InitializeNode(AVNodeIds(i));

    // setup graveyards
    GetBgMap()->GetGraveyardManager().SetGraveYardLinkTeam(BG_AV_GRAVE_MAIN_ALLIANCE, BG_AV_ZONE_MAIN, ALLIANCE);
    GetBgMap()->GetGraveyardManager().SetGraveYardLinkTeam(BG_AV_GRAVE_MAIN_HORDE, BG_AV_ZONE_MAIN, HORDE);

    m_mineYellTimer = BG_AV_MINE_YELL;

    sLog.outBasic("BattleGroundAV::Reset: ClassicMode=%u Reinforcements=%u CapTime=%us WarMachine=%u NpcMult=%.2f QuotaScale=%u%% SwellMode=%u",
        m_cfgClassicMode, uint32(m_cfgReinforcements), m_cfgCapTimeMs / IN_MILLISECONDS,
        uint32(m_cfgWarMachine), m_cfgNpcStrengthMult, m_cfgQuotaScale, m_cfgSwellOfSoulsMode);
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
            return m_wingCmdrState[teamIdx][0] == WC_AT_BASE && m_teamQuestStatus[teamIdx][1] < ScaledQuota(120);
        case AV_COND_WC1_AT_BASE_COLLECT:
            return m_wingCmdrState[teamIdx][1] == WC_AT_BASE && m_teamQuestStatus[teamIdx][2] < ScaledQuota(60);
        case AV_COND_WC2_AT_BASE_COLLECT:
            return m_wingCmdrState[teamIdx][2] == WC_AT_BASE && m_teamQuestStatus[teamIdx][3] < ScaledQuota(30);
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
    }
    else
        m_elemPosSyncTimer -= diff;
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
