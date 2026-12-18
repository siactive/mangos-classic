/* This file is part of the ScriptDev2 Project. See AUTHORS file for Copyright information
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

/* ScriptData
SDName: Battleground_AV
SD%Complete: 100
SDComment: Alterac Valley Epic 2005 Phase 2+3: Ivus & Lokholar, Arch Druid Renferal, Primalist Thurloga, Summoning Rituals, Wing Commanders & Air Strikes, Cavalry Taming & Charges, and Ground Assaults.
SDCategory: Battlegrounds
EndScriptData */

#include "AI/ScriptDevAI/include/sc_common.h"
#include "BattleGround/BattleGroundAV.h"
#include "BattleGround/BattleGroundMgr.h"
#include "Entities/GameObject.h"
#include "Grids/CellImpl.h"
#include "Grids/GridNotifiers.h"
#include "Grids/GridNotifiersImpl.h"
#include "Spells/SpellAuras.h"
#include "Server/WorldSession.h"
#include "Log/Log.h"

#include <cmath>
#include <vector>

namespace
{
    struct AvWaypoint
    {
        float x, y, z;
    };

    enum AvSummonerSpells
    {
        // Arch Druid Renferal (13442)
        SPELL_RENFERAL_THORNS           = 22128,
        SPELL_RENFERAL_MOONFIRE         = 22206,
        SPELL_RENFERAL_ENTANGLING_ROOTS = 22127,
        SPELL_RENFERAL_REJUVENATION     = 15981,

        // Primalist Thurloga (13236)
        SPELL_THURLOGA_HEALING_WAVE     = 15982,
        SPELL_THURLOGA_EARTHBIND_TOTEM  = 15786,
        SPELL_THURLOGA_CHAIN_LIGHTNING  = 16006,
        SPELL_THURLOGA_FLAME_SHOCK      = 15616,
        SPELL_THURLOGA_LIGHTNING_BOLT   = 15234,
    };

    enum AvElementalLordSpells
    {
        // Ivus the Forest Lord (13419)
        SPELL_IVUS_ENTANGLING_ROOTS     = 20654,
        SPELL_IVUS_WRATH                = 21667,
        SPELL_IVUS_STARFIRE             = 21668,
        SPELL_IVUS_MOONFIRE             = 21669,
        SPELL_IVUS_FAERIE_FIRE          = 21670,

        // Lokholar the Ice Lord (13256)
        SPELL_LOKHOLAR_FROST_NOVA       = 14907,
        SPELL_LOKHOLAR_ICE_TOMB         = 16869,
        SPELL_LOKHOLAR_FROST_SHOCK      = 19133,
        SPELL_LOKHOLAR_BLIZZARD         = 21367,
        SPELL_LOKHOLAR_FROSTBOLT        = 21369,
    };

    // Alliance Escort Path: Renferal (729.2, -78.8, 51.6) -> Dun Baldar Bridge -> Stormpike GY -> Icewing -> Stonehearth -> Alliance Circle (-203.0, -263.5, 6.67)
    static AvWaypoint const s_allianceEscortPath[] =
    {
        {  685.00f,  -68.00f, 45.00f },
        {  647.60f,  -61.20f, 41.70f },
        {  633.12f,  -67.77f, 41.39f },
        {  629.78f,  -99.92f, 40.65f },
        {  620.25f, -135.03f, 33.44f },
        {  625.31f, -191.93f, 38.78f },
        {  633.78f, -257.85f, 33.11f },
        {  638.09f, -287.84f, 30.15f },
        {  621.33f, -324.86f, 30.13f },
        {  597.59f, -336.74f, 30.29f },
        {  557.53f, -324.37f, 15.73f },
        {  517.58f, -324.73f, -1.04f },
        {  462.54f, -368.53f, -1.24f },
        {  401.92f, -389.57f, -1.24f },
        {  352.98f, -389.72f, -0.51f },
        {  315.12f, -384.08f, -0.80f },
        {  277.87f, -393.88f, 11.32f },
        {  232.21f, -406.17f, 41.25f },
        {  170.28f, -400.06f, 42.80f },
        {  123.15f, -375.13f, 42.90f },
        {   82.04f, -321.37f, 33.94f },
        {   28.13f, -302.59f, 15.08f },
        {   22.19f, -244.84f, 14.09f },
        {  -41.72f, -231.88f, 10.30f },
        { -119.03f, -245.73f,  9.13f },
        { -147.60f, -253.49f,  6.78f },
        { -203.00f, -263.50f,  6.67f },
    };

    // Horde Escort Path: Thurloga (-1319.6, -342.7, 60.3) -> verified Frostwolf Village road -> Tower Point ramp -> Iceblood -> Horde Circle (-363.5, -301.5, 9.76)
    static AvWaypoint const s_hordeEscortPath[] =
    {
        { -1242.44f, -361.62f, 59.74f },
        { -1238.08f, -364.75f, 59.37f },
        { -1210.16f, -366.52f, 55.63f },
        { -1181.12f, -360.00f, 52.45f },
        { -1160.92f, -352.50f, 51.71f },
        { -1112.80f, -338.77f, 53.49f },
        { -1081.32f, -348.20f, 54.58f },
        { -1066.70f, -361.10f, 51.39f },
        { -1047.38f, -380.34f, 51.14f },
        {  -993.78f, -397.62f, 50.09f },
        {  -934.23f, -388.41f, 48.99f },
        {  -888.68f, -365.69f, 49.37f },
        {  -828.75f, -348.59f, 50.10f },
        {  -796.76f, -340.44f, 61.58f },
        {  -773.39f, -335.63f, 66.42f },
        {  -759.77f, -342.30f, 67.22f },
        {  -748.79f, -344.15f, 66.73f },
        {  -711.44f, -362.86f, 66.75f },
        {  -653.80f, -387.04f, 62.08f },
        {  -614.14f, -396.50f, 60.86f },
        {  -618.13f, -346.85f, 55.22f },
        {  -579.70f, -315.04f, 46.35f },
        {  -544.32f, -335.20f, 37.65f },
        {  -486.03f, -344.50f, 29.48f },
        {  -455.42f, -336.25f, 30.52f },
        {  -450.55f, -332.55f, 25.45f },
        {  -440.98f, -326.83f, 18.98f },
        {  -398.60f, -318.18f, 18.58f },
        {  -387.65f, -312.29f, 21.50f },
        {  -363.50f, -301.50f,  9.76f },
    };

    // Field of Strife staging patrol loops (~35-40y radius around each summoning circle)
    static AvWaypoint const s_ivusStagingLoop[] =
    {
        { -206.65f, -264.66f,  6.67f },
        { -171.29f, -266.57f,  9.07f },
        { -206.65f, -238.00f,  6.67f },
        { -244.92f, -272.52f,  6.67f },
        { -206.65f, -294.00f,  6.67f },
    };

    static AvWaypoint const s_lokholarStagingLoop[] =
    {
        { -360.26f, -299.91f,  9.76f },
        { -325.00f, -290.00f,  7.50f },
        { -294.67f, -283.62f,  6.67f },
        { -335.00f, -315.00f,  9.00f },
        { -387.65f, -312.29f, 21.50f },
    };

    // Ivus Assault March: Alliance Circle -> Field of Strife -> Horde Circle -> Iceblood -> Tower Point -> Frostwolf Village -> Frostwolf Keep courtyard
    static AvWaypoint const s_ivusMarchPath[] =
    {
        {  -244.92f, -272.52f,  6.67f },
        {  -294.67f, -283.62f,  6.67f },
        {  -360.26f, -299.91f,  9.76f },
        {  -387.65f, -312.29f, 21.50f },
        {  -398.60f, -318.18f, 18.58f },
        {  -440.98f, -326.83f, 18.98f },
        {  -450.55f, -332.55f, 25.45f },
        {  -455.42f, -336.25f, 30.52f },
        {  -486.03f, -344.50f, 29.48f },
        {  -544.32f, -335.20f, 37.65f },
        {  -579.70f, -315.04f, 46.35f },
        {  -618.13f, -346.85f, 55.22f },
        {  -614.14f, -396.50f, 60.86f },
        {  -653.80f, -387.04f, 62.08f },
        {  -711.44f, -362.86f, 66.75f },
        {  -748.79f, -344.15f, 66.73f },
        {  -759.77f, -342.30f, 67.22f },
        {  -773.39f, -335.63f, 66.42f },
        {  -796.76f, -340.44f, 61.58f },
        {  -828.75f, -348.59f, 50.10f },
        {  -888.68f, -365.69f, 49.37f },
        {  -934.23f, -388.41f, 48.99f },
        {  -993.78f, -397.62f, 50.09f },
        { -1047.38f, -380.34f, 51.14f },
        { -1066.70f, -361.10f, 51.39f },
        { -1081.32f, -348.20f, 54.58f },
        { -1112.80f, -338.77f, 53.49f },
        { -1160.92f, -352.50f, 51.71f },
        { -1181.12f, -360.00f, 52.45f },
        { -1210.16f, -366.52f, 55.63f },
        { -1238.08f, -364.75f, 59.37f },
        { -1242.44f, -361.62f, 59.74f },
        { -1246.25f, -350.16f, 59.49f },
        { -1238.46f, -325.95f, 60.08f },
        { -1216.36f, -296.15f, 70.05f },
        { -1207.09f, -259.72f, 72.69f },
        { -1236.28f, -251.08f, 73.33f },
        { -1257.24f, -272.39f, 72.93f },
        { -1278.52f, -288.09f, 86.47f },
        { -1320.18f, -289.81f, 90.47f },
        { -1344.61f, -291.55f, 90.84f },
    };

    // Lokholar Assault March: Horde Circle -> Field of Strife -> Alliance Circle -> Stonehearth -> Icewing -> Stormpike GY -> Dun Baldar Bridge -> Aid Station
    static AvWaypoint const s_lokholarMarchPath[] =
    {
        { -294.67f, -283.62f,  6.67f },
        { -244.92f, -272.52f,  6.67f },
        { -206.65f, -264.66f,  6.67f },
        { -147.60f, -253.49f,  6.78f },
        { -119.03f, -245.73f,  9.13f },
        {  -41.72f, -231.88f, 10.30f },
        {   22.19f, -244.84f, 14.09f },
        {   28.13f, -302.59f, 15.08f },
        {   82.04f, -321.37f, 33.94f },
        {  123.15f, -375.13f, 42.90f },
        {  170.28f, -400.06f, 42.80f },
        {  232.21f, -406.17f, 41.25f },
        {  277.87f, -393.88f, 11.32f },
        {  315.12f, -384.08f, -0.80f },
        {  352.98f, -389.72f, -0.51f },
        {  401.92f, -389.57f, -1.24f },
        {  462.54f, -368.53f, -1.24f },
        {  517.58f, -324.73f, -1.04f },
        {  557.53f, -324.37f, 15.73f },
        {  597.59f, -336.74f, 30.29f },
        {  621.33f, -324.86f, 30.13f },
        {  638.09f, -287.84f, 30.15f },
        {  633.78f, -257.85f, 33.11f },
        {  625.31f, -191.93f, 38.78f },
        {  620.25f, -135.03f, 33.44f },
        {  629.78f,  -99.92f, 40.65f },
        {  633.12f,  -67.77f, 41.39f },
        {  648.59f,  -33.87f, 47.16f },
    };

    static AvWaypoint const s_ivusBasePatrol[] =
    {
        { -1344.61f, -291.55f, 90.84f },
        { -1320.18f, -289.81f, 90.47f },
        { -1353.15f, -296.18f, 90.64f },
    };

    static AvWaypoint const s_lokholarBasePatrol[] =
    {
        { 648.59f, -33.87f, 47.16f },
        { 633.12f, -67.77f, 41.39f },
        { 640.40f, -32.02f, 46.23f },
    };

    static BattleGroundAV* GetAV(WorldObject const* obj)
    {
        if (!obj || !obj->GetMap() || !obj->GetMap()->IsBattleGround())
            return nullptr;
        BattleGround* bg = static_cast<BattleGroundMap*>(obj->GetMap())->GetBG();
        if (!bg || bg->GetTypeId() != BATTLEGROUND_AV)
            return nullptr;
        return static_cast<BattleGroundAV*>(bg);
    }

    static float ResolveGroundZ(Map const* map, float x, float y, float fallbackZ)
    {
        if (!map)
            return fallbackZ;
        float const h = map->GetHeight(x, y, fallbackZ + 5.0f);
        if (h > INVALID_HEIGHT && std::fabs(h - fallbackZ) < 15.0f)
            return h;
        return fallbackZ;
    }
}

/*######
## npc_av_elemental_summoner (13442 Arch Druid Renferal / 13236 Primalist Thurloga)
######*/

struct npc_av_elemental_summonerAI : public ScriptedAI
{
    enum SummonerMode : uint8
    {
        SUMMONER_IDLE      = 0,
        SUMMONER_ESCORTING = 1,
        SUMMONER_RITUAL    = 2,
    };

    explicit npc_av_elemental_summonerAI(Creature* pCreature)
        : ScriptedAI(pCreature),
          m_isAlliance(pCreature->GetEntry() == BG_AV_NPC_ARCH_DRUID_RENFERAL),
          m_team(m_isAlliance ? TEAM_INDEX_ALLIANCE : TEAM_INDEX_HORDE),
          m_mode(SUMMONER_IDLE),
          m_wpIndex(0),
          m_anchorX(pCreature->GetPositionX()),
          m_anchorY(pCreature->GetPositionY()),
          m_anchorZ(pCreature->GetPositionZ()),
          m_combatAnchorX(pCreature->GetPositionX()),
          m_combatAnchorY(pCreature->GetPositionY()),
          m_combatAnchorZ(pCreature->GetPositionZ()),
          m_lastOocX(pCreature->GetPositionX()),
          m_lastOocY(pCreature->GetPositionY()),
          m_stuckMs(0),
          m_triedDirectMove(false),
          m_consecutiveStuckSkips(0),
          m_moveWatchdogTimer(1500),
          m_channelTimer(2000),
          m_spell1Timer(0),
          m_spell2Timer(0),
          m_spell3Timer(0),
          m_spell4Timer(0),
          m_spell5Timer(0)
    {
        ResetCombatTimers();
    }

    void Reset() override
    {
        ResetCombatTimers();
    }

    void ResetCombatTimers()
    {
        if (m_isAlliance)
        {
            m_spell1Timer = 2000;  // Thorns
            m_spell2Timer = 5000;  // Moonfire
            m_spell3Timer = 10000; // Entangling Roots
            m_spell4Timer = 12000; // Rejuvenation
            m_spell5Timer = 0;
        }
        else
        {
            m_spell1Timer = 10000; // Healing Wave
            m_spell2Timer = 14000; // Earthbind Totem
            m_spell3Timer = 8000;  // Chain Lightning
            m_spell4Timer = 6000;  // Flame Shock
            m_spell5Timer = 3000;  // Lightning Bolt
        }
    }

    void GetEscortPath(AvWaypoint const*& path, uint32& count) const
    {
        if (m_isAlliance)
        {
            path = s_allianceEscortPath;
            count = uint32(sizeof(s_allianceEscortPath) / sizeof(s_allianceEscortPath[0]));
        }
        else
        {
            path = s_hordeEscortPath;
            count = uint32(sizeof(s_hordeEscortPath) / sizeof(s_hordeEscortPath[0]));
        }
    }

    void ResetStuckTracker(bool clearConsecutive = false)
    {
        m_lastOocX = m_creature->GetPositionX();
        m_lastOocY = m_creature->GetPositionY();
        m_stuckMs = 0;
        m_triedDirectMove = false;
        if (clearConsecutive)
            m_consecutiveStuckSkips = 0;
    }

    void MoveToCurrentWaypoint(bool generatePath = true)
    {
        AvWaypoint const* path = nullptr;
        uint32 count = 0;
        GetEscortPath(path, count);

        if (m_wpIndex >= count)
            return;

        AvWaypoint const& wp = path[m_wpIndex];
        float const z = ResolveGroundZ(m_creature->GetMap(), wp.x, wp.y, wp.z);
        m_anchorX = wp.x;
        m_anchorY = wp.y;
        m_anchorZ = z;

        m_creature->SetWalk(false);
        m_creature->GetMotionMaster()->Clear(false, true);
        m_creature->GetMotionMaster()->MovePoint(m_wpIndex, wp.x, wp.y, z, FORCED_MOVEMENT_RUN, generatePath);
    }

    void MoveToRitualPosition()
    {
        AvWaypoint const* path = nullptr;
        uint32 count = 0;
        GetEscortPath(path, count);
        if (!count)
            return;

        AvWaypoint const& stand = path[count - 1];
        float const z = ResolveGroundZ(m_creature->GetMap(), stand.x, stand.y, stand.z);
        m_anchorX = stand.x;
        m_anchorY = stand.y;
        m_anchorZ = z;

        if (m_creature->GetDistance(stand.x, stand.y, z) > 4.0f)
        {
            m_creature->SetWalk(false);
            m_creature->GetMotionMaster()->Clear(false, true);
            m_creature->GetMotionMaster()->MovePoint(999, stand.x, stand.y, z, FORCED_MOVEMENT_RUN, true);
        }
    }

    void EnterEvadeMode() override
    {
        if (m_mode == SUMMONER_ESCORTING || m_mode == SUMMONER_RITUAL)
        {
            // Never teleport/run back to Dun Baldar or Frostwolf Keep during escort or ritual
            m_creature->CombatStopWithPets(true);
            m_creature->getThreatManager().clearReferences();
            m_creature->RemoveAllAurasOnEvade();
            ResetCombatTimers();
            ResetStuckTracker(true);

            if (m_mode == SUMMONER_ESCORTING)
                MoveToCurrentWaypoint();
            else
                MoveToRitualPosition();
            return;
        }

        ScriptedAI::EnterEvadeMode();
    }

