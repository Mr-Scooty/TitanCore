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
#include "PhasingHandler.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"

using namespace JadeForest;

namespace
{
    enum Quests
    {
        QUEST_REGROUP            = 29694,
        QUEST_CONSEQUENCE        = 31771,
        QUEST_SEEKING_ZINJUN     = 31774
    };

    enum Creatures
    {
        NPC_KIRYN                = 55141,
        NPC_RIVETT               = 55146,
        NPC_GORROK               = 55162,
        NPC_SHOKIA               = 55170,
        NPC_KAI_LIN              = 66853,
        NPC_TARAN_ZHU            = 66665
    };

    struct Survivor
    {
        uint32 Entry;
        uint32 Menu;
        uint32 Text;
    };

    Survivor const Survivors[] =
    {
        { NPC_KIRYN,  13087, 18387 },
        { NPC_RIVETT, 13090, 18388 },
        { NPC_GORROK, 13091, 18389 },
        { NPC_SHOKIA, 13098, 18392 }
    };
}

class npc_jade_regroup : public CreatureScript
{
public:
    npc_jade_regroup() : CreatureScript("npc_jade_regroup") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        for (Survivor const& survivor : Survivors)
            if (survivor.Entry == creature->GetEntry())
            {
                if (CanRescue(player, creature))
                    AddGossipItemFor(player, survivor.Menu, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
                SendGossipMenuFor(player, survivor.Text, creature);
                return true;
            }
        return false;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action != GOSSIP_ACTION_INFO_DEF || !CanRescue(player, creature))
            return true;

        // Each survivor independently moves to the village. The departing
        // actor belongs to this player, so another group can still find help.
        uint32 entry = creature->GetEntry();
        Position start = creature->GetPosition();
        player->KilledMonsterCredit(entry);
        PhasingHandler::OnConditionChange(player);
        TempSummon* survivor = player->SummonCreature(entry, start, TEMPSUMMON_TIMED_DESPAWN, 31000, 0, true);
        if (!survivor)
            return true;

        survivor->SetUInt32Value(UNIT_NPC_FLAGS, 0);
        survivor->SetReactState(REACT_PASSIVE);
        survivor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
        uint32 depart = 4000;
        switch (entry)
        {
            case NPC_KIRYN:
            {
                Creature* helper = player->FindNearestCreature(NPC_KAI_LIN, 12.0f);
                survivor->SetStandState(UNIT_STAND_STATE_DEAD);
                Line(player, helper, 67992, 100);
                Line(player, helper, 67993, 4100);
                Line(player, helper, 67999, 7700);
                Line(player, helper, 67997, 11700);
                After(player, 13800, [guid = survivor->GetGUID()](Player* rescuer)
                {
                    if (Creature* kiryn = ObjectAccessor::GetCreature(*rescuer, guid))
                        kiryn->SetStandState(UNIT_STAND_STATE_STAND);
                });
                Line(player, survivor, 67998, 14000);
                Line(player, survivor, 53473, 16400);
                Line(player, survivor, 53475, 20600);
                depart = 24000;
                break;
            }
            case NPC_RIVETT:
                survivor->GetMotionMaster()->MoveJump(3314.1f, -680.4f, 224.65f, 4.0f, 3.0f);
                Line(player, survivor, 67906, 1600);
                Line(player, survivor, 67908, 4500);
                depart = 9000;
                break;
            case NPC_GORROK:
                Line(player, survivor, 53499, 200);
                depart = 6500;
                break;
            case NPC_SHOKIA:
                Line(player, survivor, 53505, 200);
                depart = 4500;
                break;
        }

        After(player, depart, [guid = survivor->GetGUID()](Player* rescuer)
        {
            if (Creature* actor = ObjectAccessor::GetCreature(*rescuer, guid))
            {
                actor->SetWalk(false);
                actor->GetMotionMaster()->MovePoint(1, actor->GetFirstCollisionPosition(33.0f,
                    actor->GetAngle(3012.0f, -583.0f) - actor->GetOrientation()));
                actor->DespawnOrUnsummon(5500);
            }
        });
        return true;
    }

private:
    static bool CanRescue(Player* player, Creature* creature)
    {
        return Needs(player, QUEST_REGROUP) && !creature->IsSummon() && player->IsInPhase(creature) &&
            !player->GetReqKillOrCastCurrentCount(QUEST_REGROUP, creature->GetEntry());
    }
};

struct npc_jade_ellie : public ScriptedAI
{
    explicit npc_jade_ellie(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!Needs(player, QUEST_REGROUP) || !me->IsWithinDistInMap(player, 18.0f) || !_visitors.insert(player->GetGUID()).second)
            return;

        Creature* rivett = me->FindNearestCreature(NPC_RIVETT, 12.0f);
        Line(player, rivett, urand(67864, 67869), 300);
        Line(player, me, urand(67887, 67892), 2900);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer <= diff)
        {
            _visitors.clear();
            _timer = 40000;
        }
        else
            _timer -= diff;
    }

private:
    uint32 _timer = 40000;
    GuidSet _visitors;
};

class player_jade_honeydew : public PlayerScript
{
public:
    player_jade_honeydew() : PlayerScript("player_jade_honeydew") { }

    void OnQuestStatusChange(Player* player, uint32 quest) override
    {
        if (!player->IsInWorld() || player->GetMapId() != 870)
            return;

        if (quest == QUEST_CONSEQUENCE && player->GetQuestRewardStatus(quest))
        {
            Creature* zhu = player->FindNearestCreature(NPC_TARAN_ZHU, 18.0f);
            Line(player, zhu, 68152, 500);
            Line(player, zhu, 68153, 8000);
        }
        else if (quest == QUEST_SEEKING_ZINJUN && Needs(player, quest))
        {
            After(player, 200, [](Player* traveler)
            {
                TempSummon* zhu = traveler->SummonCreature(NPC_TARAN_ZHU, { 3008.0f, -582.4f, 243.0f, 5.85f },
                    TEMPSUMMON_TIMED_DESPAWN, 38000, 0, true);
                if (!zhu)
                    return;

                zhu->SetUInt32Value(UNIT_NPC_FLAGS, 0);
                Line(traveler, zhu, 67712, 1000);
                Line(traveler, zhu, 67713, 8000);
                Line(traveler, zhu, 68383, 17000);
                After(traveler, 23300, [guid = zhu->GetGUID()](Player* visitor)
                {
                    if (Creature* actor = ObjectAccessor::GetCreature(*visitor, guid))
                    {
                        actor->Mount(41990);
                        actor->SetCanFly(true);
                        actor->SetDisableGravity(true);
                        actor->SetSpeedRate(MOVE_RUN, 3.5f);
                        actor->GetMotionMaster()->MovePoint(1, 2730.0f, -761.0f, 423.0f, false);
                    }
                });
            });
        }
    }
};

void AddSC_jade_forest_honeydew()
{
    new npc_jade_regroup();
    RegisterCreatureAI(npc_jade_ellie);
    new player_jade_honeydew();
}
