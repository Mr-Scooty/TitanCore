/*
 * Copyright (C) 2008-2019 TrinityCore <http://www.trinitycore.org/>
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

#include "ScriptMgr.h"
#include "Creature.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ScriptedCreature.h"

namespace
{
    enum TigersWood
    {
        SPELL_PARACHUTE      = 56093,
        SPELL_AIR_STRIKE     = 125997,
        SPELL_SHIELD_SLAM    = 125978,
        NPC_PARATROOPER      = 63782,
        POINT_LANDING        = 1,
        EVENT_AIR_STRIKE     = 1,
        EVENT_SHIELD_SLAM    = 2
    };
}

// The Battleworn Paratroopers in the canopy use a different entry from
// those already on patrol. Anchor evades at the landing site on the slope.
struct npc_jade_battleworn_paratrooper : public ScriptedAI
{
    npc_jade_battleworn_paratrooper(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _descending = false;
        if (me->GetEntry() != NPC_PARATROOPER)
            return;

        Position end = me->GetPosition();
        float floor = me->GetMap()->GetHeight(me->GetPhaseShift(), end.GetPositionX(), end.GetPositionY(), end.GetPositionZ() + 1.0f, true, 90.0f);
        if (floor <= INVALID_HEIGHT || end.GetPositionZ() < floor + 3.0f)
            return;

        _descending = true;
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        me->CastSpell(me, SPELL_PARACHUTE, true);
        end.m_positionZ = floor + 0.1f;
        me->SetHomePosition(end);
        me->SetWalk(false);
        me->SetSpeed(MOVE_RUN, 3.5f);
        me->GetMotionMaster()->MovePoint(POINT_LANDING, end, false);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (!_descending || type != POINT_MOTION_TYPE || id != POINT_LANDING)
            return;

        _descending = false;
        me->RemoveAurasDueToSpell(SPELL_PARACHUTE);
        me->SetDisableGravity(false);
        me->SetSpeedRate(MOVE_RUN, me->GetCreatureTemplate()->speed_run);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void EnterCombat(Unit*) override
    {
        _events.ScheduleEvent(EVENT_AIR_STRIKE, urand(2000, 5000));
        _events.ScheduleEvent(EVENT_SHIELD_SLAM, urand(8000, 10000));
    }

    void UpdateAI(uint32 diff) override
    {
        if (_descending || !UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_AIR_STRIKE:
                DoCastVictim(SPELL_AIR_STRIKE);
                _events.Repeat(12000, 20000);
                break;
            case EVENT_SHIELD_SLAM:
                DoCastVictim(SPELL_SHIELD_SLAM);
                _events.Repeat(20000, 25000);
                break;
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    bool _descending = false;
};

void AddSC_jade_forest_tigers_wood()
{
    RegisterCreatureAI(npc_jade_battleworn_paratrooper);
}