    void ReceiveAIEvent(AIEventType eventType, Unit* /*sender*/, Unit* /*invoker*/, uint32 /*miscValue*/) override
    {
        if (eventType == AI_EVENT_CUSTOM_A)
        {
            m_mode = SUMMONER_ESCORTING;
            m_wpIndex = 0;
            m_moveWatchdogTimer = 1500;
            ResetStuckTracker(true);
            SetReactState(REACT_DEFENSIVE);
            m_creature->SetWalk(false);
            DoBroadcastText(m_isAlliance ? BCT_RENFERAL_ESCORT_START : BCT_THURLOGA_ESCORT_START, m_creature);
            MoveToCurrentWaypoint();
        }
        else if (eventType == AI_EVENT_CUSTOM_B)
        {
            m_mode = SUMMONER_IDLE;
            m_wpIndex = 0;
            m_anchorX = m_creature->GetPositionX();
            m_anchorY = m_creature->GetPositionY();
            m_anchorZ = m_creature->GetPositionZ();
            ResetStuckTracker(true);
            SetReactState(REACT_DEFENSIVE);
            ResetCombatTimers();
        }
    }

    void MovementInform(uint32 uiMotionType, uint32 uiPointId) override
    {
        if (uiMotionType != POINT_MOTION_TYPE || m_mode != SUMMONER_ESCORTING)
            return;

        if (uiPointId != m_wpIndex)
            return;

        AvWaypoint const* path = nullptr;
        uint32 count = 0;
        GetEscortPath(path, count);

        ResetStuckTracker(true);
        ++m_wpIndex;
        if (m_wpIndex >= count)
        {
            m_mode = SUMMONER_RITUAL;
            m_channelTimer = 1500;
            if (BattleGroundAV* av = GetAV(m_creature))
                av->OnElementalSummonerArrived(m_team);
        }
        else
        {
            MoveToCurrentWaypoint();
        }
    }

    void Aggro(Unit* /*pWho*/) override
    {
        ResetStuckTracker(false);
        if (m_mode == SUMMONER_RITUAL)
        {
            m_combatAnchorX = m_anchorX;
            m_combatAnchorY = m_anchorY;
            m_combatAnchorZ = m_anchorZ;
        }
        else
        {
            m_combatAnchorX = m_creature->GetPositionX();
            m_combatAnchorY = m_creature->GetPositionY();
            m_combatAnchorZ = m_creature->GetPositionZ();
        }
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        m_mode = SUMMONER_IDLE;
        if (BattleGroundAV* av = GetAV(m_creature))
            av->OnElementalSummonerDied(m_team);
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        // Defensive combat handling
        if (m_creature->SelectHostileTarget() && m_creature->GetVictim())
        {
            if ((m_mode == SUMMONER_ESCORTING || m_mode == SUMMONER_RITUAL) &&
                m_creature->GetDistance(m_combatAnchorX, m_combatAnchorY, m_combatAnchorZ) > 35.0f)
            {
                EnterEvadeMode();
                return;
            }

            Unit* victim = m_creature->GetVictim();
            if (m_isAlliance)
            {
                if (m_spell1Timer <= uiDiff)
                {
                    if (!m_creature->HasAura(SPELL_RENFERAL_THORNS))
                        DoCastSpellIfCan(m_creature, SPELL_RENFERAL_THORNS);
                    m_spell1Timer = 30000;
                }
                else
                    m_spell1Timer -= uiDiff;

                if (m_spell4Timer <= uiDiff)
                {
                    if (m_creature->GetHealthPercent() < 75.0f && DoCastSpellIfCan(m_creature, SPELL_RENFERAL_REJUVENATION) == CAST_OK)
                        m_spell4Timer = 15000;
                }
                else
                    m_spell4Timer -= uiDiff;

                if (m_spell3Timer <= uiDiff)
                {
                    if (DoCastSpellIfCan(victim, SPELL_RENFERAL_ENTANGLING_ROOTS) == CAST_OK)
                        m_spell3Timer = 14000;
                }
                else
                    m_spell3Timer -= uiDiff;

                if (m_spell2Timer <= uiDiff)
                {
                    if (DoCastSpellIfCan(victim, SPELL_RENFERAL_MOONFIRE) == CAST_OK)
                        m_spell2Timer = 8000;
                }
                else
                    m_spell2Timer -= uiDiff;
            }
            else
            {
                if (m_spell1Timer <= uiDiff)
                {
                    if (m_creature->GetHealthPercent() < 65.0f && DoCastSpellIfCan(m_creature, SPELL_THURLOGA_HEALING_WAVE) == CAST_OK)
                        m_spell1Timer = 12000;
                }
                else
                    m_spell1Timer -= uiDiff;

                if (m_spell2Timer <= uiDiff)
                {
                    if (m_creature->IsWithinDistInMap(victim, 12.0f) && DoCastSpellIfCan(m_creature, SPELL_THURLOGA_EARTHBIND_TOTEM) == CAST_OK)
                        m_spell2Timer = 18000;
                }
                else
                    m_spell2Timer -= uiDiff;

                if (m_spell3Timer <= uiDiff)
                {
                    if (DoCastSpellIfCan(victim, SPELL_THURLOGA_CHAIN_LIGHTNING) == CAST_OK)
                        m_spell3Timer = 10000;
                }
                else
                    m_spell3Timer -= uiDiff;

                if (m_spell4Timer <= uiDiff)
                {
                    if (DoCastSpellIfCan(victim, SPELL_THURLOGA_FLAME_SHOCK) == CAST_OK)
                        m_spell4Timer = 9000;
                }
                else
                    m_spell4Timer -= uiDiff;

                if (m_spell5Timer <= uiDiff)
                {
                    if (DoCastSpellIfCan(victim, SPELL_THURLOGA_LIGHTNING_BOLT) == CAST_OK)
                        m_spell5Timer = 4000;
                }
                else
                    m_spell5Timer -= uiDiff;
            }

            DoMeleeAttackIfReady();
            return;
        }

        // OOC escort watchdog / ritual channel maintenance
        if (m_mode == SUMMONER_ESCORTING)
        {
            if (m_moveWatchdogTimer <= uiDiff)
            {
                m_moveWatchdogTimer = 1500;

                AvWaypoint const* path = nullptr;
                uint32 count = 0;
                GetEscortPath(path, count);

                if (m_wpIndex < count)
                {
                    AvWaypoint const& wp = path[m_wpIndex];
                    if (m_creature->GetDistance2d(wp.x, wp.y) <= 4.5f)
                    {
                        ResetStuckTracker(true);
                        ++m_wpIndex;
                        if (m_wpIndex >= count)
                        {
                            m_mode = SUMMONER_RITUAL;
                            m_channelTimer = 1500;
                            if (BattleGroundAV* av = GetAV(m_creature))
                                av->OnElementalSummonerArrived(m_team);
                        }
                        else
                        {
                            MoveToCurrentWaypoint();
                        }
                    }
                    else if (!m_creature->hasUnitState(UNIT_STAT_NO_FREE_MOVE) && !m_creature->IsNonMeleeSpellCasted(false))
                    {
                        float const moved = m_creature->GetDistance2d(m_lastOocX, m_lastOocY);
                        m_lastOocX = m_creature->GetPositionX();
                        m_lastOocY = m_creature->GetPositionY();

                        if (moved >= 1.5f)
                        {
                            m_stuckMs = 0;
                            m_triedDirectMove = false;
                            m_consecutiveStuckSkips = 0;
                            if (m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                                MoveToCurrentWaypoint(true);
                        }
                        else
                        {
                            m_stuckMs += 1500;
                            if (m_stuckMs >= 9000)
                            {
                                float const wpZ = ResolveGroundZ(m_creature->GetMap(), wp.x, wp.y, wp.z);
                                sLog.outBasic("[EpicAV] %s stuck at wp %u/%u (pos %.1f, %.1f, %.1f -> wp %.1f, %.1f, %.1f) -> advancing.",
                                    m_isAlliance ? "Renferal" : "Thurloga", m_wpIndex, count,
                                    m_creature->GetPositionX(), m_creature->GetPositionY(), m_creature->GetPositionZ(),
                                    wp.x, wp.y, wpZ);

                                if (m_wpIndex + 1 >= count)
                                {
                                    // Final ritual stand: nudge onto stand so ritual GO and summoner align
                                    m_creature->NearTeleportTo(wp.x, wp.y, wpZ, m_creature->GetOrientation());
                                    ResetStuckTracker(true);
                                    m_wpIndex = count;
                                    m_mode = SUMMONER_RITUAL;
                                    m_channelTimer = 1500;
                                    if (BattleGroundAV* av = GetAV(m_creature))
                                        av->OnElementalSummonerArrived(m_team);
                                }
                                else if (m_consecutiveStuckSkips >= 1)
                                {
                                    // Physically wedged in geometry across multiple WPs -> step cleanly onto current verified road WP
                                    m_creature->NearTeleportTo(wp.x, wp.y, wpZ, m_creature->GetOrientation());
                                    ResetStuckTracker(true);
                                    ++m_wpIndex;
                                    MoveToCurrentWaypoint(true);
                                }
                                else
                                {
                                    ++m_consecutiveStuckSkips;
                                    ResetStuckTracker(false);
                                    ++m_wpIndex;
                                    MoveToCurrentWaypoint(true);
                                }
                            }
                            else if (m_stuckMs >= 4500 && !m_triedDirectMove)
                            {
                                m_triedDirectMove = true;
                                sLog.outDetail("[EpicAV] %s stalled 4.5s at wp %u/%u -> retrying direct move (generatePath=false).",
                                    m_isAlliance ? "Renferal" : "Thurloga", m_wpIndex, count);
                                MoveToCurrentWaypoint(false);
                            }
                            else if (m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                            {
                                MoveToCurrentWaypoint(!m_triedDirectMove);
                            }
                        }
                    }
                }
            }
            else
                m_moveWatchdogTimer -= uiDiff;
        }
        else if (m_mode == SUMMONER_RITUAL)
        {
            if (m_channelTimer <= uiDiff)
            {
                m_channelTimer = 4000;
                if (m_creature->GetDistance(m_anchorX, m_anchorY, m_anchorZ) > 6.0f)
                {
                    MoveToRitualPosition();
                }
                else if (!m_creature->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
                {
                    if (BattleGroundAV* av = GetAV(m_creature))
                    {
                        float rx = 0.0f, ry = 0.0f, rz = 0.0f;
                        av->GetElementalRitualPos(m_team, rx, ry, rz);
                        m_creature->SetFacingTo(m_creature->GetAngle(rx, ry));
                    }
                    m_creature->CastSpell(m_creature, BG_AV_SPELL_RITUAL_CHANNEL, TRIGGERED_NONE);
                }
            }
            else
                m_channelTimer -= uiDiff;
        }
    }

    bool         m_isAlliance;
    PvpTeamIndex m_team;
    SummonerMode m_mode;
    uint32       m_wpIndex;
    float        m_anchorX;
    float        m_anchorY;
    float        m_anchorZ;
    float        m_combatAnchorX;
    float        m_combatAnchorY;
    float        m_combatAnchorZ;
    float        m_lastOocX;
    float        m_lastOocY;
    uint32       m_stuckMs;
    bool         m_triedDirectMove;
    uint8        m_consecutiveStuckSkips;
    uint32       m_moveWatchdogTimer;
    uint32       m_channelTimer;

    uint32       m_spell1Timer;
    uint32       m_spell2Timer;
    uint32       m_spell3Timer;
    uint32       m_spell4Timer;
    uint32       m_spell5Timer;
};

bool GossipHello_npc_av_elemental_summoner(Player* pPlayer, Creature* pCreature)
{
    if (pCreature->isQuestGiver())
        pPlayer->PrepareQuestMenu(pCreature->GetObjectGuid());

    if (BattleGroundAV* av = GetAV(pCreature))
    {
        bool const isRenferal = (pCreature->GetEntry() == BG_AV_NPC_ARCH_DRUID_RENFERAL);
        PvpTeamIndex const npcTeam = isRenferal ? TEAM_INDEX_ALLIANCE : TEAM_INDEX_HORDE;
        PvpTeamIndex const playerTeam = GetTeamIndexByTeamId(pPlayer->GetTeam());

        if (playerTeam == npcTeam && av->GetElementalState(npcTeam) == ELEM_ESCORT_READY)
        {
            char const* optionText = isRenferal
                ? "Arch Druid Renferal, we have gathered enough Storm Crystals. Begin the march to summon Ivus the Forest Lord!"
                : "Primalist Thurloga, we have gathered enough Stormpike Blood. Begin the march to summon Lokholar the Ice Lord!";
            pPlayer->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, optionText, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        }
    }

    pPlayer->SEND_GOSSIP_MENU(pPlayer->GetGossipTextId(pCreature), pCreature->GetObjectGuid());
    return true;
}

bool GossipSelect_npc_av_elemental_summoner(Player* pPlayer, Creature* pCreature, uint32 uiSender, uint32 uiAction)
{
    if (uiSender == GOSSIP_SENDER_MAIN && uiAction == GOSSIP_ACTION_INFO_DEF + 1)
    {
        pPlayer->CLOSE_GOSSIP_MENU();
        if (BattleGroundAV* av = GetAV(pCreature))
        {
            PvpTeamIndex const npcTeam = (pCreature->GetEntry() == BG_AV_NPC_ARCH_DRUID_RENFERAL) ? TEAM_INDEX_ALLIANCE : TEAM_INDEX_HORDE;
            PvpTeamIndex const playerTeam = GetTeamIndexByTeamId(pPlayer->GetTeam());
            if (playerTeam == npcTeam)
                av->StartElementalEscort(npcTeam);
        }
        return true;
    }
    return false;
}

/*######
## boss_av_elemental_lord (13419 Ivus the Forest Lord / 13256 Lokholar the Ice Lord)
######*/

struct boss_av_elemental_lordAI : public ScriptedAI
{
    enum BossMode : uint8
    {
        BOSS_STAGING     = 0,
        BOSS_MARCHING    = 1,
        BOSS_BASE_PATROL = 2,
    };

    explicit boss_av_elemental_lordAI(Creature* pCreature)
        : ScriptedAI(pCreature),
          m_isIvus(pCreature->GetEntry() == BG_AV_NPC_IVUS_FOREST_LORD),
          m_team(m_isIvus ? TEAM_INDEX_ALLIANCE : TEAM_INDEX_HORDE),
          m_mode(BOSS_STAGING),
          m_wpIndex(0),
          m_anchorX(pCreature->GetPositionX()),
          m_anchorY(pCreature->GetPositionY()),
          m_anchorZ(pCreature->GetPositionZ()),
          m_combatAnchorX(pCreature->GetPositionX()),
          m_combatAnchorY(pCreature->GetPositionY()),
          m_combatAnchorZ(pCreature->GetPositionZ()),
          m_lastOocX(pCreature->GetPositionX()),
          m_lastOocY(pCreature->GetPositionY()),
          m_stuckMs(0),
          m_triedDirectMove(false),
          m_consecutiveStuckSkips(0),
          m_moveWatchdogTimer(2000),
          m_leashCheckTimer(1000),
          m_killYellCooldown(0),
          m_spell1Timer(0),
          m_spell2Timer(0),
          m_spell3Timer(0),
          m_spell4Timer(0),
          m_spell5Timer(0)
    {
        pCreature->SetActiveObjectState(true);
        pCreature->SetWalk(false);

        // Authentic 2005 Mode 1 asymmetry: Lokholar starts at 0.85x base HP and grows via Swell of Souls (21307)
        if (!m_isIvus)
        {
            if (BattleGroundAV* av = GetAV(pCreature))
            {
                if (av->GetSwellOfSoulsMode() == 1)
                {
                    uint32 const scaledCreateHp = uint32(std::round(std::max(1.0f, float(pCreature->GetCreateHealth()) * 0.85f)));
                    pCreature->SetCreateHealth(scaledCreateHp);
                    pCreature->UpdateMaxHealth();
                    pCreature->SetHealth(pCreature->GetMaxHealth());
                }
            }
        }

        ResetCombatTimers();
        MoveToCurrentWaypoint();
    }

    void Reset() override
    {
        ResetCombatTimers();
    }

    void ResetCombatTimers()
    {
        if (m_isIvus)
        {
            m_spell1Timer = urand(10000, 14000); // Entangling Roots (20654)
            m_spell2Timer = urand(4000, 6000);   // Wrath (21667)
            m_spell3Timer = urand(10000, 14000); // Starfire (21668)
            m_spell4Timer = urand(6000, 9000);   // Moonfire (21669)
            m_spell5Timer = urand(12000, 16000); // Faerie Fire (21670)
        }
        else
        {
            m_spell1Timer = urand(12000, 16000); // Frost Nova (14907)
            m_spell2Timer = urand(14000, 18000); // Ice Tomb (16869)
            m_spell3Timer = urand(7000, 10000);  // Frost Shock (19133)
            m_spell4Timer = urand(12000, 16000); // Blizzard (21367)
            m_spell5Timer = urand(4000, 6000);   // Frostbolt (21369)
        }
    }

    void GetActivePath(AvWaypoint const*& path, uint32& count) const
    {
        if (m_mode == BOSS_STAGING)
        {
            if (m_isIvus)
            {
                path = s_ivusStagingLoop;
                count = uint32(sizeof(s_ivusStagingLoop) / sizeof(s_ivusStagingLoop[0]));
            }
            else
            {
                path = s_lokholarStagingLoop;
                count = uint32(sizeof(s_lokholarStagingLoop) / sizeof(s_lokholarStagingLoop[0]));
            }
        }
        else if (m_mode == BOSS_MARCHING)
        {
            if (m_isIvus)
            {
                path = s_ivusMarchPath;
                count = uint32(sizeof(s_ivusMarchPath) / sizeof(s_ivusMarchPath[0]));
            }
            else
            {
                path = s_lokholarMarchPath;
                count = uint32(sizeof(s_lokholarMarchPath) / sizeof(s_lokholarMarchPath[0]));
            }
        }
        else
        {
            if (m_isIvus)
            {
                path = s_ivusBasePatrol;
                count = uint32(sizeof(s_ivusBasePatrol) / sizeof(s_ivusBasePatrol[0]));
            }
            else
            {
                path = s_lokholarBasePatrol;
                count = uint32(sizeof(s_lokholarBasePatrol) / sizeof(s_lokholarBasePatrol[0]));
            }
        }
    }

    void ResetStuckTracker(bool clearConsecutive = false)
    {
        m_lastOocX = m_creature->GetPositionX();
        m_lastOocY = m_creature->GetPositionY();
        m_stuckMs = 0;
        m_triedDirectMove = false;
        if (clearConsecutive)
            m_consecutiveStuckSkips = 0;
    }

    void MoveToCurrentWaypoint(bool generatePath = true)
    {
        AvWaypoint const* path = nullptr;
        uint32 count = 0;
        GetActivePath(path, count);
        if (!count)
            return;

        if (m_wpIndex >= count)
            m_wpIndex = count - 1;

        AvWaypoint const& wp = path[m_wpIndex];
        float const z = ResolveGroundZ(m_creature->GetMap(), wp.x, wp.y, wp.z);
        m_anchorX = wp.x;
        m_anchorY = wp.y;
        m_anchorZ = z;

        m_creature->SetWalk(false);
        m_creature->GetMotionMaster()->Clear(false, true);
        m_creature->GetMotionMaster()->MovePoint(m_wpIndex, wp.x, wp.y, z, FORCED_MOVEMENT_RUN, generatePath);
    }

    void AdvanceWaypoint()
    {
        AvWaypoint const* path = nullptr;
        uint32 count = 0;
        GetActivePath(path, count);
        if (!count)
            return;

        ++m_wpIndex;
        if (m_mode == BOSS_STAGING)
        {
            m_wpIndex %= count;
        }
        else if (m_mode == BOSS_MARCHING)
        {
            if (m_wpIndex >= count)
            {
                m_mode = BOSS_BASE_PATROL;
                m_wpIndex = 0;
                if (m_isIvus)
                {
                    if (BattleGroundAV* av = GetAV(m_creature))
                        av->SendBcdToAll(BCT_IVUS_BASE_ASSAULT, CHAT_MSG_MONSTER_YELL, m_creature);
                }
                sLog.outBasic("[EpicAV] %s reached enemy fortress courtyard -> BOSS_BASE_PATROL.",
                    m_isIvus ? "Ivus the Forest Lord" : "Lokholar the Ice Lord");
            }
        }
        else
        {
            m_wpIndex %= count;
        }

        MoveToCurrentWaypoint();
    }

    void SoftDropCombatAndResume()
    {
        // Anti-evade-loop guard: never heal back to full HP or strip Swell of Souls / friendly buffs
        m_creature->CombatStopWithPets(true);
        m_creature->getThreatManager().clearReferences();
        ResetCombatTimers();
        ResetStuckTracker(true);
        MoveToCurrentWaypoint();
    }

    void EnterEvadeMode() override
    {
        SoftDropCombatAndResume();
    }

    void Aggro(Unit* /*pWho*/) override
    {
        ResetStuckTracker(false);
        m_combatAnchorX = m_creature->GetPositionX();
        m_combatAnchorY = m_creature->GetPositionY();
        m_combatAnchorZ = m_creature->GetPositionZ();
    }

    void MoveInLineOfSight(Unit* pWho) override
    {
        if (!pWho || !pWho->IsAlive() || m_creature->GetVictim())
            return;

        // Engage players, player-controlled pets, and the opposing Elemental Lord (ignore passive road guards/wildlife)
        bool const validTargetType = pWho->IsPlayer() || pWho->IsControlledByPlayer() ||
            pWho->GetEntry() == BG_AV_NPC_IVUS_FOREST_LORD || pWho->GetEntry() == BG_AV_NPC_LOKHOLAR_ICE_LORD;
        if (!validTargetType)
            return;

        if (!m_creature->CanAttackOnSight(pWho))
            return;

        if (!m_creature->IsWithinDistInMap(pWho, 35.0f))
            return;

        if (!m_creature->IsWithinLOSInMap(pWho))
            return;

        AttackStart(pWho);
    }

    void ReceiveAIEvent(AIEventType eventType, Unit* /*sender*/, Unit* /*invoker*/, uint32 /*miscValue*/) override
    {
        if (eventType == AI_EVENT_CUSTOM_A && m_mode == BOSS_STAGING)
        {
            m_mode = BOSS_MARCHING;
            m_wpIndex = 0;
            ResetStuckTracker(true);
            if (!m_creature->GetVictim())
                MoveToCurrentWaypoint();
            else
            {
                AvWaypoint const* path = nullptr;
                uint32 count = 0;
                GetActivePath(path, count);
                if (count)
                {
                    m_anchorX = path[0].x;
                    m_anchorY = path[0].y;
                    m_anchorZ = ResolveGroundZ(m_creature->GetMap(), path[0].x, path[0].y, path[0].z);
                }
            }
        }
    }

    void MovementInform(uint32 uiMotionType, uint32 uiPointId) override
    {
        if (uiMotionType != POINT_MOTION_TYPE || uiPointId != m_wpIndex)
            return;

        if (m_creature->GetVictim())
            return;

        ResetStuckTracker(true);
        AdvanceWaypoint();
    }

    void KilledUnit(Unit* pVictim) override
    {
        if (!pVictim || !pVictim->IsPlayer())
            return;

        BattleGroundAV* av = GetAV(m_creature);
        if (!av)
            return;

        uint32 const swellMode = av->GetSwellOfSoulsMode();
        bool const allowSwell = (swellMode == 2) || (swellMode == 1 && !m_isIvus);
        if (!allowSwell)
            return;

        m_creature->CastSpell(m_creature, BG_AV_SPELL_SWELL_OF_SOULS, TRIGGERED_OLD_TRIGGERED);

        SpellAuraHolder* holder = m_creature->GetSpellAuraHolder(BG_AV_SPELL_SWELL_OF_SOULS);
        uint32 const stacks = holder ? holder->GetStackAmount() : 1;

        if (!m_isIvus && m_killYellCooldown == 0 && (stacks == 1 || stacks == 5 || stacks >= 10 || urand(0, 2) == 0))
        {
            DoBroadcastText(BCT_LOKHOLAR_KILL, m_creature);
            m_killYellCooldown = 15000;
        }

        sLog.outBasic("[EpicAV] %s gained Swell of Souls (21307) on player kill %s (stacks=%u/10).",
            m_isIvus ? "Ivus" : "Lokholar", pVictim->GetName(), stacks);
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        if (BattleGroundAV* av = GetAV(m_creature))
            av->OnElementalBossDied(m_team);
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        if (m_killYellCooldown)
            m_killYellCooldown = (m_killYellCooldown <= uiDiff) ? 0 : (m_killYellCooldown - uiDiff);

        if (m_creature->SelectHostileTarget() && m_creature->GetVictim())
        {
            // Anti-kite 60y anchor leash (drop kiter / soft-resume without full-HP evade reset!)
            if (m_leashCheckTimer <= uiDiff)
            {
                m_leashCheckTimer = 1000;
                Unit* victim = m_creature->GetVictim();
                bool const victimTooFar = victim->GetDistance(m_combatAnchorX, m_combatAnchorY, m_combatAnchorZ) > 60.0f;
                bool const selfTooFar = m_creature->GetDistance(m_combatAnchorX, m_combatAnchorY, m_combatAnchorZ) > 70.0f;
                if (victimTooFar || selfTooFar)
                {
                    // Prune all distant kiters (> 60y from combat anchor) from threat so SelectHostileTarget picks an in-range fighter
                    std::vector<Unit*> outOfRange;
                    if (victimTooFar)
                        outOfRange.push_back(victim);
                    Unit* replacement = nullptr;
                    float bestDist = 55.0f;
                    ThreatList const& tList = m_creature->getThreatManager().getThreatList();
                    for (HostileReference const* ref : tList)
                    {
                        Unit* candidate = ref ? ref->getTarget() : nullptr;
                        if (!candidate || candidate == victim)
                            continue;
                        float const d = candidate->GetDistance(m_combatAnchorX, m_combatAnchorY, m_combatAnchorZ);
                        if (!candidate->IsAlive() || d > 60.0f)
                            outOfRange.push_back(candidate);
                        else if (d <= bestDist)
                        {
                            bestDist = d;
                            replacement = candidate;
                        }
                    }

                    for (Unit* dropped : outOfRange)
                        m_creature->getThreatManager().modifyThreatPercent(dropped, -101);

                    if (!selfTooFar && replacement)
                        AttackStart(replacement);
                    else
                    {
                        SoftDropCombatAndResume();
                        return;
                    }
                }
            }
            else
                m_leashCheckTimer -= uiDiff;

            Unit* victim = m_creature->GetVictim();
            if (!victim)
                return;
            if (m_isIvus)
            {
                if (m_spell1Timer <= uiDiff)
                {
                    Unit* target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, SPELL_IVUS_ENTANGLING_ROOTS, SELECT_FLAG_PLAYER);
                    if (!target)
                        target = victim;
                    if (DoCastSpellIfCan(target, SPELL_IVUS_ENTANGLING_ROOTS) == CAST_OK)
                        m_spell1Timer = urand(12000, 16000);
                }
                else
                    m_spell1Timer -= uiDiff;

                if (m_spell3Timer <= uiDiff)
                {
                    Unit* target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, SPELL_IVUS_STARFIRE, SELECT_FLAG_PLAYER);
                    if (!target)
                        target = victim;
                    if (DoCastSpellIfCan(target, SPELL_IVUS_STARFIRE) == CAST_OK)
                        m_spell3Timer = urand(10000, 14000);
                }
                else
                    m_spell3Timer -= uiDiff;

                if (m_spell4Timer <= uiDiff)
                {
                    Unit* target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, SPELL_IVUS_MOONFIRE, SELECT_FLAG_PLAYER);
                    if (!target)
                        target = victim;
                    if (DoCastSpellIfCan(target, SPELL_IVUS_MOONFIRE) == CAST_OK)
                        m_spell4Timer = urand(7000, 10000);
                }
                else
                    m_spell4Timer -= uiDiff;

                if (m_spell5Timer <= uiDiff)
                {
                    if (DoCastSpellIfCan(victim, SPELL_IVUS_FAERIE_FIRE) == CAST_OK)
                        m_spell5Timer = urand(14000, 18000);
                }
                else
                    m_spell5Timer -= uiDiff;

                if (m_spell2Timer <= uiDiff)
                {
                    if (DoCastSpellIfCan(victim, SPELL_IVUS_WRATH) == CAST_OK)
                        m_spell2Timer = urand(4000, 6000);
                }
                else
                    m_spell2Timer -= uiDiff;
            }
            else
            {
                if (m_spell1Timer <= uiDiff)
                {
                    if (m_creature->IsWithinDistInMap(victim, 10.0f) && DoCastSpellIfCan(m_creature, SPELL_LOKHOLAR_FROST_NOVA) == CAST_OK)
                        m_spell1Timer = urand(14000, 18000);
                }
                else
                    m_spell1Timer -= uiDiff;

                if (m_spell2Timer <= uiDiff)
                {
                    Unit* target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, SPELL_LOKHOLAR_ICE_TOMB, SELECT_FLAG_PLAYER);
                    if (!target)
                        target = victim;
                    if (DoCastSpellIfCan(target, SPELL_LOKHOLAR_ICE_TOMB) == CAST_OK)
                        m_spell2Timer = urand(16000, 20000);
                }
                else
                    m_spell2Timer -= uiDiff;

                if (m_spell4Timer <= uiDiff)
                {
                    Unit* target = m_creature->SelectAttackingTarget(ATTACKING_TARGET_RANDOM, 0, SPELL_LOKHOLAR_BLIZZARD, SELECT_FLAG_PLAYER);
                    if (!target)
                        target = victim;
                    if (DoCastSpellIfCan(target, SPELL_LOKHOLAR_BLIZZARD) == CAST_OK)
                        m_spell4Timer = urand(12000, 16000);
                }
                else
                    m_spell4Timer -= uiDiff;

                if (m_spell3Timer <= uiDiff)
                {
                    if (DoCastSpellIfCan(victim, SPELL_LOKHOLAR_FROST_SHOCK) == CAST_OK)
                        m_spell3Timer = urand(7000, 10000);
                }
                else
                    m_spell3Timer -= uiDiff;

                if (m_spell5Timer <= uiDiff)
                {
                    if (DoCastSpellIfCan(victim, SPELL_LOKHOLAR_FROSTBOLT) == CAST_OK)
                        m_spell5Timer = urand(4000, 6000);
                }
                else
                    m_spell5Timer -= uiDiff;
            }

            DoMeleeAttackIfReady();
            return;
        }

