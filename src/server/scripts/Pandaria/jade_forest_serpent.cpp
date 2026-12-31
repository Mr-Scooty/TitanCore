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
#include "jade_forest_reports.h"

using namespace JadeForest;
using namespace JadeReports;

namespace
{
    enum Creatures
    {
        NPC_SULLY   = 55286,
        NPC_AMBER   = 55353,
        NPC_LU      = 55354,
        NPC_RELL    = 55355,
        NPC_TIGER   = 55550,
        NPC_GIZMO   = 55637,
        NPC_SOCKS   = 55611,
        NPC_HOZEN   = 55589
    };

    enum Events
    {
        EVENT_PERCH = 1,
        EVENT_RACCOON,
        EVENT_GIZMO,
        EVENT_SOCKS,
        EVENT_DISTRESS,
        EVENT_RETURN
    };

    struct Shrine
    {
        uint32 Credit;
        Position Location;
        Position Tiger;
    };

    Shrine const Shrines[] =
    {
        { 55349, { 700.0f, -2033.0f, 74.7f }, { 713.0f, -2021.0f, 75.3f } },
        { 55350, { 735.0f, -1700.0f, 69.0f }, { 727.0f, -1716.0f, 69.0f } },
        { 55351, { 997.0f, -1901.0f, 70.0f }, { 970.0f, -1891.0f, 70.4f } }
    };

    Position const Camp = { 717.0f, -2104.0f, 65.7f };
    Position const Ambush[] =
    {
        { 725.0f, -2101.0f, 66.65f }, { 709.0f, -2107.0f, 65.3f }, { 712.0f, -2099.0f, 66.2f }
    };
}

struct npc_jade_sully_report : public ReportAI
{
    explicit npc_jade_sully_report(Creature* creature) : ReportAI(creature, FIRE_FROM_THE_SKY) { }

    void Begin(Player* player) override
    {
        Spawn(player, NPC_RELL, Camp);
        Spawn(player, NPC_AMBER, { 715.03f, -2109.59f, 65.58f, 1.2f });
        Spawn(player, NPC_LU, { 719.21f, -2111.33f, 65.81f, 1.9f });

        Narrate(player, 54019);
        Speak(player, NPC_RELL, 53998, 2500);
        Speak(player, NPC_LU, 53999, 4300);
        Speak(player, NPC_RELL, 54000, 6500);
        Speak(player, NPC_SULLY, 54001, 10800);
        Speak(player, NPC_RELL, 54002, 15800);
        Speak(player, NPC_LU, 54003, 19000);
        Speak(player, NPC_RELL, 54004, 20300);
        Speak(player, NPC_RELL, 54005, 24800);
        Speak(player, NPC_SULLY, 54006, 29100);
        Speak(player, NPC_AMBER, 54007, 30200);
        Speak(player, NPC_AMBER, 54008, 32300);
        Speak(player, NPC_AMBER, 54009, 35100);
        _events.ScheduleEvent(EVENT_PERCH, 36300);

        // Partial shrine progress survives a voluntary vehicle exit.
        for (uint8 i = 0; i < std::size(Shrines); ++i)
            if (player->GetReqKillOrCastCurrentCount(FIRE_FROM_THE_SKY, Shrines[i].Credit))
                _visited |= 1 << i;
        if (_visited & 2)
            BringSocks(player);
    }

    void DoAction(int32 action) override
    {
        if (action == NPC_HOZEN && ++_cleared == std::size(Ambush))
            _events.ScheduleEvent(EVENT_DISTRESS, 900);
    }

