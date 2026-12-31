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
#include "ScriptedGossip.h"

using namespace JadeForest;
using namespace JadeReports;

namespace
{
    enum Creatures
    {
        NPC_RELL        = 55335,
        NPC_SULLY       = 55337,
        NPC_LITTLE_LU   = 55338,
        NPC_AMBER       = 55343,
        NPC_NIMM        = 55590,
        NPC_BOMBER      = 54863,
        NPC_FIRE        = 55620,
        NPC_HOZEN       = 55344,
        NPC_RIK_RIK     = 55454
    };

    enum Actions
    {
        ACTION_PROTECT_AMBER = 1,
        ACTION_AMBUSHER_DIED,
        ACTION_GENERAL_DIED
    };

    enum Events
    {
        EVENT_FALLEN_TREE = 1,
        EVENT_RUN_TO_CRASH,
        EVENT_ALERT,
        EVENT_AMBUSH,
        EVENT_GENERAL,
        EVENT_END,
        EVENT_RETURN
    };

    Position const CrashSite = { 334.0f, -2011.0f, 64.1f, 3.2f };
    Position const Ambush[] =
    {
        { 348.0f, -1999.0f, 64.0f, 3.9f },
        { 350.5f, -2015.0f, 63.5f, 3.1f },
        { 330.4f, -2025.0f, 61.7f, 1.5f }
    };
}

struct npc_jade_rell_report : public ReportAI
{
    explicit npc_jade_rell_report(Creature* creature) : ReportAI(creature, LOST_IN_THE_WOODS) { }

    void Begin(Player* player) override
    {
        if (Creature* sully = Spawn(player, NPC_SULLY, { 277.0f, -2011.2f, 69.73f, 0.4f }))
            sully->SetWalk(false);
        if (Creature* lu = Spawn(player, NPC_LITTLE_LU, { 274.0f, -2007.4f, 69.9f, 5.9f }))
            lu->GetMotionMaster()->MoveFollow(me, 3.5f, 2.4f);

        if (Creature* amber = Spawn(player, NPC_AMBER, CrashSite))
        {
            amber->SetStandState(UNIT_STAND_STATE_KNEEL);
            amber->CastSpell(amber, 103444, true);
        }

        if (Creature* plane = Spawn(player, NPC_BOMBER, { 337.0f, -2006.0f, 64.65f, 5.0f }))
        {
            plane->SetDisplayId(27885);
            plane->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        }
        if (Creature* fire = Spawn(player, NPC_FIRE, { 335.0f, -2008.0f, 64.6f, 0.0f }))
            fire->CastSpell(fire, 93393, true);
        if (Creature* nimm = Spawn(player, NPC_NIMM, { 336.25f, -2012.9f, 63.65f, 3.7f }))
            nimm->SetStandState(UNIT_STAND_STATE_DEAD);

        Narrate(player, 53990);
        _events.ScheduleEvent(EVENT_FALLEN_TREE, 2800);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_PROTECT_AMBER && _ready)
        {
            _ready = false;
            if (Creature* amber = Get(NPC_AMBER))
            {
                amber->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                if (Creature* lu = Get(NPC_LITTLE_LU))
                    lu->GetMotionMaster()->MovePoint(1, 333.4f, -2012.2f, 63.99f);
            }
            _events.ScheduleEvent(EVENT_ALERT, 100);
        }
        else if (action == ACTION_AMBUSHER_DIED && ++_defeated == std::size(Ambush))
            _events.ScheduleEvent(EVENT_GENERAL, 1200);
        else if (action == ACTION_GENERAL_DIED)
            _events.ScheduleEvent(EVENT_END, 500);
    }

    void Progress(Player* player, uint32 diff) override
    {
        if (me->GetDistance(CrashSite) > 120.0f)
        {
            Return(player);
            return;
        }

        _events.Update(diff);
        while (uint32 event = _events.ExecuteEvent())
        {
            switch (event)
            {
                case EVENT_FALLEN_TREE:
                    Narrate(player, 53994);
                    Speak(player, NPC_RELL, 53831, 2200);
                    Speak(player, NPC_SULLY, 53832, 5500);
                    Speak(player, NPC_LITTLE_LU, 53833, 9600);
                    Speak(player, NPC_SULLY, 53834, 13300);
                    Speak(player, NPC_SULLY, 53835, 16400);
                    Speak(player, NPC_LITTLE_LU, 53836, 20300);
                    _events.ScheduleEvent(EVENT_RUN_TO_CRASH, 16500);
                    break;
                case EVENT_RUN_TO_CRASH:
                    if (Creature* sully = Get(NPC_SULLY))
                    {
                        Position const path[] =
                        {
                            sully->GetPosition(), { 293.0f, -2012.0f, 68.75f }, { 309.0f, -2011.0f, 67.47f },
                            { 326.0f, -2014.0f, 63.0f }, { 335.0f, -2010.1f, 64.12f }
                        };
                        sully->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path));
                        Speak(player, NPC_SULLY, 53837, 8200);
                    }
                    if (Creature* amber = Get(NPC_AMBER))
                        amber->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                    _ready = true;
                    break;
                case EVENT_ALERT:
                    Speak(player, NPC_RELL, 53838);
                    Speak(player, NPC_RELL, 53839, 2800);
                    Speak(player, NPC_RELL, 53840, 7000);
                    _events.ScheduleEvent(EVENT_AMBUSH, 9500);
                    break;
                case EVENT_AMBUSH:
                    Narrate(player, 54022);
                    me->SetSheath(SHEATH_STATE_MELEE);
                    for (Position const& pos : Ambush)
                        SendFoe(player, NPC_HOZEN, pos);
                    break;
                case EVENT_GENERAL:
                    SendFoe(player, NPC_RIK_RIK, { 373.93f, -2006.06f, 61.65f, 3.14f });
                    break;
                case EVENT_END:
                    if (Creature* amber = Get(NPC_AMBER))
                    {
                        amber->RemoveAurasDueToSpell(103444);
                        amber->SetStandState(UNIT_STAND_STATE_STAND);
                    }
                    Speak(player, NPC_RELL, 53882);
                    Speak(player, NPC_AMBER, 53883, 4600);
                    Speak(player, NPC_SULLY, 53884, 8100);
                    Speak(player, NPC_AMBER, 53885, 12000);
                    Speak(player, NPC_LITTLE_LU, 53886, 16300);
                    _events.ScheduleEvent(EVENT_RETURN, 20200);
                    break;
                case EVENT_RETURN:
                    player->KilledMonsterCredit(67152);
                    Return(player);
                    return;
            }
        }
    }