        // OOC staging patrol / road assault march watchdog
        if (m_moveWatchdogTimer <= uiDiff)
        {
            m_moveWatchdogTimer = 1500;

            AvWaypoint const* path = nullptr;
            uint32 count = 0;
            GetActivePath(path, count);
            if (count && m_wpIndex < count)
            {
                AvWaypoint const& wp = path[m_wpIndex];
                if (m_creature->GetDistance2d(wp.x, wp.y) <= 5.5f)
                {
                    ResetStuckTracker(true);
                    AdvanceWaypoint();
                }
                else if (!m_creature->hasUnitState(UNIT_STAT_NO_FREE_MOVE) && !m_creature->IsNonMeleeSpellCasted(false))
                {
                    float const moved = m_creature->GetDistance2d(m_lastOocX, m_lastOocY);
                    m_lastOocX = m_creature->GetPositionX();
                    m_lastOocY = m_creature->GetPositionY();

                    if (moved >= 1.5f)
                    {
                        m_stuckMs = 0;
                        m_triedDirectMove = false;
                        m_consecutiveStuckSkips = 0;
                        if (m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                            MoveToCurrentWaypoint(true);
                    }
                    else
                    {
                        m_stuckMs += 1500;
                        if (m_stuckMs >= 9000)
                        {
                            float const wpZ = ResolveGroundZ(m_creature->GetMap(), wp.x, wp.y, wp.z);
                            sLog.outBasic("[EpicAV] %s stuck at wp %u/%u (pos %.1f, %.1f, %.1f -> wp %.1f, %.1f, %.1f) -> advancing.",
                                m_isIvus ? "Ivus" : "Lokholar", m_wpIndex, count,
                                m_creature->GetPositionX(), m_creature->GetPositionY(), m_creature->GetPositionZ(),
                                wp.x, wp.y, wpZ);

                            if (m_consecutiveStuckSkips >= 1)
                            {
                                m_creature->NearTeleportTo(wp.x, wp.y, wpZ, m_creature->GetOrientation());
                                ResetStuckTracker(true);
                                AdvanceWaypoint();
                            }
                            else
                            {
                                ++m_consecutiveStuckSkips;
                                ResetStuckTracker(false);
                                AdvanceWaypoint();
                            }
                        }
                        else if (m_stuckMs >= 4500 && !m_triedDirectMove)
                        {
                            m_triedDirectMove = true;
                            sLog.outDetail("[EpicAV] %s stalled 4.5s at wp %u/%u -> retrying direct move (generatePath=false).",
                                m_isIvus ? "Ivus" : "Lokholar", m_wpIndex, count);
                            MoveToCurrentWaypoint(false);
                        }
                        else if (m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                        {
                            MoveToCurrentWaypoint(!m_triedDirectMove);
                        }
                    }
                }
            }
        }
        else
            m_moveWatchdogTimer -= uiDiff;
    }

    bool         m_isIvus;
    PvpTeamIndex m_team;
    BossMode     m_mode;
    uint32       m_wpIndex;
    float        m_anchorX;
    float        m_anchorY;
    float        m_anchorZ;
    float        m_combatAnchorX;
    float        m_combatAnchorY;
    float        m_combatAnchorZ;
    float        m_lastOocX;
    float        m_lastOocY;
    uint32       m_stuckMs;
    bool         m_triedDirectMove;
    uint8        m_consecutiveStuckSkips;
    uint32       m_moveWatchdogTimer;
    uint32       m_leashCheckTimer;
    uint32       m_killYellCooldown;

    uint32       m_spell1Timer;
    uint32       m_spell2Timer;
    uint32       m_spell3Timer;
    uint32       m_spell4Timer;
    uint32       m_spell5Timer;
};

/*######
## event_av_summon_elemental (Events 7268 Ivus / 7060 Lokholar)
######*/

bool ProcessEventId_event_av_summon_elemental(uint32 uiEventId, Object* pSource, Object* /*pTarget*/, bool bIsStart)
{
    if (!bIsStart || !pSource || !pSource->isType(TYPEMASK_WORLDOBJECT))
        return false;

    BattleGroundAV* av = GetAV(static_cast<WorldObject*>(pSource));
    if (!av)
        return false;

    if (uiEventId == BG_AV_EVENT_SUMMON_IVUS)
    {
        av->OnElementalRitualComplete(TEAM_INDEX_ALLIANCE);
        return true;
    }

    if (uiEventId == BG_AV_EVENT_SUMMON_LOKHOLAR)
    {
        av->OnElementalRitualComplete(TEAM_INDEX_HORDE);
        return true;
    }

    return false;
}

/*######
## Phase 3 Shared Valley Road Spine (100% verified BattleBotPath points, North -> South)
######*/

namespace
{
    static AvWaypoint const s_avValleyRoadN2S[] =
    {
        {   648.59f,  -33.87f, 47.16f }, // 0  Dun Baldar Aid Station
        {   633.12f,  -67.77f, 41.39f }, // 1  DB Crossroad 2
        {   629.78f,  -99.92f, 40.65f }, // 2  DB Crossroad 1 (North Bunker exit)
        {   620.25f, -135.03f, 33.44f }, // 3  DB Bridge North
        {   625.31f, -191.93f, 38.78f }, // 4  DB Bridge Mid
        {   633.78f, -257.85f, 33.11f }, // 5  DB Bridge South
        {   638.09f, -287.84f, 30.15f }, // 6  Stormpike Crossroad
        {   621.33f, -324.86f, 30.13f }, // 7  Stormpike South
        {   597.59f, -336.74f, 30.29f }, // 8  Stormpike Slope Top
        {   557.53f, -324.37f, 15.73f }, // 9  Stormpike Slope Mid
        {   517.58f, -324.73f, -1.04f }, // 10 Stormpike Valley Floor
        {   462.54f, -368.53f, -1.24f }, // 11 Valley North
        {   401.92f, -389.57f, -1.24f }, // 12 Alliance Slope Crossroad
        {   352.98f, -389.72f, -0.51f }, // 13 Icewing Valley
        {   315.12f, -384.08f, -0.80f }, // 14 Below SP Lumber Mill (Jeztor join)
        {   277.87f, -393.88f, 11.32f }, // 15 Icewing Approach
        {   232.21f, -406.17f, 41.25f }, // 16 Icewing Bunker Crossroad (Guse join)
        {   170.28f, -400.06f, 42.80f }, // 17 Icewing South
        {   123.15f, -375.13f, 42.90f }, // 18 Stonehearth GY Crossroad
        {    82.04f, -321.37f, 33.94f }, // 19 Stonehearth Ramp
        {    28.13f, -302.59f, 15.08f }, // 20 Stonehearth Outpost
        {    22.19f, -244.84f, 14.09f }, // 21 Stonehearth South
        {   -41.72f, -231.88f, 10.30f }, // 22 Balinda East Road
        {  -119.03f, -245.73f,  9.13f }, // 23 Field of Strife North
        {  -147.60f, -253.49f,  6.78f }, // 24 Field of Strife Crossroad
        {  -206.65f, -264.66f,  6.67f }, // 25 Alliance Circle / FoS North-Mid
        {  -244.92f, -272.52f,  6.67f }, // 26 FoS Center
        {  -294.67f, -283.62f,  6.67f }, // 27 FoS South-Mid
        {  -360.26f, -299.91f,  9.76f }, // 28 Horde Circle / FoS South
        {  -387.65f, -312.29f, 21.50f }, // 29 Iceblood Approach
        {  -398.60f, -318.18f, 18.58f }, // 30 Iceblood Rise
        {  -440.98f, -326.83f, 18.98f }, // 31 Iceblood Ramp Bottom
        {  -450.55f, -332.55f, 25.45f }, // 32 Iceblood Ramp Mid
        {  -455.42f, -336.25f, 30.52f }, // 33 Iceblood Ramp Top
        {  -486.03f, -344.50f, 29.48f }, // 34 Iceblood Choke
        {  -544.32f, -335.20f, 37.65f }, // 35 Iceblood Tower North
        {  -579.70f, -315.04f, 46.35f }, // 36 Iceblood Tower Crossroad
        {  -618.13f, -346.85f, 55.22f }, // 37 Iceblood GY North
        {  -614.14f, -396.50f, 60.86f }, // 38 Iceblood GY Flag
        {  -653.80f, -387.04f, 62.08f }, // 39 Iceblood South
        {  -711.44f, -362.86f, 66.75f }, // 40 Tower Point Crossroad
        {  -748.79f, -344.15f, 66.73f }, // 41 Tower Point East
        {  -759.77f, -342.30f, 67.22f }, // 42 Tower Point Bottom (Slidore join)
        {  -773.39f, -335.63f, 66.42f }, // 43 Tower Point Ramp Top
        {  -796.76f, -340.44f, 61.58f }, // 44 Tower Point Ramp Mid
        {  -828.75f, -348.59f, 50.10f }, // 45 Tower Point Ramp Bottom
        {  -888.68f, -365.69f, 49.37f }, // 46 Frostwolf Road North
        {  -934.23f, -388.41f, 48.99f }, // 47 Frostwolf Road Mid
        {  -993.78f, -397.62f, 50.09f }, // 48 Frostwolf Road Bend
        { -1047.38f, -380.34f, 51.14f }, // 49 Frostwolf GY North
        { -1066.70f, -361.10f, 51.39f }, // 50 Frostwolf GY Approach
        { -1081.32f, -348.20f, 54.58f }, // 51 Frostwolf GY Flag (Horde Cav join)
        { -1112.80f, -338.77f, 53.49f }, // 52 Frostwolf Village North
        { -1160.92f, -352.50f, 51.71f }, // 53 Frostwolf Village Mid
        { -1181.12f, -360.00f, 52.45f }, // 54 Frostwolf Village South
        { -1210.16f, -366.52f, 55.63f }, // 55 Frostwolf Village Bend (Vipore join)
        { -1238.08f, -364.75f, 59.37f }, // 56 Frostwolf South Road
        { -1242.44f, -361.62f, 59.74f }, // 57 Frostwolf Gate Approach
        { -1246.25f, -350.16f, 59.49f }, // 58 Frostwolf Keep Base Road
        { -1238.46f, -325.95f, 60.08f }, // 59 Frostwolf Village Smith Road
    };