    void Progress(Player* player, uint32 diff) override
    {
        if (!me->IsWithinDist2d(847.0f, -1895.0f, 395.0f))
        {
            Return(player);
            return;
        }

        for (uint8 i = 0; i < std::size(Shrines); ++i)
        {
            Shrine const& shrine = Shrines[i];
            if (_visited & (1 << i))
                continue;

            if (!(_hunting & (1 << i)) && me->IsWithinDist2d(&shrine.Location, 52.0f))
            {
                _hunting |= 1 << i;
                if (Creature* tiger = Threat(player, NPC_TIGER, shrine.Tiger))
                    tiger->AI()->AttackStart(me);
            }

            if (me->IsWithinDist2d(&shrine.Location, 25.0f) && me->IsWithinDist3d(&shrine.Location, 40.0f))
            {
                _visited |= 1 << i;
                player->KilledMonsterCredit(shrine.Credit);
                if (shrine.Credit == 55350)
                {
                    Narrate(player, 54026);
                    _events.ScheduleEvent(EVENT_RACCOON, 2200);
                }
                else if (shrine.Credit == 55351)
                    Narrate(player, 54038);

                if (_visited == 7)
                {
                    Speak(player, NPC_SULLY, 54039, 3500);
                    Speak(player, NPC_SULLY, 54040, 6100);
                }
            }
        }

        if (_visited == 7 && !_ambushed && me->IsWithinDist3d(&Camp, 65.0f))
        {
            _ambushed = true;
            Creature* rell = Get(NPC_RELL);
            if (rell)
            {
                rell->SetStandState(UNIT_STAND_STATE_KNEEL);
                Speak(player, NPC_RELL, 58591);
                Speak(player, NPC_RELL, 58589, 1100);
                Speak(player, NPC_RELL, 58590, 7900);
            }
            Speak(player, NPC_SULLY, 54067, 2100);
            Speak(player, NPC_SULLY, 54068, 5200);
            for (Position const& pos : Ambush)
                if (Creature* enemy = Threat(player, NPC_HOZEN, pos))
                    enemy->AI()->AttackStart(rell ? rell : me);
        }

        _events.Update(diff);
        while (uint32 event = _events.ExecuteEvent())
        {
            switch (event)
            {
                case EVENT_PERCH:
                    if (Creature* amber = Get(NPC_AMBER))
                        amber->GetMotionMaster()->MoveJump(700.0f, -2033.0f, 123.47f, 20.0f, 34.0f);
                    Narrate(player, 54021);
                    Speak(player, NPC_SULLY, 54023, 3000);
                    break;
                case EVENT_RACCOON:
                    if (Creature* gizmo = Spawn(player, NPC_GIZMO, me->GetNearPosition(3.0f, 0.0f)))
                        gizmo->GetMotionMaster()->MoveFollow(me, 2.5f, 2.8f);
                    Narrate(player, 54027);
                    Speak(player, NPC_SULLY, 54031, 3000);
                    Speak(player, NPC_GIZMO, 54128, 5600);
                    _events.ScheduleEvent(EVENT_GIZMO, 6600);
                    break;
                case EVENT_GIZMO:
                    if (Creature* gizmo = Get(NPC_GIZMO))
                    {
                        gizmo->GetMotionMaster()->Clear();
                        gizmo->SetStandState(UNIT_STAND_STATE_DEAD);
                        gizmo->DespawnOrUnsummon(4700);
                    }
                    Speak(player, NPC_SULLY, 54029);
                    Speak(player, NPC_SULLY, 54032, 1800);
                    _events.ScheduleEvent(EVENT_SOCKS, 6000);
                    break;
                case EVENT_SOCKS:
                    BringSocks(player);
                    Narrate(player, 54033);
                    Speak(player, NPC_SULLY, 54035, 3300);
                    break;
                case EVENT_DISTRESS:
                    Speak(player, NPC_SULLY, 54044);
                    _events.ScheduleEvent(EVENT_RETURN, 3400);
                    break;
                case EVENT_RETURN:
                    player->KilledMonsterCredit(55352);
                    Return(player);
                    return;
            }
        }
    }

private:
    Creature* Threat(Player* player, uint32 entry, Position const& pos)
    {
        Creature* enemy = Spawn(player, entry, pos);
        if (enemy)
            enemy->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        return enemy;
    }

    void BringSocks(Player* player)
    {
        if (Creature* socks = Spawn(player, NPC_SOCKS, me->GetNearPosition(2.0f, 1.2f)))
            socks->GetMotionMaster()->MoveFollow(me, 2.5f, 2.5f);
    }

    EventMap _events;
    uint8 _visited = 0;
    uint8 _hunting = 0;
    uint8 _cleared = 0;
    bool _ambushed = false;
};

struct npc_jade_scope_target : public ScriptedAI
{
    explicit npc_jade_scope_target(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (spell->Id == 104005)
            if (Player* player = Listener(me, FIRE_FROM_THE_SKY))
                if (player->GetVehicleBase() == caster && !_timer)
                    _timer = 1000;
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        // Kiryn's Smoke Bomb makes the marked tiger trigger Sniper Shot
        // on itself. Sully's scope uses an external shooter instead.
        if (Player* listener = Listener(me, ON_THE_RIGHT_TRACK))
        {
            if (attacker != me && attacker != listener->GetVehicleBase())
                damage = 0;
            return;
        }

        Player* player = Listener(me, FIRE_FROM_THE_SKY);
        if (!player || (attacker != player->GetVehicleBase() && attacker != FindCompanion(player, NPC_AMBER)))
            damage = 0;
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Player* player = Listener(me, FIRE_FROM_THE_SKY))
        {
            if (me->GetEntry() == NPC_HOZEN)
                player->GetVehicleBase()->GetAI()->DoAction(NPC_HOZEN);
            else
                JadeForest::Talk(player, player->GetVehicleBase()->ToCreature(), urand(54010, 54017));
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer)
        {
            if (_timer > diff)
                _timer -= diff;
            else
            {
                _timer = 0;
                if (Player* player = Listener(me, FIRE_FROM_THE_SKY))
                {
                    // Amber can be beyond the loaded grid, on the other
                    // side of the island. The scope still marks her target.
                    Unit* shooter = FindCompanion(player, NPC_AMBER);
                    if (!shooter || !shooter->IsWithinDistInMap(me, 95.0f))
                        shooter = player->GetVehicleBase();
                    shooter->CastSpell(me, 103621, true);
                    if (me->IsAlive())
                        shooter->Kill(me);
                }
                return;
            }
        }
        if (me->GetVictim() && me->GetEntry() == NPC_TIGER)
            DoMeleeAttackIfReady();
        else if (me->GetEntry() == NPC_HOZEN && me->isAttackReady())
        {
            me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);
            me->resetAttackTimer();
        }
    }

private:
    uint32 _timer = 0;
};

void AddSC_jade_forest_serpent()
{
    RegisterCreatureAI(npc_jade_sully_report);
    RegisterCreatureAI(npc_jade_scope_target);
}