private:
    void SendFoe(Player* player, uint32 entry, Position const& pos)
    {
        if (Creature* attacker = Spawn(player, entry, pos))
        {
            attacker->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            attacker->AI()->AttackStart(me);
        }
    }

    EventMap _events;
    uint8 _defeated = 0;
    bool _ready = false;
};

class npc_jade_wounded_amber : public CreatureScript
{
public:
    npc_jade_wounded_amber() : CreatureScript("npc_jade_wounded_amber") { }

    bool OnGossipHello(Player* player, Creature* amber) override
    {
        if (player != Listener(amber, LOST_IN_THE_WOODS))
            return true;
        AddGossipItemFor(player, 53012, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, 870034, amber);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* amber, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && player == Listener(amber, LOST_IN_THE_WOODS))
            player->GetVehicleBase()->GetAI()->DoAction(ACTION_PROTECT_AMBER);
        return true;
    }
};

struct npc_jade_report_ambusher : public ScriptedAI
{
    explicit npc_jade_report_ambusher(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        Player* player = Listener(me, LOST_IN_THE_WOODS);
        if (!player || attacker != player->GetVehicleBase())
            damage = 0;
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Player* player = Listener(me, LOST_IN_THE_WOODS))
            player->GetVehicleBase()->GetAI()->DoAction(me->GetEntry() == NPC_RIK_RIK ? ACTION_GENERAL_DIED : ACTION_AMBUSHER_DIED);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (me->GetVictim())
            DoMeleeAttackIfReady();
    }
};

void AddSC_jade_forest_fox_grove()
{
    RegisterCreatureAI(npc_jade_rell_report);
    RegisterCreatureAI(npc_jade_report_ambusher);
    new npc_jade_wounded_amber();
}