    static uint32 const s_avValleyRoadCount = uint32(sizeof(s_avValleyRoadN2S) / sizeof(s_avValleyRoadN2S[0]));

    static void AppendRoadRange(std::vector<AvWaypoint>& out, uint32 fromIdx, uint32 toIdx)
    {
        if (fromIdx >= s_avValleyRoadCount || toIdx >= s_avValleyRoadCount)
            return;

        if (fromIdx <= toIdx)
        {
            for (uint32 i = fromIdx; i <= toIdx; ++i)
                out.push_back(s_avValleyRoadN2S[i]);
        }
        else
        {
            for (uint32 i = fromIdx; ; --i)
            {
                out.push_back(s_avValleyRoadN2S[i]);
                if (i == toIdx)
                    break;
            }
        }
    }

    static bool PlayerMeetsAirStrikeRep(Player const* pPlayer, PvpTeamIndex team)
    {
        if (!pPlayer)
            return false;
#ifdef ENABLE_PLAYERBOTS
        if (pPlayer->GetPlayerbotAI())
            return true;
#endif
        uint32 const fac = (team == TEAM_INDEX_ALLIANCE) ? BG_AV_FACTION_ID_STORMPIKE : BG_AV_FACTION_ID_FROSTWOLF;
        return pPlayer->GetReputationRank(fac) >= REP_REVERED;
    }

    static void GrantItemViaSpellOrFallback(Player* pPlayer, uint32 spellId, uint32 itemId)
    {
        if (!pPlayer || !itemId)
            return;

        if (pPlayer->HasItemCount(itemId, 1, true))
            return;

        if (spellId)
            pPlayer->CastSpell(pPlayer, spellId, TRIGGERED_OLD_TRIGGERED);

        if (!pPlayer->HasItemCount(itemId, 1, true))
            pPlayer->StoreNewItemInBestSlots(itemId, 1);
    }
}

/*######
## npc_av_wing_commander (13438 Slidore, 13439 Vipore, 13437 Ichman / 13179 Guse, 13180 Jeztor, 13181 Mulverick)
######*/

struct npc_av_wing_commanderAI : public ScriptedAI
{
    explicit npc_av_wing_commanderAI(Creature* pCreature)
        : ScriptedAI(pCreature),
          m_team(TEAM_INDEX_ALLIANCE),
          m_wcIdx(0),
          m_escorting(false),
          m_wpIndex(0),
          m_combatAnchorX(pCreature->GetPositionX()),
          m_combatAnchorY(pCreature->GetPositionY()),
          m_combatAnchorZ(pCreature->GetPositionZ()),
          m_lastOocX(pCreature->GetPositionX()),
          m_lastOocY(pCreature->GetPositionY()),
          m_stuckMs(0),
          m_triedDirectMove(false),
          m_consecutiveStuckSkips(0),
          m_moveWatchdogTimer(1500)
    {
        BattleGroundAV::GetWingCommanderTeamIdx(pCreature->GetEntry(), m_team, m_wcIdx);
    }

    void Reset() override
    {
    }

    void ResetStuckTracker(bool clearConsecutive = false)
    {
        m_lastOocX = m_creature->GetPositionX();
        m_lastOocY = m_creature->GetPositionY();
        m_stuckMs = 0;
        m_triedDirectMove = false;
        if (clearConsecutive)
            m_consecutiveStuckSkips = 0;
    }

    void BuildRescuePath()
    {
        m_path.clear();

        if (m_team == TEAM_INDEX_ALLIANCE)
        {
            if (m_wcIdx == 0) // Slidore: Tower Point -> Dun Baldar
            {
                m_path.push_back({ -766.11f, -357.95f, 68.70f });
                m_path.push_back({ -759.77f, -342.30f, 67.22f });
                AppendRoadRange(m_path, 41, 1);
                m_path.push_back({ 641.50f, -54.00f, 42.30f });
            }
            else if (m_wcIdx == 1) // Vipore: Frostwolf Village -> Dun Baldar
            {
                AppendRoadRange(m_path, 55, 1);
                m_path.push_back({ 644.50f, -49.50f, 42.80f });
            }
            else // Ichman: West Frostwolf Tower -> Frostwolf Keep gate -> Dun Baldar
            {
                m_path.push_back({ -1306.39f, -269.65f, 92.05f });
                m_path.push_back({ -1315.58f, -275.04f, 91.11f });
                m_path.push_back({ -1320.18f, -289.81f, 90.47f });
                m_path.push_back({ -1278.52f, -288.09f, 86.47f });
                m_path.push_back({ -1257.24f, -272.39f, 72.93f });
                m_path.push_back({ -1236.28f, -251.08f, 73.33f });
                m_path.push_back({ -1207.09f, -259.72f, 72.69f });
                m_path.push_back({ -1216.36f, -296.15f, 70.05f });
                m_path.push_back({ -1238.46f, -325.95f, 60.08f });
                AppendRoadRange(m_path, 58, 1);
                m_path.push_back({ 638.50f, -49.00f, 42.60f });
            }
        }
        else
        {
            if (m_wcIdx == 0) // Guse: Icewing Bunker spiral -> Frostwolf Village
            {
                m_path.push_back({ 200.79f, -361.88f, 56.38f });
                m_path.push_back({ 206.69f, -377.63f, 56.39f });
                m_path.push_back({ 214.64f, -374.75f, 56.38f });
                m_path.push_back({ 204.64f, -363.32f, 49.27f });
                m_path.push_back({ 199.00f, -374.95f, 49.27f });
                m_path.push_back({ 208.56f, -367.64f, 44.89f });
                m_path.push_back({ 233.60f, -348.56f, 42.47f });
                m_path.push_back({ 243.69f, -361.50f, 43.26f });
                AppendRoadRange(m_path, 16, 59);
                m_path.push_back({ -1244.00f, -323.00f, 61.50f });
            }
            else if (m_wcIdx == 1) // Jeztor: SP Lumber Mill -> Frostwolf Village
            {
                AppendRoadRange(m_path, 14, 59);
                m_path.push_back({ -1247.50f, -320.00f, 62.00f });
            }
            else // Mulverick: DB North Bunker spiral -> Frostwolf Village
            {
                m_path.push_back({ 672.69f, -142.49f, 63.66f });
                m_path.push_back({ 669.38f, -135.55f, 63.66f });
                m_path.push_back({ 678.01f, -125.25f, 63.67f });
                m_path.push_back({ 684.15f, -127.20f, 63.65f });
                m_path.push_back({ 676.46f, -140.68f, 56.54f });
                m_path.push_back({ 689.79f, -142.71f, 56.54f });
                m_path.push_back({ 679.01f, -135.63f, 52.00f });
                m_path.push_back({ 661.43f, -124.15f, 49.64f });
                m_path.push_back({ 659.71f, -104.84f, 51.50f });
                m_path.push_back({ 642.07f,  -93.74f, 46.12f });
                AppendRoadRange(m_path, 2, 59);
                m_path.push_back({ -1242.00f, -327.00f, 60.80f });
            }
        }
    }

    void MoveToCurrentWaypoint(bool generatePath = true)
    {
        if (m_wpIndex >= m_path.size())
            return;

        AvWaypoint const& wp = m_path[m_wpIndex];
        float const z = ResolveGroundZ(m_creature->GetMap(), wp.x, wp.y, wp.z);
        m_creature->SetWalk(false);
        m_creature->GetMotionMaster()->Clear(false, true);
        m_creature->GetMotionMaster()->MovePoint(m_wpIndex, wp.x, wp.y, z, FORCED_MOVEMENT_RUN, generatePath);
    }

    void RestoreNormalState()
    {
        SetReactState(REACT_DEFENSIVE);
        SetCombatMovement(true);
        m_creature->SetSpeedRate(MOVE_RUN, 1.0f);
    }

    void CompleteArrival()
    {
        m_escorting = false;
        RestoreNormalState();
        ResetStuckTracker(true);
        if (BattleGroundAV* av = GetAV(m_creature))
            av->OnWingCommanderArrivedHome(m_team, m_wcIdx);
    }

    void AttackStart(Unit* pWho) override
    {
        if (m_escorting)
            return;
        ScriptedAI::AttackStart(pWho);
    }

    void EnterEvadeMode() override
    {
        if (m_escorting)
        {
            m_creature->CombatStopWithPets(true);
            m_creature->getThreatManager().clearReferences();
            m_creature->RemoveAllAurasOnEvade();
            ResetStuckTracker(true);
            MoveToCurrentWaypoint(true);
            return;
        }
        ScriptedAI::EnterEvadeMode();
    }

    void Aggro(Unit* /*pWho*/) override
    {
        ResetStuckTracker(false);
        m_combatAnchorX = m_creature->GetPositionX();
        m_combatAnchorY = m_creature->GetPositionY();
        m_combatAnchorZ = m_creature->GetPositionZ();
    }

    void ReceiveAIEvent(AIEventType eventType, Unit* /*sender*/, Unit* /*invoker*/, uint32 /*miscValue*/) override
    {
        if (eventType == AI_EVENT_CUSTOM_A)
        {
            static int32 const rescueBct[PVP_TEAM_COUNT][BG_AV_MAX_WING_COMMANDERS] =
            {
                { BCT_WC_RESCUE_SLIDORE, BCT_WC_RESCUE_VIPORE, BCT_WC_RESCUE_ICHMAN },
                { BCT_WC_RESCUE_GUSE,    BCT_WC_RESCUE_JEZTOR, BCT_WC_RESCUE_MULVERICK },
            };

            BuildRescuePath();
            m_escorting = true;
            m_wpIndex = 0;
            m_moveWatchdogTimer = 1500;
            ResetStuckTracker(true);
            m_creature->CombatStopWithPets(true);
            m_creature->getThreatManager().clearReferences();
            SetReactState(REACT_PASSIVE);
            SetCombatMovement(false);
            m_creature->SetWalk(false);
            m_creature->SetSpeedRate(MOVE_RUN, 1.35f);
            DoBroadcastText(rescueBct[m_team][m_wcIdx], m_creature);
            MoveToCurrentWaypoint(true);
        }
        else if (eventType == AI_EVENT_CUSTOM_B)
        {
            m_escorting = false;
            m_wpIndex = 0;
            ResetStuckTracker(true);
            RestoreNormalState();
        }
    }

