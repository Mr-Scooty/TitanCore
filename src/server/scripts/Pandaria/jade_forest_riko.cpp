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
#include "SpellScript.h"

using namespace JadeForest;
using namespace JadeReports;

namespace
{
    enum Rescue
    {
        NPC_RIKO          = 55686,
        NPC_SHOKIA        = 55687,
        NPC_KIRYN         = 55688,
        NPC_JINYU         = 55692,
        NPC_SCOUT         = 55693,
        NPC_SOLDIER       = 55780,
        NPC_BOMBER        = 54863,
        SPELL_HELMET      = 104720,
        SPELL_STEALTH     = 1784,
        SPELL_NET         = 104716,
        SPELL_REMOVE_MASK = 104696
    };

    enum Actions
    {
        ACTION_DEFEND = 1,
        ACTION_JINYU_DIED,
        ACTION_SCOUT_DIED
    };

    enum Events
    {
        EVENT_SCOUT_AHEAD = 1,
        EVENT_TEMPER,
        EVENT_FOLLOW,
        EVENT_TRAP,
        EVENT_HELP,
        EVENT_PREPARE,
        EVENT_ATTACK,
        EVENT_SCOUT,
        EVENT_REWARD,
        EVENT_UNMASK,
        EVENT_FLEE,
        EVENT_RETURN
    };

    Position const ToPlane[] =
    {
        { 435.4f, -2033.2f, 49.46f }, { 421.0f, -2029.0f, 49.18f }, { 409.0f, -2029.0f, 51.23f },
        { 389.0f, -2029.0f, 54.58f }, { 375.5f, -2026.9f, 56.58f }
    };
    Position const Ambush[] =
    {
        { 352.14f, -2007.82f, 64.4f, 5.14f },
        { 358.0f, -2053.0f, 57.09f, 0.91f },
        { 352.14f, -2007.82f, 64.4f, 5.14f }
    };
}

struct npc_jade_riko_rescue : public ReportAI
{
    explicit npc_jade_riko_rescue(Creature* creature) : ReportAI(creature, FRIEND_OF_MY_ENEMY) { }

    void Begin(Player* player) override
    {
        Spawn(player, NPC_SHOKIA, { 435.0f, -2027.0f, 49.99f, 3.2f });
        Spawn(player, NPC_KIRYN, { 435.4f, -2033.2f, 49.46f, 3.2f });
        if (Creature* prisoner = Spawn(player, NPC_SOLDIER, { 436.0f, -2026.0f, 49.89f, 3.9f }))
        {
            // The captive is normally hostile to the Horde.
            prisoner->setFaction(35);
            prisoner->CastSpell(prisoner, SPELL_HELMET, true);
            prisoner->SetStandState(UNIT_STAND_STATE_KNEEL);
        }
        if (Creature* plane = Spawn(player, NPC_BOMBER, { 365.0f, -2021.0f, 58.99f, 5.0f }))
        {
            plane->SetDisplayId(27885);
            plane->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        }

        Narrate(player, 54428);
        Speak(player, NPC_SHOKIA, 54433, 2300);
        Speak(player, NPC_KIRYN, 54434, 5200);
        _events.ScheduleEvent(EVENT_SCOUT_AHEAD, 8200);
        _events.ScheduleEvent(EVENT_TEMPER, 16400);
        _events.ScheduleEvent(EVENT_FOLLOW, 22200);
        _events.ScheduleEvent(EVENT_TRAP, 24100);
        _events.ScheduleEvent(EVENT_HELP, 26300);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (!attacker || (attacker->GetEntry() != NPC_JINYU && attacker->GetEntry() != NPC_SCOUT))
            damage = 0;
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_DEFEND:
                if (Creature* kiryn = Get(NPC_KIRYN))
                    if (kiryn->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP))
                    {
                        kiryn->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                        _events.ScheduleEvent(EVENT_PREPARE, 100);
                    }
                break;
            case ACTION_JINYU_DIED:
                if (++_defeated == std::size(Ambush))
                    _events.ScheduleEvent(EVENT_SCOUT, 1200);
                break;
            case ACTION_SCOUT_DIED:
                _events.ScheduleEvent(EVENT_REWARD, 800);
                break;
        }
    }

    void Progress(Player* player, uint32 diff) override
    {
        if (!me->IsWithinDist3d(&ToPlane[std::size(ToPlane) - 1], 105.0f))
        {
            Return(player);
            return;
        }

        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case EVENT_SCOUT_AHEAD:
                if (Creature* kiryn = Get(NPC_KIRYN))
                {
                    kiryn->CastSpell(kiryn, SPELL_STEALTH, true);
                    kiryn->GetMotionMaster()->MoveSmoothPath(1, ToPlane, std::size(ToPlane));
                }
                Narrate(player, 54429);
                Speak(player, NPC_SHOKIA, 54435, 1200);
                Speak(player, NPC_RIKO, 54436, 5100);
                break;
            case EVENT_TEMPER:
                Narrate(player, 54430);
                Speak(player, NPC_RIKO, 54437, 1600);
                break;
            case EVENT_FOLLOW:
                Narrate(player, 54431);
                break;
            case EVENT_TRAP:
                if (Creature* kiryn = Get(NPC_KIRYN))
                {
                    kiryn->RemoveAurasDueToSpell(SPELL_STEALTH);
                    kiryn->CastSpell(kiryn, SPELL_NET, true);
                    kiryn->SetFacingToObject(me);
                    Speak(player, NPC_KIRYN, 54438);
                }
                break;
            case EVENT_HELP:
                Narrate(player, 54449);
                Speak(player, NPC_RIKO, 54439, 1800);
                if (Creature* kiryn = Get(NPC_KIRYN))
                    kiryn->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                break;
            case EVENT_PREPARE:
                me->HandleEmoteCommand(EMOTE_ONESHOT_FLEX);
                Speak(player, NPC_RIKO, 54452);
                Speak(player, NPC_RIKO, 54450, 2300);
                _events.ScheduleEvent(EVENT_ATTACK, 4300);
                break;
            case EVENT_ATTACK:
                if (!_sent)
                    Narrate(player, 54432);
                Attack(player, NPC_JINYU, Ambush[_sent++]);
                if (_sent < std::size(Ambush))
                    _events.ScheduleEvent(EVENT_ATTACK, 5100);
                break;
            case EVENT_SCOUT:
                Attack(player, NPC_SCOUT, { 352.18f, -2027.27f, 58.74f, 5.96f });
                Speak(player, NPC_SCOUT, 54454);
                Speak(player, NPC_RIKO, 54453, 1900);
                break;
            case EVENT_REWARD:
                Narrate(player, 54456);
                if (Creature* kiryn = Get(NPC_KIRYN))
                {
                    kiryn->RemoveAurasDueToSpell(SPELL_NET);
                    kiryn->SetFacingToObject(me);
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL);
                    me->GetMotionMaster()->MovePoint(2, kiryn->GetNearPosition(2.0f, 0.0f));
                    Speak(player, NPC_KIRYN, 54440, 3200);
                    Speak(player, NPC_RIKO, 54441, 6100);
                    Speak(player, NPC_KIRYN, 54442, 9800);
                }
                _events.ScheduleEvent(EVENT_UNMASK, 12700);
                break;
            case EVENT_UNMASK:
                if (Creature* kiryn = Get(NPC_KIRYN))
                {
                    me->SetFacingToObject(kiryn);
                    kiryn->CastSpell(kiryn, SPELL_REMOVE_MASK, true);
                }
                me->HandleEmoteCommand(EMOTE_ONESHOT_COWER);
                Speak(player, NPC_RIKO, 54443, 700);
                _events.ScheduleEvent(EVENT_FLEE, 5200);
                break;
            case EVENT_FLEE:
                Speak(player, NPC_RIKO, 54455);
                me->GetMotionMaster()->MovePoint(3, ToPlane[1]);
                _events.ScheduleEvent(EVENT_RETURN, 4300);
                break;
            case EVENT_RETURN:
                Return(player);
                break;
        }
    }

