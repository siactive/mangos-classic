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
SDComment: Alterac Valley Epic 2005 Phase 2: Ivus the Forest Lord, Lokholar the Ice Lord, Arch Druid Renferal, Primalist Thurloga, and 10-player Summoning Ritual event handler.
SDCategory: Battlegrounds
EndScriptData */

#include "AI/ScriptDevAI/include/sc_common.h"
#include "BattleGround/BattleGroundAV.h"
#include "BattleGround/BattleGroundMgr.h"
#include "Entities/GameObject.h"
#include "Spells/SpellAuras.h"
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

void AddSC_battleground_av()
{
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
}