    void MovementInform(uint32 uiMotionType, uint32 uiPointId) override
    {
        if (!m_escorting || uiMotionType != POINT_MOTION_TYPE || uiPointId != m_wpIndex)
            return;

        ResetStuckTracker(true);
        ++m_wpIndex;
        if (m_wpIndex >= m_path.size())
            CompleteArrival();
        else
            MoveToCurrentWaypoint(true);
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        m_escorting = false;
        RestoreNormalState();
        if (BattleGroundAV* av = GetAV(m_creature))
            av->OnWingCommanderDied(m_team, m_wcIdx);
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        if (!m_escorting)
        {
            if (m_creature->SelectHostileTarget() && m_creature->GetVictim())
                DoMeleeAttackIfReady();
            return;
        }

        if (m_wpIndex >= m_path.size())
            return;

        if (m_moveWatchdogTimer <= uiDiff)
        {
            m_moveWatchdogTimer = 1500;
            AvWaypoint const& wp = m_path[m_wpIndex];

            if (m_creature->GetDistance2d(wp.x, wp.y) <= 4.5f)
            {
                ResetStuckTracker(true);
                ++m_wpIndex;
                if (m_wpIndex >= m_path.size())
                    CompleteArrival();
                else
                    MoveToCurrentWaypoint(true);
            }
            else if (!m_creature->hasUnitState(UNIT_STAT_NO_FREE_MOVE) && !m_creature->IsNonMeleeSpellCasted(false))
            {
                float const moved = m_creature->GetDistance2d(m_lastOocX, m_lastOocY);
                m_lastOocX = m_creature->GetPositionX();
                m_lastOocY = m_creature->GetPositionY();

                if (moved >= 1.5f)
                {
                    m_stuckMs = 0;
                    m_triedDirectMove = false;
                    m_consecutiveStuckSkips = 0;
                    if (m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                        MoveToCurrentWaypoint(true);
                }
                else
                {
                    m_stuckMs += 1500;
                    if (m_stuckMs >= 9000)
                    {
                        float const wpZ = ResolveGroundZ(m_creature->GetMap(), wp.x, wp.y, wp.z);
                        sLog.outBasic("[EpicAV] Wing Commander %u stuck at wp %u/%u (pos %.1f, %.1f, %.1f -> wp %.1f, %.1f, %.1f) -> advancing.",
                            m_creature->GetEntry(), m_wpIndex, uint32(m_path.size()),
                            m_creature->GetPositionX(), m_creature->GetPositionY(), m_creature->GetPositionZ(),
                            wp.x, wp.y, wpZ);

                        if (m_wpIndex + 1 >= m_path.size())
                        {
                            m_creature->NearTeleportTo(wp.x, wp.y, wpZ, m_creature->GetOrientation());
                            CompleteArrival();
                        }
                        else if (m_consecutiveStuckSkips >= 1)
                        {
                            m_creature->NearTeleportTo(wp.x, wp.y, wpZ, m_creature->GetOrientation());
                            ResetStuckTracker(true);
                            ++m_wpIndex;
                            MoveToCurrentWaypoint(true);
                        }
                        else
                        {
                            ++m_consecutiveStuckSkips;
                            ResetStuckTracker(false);
                            ++m_wpIndex;
                            MoveToCurrentWaypoint(true);
                        }
                    }
                    else if (m_stuckMs >= 4500 && !m_triedDirectMove)
                    {
                        m_triedDirectMove = true;
                        MoveToCurrentWaypoint(false);
                    }
                    else if (m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                    {
                        MoveToCurrentWaypoint(!m_triedDirectMove);
                    }
                }
            }
        }
        else
            m_moveWatchdogTimer -= uiDiff;
    }

    PvpTeamIndex            m_team;
    uint8                   m_wcIdx;
    bool                    m_escorting;
    uint32                  m_wpIndex;
    std::vector<AvWaypoint> m_path;
    float                   m_combatAnchorX;
    float                   m_combatAnchorY;
    float                   m_combatAnchorZ;
    float                   m_lastOocX;
    float                   m_lastOocY;
    uint32                  m_stuckMs;
    bool                    m_triedDirectMove;
    uint8                   m_consecutiveStuckSkips;
    uint32                  m_moveWatchdogTimer;
};

bool GossipHello_npc_av_wing_commander(Player* pPlayer, Creature* pCreature)
{
    if (pCreature->isQuestGiver())
        pPlayer->PrepareQuestMenu(pCreature->GetObjectGuid());

    if (BattleGroundAV* av = GetAV(pCreature))
    {
        PvpTeamIndex wcTeam = TEAM_INDEX_ALLIANCE;
        uint8 wcIdx = 0;
        if (av->IsWarMachineEnabled() && BattleGroundAV::GetWingCommanderTeamIdx(pCreature->GetEntry(), wcTeam, wcIdx))
        {
            PvpTeamIndex const playerTeam = GetTeamIndexByTeamId(pPlayer->GetTeam());
            if (playerTeam == wcTeam)
            {
                AVWingCmdrState const state = av->GetWingCommanderState(wcTeam, wcIdx);
                if (state == WC_CAPTIVE)
                {
                    pPlayer->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT,
                        "Follow me! I will escort you safely back to base!",
                        GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
                }
                else if (state == WC_AIRSTRIKE_READY && PlayerMeetsAirStrikeRep(pPlayer, wcTeam))
                {
                    pPlayer->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT,
                        "Give me your Signal Beacon! Let us call in the Air Strike!",
                        GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 2);
                }
            }
        }
    }

    pPlayer->SEND_GOSSIP_MENU(pPlayer->GetGossipTextId(pCreature), pCreature->GetObjectGuid());
    return true;
}

bool GossipSelect_npc_av_wing_commander(Player* pPlayer, Creature* pCreature, uint32 uiSender, uint32 uiAction)
{
    if (uiSender != GOSSIP_SENDER_MAIN)
        return false;

    BattleGroundAV* av = GetAV(pCreature);
    PvpTeamIndex wcTeam = TEAM_INDEX_ALLIANCE;
    uint8 wcIdx = 0;
    if (!av || !BattleGroundAV::GetWingCommanderTeamIdx(pCreature->GetEntry(), wcTeam, wcIdx))
        return false;

    if (GetTeamIndexByTeamId(pPlayer->GetTeam()) != wcTeam)
        return false;

    if (uiAction == GOSSIP_ACTION_INFO_DEF + 1)
    {
        pPlayer->CLOSE_GOSSIP_MENU();
        av->StartWingCommanderEscort(wcTeam, wcIdx);
        return true;
    }

    if (uiAction == GOSSIP_ACTION_INFO_DEF + 2)
    {
        pPlayer->CLOSE_GOSSIP_MENU();
        if (av->GetWingCommanderState(wcTeam, wcIdx) == WC_AIRSTRIKE_READY && PlayerMeetsAirStrikeRep(pPlayer, wcTeam))
        {
            uint32 const conjureSpell = av->GetBeaconConjureSpellId(wcTeam, wcIdx);
            uint32 const beaconItem = av->GetBeaconItemId(wcTeam, wcIdx);
            GrantItemViaSpellOrFallback(pPlayer, conjureSpell, beaconItem);
            sLog.outBasic("[EpicAV] %s granted Beacon item %u (spell %u) to %s.",
                pCreature->GetName(), beaconItem, conjureSpell, pPlayer->GetName());
        }
        return true;
    }

    return false;
}

/*######
## npc_av_aerial_unit (14946/14948/14947 Gryphons, 14943/14944/14945 War Riders)
######*/

struct npc_av_aerial_unitAI : public ScriptedAI
{
    explicit npc_av_aerial_unitAI(Creature* pCreature)
        : ScriptedAI(pCreature),
          m_team(TEAM_INDEX_ALLIANCE),
          m_wcIdx(0),
          m_wpIndex(0),
          m_loopStartIdx(3),
          m_moveWatchdogTimer(2000),
          m_strafeTimer(4000),
          m_spellCycle(0)
    {
        BattleGroundAV::GetAerialTeamIdx(pCreature->GetEntry(), m_team, m_wcIdx);
        pCreature->SetActiveObjectState(true);
        pCreature->SetLevitate(true);
        pCreature->SetCanFly(true);
        pCreature->SetWalk(false);
        SetCombatMovement(false);

        BuildFlightPath();
        FlyToCurrentWaypoint();
    }

    void Reset() override {}
    void AttackStart(Unit* /*pWho*/) override {}
    void MoveInLineOfSight(Unit* /*pWho*/) override {}
    void EnterEvadeMode() override {}

    void BuildFlightPath()
    {
        m_path.clear();

        float fx = -270.0f, fy = -290.0f, fz = 10.0f;
        if (BattleGroundAV* av = GetAV(m_creature))
            av->GetBeaconFocusPos(m_team, m_wcIdx, fx, fy, fz);

        if (m_team == TEAM_INDEX_ALLIANCE)
        {
            m_path.push_back({  625.31f, -191.93f, 52.0f }); // 0 DB Bridge (+13y)
            m_path.push_back({  232.21f, -406.17f, 54.0f }); // 1 Icewing (+13y)
            m_path.push_back({   28.13f, -302.59f, 28.0f }); // 2 Stonehearth (+13y)
            m_loopStartIdx = 3;
            m_path.push_back({ fx, fy, fz + 13.0f });        // 3 Beacon Focus (+13y)
            m_path.push_back({ -544.32f, -335.20f, 50.0f }); // 4 Iceblood (+13y)
            m_path.push_back({ -773.39f, -335.63f, 79.0f }); // 5 Tower Point (+13y)
            m_path.push_back({ -1112.80f, -338.77f, 66.0f });// 6 Frostwolf Village (+13y)
            m_path.push_back({ -773.39f, -335.63f, 79.0f }); // 7 Return TP
            m_path.push_back({ -544.32f, -335.20f, 50.0f }); // 8 Return IB
        }
        else
        {
            m_path.push_back({ -1081.32f, -348.20f, 67.0f });// 0 Frostwolf GY (+13y)
            m_path.push_back({  -773.39f, -335.63f, 79.0f });// 1 Tower Point (+13y)
            m_path.push_back({  -544.32f, -335.20f, 50.0f });// 2 Iceblood (+13y)
            m_loopStartIdx = 3;
            m_path.push_back({ fx, fy, fz + 13.0f });        // 3 Beacon Focus (+13y)
            m_path.push_back({    28.13f, -302.59f, 28.0f });// 4 Stonehearth (+13y)
            m_path.push_back({   232.21f, -406.17f, 54.0f });// 5 Icewing (+13y)
            m_path.push_back({   597.59f, -336.74f, 44.0f });// 6 Stormpike (+13y)
            m_path.push_back({   232.21f, -406.17f, 54.0f });// 7 Return IW
            m_path.push_back({    28.13f, -302.59f, 28.0f });// 8 Return SH
        }
    }

    void FlyToCurrentWaypoint()
    {
        if (m_wpIndex >= m_path.size())
            return;

        AvWaypoint const& wp = m_path[m_wpIndex];
        m_creature->SetLevitate(true);
        m_creature->SetCanFly(true);
        m_creature->SetWalk(false);
        m_creature->GetMotionMaster()->Clear(false, true);
        m_creature->GetMotionMaster()->MovePoint(m_wpIndex, wp.x, wp.y, wp.z, FORCED_MOVEMENT_FLIGHT, false);
    }

    void AdvanceFlightWaypoint()
    {
        ++m_wpIndex;
        if (m_wpIndex >= m_path.size())
            m_wpIndex = std::min<uint32>(m_loopStartIdx, uint32(m_path.size() - 1));
        FlyToCurrentWaypoint();
    }

    void MovementInform(uint32 uiMotionType, uint32 uiPointId) override
    {
        if (uiMotionType != POINT_MOTION_TYPE || uiPointId != m_wpIndex)
            return;
        AdvanceFlightWaypoint();
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        if (BattleGroundAV* av = GetAV(m_creature))
            av->OnAerialUnitDied(m_team, m_wcIdx);
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        // Strict 4.0s minimum spell GCD for 40v40 tick-diff safety
        if (m_strafeTimer <= uiDiff)
        {
            m_strafeTimer = 4000;

            Unit* bestTarget = nullptr;
            float bestDist = 46.0f;

            // Prioritize hostile players within 45y (low-cost WorldObjects scan first)
            UnitList targets;
            MaNGOS::AnyUnfriendlyUnitInObjectRangeCheck u_check(m_creature, 45.0f);
            MaNGOS::UnitListSearcher<MaNGOS::AnyUnfriendlyUnitInObjectRangeCheck> searcher(targets, u_check);
            Cell::VisitWorldObjects(m_creature, searcher, 45.0f);
            if (targets.empty())
                Cell::VisitGridObjects(m_creature, searcher, 45.0f);

            for (Unit* u : targets)
            {
                if (!u || !u->IsAlive())
                    continue;
                float const d = m_creature->GetDistance(u);
                if (d < bestDist)
                {
                    bestDist = d;
                    bestTarget = u;
                }
            }

            if (bestTarget)
            {
                // 15285 Fireball Volley has 20y caster-centered AoE radius; use it when directly overhead (<=19y 3D),
                // otherwise bomb ground target with 21188 Stun Bomb Attack (100y dest-loc AoE).
                uint32 const cycle = (m_spellCycle++) % 2;
                if (cycle == 0 && bestDist <= 19.0f)
                    m_creature->CastSpell(bestTarget, BG_AV_SPELL_AERIAL_FIREBALL_VOLLEY, TRIGGERED_OLD_TRIGGERED);
                else
                    m_creature->CastSpell(bestTarget->GetPositionX(), bestTarget->GetPositionY(), bestTarget->GetPositionZ(),
                        BG_AV_SPELL_AERIAL_STUN_BOMB, TRIGGERED_OLD_TRIGGERED);
            }
        }
        else
            m_strafeTimer -= uiDiff;

        if (m_moveWatchdogTimer <= uiDiff)
        {
            m_moveWatchdogTimer = 2000;
            if (!m_path.empty() && m_wpIndex < m_path.size())
            {
                AvWaypoint const& wp = m_path[m_wpIndex];
                if (m_creature->GetDistance2d(wp.x, wp.y) <= 8.0f)
                    AdvanceFlightWaypoint();
                else if (m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                    FlyToCurrentWaypoint();
            }
        }
        else
            m_moveWatchdogTimer -= uiDiff;
    }

    PvpTeamIndex            m_team;
    uint8                   m_wcIdx;
    uint32                  m_wpIndex;
    uint32                  m_loopStartIdx;
    std::vector<AvWaypoint> m_path;
    uint32                  m_moveWatchdogTimer;
    uint32                  m_strafeTimer;
    uint32                  m_spellCycle;
};

/*######
## npc_av_tameable_mount (10990 Alterac Ram / 10981 Frostwolf)
######*/

struct npc_av_tameable_mountAI : public ScriptedAI
{
    explicit npc_av_tameable_mountAI(Creature* pCreature)
        : ScriptedAI(pCreature),
          m_isRam(pCreature->GetEntry() == BG_AV_NPC_ALTERAC_RAM),
          m_team(m_isRam ? TEAM_INDEX_ALLIANCE : TEAM_INDEX_HORDE),
          m_tamed(false),
          m_checkTimer(500)
    {
    }

    void Reset() override
    {
        if (m_tamed)
            ReleaseTame(false);
    }

    void AttackStart(Unit* pWho) override
    {
        if (m_tamed)
            return;
        ScriptedAI::AttackStart(pWho);
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        if (m_tamed)
        {
            m_creature->SetActiveObjectState(false);
            m_tamed = false;
            m_tamerGuid.Clear();
        }
    }

    void ClearTameAuras()
    {
        m_creature->RemoveAurasDueToSpell(m_isRam ? BG_AV_SPELL_TAME_RAM_AURA : BG_AV_SPELL_TAME_WOLF_AURA);
        m_creature->RemoveAurasDueToSpell(m_isRam ? BG_AV_SPELL_TAME_RAM_COLLAR : BG_AV_SPELL_TAME_WOLF_MUZZLE);
    }

    void ReleaseTame(bool evade)
    {
        ClearTameAuras();
        m_creature->SetActiveObjectState(false);
        m_tamed = false;
        m_tamerGuid.Clear();
        if (evade)
            ScriptedAI::EnterEvadeMode();
    }

    void SpellHit(Unit* pCaster, const SpellEntry* pSpell) override
    {
        if (m_tamed || !pCaster || !pCaster->IsPlayer() || !pSpell)
            return;

        uint32 const expectedSpell = m_isRam ? BG_AV_SPELL_TAME_RAM_COLLAR : BG_AV_SPELL_TAME_WOLF_MUZZLE;
        if (pSpell->Id != expectedSpell)
            return;

        Player* pPlayer = static_cast<Player*>(pCaster);
        Team const expectedTeam = m_isRam ? ALLIANCE : HORDE;
        if (pPlayer->GetTeam() != expectedTeam)
            return;

        BattleGroundAV* av = GetAV(m_creature);
        if (!av || !av->IsWarMachineEnabled())
            return;

        m_tamed = true;
        m_tamerGuid = pPlayer->GetObjectGuid();
        m_checkTimer = 500;

        m_creature->CombatStopWithPets(true);
        m_creature->getThreatManager().clearReferences();
        m_creature->SetActiveObjectState(true);
        m_creature->SetWalk(false);
        m_creature->CastSpell(m_creature, m_isRam ? BG_AV_SPELL_TAME_RAM_AURA : BG_AV_SPELL_TAME_WOLF_AURA, TRIGGERED_OLD_TRIGGERED);
        m_creature->GetMotionMaster()->Clear(false, true);
        m_creature->GetMotionMaster()->MoveFollow(pPlayer, 2.5f, M_PI_F, true);

        sLog.outDetail("[EpicAV] %s collared/muzzled %s (entry %u) -> following to stables.",
            pPlayer->GetName(), m_creature->GetName(), m_creature->GetEntry());
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        if (m_tamed)
        {
            if (m_checkTimer <= uiDiff)
            {
                m_checkTimer = 500;
                Player* tamer = m_creature->GetMap()->GetPlayer(m_tamerGuid);
                if (!tamer || !tamer->IsAlive() || !tamer->IsInWorld() || m_creature->GetDistance(tamer) > 60.0f)
                {
                    ReleaseTame(true);
                    return;
                }

                float const stableX = m_isRam ? 610.24f : -1244.96f;
                float const stableY = m_isRam ? -21.85f : -638.00f;
                if (m_creature->GetDistance2d(stableX, stableY) <= 15.0f)
                {
                    tamer->AreaExploredOrEventHappens(m_isRam ? BG_AV_QUEST_EMPTY_STABLES_A : BG_AV_QUEST_EMPTY_STABLES_H);
                    if (BattleGroundAV* av = GetAV(m_creature))
                        av->OnMountStabled(m_team, tamer);

                    ClearTameAuras();
                    m_creature->SetActiveObjectState(false);
                    m_tamed = false;
                    m_tamerGuid.Clear();
                    m_creature->ForcedDespawn(500);
                    return;
                }

                if (m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                    m_creature->GetMotionMaster()->MoveFollow(tamer, 2.5f, M_PI_F, true);
            }
            else
                m_checkTimer -= uiDiff;
            return;
        }

        if (m_creature->SelectHostileTarget() && m_creature->GetVictim())
            DoMeleeAttackIfReady();
    }

    bool         m_isRam;
    PvpTeamIndex m_team;
    bool         m_tamed;
    ObjectGuid   m_tamerGuid;
    uint32       m_checkTimer;
};

/*######
## npc_av_war_assault_unit (Cavalry 13576/13440 & Ground Assault Commandos/Rangers/Reavers/Outrunners)
######*/

struct npc_av_war_assault_unitAI : public ScriptedAI
{
    explicit npc_av_war_assault_unitAI(Creature* pCreature)
        : ScriptedAI(pCreature),
          m_team(TEAM_INDEX_ALLIANCE),
          m_isCavalry(false),
          m_wpIndex(0),
          m_combatAnchorX(pCreature->GetPositionX()),
          m_combatAnchorY(pCreature->GetPositionY()),
          m_combatAnchorZ(pCreature->GetPositionZ()),
          m_lastOocX(pCreature->GetPositionX()),
          m_lastOocY(pCreature->GetPositionY()),
          m_stuckMs(0),
          m_triedDirectMove(false),
          m_consecutiveStuckSkips(0),
          m_moveWatchdogTimer(1500),
          m_leashCheckTimer(1000)
    {
        uint32 const entry = pCreature->GetEntry();
        if (entry == BG_AV_NPC_STORMPIKE_RAM_RIDER)
        {
            m_team = TEAM_INDEX_ALLIANCE;
            m_isCavalry = true;
        }
        else if (entry == BG_AV_NPC_FROSTWOLF_WOLF_RIDER)
        {
            m_team = TEAM_INDEX_HORDE;
            m_isCavalry = true;
        }
        else if ((entry >= BG_AV_NPC_STORMPIKE_COMMANDO_BASE && entry <= BG_AV_NPC_STORMPIKE_COMMANDO_BASE + 3) ||
                 (entry >= BG_AV_NPC_STORMPIKE_RANGER_BASE && entry <= BG_AV_NPC_STORMPIKE_RANGER_BASE + 3))
        {
            m_team = TEAM_INDEX_ALLIANCE;
            m_isCavalry = false;
        }
        else
        {
            m_team = TEAM_INDEX_HORDE;
            m_isCavalry = false;
        }

        pCreature->SetActiveObjectState(true);
        pCreature->SetWalk(false);
        BuildMarchPath();
        MoveToCurrentWaypoint(true);
    }

