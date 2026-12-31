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
#include "GameObject.h"
#include "ScriptedGossip.h"

using namespace JadeForest;
using namespace JadeReports;

namespace
{
    enum Creatures
    {
        NPC_LITTLE_LU      = 55371,
        NPC_AMBER          = 55372,
        NPC_RELL           = 55373,
        NPC_SULLY          = 55374,
        NPC_STATUE         = 55378,
        NPC_ORC_STATUE     = 55380,
        NPC_WIDOW_GREENPAW = 55381,
        NPC_SOCKS          = 55611,
        NPC_RIKO           = 55668,
        NPC_SHOKIA         = 55669,
        NPC_KIRYN          = 55670,
        NPC_GORROK         = 55671
    };

    constexpr uint32 GO_WARNING = 209615;
    constexpr uint32 SPELL_JADEFICATION = 103475;
    constexpr uint32 SPELL_JADE_FLAY = 103555;

    Position const Statues[] =
    {
        { 1488.0f, -1275.0f, 245.33f, 1.2f }, { 1492.0f, -1264.0f, 244.45f, 0.06f },
        { 1502.0f, -1261.0f, 244.23f, 4.1f }, { 1515.0f, -1262.0f, 244.56f, 2.6f },
        { 1521.0f, -1283.0f, 246.04f, 0.87f }
    };

    uint32 ActiveReport(Player* player)
    {
        if (Unit* vehicle = player->GetVehicleBase())
        {
            if (vehicle->GetEntry() == NPC_LITTLE_LU && Needs(player, LITTLE_LU_REPORT))
                return LITTLE_LU_REPORT;
            if (vehicle->GetEntry() == NPC_GORROK && Needs(player, RIKO_REPORT))
                return RIKO_REPORT;
        }

        return 0;
    }

    bool Investigated(Player* player, uint32 quest)
    {
        return player->GetReqKillOrCastCurrentCount(quest, GO_WARNING) && player->GetReqKillOrCastCurrentCount(quest, NPC_STATUE) &&
            (quest == RIKO_REPORT || player->GetReqKillOrCastCurrentCount(quest, NPC_ORC_STATUE));
    }

    void Flee(Player*, Creature* runner)
    {
        runner->SetWalk(false);
        runner->GetMotionMaster()->MovePoint(1, 1522.0f, -1230.0f, 241.94f);
    }
}

struct npc_jade_hut_report : public ReportAI
{
    explicit npc_jade_hut_report(Creature* creature) : ReportAI(creature, creature->GetEntry() == NPC_LITTLE_LU ? LITTLE_LU_REPORT : RIKO_REPORT),
        _alliance(creature->GetEntry() == NPC_LITTLE_LU) { }

