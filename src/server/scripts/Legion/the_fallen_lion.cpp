/*
 * Copyright (C) 2008-2018 TrinityCore <https://www.trinitycore.org/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "legion_intro.h"
#include "Creature.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

using namespace LegionIntro;

namespace
{
    enum Flight : uint32
    {
        NPC_GILNEAN_GRYPHON    = 100696,
        NPC_PLAYER_GRYPHON     = 101677,
        NPC_TESS_GRYPHON       = 101816,
        NPC_TESS               = 101820,
        NPC_LORNA              = 101822,
        SPELL_FLY_IN           = 200569,
        SPELL_RIDE             = 125684,
        SPELL_APPROACH_KEEP    = 220598,
        POINT_STORMWIND_KEEP   = 1
    };

    Position const FlightToKeep[] =
    {
        { -8386.34f, 1351.83f, 136.35f },
        { -8387.71f, 1331.25f, 136.949f },
        { -8388.00f, 1276.64f, 136.949f },
        { -8394.79f, 1234.05f, 136.949f },
        { -8422.32f, 1168.42f, 136.949f },
        { -8454.29f, 1049.01f, 136.949f },
        { -8507.18f, 983.802f, 136.949f },
        { -8544.52f, 931.611f, 142.362f },
        { -8573.88f, 895.201f, 136.949f },
        { -8601.33f, 858.684f, 136.949f },
        { -8630.59f, 817.844f, 136.949f },
        { -8634.53f, 789.677f, 136.949f },
        { -8653.88f, 752.198f, 140.626f },
        { -8689.17f, 716.826f, 142.876f },
        { -8697.11f, 660.427f, 136.949f },
        { -8696.37f, 587.007f, 136.949f },
        { -8640.24f, 551.757f, 136.949f },
        { -8583.79f, 509.368f, 123.235f },
        { -8541.48f, 459.236f, 108.580f }
    };
}

// Each cast produces three personal mounts. Only the centre one carries
// the player. Other players on deck can start their own escort immediately.
struct npc_fallen_lion_gryphon : public ScriptedAI
{
    explicit npc_fallen_lion_gryphon(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        me->SetCanFly(true);
    }

    void OnCharmed(bool /*apply*/) override { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_THE_FALLEN_LION) != QUEST_STATUS_INCOMPLETE || !me->GetVehicleKit())
        {
            me->DespawnOrUnsummon(100);
            return;
        }

        me->setFaction(player->getFaction());
        if (me->GetEntry() == NPC_PLAYER_GRYPHON)
            player->CastSpell(me, SPELL_RIDE, true);
        else if (TempSummon* escort = player->SummonCreature(me->GetEntry() == NPC_TESS_GRYPHON ? NPC_TESS : NPC_LORNA,
            me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 90000, 0, true))
            escort->EnterVehicle(me);
    }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        if (!apply)
        {
            if (Player* player = passenger->ToPlayer())
                player->RemoveAurasDueToSpell(SPELL_FLY_IN);
            else if (Creature* escort = passenger->ToCreature())
                escort->DespawnOrUnsummon(500);
            me->DespawnOrUnsummon(1000);
            return;
        }

        if (Player* player = passenger->ToPlayer())
            player->KilledMonsterCredit(NPC_GILNEAN_GRYPHON);

        _takeOff = 700;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_takeOff)
        {
            if (_takeOff > diff)
            {
                _takeOff -= diff;
                return;
            }

            _takeOff = 0;
            if (!me->GetVehicleKit()->GetPassenger(0))
                return;

            float side = me->GetEntry() == NPC_PLAYER_GRYPHON ? 0.0f : me->GetEntry() == NPC_TESS_GRYPHON ? -4.0f : 4.0f;
            std::array<Position, std::size(FlightToKeep)> path;
            std::copy(std::begin(FlightToKeep), std::end(FlightToKeep), path.begin());
            for (Position& waypoint : path)
                waypoint.m_positionX += side;
            path.front() = me->GetPosition();
            me->SetSpeed(MOVE_FLIGHT, 28.0f);
            me->SetSpeed(MOVE_RUN, 28.0f);
            me->GetMotionMaster()->MoveSmoothPath(POINT_STORMWIND_KEEP, path.data(), path.size(), false, true);
            _approaching = me->GetEntry() == NPC_PLAYER_GRYPHON;
        }

        if (_approaching && me->IsWithinDist3d(std::end(FlightToKeep) - 1, 180.0f))
        {
            _approaching = false;
            if (Unit* passenger = me->GetVehicleKit()->GetPassenger(0))
                passenger->CastSpell(passenger, SPELL_APPROACH_KEEP, true);
        }
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == EFFECT_MOTION_TYPE && point == POINT_STORMWIND_KEEP)
            me->GetVehicleKit()->RemoveAllPassengers();
    }

private:
    uint32 _takeOff = 0;
    bool _approaching = false;
};

void AddSC_the_fallen_lion()
{
    RegisterCreatureAI(npc_fallen_lion_gryphon);
}