private:
    void Attack(Player* player, uint32 entry, Position const& position)
    {
        if (Creature* enemy = Spawn(player, entry, position))
        {
            enemy->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            enemy->AI()->AttackStart(me);
        }
    }

    EventMap _events;
    uint8 _sent = 0;
    uint8 _defeated = 0;
};

class npc_jade_trapped_kiryn : public CreatureScript
{
public:
    npc_jade_trapped_kiryn() : CreatureScript("npc_jade_trapped_kiryn") { }

    bool OnGossipHello(Player* player, Creature* kiryn) override
    {
        if (player == Listener(kiryn, FRIEND_OF_MY_ENEMY))
        {
            AddGossipItemFor(player, 53026, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
            SendGossipMenuFor(player, 870067, kiryn);
        }
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* kiryn, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && player == Listener(kiryn, FRIEND_OF_MY_ENEMY))
            player->GetVehicleBase()->GetAI()->DoAction(ACTION_DEFEND);
        return true;
    }
};

struct npc_jade_riko_ambusher : public ScriptedAI
{
    explicit npc_jade_riko_ambusher(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        Player* player = Listener(me, FRIEND_OF_MY_ENEMY);
        if (!player || attacker != player->GetVehicleBase())
            damage = 0;
    }

    void JustDied(Unit* /*killer*/) override
    {
        // The scout's death can already have completed the quest before JustDied.
        if (TempSummon* summon = me->ToTempSummon())
            if (Player* player = ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()))
                if (Unit* riko = player->GetVehicleBase())
                    if (riko->GetEntry() == NPC_RIKO)
                    {
                        if (me->GetEntry() == NPC_SCOUT && Needs(player, FRIEND_OF_MY_ENEMY))
                            player->KilledMonsterCredit(NPC_SCOUT);
                        riko->GetAI()->DoAction(me->GetEntry() == NPC_SCOUT ? ACTION_SCOUT_DIED : ACTION_JINYU_DIED);
                    }
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (me->GetVictim())
            DoMeleeAttackIfReady();
    }
};

class spell_jade_riko_attack : public SpellScript
{
    PrepareSpellScript(spell_jade_riko_attack);

    SpellCastResult Check()
    {
        Creature* target = GetExplTargetUnit() ? GetExplTargetUnit()->ToCreature() : nullptr;
        if (target && (target->GetEntry() == NPC_JINYU || target->GetEntry() == NPC_SCOUT))
            if (Player* player = Listener(target, FRIEND_OF_MY_ENEMY))
                if (player->GetVehicleBase() == GetCaster())
                    return SPELL_CAST_OK;

        return SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_riko_attack::Check);
    }
};

void AddSC_jade_forest_riko()
{
    RegisterCreatureAI(npc_jade_riko_rescue);
    RegisterCreatureAI(npc_jade_riko_ambusher);
    new npc_jade_trapped_kiryn();
    RegisterSpellScript(spell_jade_riko_attack);
}