    void Begin(Player* player) override
    {
        for (Position const& pos : Statues)
            PlaceStatue(player, NPC_STATUE, pos);

        if (_alliance)
        {
            // This is the very orc that Greenpaw petrifies in Riko's report.
            PlaceStatue(player, NPC_ORC_STATUE, { 1494.0f, -1268.0f, 244.76f, 4.85f });
            if (Creature* rell = Spawn(player, NPC_RELL, { 1528.49f, -1212.56f, 239.55f, 3.0f }))
                rell->SetStandState(UNIT_STAND_STATE_KNEEL);
            Spawn(player, NPC_AMBER, { 1533.57f, -1212.19f, 240.08f, 3.0f });
            if (Creature* sully = Spawn(player, NPC_SULLY, { 1518.0f, -1220.0f, 239.02f, 1.2f }))
                sully->GetMotionMaster()->MoveFollow(me, 2.75f, 2.7f);
            if (Creature* socks = Spawn(player, NPC_SOCKS, me->GetNearPosition(2.0f, 2.2f)))
                socks->GetMotionMaster()->MoveFollow(me, 3.5f, 3.7f);
            Narrate(player, 54071);
            Speak(player, NPC_AMBER, 53897, 2700);
            Speak(player, NPC_SULLY, 53898, 6500);
            Speak(player, NPC_LITTLE_LU, 53899, 10000);
            Speak(player, NPC_AMBER, 53900, 13300);
            Speak(player, NPC_SULLY, 53901, 17400);
            Speak(player, NPC_AMBER, 53902, 18600);
        }
        else
        {
            Creature* shokia = Spawn(player, NPC_SHOKIA, { 1546.0f, -1185.0f, 243.03f, 3.6f });
            Creature* kiryn = Spawn(player, NPC_KIRYN, { 1541.0f, -1184.0f, 243.14f, 0.0f });
            if (Creature* riko = Spawn(player, NPC_RIKO, { 1541.0f, -1186.0f, 242.94f, 0.7f }))
                riko->GetMotionMaster()->MoveFollow(me, 3.25f, 2.85f);
            Narrate(player, 54298);
            Speak(player, NPC_GORROK, 54312, 3200);
            Speak(player, NPC_RIKO, 54300, 5500);
            Speak(player, NPC_RIKO, 54301, 8400);
            Speak(player, NPC_SHOKIA, 54313, 11000);
            Perform(player, shokia, 12500, [](Player*, Creature* scout)
            {
                scout->GetMotionMaster()->MovePoint(1, 1538.0f, -1165.0f, 245.15f);
                scout->DespawnOrUnsummon(5800);
            });
            Perform(player, kiryn, 13200, [](Player*, Creature* scout)
            {
                scout->GetMotionMaster()->MovePoint(1, 1542.0f, -1165.0f, 245.18f);
                scout->DespawnOrUnsummon(5800);
            });
            Speak(player, NPC_RIKO, 54310, 14500);
            Speak(player, NPC_GORROK, 54314, 18200);
            Speak(player, NPC_RIKO, 54315, 22000);
        }
    }

    void DoAction(int32 action) override
    {
        Player* player = Listener(me, _alliance ? LITTLE_LU_REPORT : RIKO_REPORT);
        if (!player || _ending)
            return;

        switch (action)
        {
            case GO_WARNING:
                Narrate(player, _alliance ? 54083 : 54316);
                Speak(player, _alliance ? NPC_SULLY : NPC_RIKO, _alliance ? 54086 : 54317, 2400);
                break;
            case NPC_STATUE:
                Narrate(player, _alliance ? 54084 : 54318);
                Speak(player, _alliance ? NPC_SULLY : NPC_RIKO, _alliance ? 54087 : 54319, 3200);
                if (!_alliance)
                    Speak(player, NPC_RIKO, 54341, 6100);
                break;
            case NPC_ORC_STATUE:
                Narrate(player, 54085);
                Speak(player, NPC_SULLY, 54088, 3000);
                break;
            case NPC_WIDOW_GREENPAW:
                _ending = true;
                Confront(player);
                break;
        }
    }

    void Progress(Player* player, uint32 diff) override
    {
        if (!me->IsWithinDist2d(1514.0f, -1250.0f, 160.0f))
        {
            Return(player);
            return;
        }

        if (!_ending && !Get(NPC_WIDOW_GREENPAW) && Investigated(player, _alliance ? LITTLE_LU_REPORT : RIKO_REPORT))
        {
            Position entrance = _alliance ? Position(1500.92f, -1295.4f, 249.68f, 1.47f) : Position(1548.0f, -1315.0f, 242.75f, 2.0f);
            if (Creature* widow = Spawn(player, NPC_WIDOW_GREENPAW, entrance))
            {
                widow->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                Speak(player, _alliance ? NPC_LITTLE_LU : NPC_RIKO, _alliance ? 54115 : 54311, 5000);
            }
        }
        else if (_ending)
        {
            _elapsed += diff;
            if (_elapsed >= (_alliance ? 27400 : 17000))
            {
                player->KilledMonsterCredit(NPC_WIDOW_GREENPAW);
                Return(player);
            }
        }
    }

private:
    void PlaceStatue(Player* player, uint32 entry, Position const& pos)
    {
        if (Creature* statue = Spawn(player, entry, pos))
        {
            statue->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            statue->CastSpell(statue, SPELL_JADEFICATION, true);
        }
    }