    void Reset() override {}

    void ResetStuckTracker(bool clearConsecutive = false)
    {
        m_lastOocX = m_creature->GetPositionX();
        m_lastOocY = m_creature->GetPositionY();
        m_stuckMs = 0;
        m_triedDirectMove = false;
        if (clearConsecutive)
            m_consecutiveStuckSkips = 0;
    }

    void BuildMarchPath()
    {
        m_path.clear();

        if (m_isCavalry)
        {
            if (m_team == TEAM_INDEX_ALLIANCE)
            {
                AppendRoadRange(m_path, 1, 58);
                m_path.push_back({ -1238.46f, -325.95f, 60.08f });
                m_path.push_back({ -1216.36f, -296.15f, 70.05f });
                m_path.push_back({ -1236.28f, -251.08f, 73.33f });
                m_path.push_back({ -1278.52f, -288.09f, 86.47f });
                m_path.push_back({ -1320.18f, -289.81f, 90.47f });
            }
            else
            {
                // Verified Frostwolf Wolf Stables -> Frostwolf GY Flag road
                m_path.push_back({ -1229.15f, -511.43f, 50.74f });
                m_path.push_back({ -1183.44f, -484.12f, 51.85f });
                m_path.push_back({ -1144.19f, -442.15f, 56.74f });
                m_path.push_back({ -1107.65f, -377.76f, 51.43f });
                AppendRoadRange(m_path, 51, 0);
            }
        }
        else
        {
            if (m_team == TEAM_INDEX_ALLIANCE)
            {
                // Teravaine (-256.5, -415.5) -> Field of Strife South -> Iceblood -> Frostwolf Village
                m_path.push_back({ -244.18f, -433.90f, 20.02f });
                m_path.push_back({ -273.74f, -342.93f,  6.67f });
                m_path.push_back({ -307.06f, -315.78f,  6.67f });
                m_path.push_back({ -329.57f, -296.80f,  6.67f });
                AppendRoadRange(m_path, 28, 55);
            }
            else
            {
                // Garrick (-499.5, -204.6) -> Field of Strife -> Stonehearth -> Icewing -> Stormpike
                m_path.push_back({ -492.17f, -187.08f, 57.13f });
                m_path.push_back({ -464.59f, -196.57f, 49.14f });
                m_path.push_back({ -425.52f, -195.32f, 26.27f });
                m_path.push_back({ -391.21f, -185.40f, 15.92f });
                m_path.push_back({ -360.85f, -211.82f, 12.33f });
                m_path.push_back({ -325.40f, -233.39f, 17.92f });
                m_path.push_back({ -287.90f, -256.01f,  6.72f });
                AppendRoadRange(m_path, 26, 6);
            }
        }
    }

    void MoveToCurrentWaypoint(bool generatePath = true)
    {
        if (m_wpIndex >= m_path.size())
            return;

        AvWaypoint const& wp = m_path[m_wpIndex];
        float const z = ResolveGroundZ(m_creature->GetMap(), wp.x, wp.y, wp.z);
        m_creature->SetWalk(false);
        m_creature->GetMotionMaster()->Clear(false, true);
        m_creature->GetMotionMaster()->MovePoint(m_wpIndex, wp.x, wp.y, z, FORCED_MOVEMENT_RUN, generatePath);
    }

    void SoftDropCombatAndResume()
    {
        m_creature->CombatStopWithPets(true);
        m_creature->getThreatManager().clearReferences();
        ResetStuckTracker(true);
        MoveToCurrentWaypoint(true);
    }

    void EnterEvadeMode() override
    {
        SoftDropCombatAndResume();
    }

    void Aggro(Unit* /*pWho*/) override
    {
        ResetStuckTracker(false);
        m_combatAnchorX = m_creature->GetPositionX();
        m_combatAnchorY = m_creature->GetPositionY();
        m_combatAnchorZ = m_creature->GetPositionZ();
    }

    void MoveInLineOfSight(Unit* pWho) override
    {
        if (!pWho || !pWho->IsAlive() || m_creature->GetVictim())
            return;
        if (!m_creature->CanAttackOnSight(pWho))
            return;
        if (!m_creature->IsWithinDistInMap(pWho, 28.0f) || !m_creature->IsWithinLOSInMap(pWho))
            return;
        AttackStart(pWho);
    }

