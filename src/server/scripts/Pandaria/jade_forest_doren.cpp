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
#include "jade_forest.h"
#include "MotionMaster.h"
#include "ScriptedCreature.h"

using namespace JadeForest;

namespace
{
    enum Creatures
    {
        NPC_NAZGRIM_CAMP    = 65999,
        NPC_NAZGRIM_DEN     = 66682,
        NPC_TARAN_ZHU       = 66644
    };

    enum Spells
    {
        SPELL_LEAP           = 130528,
        SPELL_THRUST         = 130515,
        SPELL_BLADESTORM     = 128969,
        SPELL_SHA_EFFECT     = 129925,
        SPELL_SHA_TRANSFORM  = 129943,
        SPELL_REJECTION      = 130925,
        SPELL_CRUSHING_DOUBT = 131097
    };
}

struct npc_jade_captain_doren : public ScriptedAI
{
    explicit npc_jade_captain_doren(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _changing = false;
        _sha = false;
        _bladestorm = false;
        for (uint32 aura : { SPELL_SHA_EFFECT, SPELL_SHA_TRANSFORM, SPELL_BLADESTORM })
            me->RemoveAurasDueToSpell(aura);
    }

    void EnterCombat(Unit* who) override
    {
        if (Player* player = who->GetCharmerOrOwnerPlayerOrPlayerItself())
            JadeForest::Talk(player, me, 67252);
        DoCastVictim(SPELL_LEAP);
        _events.ScheduleEvent(EVENT_THRUST, 2500);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (_changing)
        {
            damage = 0;
            return;
        }

        if (_sha || damage >= me->GetHealth())
            return;

        if (!me->HealthBelowPctDamaged(50, damage))
        {
            if (!_bladestorm && me->HealthBelowPctDamaged(75, damage))
            {
                _bladestorm = true;
                DoCastSelf(SPELL_BLADESTORM, true);
            }
            return;
        }

        _changing = true;
        me->RemoveAurasDueToSpell(SPELL_BLADESTORM);
        me->InterruptNonMeleeSpells(true);
        me->StopMoving();
        DoCastSelf(SPELL_SHA_EFFECT, true);
        if (Player* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr)
        {
            JadeForest::Talk(player, me, 67253);
            Line(player, me, 67266, 3000);
            Line(player, me, 67254, 5100);
        }

        _events.Reset();
        _events.ScheduleEvent(EVENT_TRANSFORM, 4400);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_THRUST:
                DoCastVictim(SPELL_THRUST); // Triggers Hack, then Slash.
                _events.ScheduleEvent(EVENT_THRUST, 8000);
                break;
            case EVENT_TRANSFORM:
                _changing = false;
                _sha = true;
                DoCastSelf(SPELL_SHA_TRANSFORM, true);
                _events.ScheduleEvent(EVENT_REJECTION, 2000);
                _events.ScheduleEvent(EVENT_DOUBT, 5000);
                break;
            case EVENT_REJECTION:
                DoCastSelf(SPELL_REJECTION);
                _events.ScheduleEvent(EVENT_REJECTION, 5000);
                break;
            case EVENT_DOUBT:
                DoCastVictim(SPELL_CRUSHING_DOUBT);
                break;
            default:
                break;
        }
        if (!_changing)
            DoMeleeAttackIfReady();
    }

private:
    enum Events
    {
        EVENT_THRUST = 1,
        EVENT_TRANSFORM,
        EVENT_REJECTION,
        EVENT_DOUBT
    };

    EventMap _events;
    bool _changing = false;
    bool _sha = false;
    bool _bladestorm = false;
};

class quest_jade_darkness_within : public QuestScript
{
public:
    quest_jade_darkness_within() : QuestScript("quest_jade_darkness_within") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus status) override
    {
        if (player->GetMapId() != 870 || !player->IsInWorld())
            return;

        if (status == QUEST_STATUS_INCOMPLETE)
            Line(player, player->FindNearestCreature(NPC_NAZGRIM_CAMP, 20.0f), 67750, 500);
        else if (status == QUEST_STATUS_COMPLETE)
            After(player, 600, &Debrief);
    }

private:
    static void Debrief(Player* player)
    {
        if (player->GetDistance2d(2551.12f, -347.25f) > 85.0f)
            return;

        TempSummon* nazgrim = player->SummonCreature(NPC_NAZGRIM_DEN, { 2550.0f, -358.0f, 343.6f, 1.4f },
            TEMPSUMMON_TIMED_DESPAWN, 73000, 0, true);
        TempSummon* zhu = player->SummonCreature(NPC_TARAN_ZHU, { 2544.0f, -355.0f, 343.7f, 0.1f },
            TEMPSUMMON_TIMED_DESPAWN, 56800, 0, true);
        if (!nazgrim || !zhu)
            return;

        nazgrim->GetMotionMaster()->MovePoint(1, 2550.4f, -352.2f, 343.7f);
        zhu->SetWalk(true);
        zhu->GetMotionMaster()->MovePoint(1, 2546.9f, -352.0f, 343.7f);
        Line(player, nazgrim, 67751, 1100);
        Line(player, nazgrim, 67752, 4300);
        Line(player, zhu, 67753, 9500);
        Line(player, zhu, 68335, 17300);
        Line(player, nazgrim, 67754, 22200);
        Line(player, nazgrim, 68334, 25500);
        Line(player, zhu, 67755, 31400);
        Line(player, nazgrim, 67756, 37000);
        Line(player, zhu, 67757, 39900);
        Line(player, zhu, 67819, 45500);
        Line(player, zhu, 67820, 50100);
        Line(player, nazgrim, 67758, 56900);
        Line(player, nazgrim, 67759, 63400);
    }
};

void AddSC_jade_forest_doren()
{
    RegisterCreatureAI(npc_jade_captain_doren);
    new quest_jade_darkness_within();
}