    void Confront(Player* player)
    {
        Creature* widow = Get(NPC_WIDOW_GREENPAW);
        if (!widow)
            return;

        widow->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        if (_alliance)
        {
            Creature* sully = Get(NPC_SULLY);
            Creature* socks = Get(NPC_SOCKS);
            Speak(player, NPC_WIDOW_GREENPAW, 54089);
            Speak(player, NPC_SULLY, 54090, 4900);
            Speak(player, NPC_WIDOW_GREENPAW, 54091, 8450);
            Perform(player, widow, 10500, [](Player* owner, Creature* witch)
            {
                if (Creature* target = FindCompanion(owner, NPC_SULLY))
                    witch->CastSpell(target, SPELL_JADE_FLAY, true);
            });
            Speak(player, NPC_SULLY, 54092, 11800);
            Speak(player, NPC_LITTLE_LU, 54094, 14300);
            Speak(player, NPC_LITTLE_LU, 54093, 16300);
            Perform(player, socks, 18100, [](Player* owner, Creature* raccoon)
            {
                if (Creature* witch = FindCompanion(owner, NPC_WIDOW_GREENPAW))
                {
                    Position landing = witch->GetNearPosition(2.0f, 0.0f);
                    raccoon->GetMotionMaster()->MoveJump(landing, 11.0f, 5.0f);
                }
                JadeForest::Talk(owner, raccoon, 54128);
            });
            Perform(player, socks, 19100, [](Player*, Creature* raccoon) { raccoon->CastSpell(raccoon, SPELL_JADEFICATION, true); });
            Speak(player, NPC_WIDOW_GREENPAW, 54095, 19800);
            Speak(player, NPC_SULLY, 54096, 21600);
            Speak(player, NPC_SULLY, 54127, 24000);
            Perform(player, sully, 24600, &Flee);
        }
        else
        {
            Speak(player, NPC_WIDOW_GREENPAW, 54320);
            Speak(player, NPC_WIDOW_GREENPAW, 54321, 3350);
            Perform(player, me, 6500, [](Player*, Creature* gorrok) { gorrok->CastSpell(gorrok, SPELL_JADEFICATION, true); });
            Speak(player, NPC_RIKO, 54322, 7200);
            Speak(player, NPC_RIKO, 54323, 11500);
            Perform(player, Get(NPC_RIKO), 12900, &Flee);
        }
    }

    bool _alliance;
    bool _ending = false;
    uint32 _elapsed = 0;
};

class go_jade_witch_sign : public GameObjectScript
{
public:
    go_jade_witch_sign() : GameObjectScript("go_jade_witch_sign") { }

    bool OnGossipHello(Player* player, GameObject* sign) override
    {
        uint32 quest = ActiveReport(player);
        if (quest && !player->GetReqKillOrCastCurrentCount(quest, GO_WARNING))
        {
            player->KillCreditGO(GO_WARNING, sign->GetGUID());
            player->GetVehicleBase()->GetAI()->DoAction(GO_WARNING);
        }
        return true;
    }
};

class npc_jade_witch_hut : public CreatureScript
{
public:
    npc_jade_witch_hut() : CreatureScript("npc_jade_witch_hut") { }

    bool OnGossipHello(Player* player, Creature* actor) override
    {
        uint32 quest = ActiveReport(player);
        if (!quest || player != Listener(actor, quest))
            return true;

        uint32 entry = actor->GetEntry();
        if (entry == NPC_WIDOW_GREENPAW)
        {
            if (Investigated(player, quest))
            {
                AddGossipItemFor(player, quest == LITTLE_LU_REPORT ? 53013 : 53014, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
                SendGossipMenuFor(player, quest == LITTLE_LU_REPORT ? 870035 : 870036, actor);
            }
        }
        else if (!player->GetReqKillOrCastCurrentCount(quest, entry))
        {
            player->KilledMonsterCredit(entry, actor->GetGUID());
            player->GetVehicleBase()->GetAI()->DoAction(entry);
        }
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* actor, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        uint32 quest = ActiveReport(player);
        if (quest && action == GOSSIP_ACTION_INFO_DEF && actor->GetEntry() == NPC_WIDOW_GREENPAW &&
            player == Listener(actor, quest) && Investigated(player, quest))
            player->GetVehicleBase()->GetAI()->DoAction(NPC_WIDOW_GREENPAW);
        return true;
    }
};

void AddSC_jade_forest_witch()
{
    RegisterCreatureAI(npc_jade_hut_report);
    new go_jade_witch_sign();
    new npc_jade_witch_hut();
}