    void MovementInform(uint32 uiMotionType, uint32 uiPointId) override
    {
        if (uiMotionType != POINT_MOTION_TYPE || uiPointId != m_wpIndex || m_creature->GetVictim())
            return;

        ResetStuckTracker(true);
        if (m_wpIndex + 1 < m_path.size())
        {
            ++m_wpIndex;
            MoveToCurrentWaypoint(true);
        }
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        if (m_creature->SelectHostileTarget() && m_creature->GetVictim())
        {
            if (m_leashCheckTimer <= uiDiff)
            {
                m_leashCheckTimer = 1000;
                if (m_creature->GetDistance(m_combatAnchorX, m_combatAnchorY, m_combatAnchorZ) > 30.0f)
                {
                    SoftDropCombatAndResume();
                    return;
                }
            }
            else
                m_leashCheckTimer -= uiDiff;

            DoMeleeAttackIfReady();
            return;
        }

        if (m_path.empty() || m_wpIndex >= m_path.size())
            return;

        if (m_moveWatchdogTimer <= uiDiff)
        {
            m_moveWatchdogTimer = 1500;
            AvWaypoint const& wp = m_path[m_wpIndex];

            if (m_creature->GetDistance2d(wp.x, wp.y) <= 5.5f)
            {
                ResetStuckTracker(true);
                if (m_wpIndex + 1 < m_path.size())
                {
                    ++m_wpIndex;
                    MoveToCurrentWaypoint(true);
                }
            }
            else if (!m_creature->hasUnitState(UNIT_STAT_NO_FREE_MOVE) && !m_creature->IsNonMeleeSpellCasted(false))
            {
                float const moved = m_creature->GetDistance2d(m_lastOocX, m_lastOocY);
                m_lastOocX = m_creature->GetPositionX();
                m_lastOocY = m_creature->GetPositionY();

                if (moved >= 1.5f)
                {
                    m_stuckMs = 0;
                    m_triedDirectMove = false;
                    m_consecutiveStuckSkips = 0;
                    if (m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                        MoveToCurrentWaypoint(true);
                }
                else
                {
                    m_stuckMs += 1500;
                    if (m_stuckMs >= 9000)
                    {
                        float const wpZ = ResolveGroundZ(m_creature->GetMap(), wp.x, wp.y, wp.z);
                        if (m_consecutiveStuckSkips >= 1)
                        {
                            m_creature->NearTeleportTo(wp.x, wp.y, wpZ, m_creature->GetOrientation());
                            ResetStuckTracker(true);
                        }
                        else
                        {
                            ++m_consecutiveStuckSkips;
                            ResetStuckTracker(false);
                        }
                        if (m_wpIndex + 1 < m_path.size())
                            ++m_wpIndex;
                        MoveToCurrentWaypoint(true);
                    }
                    else if (m_stuckMs >= 4500 && !m_triedDirectMove)
                    {
                        m_triedDirectMove = true;
                        MoveToCurrentWaypoint(false);
                    }
                    else if (m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                    {
                        MoveToCurrentWaypoint(!m_triedDirectMove);
                    }
                }
            }
        }
        else
            m_moveWatchdogTimer -= uiDiff;
    }

    PvpTeamIndex            m_team;
    bool                    m_isCavalry;
    uint32                  m_wpIndex;
    std::vector<AvWaypoint> m_path;
    float                   m_combatAnchorX;
    float                   m_combatAnchorY;
    float                   m_combatAnchorZ;
    float                   m_lastOocX;
    float                   m_lastOocY;
    uint32                  m_stuckMs;
    bool                    m_triedDirectMove;
    uint8                   m_consecutiveStuckSkips;
    uint32                  m_moveWatchdogTimer;
    uint32                  m_leashCheckTimer;
};

/*######
## npc_av_cavalry_commander (13577 Ram Rider Commander / 13441 Wolf Rider Commander)
######*/

bool GossipHello_npc_av_cavalry_commander(Player* pPlayer, Creature* pCreature)
{
    if (pCreature->isQuestGiver())
        pPlayer->PrepareQuestMenu(pCreature->GetObjectGuid());

    if (BattleGroundAV* av = GetAV(pCreature))
    {
        bool const isAlliance = (pCreature->GetEntry() == BG_AV_NPC_RAM_RIDER_COMMANDER);
        PvpTeamIndex const npcTeam = isAlliance ? TEAM_INDEX_ALLIANCE : TEAM_INDEX_HORDE;
        if (av->IsWarMachineEnabled() &&
            GetTeamIndexByTeamId(pPlayer->GetTeam()) == npcTeam &&
            av->GetCavalryState(npcTeam) == CAV_READY)
        {
            char const* text = isAlliance
                ? "Command the Stormpike Ram Riders to launch the Cavalry Charge!"
                : "Command the Frostwolf Wolf Riders to launch the Cavalry Charge!";
            pPlayer->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, text, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        }
    }

    pPlayer->SEND_GOSSIP_MENU(pPlayer->GetGossipTextId(pCreature), pCreature->GetObjectGuid());
    return true;
}

bool GossipSelect_npc_av_cavalry_commander(Player* pPlayer, Creature* pCreature, uint32 uiSender, uint32 uiAction)
{
    if (uiSender == GOSSIP_SENDER_MAIN && uiAction == GOSSIP_ACTION_INFO_DEF + 1)
    {
        pPlayer->CLOSE_GOSSIP_MENU();
        if (BattleGroundAV* av = GetAV(pCreature))
        {
            PvpTeamIndex const npcTeam = (pCreature->GetEntry() == BG_AV_NPC_RAM_RIDER_COMMANDER) ? TEAM_INDEX_ALLIANCE : TEAM_INDEX_HORDE;
            if (GetTeamIndexByTeamId(pPlayer->GetTeam()) == npcTeam)
                av->StartCavalryCharge(npcTeam);
        }
        return true;
    }
    return false;
}

/*######
## npc_av_quartermaster (12096 Stormpike Quartermaster / 12097 Frostwolf Quartermaster)
######*/

bool GossipHello_npc_av_quartermaster(Player* pPlayer, Creature* pCreature)
{
    if (pCreature->isQuestGiver())
        pPlayer->PrepareQuestMenu(pCreature->GetObjectGuid());

    if (BattleGroundAV* av = GetAV(pCreature))
    {
        bool const isAlliance = (pCreature->GetEntry() == BG_AV_NPC_STORMPIKE_QUARTERMASTER);
        PvpTeamIndex const npcTeam = isAlliance ? TEAM_INDEX_ALLIANCE : TEAM_INDEX_HORDE;
        if (av->IsWarMachineEnabled() &&
            GetTeamIndexByTeamId(pPlayer->GetTeam()) == npcTeam &&
            av->GetGroundAssaultState(npcTeam) == GA_READY)
        {
            char const* text = isAlliance
                ? "Give me the Stormpike Assault Orders for Field Marshal Teravaine!"
                : "Give me the Frostwolf Assault Orders for Warmaster Garrick!";
            pPlayer->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, text, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        }
    }

    pPlayer->SEND_GOSSIP_MENU(pPlayer->GetGossipTextId(pCreature), pCreature->GetObjectGuid());
    return true;
}

bool GossipSelect_npc_av_quartermaster(Player* pPlayer, Creature* pCreature, uint32 uiSender, uint32 uiAction)
{
    if (uiSender == GOSSIP_SENDER_MAIN && uiAction == GOSSIP_ACTION_INFO_DEF + 1)
    {
        pPlayer->CLOSE_GOSSIP_MENU();
        if (BattleGroundAV* av = GetAV(pCreature))
        {
            bool const isAlliance = (pCreature->GetEntry() == BG_AV_NPC_STORMPIKE_QUARTERMASTER);
            PvpTeamIndex const npcTeam = isAlliance ? TEAM_INDEX_ALLIANCE : TEAM_INDEX_HORDE;
            if (GetTeamIndexByTeamId(pPlayer->GetTeam()) == npcTeam && av->GetGroundAssaultState(npcTeam) == GA_READY)
            {
                uint32 const orderSpell = isAlliance ? BG_AV_SPELL_ATTACK_ORDERS_A : BG_AV_SPELL_ATTACK_ORDERS_H;
                uint32 const orderItem  = isAlliance ? BG_AV_ITEM_ATTACK_ORDERS_A  : BG_AV_ITEM_ATTACK_ORDERS_H;
                GrantItemViaSpellOrFallback(pPlayer, orderSpell, orderItem);
                sLog.outBasic("[EpicAV] %s granted Ground Assault Orders %u (spell %u) to %s.",
                    pCreature->GetName(), orderItem, orderSpell, pPlayer->GetName());
            }
        }
        return true;
    }
    return false;
}

/*######
## npc_av_ground_assault_marshal (13446 Field Marshal Teravaine / 13449 Warmaster Garrick)
######*/

bool GossipHello_npc_av_ground_assault_marshal(Player* pPlayer, Creature* pCreature)
{
    if (pCreature->isQuestGiver())
        pPlayer->PrepareQuestMenu(pCreature->GetObjectGuid());

    if (BattleGroundAV* av = GetAV(pCreature))
    {
        bool const isAlliance = (pCreature->GetEntry() == BG_AV_NPC_FIELD_MARSHAL_TERAVAINE);
        PvpTeamIndex const npcTeam = isAlliance ? TEAM_INDEX_ALLIANCE : TEAM_INDEX_HORDE;
        if (av->IsWarMachineEnabled() &&
            GetTeamIndexByTeamId(pPlayer->GetTeam()) == npcTeam &&
            av->GetGroundAssaultState(npcTeam) == GA_READY)
        {
            char const* text = isAlliance
                ? "Field Marshal Teravaine, our supplies are ready — launch the Ground Assault!"
                : "Warmaster Garrick, our supplies are ready — launch the Ground Assault!";
            pPlayer->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, text, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        }
    }

    pPlayer->SEND_GOSSIP_MENU(pPlayer->GetGossipTextId(pCreature), pCreature->GetObjectGuid());
    return true;
}

bool GossipSelect_npc_av_ground_assault_marshal(Player* pPlayer, Creature* pCreature, uint32 uiSender, uint32 uiAction)
{
    if (uiSender == GOSSIP_SENDER_MAIN && uiAction == GOSSIP_ACTION_INFO_DEF + 1)
    {
        pPlayer->CLOSE_GOSSIP_MENU();
        if (BattleGroundAV* av = GetAV(pCreature))
        {
            PvpTeamIndex const npcTeam = (pCreature->GetEntry() == BG_AV_NPC_FIELD_MARSHAL_TERAVAINE) ? TEAM_INDEX_ALLIANCE : TEAM_INDEX_HORDE;
            if (GetTeamIndexByTeamId(pPlayer->GetTeam()) == npcTeam)
                av->StartGroundAssault(npcTeam);
        }
        return true;
    }
    return false;
}

/*######
## go_av_airstrike_beacon (178725/178724/178726 A; 178545/178547/178549 H)
######*/

bool GOUse_go_av_airstrike_beacon(Player* pPlayer, GameObject* pGo)
{
    if (!pPlayer || !pGo)
        return false;

    BattleGroundAV* av = GetAV(pGo);
    PvpTeamIndex beaconTeam = TEAM_INDEX_ALLIANCE;
    uint8 idx = 0;
    if (!av || !BattleGroundAV::GetBeaconTeamIdxFromGo(pGo->GetEntry(), beaconTeam, idx))
        return false;

    if (av->OnBeaconDisarmed(beaconTeam, idx, pPlayer))
        pGo->SetForcedDespawn();
    return true;
}

/*######
## event_av_beacon_plant (Events 7323/7327/7319 A; 7143/7150/7158 H)
######*/

bool ProcessEventId_event_av_beacon_plant(uint32 uiEventId, Object* pSource, Object* /*pTarget*/, bool bIsStart)
{
    if (!bIsStart || !pSource || !pSource->isType(TYPEMASK_WORLDOBJECT))
        return false;

    BattleGroundAV* av = GetAV(static_cast<WorldObject*>(pSource));
    PvpTeamIndex team = TEAM_INDEX_ALLIANCE;
    uint8 idx = 0;
    if (!av || !BattleGroundAV::GetBeaconTeamIdxFromEvent(uiEventId, team, idx))
        return false;

    Player* caster = (pSource->GetTypeId() == TYPEID_PLAYER) ? static_cast<Player*>(pSource) : nullptr;
    return av->OnBeaconPlanted(team, idx, caster);
}

/*######
## Phase 4: Patch 1.5 Mode (Korrak, Winterax, Mine Layers, Zinfizzlex, Shredders, Syndicate/Ryson)
######*/

namespace
{
    enum AvPhase4Spells
    {
        // Korrak the Bloodrager (12159) & Winterax Trolls (100% verified Classic 1.12 IDs)
        SPELL_AV_CLEAVE                 = 15284,
        SPELL_AV_MORTAL_STRIKE          = 16856,
        SPELL_AV_ENRAGE                 = 8269,
        SPELL_AV_HEALING_WAVE           = 15982,
        SPELL_AV_FLAME_SHOCK            = 15616,
        SPELL_AV_LIGHTNING_BOLT         = 15234,
        SPELL_AV_SHADOW_BOLT            = 12739,
        SPELL_AV_FROST_SHOCK            = 19133,
        SPELL_AV_FROSTBOLT              = 21369,
        SPELL_AV_FROST_NOVA             = 14907,
    };
}

/*######
## boss_av_korrak (12159 Korrak the Bloodrager)
######*/

struct boss_av_korrakAI : public ScriptedAI
{
    explicit boss_av_korrakAI(Creature* pCreature)
        : ScriptedAI(pCreature),
          m_homeX(pCreature->GetPositionX()),
          m_homeY(pCreature->GetPositionY()),
          m_homeZ(pCreature->GetPositionZ()),
          m_cleaveTimer(6000),
          m_mortalStrikeTimer(9000),
          m_requiemTimer(18000),
          m_enrageTimer(25000),
          m_leashTimer(1500),
          m_enraged(false)
    {
    }

    void Reset() override
    {
        m_cleaveTimer = 6000;
        m_mortalStrikeTimer = 9000;
        m_requiemTimer = 18000;
        m_enrageTimer = 25000;
        m_leashTimer = 1500;
        m_enraged = false;
    }

    void Aggro(Unit* /*pWho*/) override
    {
        if (BattleGroundAV* av = GetAV(m_creature))
            av->SendBcdToAll(BCT_KORRAK_AGGRO, CHAT_MSG_MONSTER_YELL, m_creature);
        else
            DoBroadcastText(BCT_KORRAK_AGGRO, m_creature);
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        if (BattleGroundAV* av = GetAV(m_creature))
            av->OnKorrakDied(m_creature);
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        // 45y Snowfall plateau leash so Korrak cannot be kited off the hilltop
        if (m_leashTimer <= uiDiff)
        {
            m_leashTimer = 1500;
            if (m_creature->GetDistance(m_homeX, m_homeY, m_homeZ) > 45.0f)
            {
                EnterEvadeMode();
                return;
            }
        }
        else
            m_leashTimer -= uiDiff;

        if (m_requiemTimer <= uiDiff)
        {
            if (DoCastSpellIfCan(m_creature, BG_AV_SPELL_KORRAK_REQUIEM) == CAST_OK)
                m_requiemTimer = 65000;
        }
        else
            m_requiemTimer -= uiDiff;

        if (!m_enraged && m_creature->GetHealthPercent() <= 35.0f)
        {
            if (DoCastSpellIfCan(m_creature, SPELL_AV_ENRAGE) == CAST_OK)
                m_enraged = true;
        }
        else if (m_enrageTimer <= uiDiff)
        {
            if (DoCastSpellIfCan(m_creature, SPELL_AV_ENRAGE) == CAST_OK)
                m_enrageTimer = urand(35000, 45000);
        }
        else
            m_enrageTimer -= uiDiff;

        if (m_mortalStrikeTimer <= uiDiff)
        {
            if (DoCastSpellIfCan(m_creature->GetVictim(), SPELL_AV_MORTAL_STRIKE) == CAST_OK)
                m_mortalStrikeTimer = urand(10000, 14000);
        }
        else
            m_mortalStrikeTimer -= uiDiff;

        if (m_cleaveTimer <= uiDiff)
        {
            if (DoCastSpellIfCan(m_creature->GetVictim(), SPELL_AV_CLEAVE) == CAST_OK)
                m_cleaveTimer = urand(6000, 9000);
        }
        else
            m_cleaveTimer -= uiDiff;

        DoMeleeAttackIfReady();
    }

    float  m_homeX;
    float  m_homeY;
    float  m_homeZ;
    uint32 m_cleaveTimer;
    uint32 m_mortalStrikeTimer;
    uint32 m_requiemTimer;
    uint32 m_enrageTimer;
    uint32 m_leashTimer;
    bool   m_enraged;
};

/*######
## npc_av_winterax_troll (10984, 11679, 12156, 12157, 13956, 13957)
######*/

struct npc_av_winterax_trollAI : public ScriptedAI
{
    explicit npc_av_winterax_trollAI(Creature* pCreature)
        : ScriptedAI(pCreature),
          m_homeX(pCreature->GetPositionX()),
          m_homeY(pCreature->GetPositionY()),
          m_homeZ(pCreature->GetPositionZ()),
          m_primaryTimer(4000),
          m_secondaryTimer(10000),
          m_leashTimer(1500),
          m_enraged(false)
    {
    }

    void Reset() override
    {
        m_primaryTimer = urand(3000, 6000);
        m_secondaryTimer = urand(9000, 14000);
        m_leashTimer = 1500;
        m_enraged = false;
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (m_leashTimer <= uiDiff)
        {
            m_leashTimer = 1500;
            if (m_creature->GetDistance(m_homeX, m_homeY, m_homeZ) > 45.0f)
            {
                EnterEvadeMode();
                return;
            }
        }
        else
            m_leashTimer -= uiDiff;

        Unit* victim = m_creature->GetVictim();
        switch (m_creature->GetEntry())
        {
            case BG_AV_NPC_WINTERAX_WITCH_DOCTOR:
            {
                if (m_secondaryTimer <= uiDiff && m_creature->GetHealthPercent() <= 65.0f)
                {
                    if (DoCastSpellIfCan(m_creature, SPELL_AV_HEALING_WAVE) == CAST_OK)
                        m_secondaryTimer = urand(12000, 16000);
                }
                else if (m_secondaryTimer > uiDiff)
                    m_secondaryTimer -= uiDiff;

                if (m_primaryTimer <= uiDiff)
                {
                    uint32 const spellId = urand(0, 1) ? SPELL_AV_FLAME_SHOCK : SPELL_AV_LIGHTNING_BOLT;
                    if (DoCastSpellIfCan(victim, spellId) == CAST_OK)
                        m_primaryTimer = urand(5000, 8000);
                }
                else
                    m_primaryTimer -= uiDiff;
                break;
            }
            case BG_AV_NPC_WINTERAX_SHADOW_HUNTER:
            {
                if (m_secondaryTimer <= uiDiff && m_creature->GetHealthPercent() <= 55.0f)
                {
                    if (DoCastSpellIfCan(m_creature, SPELL_AV_HEALING_WAVE) == CAST_OK)
                        m_secondaryTimer = urand(14000, 18000);
                }
                else if (m_secondaryTimer > uiDiff)
                    m_secondaryTimer -= uiDiff;

                if (m_primaryTimer <= uiDiff)
                {
                    if (DoCastSpellIfCan(victim, SPELL_AV_SHADOW_BOLT) == CAST_OK)
                        m_primaryTimer = urand(4500, 7500);
                }
                else
                    m_primaryTimer -= uiDiff;
                break;
            }
            case BG_AV_NPC_WINTERAX_MYSTIC:
            {
                if (m_secondaryTimer <= uiDiff && m_creature->IsWithinDistInMap(victim, 9.0f))
                {
                    if (DoCastSpellIfCan(m_creature, SPELL_AV_FROST_NOVA) == CAST_OK)
                        m_secondaryTimer = urand(14000, 18000);
                }
                else if (m_secondaryTimer > uiDiff)
                    m_secondaryTimer -= uiDiff;

                if (m_primaryTimer <= uiDiff)
                {
                    if (DoCastSpellIfCan(victim, SPELL_AV_FROSTBOLT) == CAST_OK)
                        m_primaryTimer = urand(4500, 7500);
                }
                else
                    m_primaryTimer -= uiDiff;
                break;
            }
            case BG_AV_NPC_WINTERAX_AXE_THROWER:
            {
                if (m_primaryTimer <= uiDiff)
                {
                    uint32 const spellId = m_creature->IsWithinDistInMap(victim, 6.0f) ? SPELL_AV_CLEAVE : SPELL_AV_FROST_SHOCK;
                    if (DoCastSpellIfCan(victim, spellId) == CAST_OK)
                        m_primaryTimer = urand(5000, 8000);
                }
                else
                    m_primaryTimer -= uiDiff;
                break;
            }
            default: // Berserker (10984) & Warrior (13957)
            {
                if (!m_enraged && m_creature->GetHealthPercent() <= 45.0f)
                {
                    if (DoCastSpellIfCan(m_creature, SPELL_AV_ENRAGE) == CAST_OK)
                        m_enraged = true;
                }
                if (m_primaryTimer <= uiDiff)
                {
                    if (DoCastSpellIfCan(victim, SPELL_AV_CLEAVE) == CAST_OK)
                        m_primaryTimer = urand(6000, 9000);
                }
                else
                    m_primaryTimer -= uiDiff;
                break;
            }
        }

        DoMeleeAttackIfReady();
    }

    float  m_homeX;
    float  m_homeY;
    float  m_homeZ;
    uint32 m_primaryTimer;
    uint32 m_secondaryTimer;
    uint32 m_leashTimer;
    bool   m_enraged;
};

/*######
## npc_av_mine_layer (13356 Stormpike Mine Layer / 13357 Frostwolf Mine Layer)
######*/

struct npc_av_mine_layerAI : public ScriptedAI
{
    explicit npc_av_mine_layerAI(Creature* pCreature)
        : ScriptedAI(pCreature),
          m_team(pCreature->GetEntry() == BG_AV_NPC_STORMPIKE_MINE_LAYER ? TEAM_INDEX_ALLIANCE : TEAM_INDEX_HORDE),
          m_homeX(pCreature->GetPositionX()),
          m_homeY(pCreature->GetPositionY()),
          m_homeZ(pCreature->GetPositionZ()),
          m_patrolIndex(0),
          m_patrolForward(true),
          m_patrolTimer(3000),
          m_plantTimer(urand(12000, 22000)),
          m_leashTimer(1500),
          m_cleaveTimer(6000)
    {
        BuildChokePatrol();
    }

    void Reset() override
    {
        m_patrolTimer = 3000;
        m_leashTimer = 1500;
        m_cleaveTimer = 6000;
    }

    void BuildChokePatrol()
    {
        m_patrolPoints.clear();

        // Anchor patrol to nearest verified valley road spine node (15-35y choke loop, zero cliff/building clips)
        uint32 bestIdx = 0;
        float bestDistSq = 1e9f;
        for (uint32 i = 0; i < s_avValleyRoadCount; ++i)
        {
            float const dx = m_homeX - s_avValleyRoadN2S[i].x;
            float const dy = m_homeY - s_avValleyRoadN2S[i].y;
            float const d2 = dx * dx + dy * dy;
            if (d2 < bestDistSq)
            {
                bestDistSq = d2;
                bestIdx = i;
            }
        }

        if (bestDistSq <= 60.0f * 60.0f)
        {
            if (bestIdx > 0)
                m_patrolPoints.push_back(s_avValleyRoadN2S[bestIdx - 1]);
            m_patrolPoints.push_back(s_avValleyRoadN2S[bestIdx]);
            if (bestIdx + 1 < s_avValleyRoadCount)
                m_patrolPoints.push_back(s_avValleyRoadN2S[bestIdx + 1]);
        }
        else
        {
            m_patrolPoints.push_back({ m_homeX, m_homeY, m_homeZ });
            m_patrolPoints.push_back({ m_homeX + 12.0f, m_homeY + 6.0f, m_homeZ });
            m_patrolPoints.push_back({ m_homeX - 12.0f, m_homeY - 6.0f, m_homeZ });
        }
    }

    void MoveToPatrolPoint()
    {
        if (m_patrolPoints.empty() || m_patrolIndex >= m_patrolPoints.size())
            return;

        AvWaypoint const& wp = m_patrolPoints[m_patrolIndex];
        float const z = ResolveGroundZ(m_creature->GetMap(), wp.x, wp.y, wp.z);
        m_creature->SetWalk(true);
        m_creature->GetMotionMaster()->Clear(false, true);
        m_creature->GetMotionMaster()->MovePoint(m_patrolIndex, wp.x, wp.y, z, FORCED_MOVEMENT_WALK, true);
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        if (m_creature->SelectHostileTarget() && m_creature->GetVictim())
        {
            if (m_leashTimer <= uiDiff)
            {
                m_leashTimer = 1500;
                if (m_creature->GetDistance(m_homeX, m_homeY, m_homeZ) > 45.0f)
                {
                    EnterEvadeMode();
                    return;
                }
            }
            else
                m_leashTimer -= uiDiff;

            if (m_cleaveTimer <= uiDiff)
            {
                if (DoCastSpellIfCan(m_creature->GetVictim(), SPELL_AV_CLEAVE) == CAST_OK)
                    m_cleaveTimer = urand(7000, 10000);
            }
            else
                m_cleaveTimer -= uiDiff;

            DoMeleeAttackIfReady();
            return;
        }

        // OOC Landmine planting every 45s while match is in progress
        if (m_plantTimer <= uiDiff)
        {
            m_plantTimer = 45000;
            if (BattleGroundAV* av = GetAV(m_creature))
            {
                if (av->IsLandminesEnabled() && av->GetStatus() == STATUS_IN_PROGRESS)
                    av->PlantAvLandmine(m_team, m_creature->GetPositionX(), m_creature->GetPositionY(), m_creature->GetPositionZ());
            }
        }
        else
            m_plantTimer -= uiDiff;

        // OOC road choke patrol
        if (!m_patrolPoints.empty())
        {
            if (m_patrolTimer <= uiDiff)
            {
                m_patrolTimer = 4000;
                AvWaypoint const& wp = m_patrolPoints[m_patrolIndex];
                if (m_creature->GetDistance2d(wp.x, wp.y) <= 4.0f)
                {
                    if (m_patrolPoints.size() > 1)
                    {
                        if (m_patrolForward)
                        {
                            if (m_patrolIndex + 1 < m_patrolPoints.size())
                                ++m_patrolIndex;
                            else
                            {
                                m_patrolForward = false;
                                --m_patrolIndex;
                            }
                        }
                        else
                        {
                            if (m_patrolIndex > 0)
                                --m_patrolIndex;
                            else
                            {
                                m_patrolForward = true;
                                ++m_patrolIndex;
                            }
                        }
                    }
                    MoveToPatrolPoint();
                }
                else if (m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                {
                    MoveToPatrolPoint();
                }
            }
            else
                m_patrolTimer -= uiDiff;
        }
    }

    PvpTeamIndex            m_team;
    float                   m_homeX;
    float                   m_homeY;
    float                   m_homeZ;
    std::vector<AvWaypoint> m_patrolPoints;
    uint32                  m_patrolIndex;
    bool                    m_patrolForward;
    uint32                  m_patrolTimer;
    uint32                  m_plantTimer;
    uint32                  m_leashTimer;
    uint32                  m_cleaveTimer;
};

/*######
## npc_av_zinfizzlex (13377 Master Engineer Zinfizzlex)
######*/

bool GossipHello_npc_av_zinfizzlex(Player* pPlayer, Creature* pCreature)
{
    if (pCreature->isQuestGiver())
        pPlayer->PrepareQuestMenu(pCreature->GetObjectGuid());

    if (BattleGroundAV* av = GetAV(pCreature))
    {
        PvpTeamIndex const team = GetTeamIndexByTeamId(pPlayer->GetTeam());
        if (av->IsShreddersEnabled() && team < PVP_TEAM_COUNT && av->GetShredderState(team) == SHREDDER_READY)
        {
            pPlayer->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT,
                "Deploy a battle Shredder into the Field of Strife (20 Armor Scraps or 10 Mine Supplies).",
                GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        }
    }

    pPlayer->SEND_GOSSIP_MENU(pPlayer->GetGossipTextId(pCreature), pCreature->GetObjectGuid());
    return true;
}

bool GossipSelect_npc_av_zinfizzlex(Player* pPlayer, Creature* pCreature, uint32 uiSender, uint32 uiAction)
{
    if (uiSender == GOSSIP_SENDER_MAIN && uiAction == GOSSIP_ACTION_INFO_DEF + 1)
    {
        pPlayer->CLOSE_GOSSIP_MENU();
        if (BattleGroundAV* av = GetAV(pCreature))
        {
            PvpTeamIndex const team = GetTeamIndexByTeamId(pPlayer->GetTeam());
            if (!av->IsShreddersEnabled() || team >= PVP_TEAM_COUNT || av->GetShredderState(team) != SHREDDER_READY)
                return true;

            uint32 payItem = 0;
            uint32 payCount = 0;
            if (pPlayer->HasItemCount(BG_AV_ITEM_ARMOR_SCRAPS, 20))
            {
                payItem = BG_AV_ITEM_ARMOR_SCRAPS;
                payCount = 20;
            }
            else if (pPlayer->HasItemCount(BG_AV_ITEM_IRONDEEP_SUPPLIES, 10))
            {
                payItem = BG_AV_ITEM_IRONDEEP_SUPPLIES;
                payCount = 10;
            }
            else if (pPlayer->HasItemCount(BG_AV_ITEM_COLDTOOTH_SUPPLIES, 10))
            {
                payItem = BG_AV_ITEM_COLDTOOTH_SUPPLIES;
                payCount = 10;
            }
            else
            {
                if (pPlayer->GetSession())
                    pPlayer->GetSession()->SendNotification("Requires 20 Armor Scraps or 10 Mine Supplies to deploy a Shredder.");
                return true;
            }

            if (av->SpawnAssaultShredder(team, pPlayer))
                pPlayer->DestroyItemCount(payItem, payCount, true);
        }
        return true;
    }
    return false;
}

/*######
## npc_av_shredder (13416 Stormpike Shredder Unit / 13378 Frostwolf Shredder Unit)
######*/

struct npc_av_shredderAI : public ScriptedAI
{
    explicit npc_av_shredderAI(Creature* pCreature)
        : ScriptedAI(pCreature),
          m_team(pCreature->GetEntry() == BG_AV_NPC_STORMPIKE_SHREDDER ? TEAM_INDEX_ALLIANCE : TEAM_INDEX_HORDE),
          m_marchInitialized(false),
          m_wpIndex(0),
          m_combatAnchorX(pCreature->GetPositionX()),
          m_combatAnchorY(pCreature->GetPositionY()),
          m_combatAnchorZ(pCreature->GetPositionZ()),
          m_lastOocX(pCreature->GetPositionX()),
          m_lastOocY(pCreature->GetPositionY()),
          m_stuckMs(0),
          m_triedDirectMove(false),
          m_consecutiveStuckSkips(0),
          m_moveWatchdogTimer(1500),
          m_leashCheckTimer(1000),
          m_armorMeltTimer(7000),
          m_cleaveTimer(5000)
    {
    }

    void Reset() override
    {
        m_armorMeltTimer = 7000;
        m_cleaveTimer = 5000;
    }

    bool IsPossessedByPlayer() const
    {
        return m_creature->HasCharmer() ||
               m_creature->HasAuraType(SPELL_AURA_MOD_POSSESS) ||
               m_creature->hasUnitState(UNIT_STAT_POSSESSED);
    }

    bool IsAutonomousBgShredder() const
    {
        BattleGroundAV* av = GetAV(m_creature);
        return av && av->GetShredderGuid(m_team) == m_creature->GetObjectGuid();
    }

    void ResetStuckTracker(bool clearConsecutive = false)
    {
        m_lastOocX = m_creature->GetPositionX();
        m_lastOocY = m_creature->GetPositionY();
        m_stuckMs = 0;
        m_triedDirectMove = false;
        if (clearConsecutive)
            m_consecutiveStuckSkips = 0;
    }

    void BuildMarchPath()
    {
        m_path.clear();
        // Start from Zinfizzlex camp (-154.95, -220.11, 16.62) onto verified FoS road spine (idx 24)
        if (m_team == TEAM_INDEX_ALLIANCE)
            AppendRoadRange(m_path, 24, 55);
        else
            AppendRoadRange(m_path, 24, 6);
    }

    void MoveToCurrentWaypoint(bool generatePath = true)
    {
        if (m_wpIndex >= m_path.size())
            return;

        AvWaypoint const& wp = m_path[m_wpIndex];
        float const z = ResolveGroundZ(m_creature->GetMap(), wp.x, wp.y, wp.z);
        m_creature->SetWalk(false);
        m_creature->GetMotionMaster()->Clear(false, true);
        m_creature->GetMotionMaster()->MovePoint(m_wpIndex, wp.x, wp.y, z, FORCED_MOVEMENT_RUN, generatePath);
    }

    void SoftDropCombatAndResume()
    {
        m_creature->CombatStopWithPets(true);
        m_creature->getThreatManager().clearReferences();
        ResetStuckTracker(true);
        MoveToCurrentWaypoint(true);
    }

    void EnterEvadeMode() override
    {
        if (!IsPossessedByPlayer() && IsAutonomousBgShredder())
            SoftDropCombatAndResume();
        else
            ScriptedAI::EnterEvadeMode();
    }

    void Aggro(Unit* /*pWho*/) override
    {
        ResetStuckTracker(false);
        m_combatAnchorX = m_creature->GetPositionX();
        m_combatAnchorY = m_creature->GetPositionY();
        m_combatAnchorZ = m_creature->GetPositionZ();
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        if (BattleGroundAV* av = GetAV(m_creature))
            if (av->GetShredderGuid(m_team) == m_creature->GetObjectGuid())
                av->OnShredderDied(m_team);
    }

    void MoveInLineOfSight(Unit* pWho) override
    {
        if (IsPossessedByPlayer() || !IsAutonomousBgShredder())
            return;
        if (!pWho || !pWho->IsAlive() || m_creature->GetVictim())
            return;
        if (!m_creature->CanAttackOnSight(pWho))
            return;
        if (!m_creature->IsWithinDistInMap(pWho, 28.0f) || !m_creature->IsWithinLOSInMap(pWho))
            return;
        AttackStart(pWho);
    }

    void MovementInform(uint32 uiMotionType, uint32 uiPointId) override
    {
        if (IsPossessedByPlayer() || !IsAutonomousBgShredder())
            return;
        if (uiMotionType != POINT_MOTION_TYPE || uiPointId != m_wpIndex || m_creature->GetVictim())
            return;

        ResetStuckTracker(true);
        if (m_wpIndex + 1 < m_path.size())
        {
            ++m_wpIndex;
            MoveToCurrentWaypoint(true);
        }
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        // Yield completely if a human player is possessing this Shredder
        if (IsPossessedByPlayer())
            return;

        // Player-crafted personal Shredders (items 17384/17410) stay passive until possessed
        if (!IsAutonomousBgShredder())
            return;

        if (!m_marchInitialized)
        {
            m_marchInitialized = true;
            BuildMarchPath();
            MoveToCurrentWaypoint(true);
        }

        if (m_creature->SelectHostileTarget() && m_creature->GetVictim())
        {
            if (m_leashCheckTimer <= uiDiff)
            {
                m_leashCheckTimer = 1000;
                if (m_creature->GetDistance(m_combatAnchorX, m_combatAnchorY, m_combatAnchorZ) > 30.0f)
                {
                    SoftDropCombatAndResume();
                    return;
                }
            }
            else
                m_leashCheckTimer -= uiDiff;

            if (m_armorMeltTimer <= uiDiff)
            {
                if (DoCastSpellIfCan(m_creature->GetVictim(), BG_AV_SPELL_SHREDDER_ARMOR_MELT) == CAST_OK)
                    m_armorMeltTimer = urand(8000, 12000);
            }
            else
                m_armorMeltTimer -= uiDiff;

            if (m_cleaveTimer <= uiDiff)
            {
                if (DoCastSpellIfCan(m_creature->GetVictim(), SPELL_AV_CLEAVE) == CAST_OK)
                    m_cleaveTimer = urand(6000, 9000);
            }
            else
                m_cleaveTimer -= uiDiff;

            DoMeleeAttackIfReady();
            return;
        }

        if (m_path.empty() || m_wpIndex >= m_path.size())
            return;

        if (m_moveWatchdogTimer <= uiDiff)
        {
            m_moveWatchdogTimer = 1500;
            AvWaypoint const& wp = m_path[m_wpIndex];

            if (m_creature->GetDistance2d(wp.x, wp.y) <= 5.5f)
            {
                ResetStuckTracker(true);
                if (m_wpIndex + 1 < m_path.size())
                {
                    ++m_wpIndex;
                    MoveToCurrentWaypoint(true);
                }
            }
            else if (!m_creature->hasUnitState(UNIT_STAT_NO_FREE_MOVE) && !m_creature->IsNonMeleeSpellCasted(false))
            {
                float const moved = m_creature->GetDistance2d(m_lastOocX, m_lastOocY);
                m_lastOocX = m_creature->GetPositionX();
                m_lastOocY = m_creature->GetPositionY();

                if (moved >= 1.5f)
                {
                    m_stuckMs = 0;
                    m_triedDirectMove = false;
                    m_consecutiveStuckSkips = 0;
                    if (m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                        MoveToCurrentWaypoint(true);
                }
                else
                {
                    m_stuckMs += 1500;
                    if (m_stuckMs >= 9000)
                    {
                        float const wpZ = ResolveGroundZ(m_creature->GetMap(), wp.x, wp.y, wp.z);
                        if (m_consecutiveStuckSkips >= 1)
                        {
                            m_creature->NearTeleportTo(wp.x, wp.y, wpZ, m_creature->GetOrientation());
                            ResetStuckTracker(true);
                        }
                        else
                        {
                            ++m_consecutiveStuckSkips;
                            ResetStuckTracker(false);
                        }
                        if (m_wpIndex + 1 < m_path.size())
                            ++m_wpIndex;
                        MoveToCurrentWaypoint(true);
                    }
                    else if (m_stuckMs >= 4500 && !m_triedDirectMove)
                    {
                        m_triedDirectMove = true;
                        MoveToCurrentWaypoint(false);
                    }
                    else if (m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                    {
                        MoveToCurrentWaypoint(!m_triedDirectMove);
                    }
                }
            }
        }
        else
            m_moveWatchdogTimer -= uiDiff;
    }

    PvpTeamIndex            m_team;
    bool                    m_marchInitialized;
    uint32                  m_wpIndex;
    std::vector<AvWaypoint> m_path;
    float                   m_combatAnchorX;
    float                   m_combatAnchorY;
    float                   m_combatAnchorZ;
    float                   m_lastOocX;
    float                   m_lastOocY;
    uint32                  m_stuckMs;
    bool                    m_triedDirectMove;
    uint8                   m_consecutiveStuckSkips;
    uint32                  m_moveWatchdogTimer;
    uint32                  m_leashCheckTimer;
    uint32                  m_armorMeltTimer;
    uint32                  m_cleaveTimer;
};

/*######
## npc_av_ryson (13151 Syndicate Master Ryson) & event_av_ryson_eye (Events 7216, 7218, 7219)
######*/

bool GossipHello_npc_av_ryson(Player* pPlayer, Creature* pCreature)
{
    if (pCreature->isQuestGiver())
        pPlayer->PrepareQuestMenu(pCreature->GetObjectGuid());

    if (BattleGroundAV* av = GetAV(pCreature))
    {
        if (av->IsSyndicateEnabled())
        {
            bool const isAlliance = (pPlayer->GetTeam() == ALLIANCE);
            uint32 const questId = isAlliance ? BG_AV_QUEST_RYSON_EYE_A : BG_AV_QUEST_RYSON_EYE_H;
            if (pPlayer->GetQuestRewardStatus(questId) || pPlayer->HasItemCount(17354, 1))
            {
                pPlayer->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT,
                    "Give me a Ryson's Beacon to summon the All Seeing Eye.",
                    GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
            }
        }
    }

    pPlayer->SEND_GOSSIP_MENU(pPlayer->GetGossipTextId(pCreature), pCreature->GetObjectGuid());
    return true;
}

bool GossipSelect_npc_av_ryson(Player* pPlayer, Creature* pCreature, uint32 uiSender, uint32 uiAction)
{
    if (uiSender == GOSSIP_SENDER_MAIN && uiAction == GOSSIP_ACTION_INFO_DEF + 1)
    {
        pPlayer->CLOSE_GOSSIP_MENU();
        if (BattleGroundAV* av = GetAV(pCreature))
        {
            if (av->IsSyndicateEnabled())
            {
                bool const isAlliance = (pPlayer->GetTeam() == ALLIANCE);
                uint32 const spellId = isAlliance ? BG_AV_SPELL_RYSON_BEACON_A : BG_AV_SPELL_RYSON_BEACON_H;
                uint32 const itemId  = isAlliance ? BG_AV_ITEM_RYSON_BEACON_A  : BG_AV_ITEM_RYSON_BEACON_H;
                GrantItemViaSpellOrFallback(pPlayer, spellId, itemId);
                sLog.outBasic("[EpicAV] Syndicate Master Ryson granted beacon %u (spell %u) to %s.",
                    itemId, spellId, pPlayer->GetName());
            }
        }
        return true;
    }
    return false;
}

bool ProcessEventId_event_av_ryson_eye(uint32 uiEventId, Object* pSource, Object* /*pTarget*/, bool bIsStart)
{
    if (!bIsStart || !pSource || !pSource->isType(TYPEMASK_WORLDOBJECT))
        return false;

    WorldObject* sourceObj = static_cast<WorldObject*>(pSource);
    BattleGroundAV* av = GetAV(sourceObj);
    if (!av || !av->IsSyndicateEnabled())
        return false;

    PvpTeamIndex team = TEAM_INDEX_NEUTRAL;
    if (uiEventId == BG_AV_EVENT_RYSON_EYE_A)
        team = TEAM_INDEX_ALLIANCE;
    else if (uiEventId == BG_AV_EVENT_RYSON_EYE_H)
        team = TEAM_INDEX_HORDE;
    else if (uiEventId == BG_AV_EVENT_RYSON_BEACON_USE && pSource->GetTypeId() == TYPEID_PLAYER)
        team = GetTeamIndexByTeamId(static_cast<Player*>(pSource)->GetTeam());

    if (team >= PVP_TEAM_COUNT)
        return false;

    return av->OnRysonEyeActivated(team, sourceObj);
}

void AddSC_battleground_av()
{
    // Phase 2: Elemental Lords & Summoning Rituals
    Script* pNewScript = new Script;
    pNewScript->Name = "npc_av_elemental_summoner";
    pNewScript->GetAI = &GetNewAIInstance<npc_av_elemental_summonerAI>;
    pNewScript->pGossipHello = &GossipHello_npc_av_elemental_summoner;
    pNewScript->pGossipSelect = &GossipSelect_npc_av_elemental_summoner;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "boss_av_elemental_lord";
    pNewScript->GetAI = &GetNewAIInstance<boss_av_elemental_lordAI>;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "event_av_summon_elemental";
    pNewScript->pProcessEventId = &ProcessEventId_event_av_summon_elemental;
    pNewScript->RegisterSelf();

    // Phase 3: Wing Commanders, Air Strikes, Cavalry & Ground Assaults
    pNewScript = new Script;
    pNewScript->Name = "npc_av_wing_commander";
    pNewScript->GetAI = &GetNewAIInstance<npc_av_wing_commanderAI>;
    pNewScript->pGossipHello = &GossipHello_npc_av_wing_commander;
    pNewScript->pGossipSelect = &GossipSelect_npc_av_wing_commander;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "npc_av_aerial_unit";
    pNewScript->GetAI = &GetNewAIInstance<npc_av_aerial_unitAI>;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "npc_av_cavalry_commander";
    pNewScript->GetAI = &GetNewAIInstance<ScriptedAI>;
    pNewScript->pGossipHello = &GossipHello_npc_av_cavalry_commander;
    pNewScript->pGossipSelect = &GossipSelect_npc_av_cavalry_commander;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "npc_av_tameable_mount";
    pNewScript->GetAI = &GetNewAIInstance<npc_av_tameable_mountAI>;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "npc_av_war_assault_unit";
    pNewScript->GetAI = &GetNewAIInstance<npc_av_war_assault_unitAI>;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "npc_av_quartermaster";
    pNewScript->GetAI = &GetNewAIInstance<ScriptedAI>;
    pNewScript->pGossipHello = &GossipHello_npc_av_quartermaster;
    pNewScript->pGossipSelect = &GossipSelect_npc_av_quartermaster;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "npc_av_ground_assault_marshal";
    pNewScript->GetAI = &GetNewAIInstance<ScriptedAI>;
    pNewScript->pGossipHello = &GossipHello_npc_av_ground_assault_marshal;
    pNewScript->pGossipSelect = &GossipSelect_npc_av_ground_assault_marshal;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "go_av_airstrike_beacon";
    pNewScript->pGOUse = &GOUse_go_av_airstrike_beacon;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "event_av_beacon_plant";
    pNewScript->pProcessEventId = &ProcessEventId_event_av_beacon_plant;
    pNewScript->RegisterSelf();

    // Phase 4: True 2005 Patch 1.5 Mode (Korrak, Winterax, Landmines, Shredders, Syndicate/Ryson)
    pNewScript = new Script;
    pNewScript->Name = "boss_av_korrak";
    pNewScript->GetAI = &GetNewAIInstance<boss_av_korrakAI>;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "npc_av_winterax_troll";
    pNewScript->GetAI = &GetNewAIInstance<npc_av_winterax_trollAI>;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "npc_av_mine_layer";
    pNewScript->GetAI = &GetNewAIInstance<npc_av_mine_layerAI>;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "npc_av_zinfizzlex";
    pNewScript->GetAI = &GetNewAIInstance<ScriptedAI>;
    pNewScript->pGossipHello = &GossipHello_npc_av_zinfizzlex;
    pNewScript->pGossipSelect = &GossipSelect_npc_av_zinfizzlex;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "npc_av_shredder";
    pNewScript->GetAI = &GetNewAIInstance<npc_av_shredderAI>;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "npc_av_ryson";
    pNewScript->GetAI = &GetNewAIInstance<ScriptedAI>;
    pNewScript->pGossipHello = &GossipHello_npc_av_ryson;
    pNewScript->pGossipSelect = &GossipSelect_npc_av_ryson;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "event_av_ryson_eye";
    pNewScript->pProcessEventId = &ProcessEventId_event_av_ryson_eye;
    pNewScript->RegisterSelf();
}
