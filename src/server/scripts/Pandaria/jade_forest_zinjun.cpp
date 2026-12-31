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
#include "GameObject.h"
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "ScriptedGossip.h"

using namespace JadeForest;

namespace
{
    enum Quests
    {
        QUEST_MONSTROSITY     = 29743,
        QUEST_CRYIN           = 29765,
        QUEST_SEEIN_RED       = 29804
    };

    enum Creatures
    {
        NPC_ZINJUN            = 55497,
        NPC_ZINJUN_RECOVERED  = 67153,
        NPC_ZINJUN_SPIRIT     = 61868,
        NPC_SNUFF             = 61869
    };

    TempSummon* Companion(Player* player)
    {
        if (TempSummon* follower = FindCompanion(player, NPC_ZINJUN))
            return follower;
        return FindCompanion(player, NPC_ZINJUN_RECOVERED);
    }

    bool NeedsCompanion(Player* player)
    {
        return Needs(player, QUEST_CRYIN) || player->GetQuestStatus(QUEST_CRYIN) == QUEST_STATUS_COMPLETE ||
            Needs(player, QUEST_SEEIN_RED);
    }

    TempSummon* Join(Player* player, uint32 entry)
    {
        TempSummon* follower = Companion(player);
        if (!follower && player->GetMapId() == 870 && NeedsCompanion(player))
        {
            follower = player->SummonCreature(entry, player->GetNearPosition(2.0f, 2.4f), TEMPSUMMON_MANUAL_DESPAWN, 0, 0, true);
            if (follower)
            {
                follower->CastSpell(follower, 119437, true); // Zin'Jun's Blindfold
                follower->GetMotionMaster()->MoveFollow(player, 2.0f, 2.4f);
            }
        }
        return follower;
    }
}

struct npc_jade_zinjun_follower : public PassiveAI
{
    explicit npc_jade_zinjun_follower(Creature* creature) : PassiveAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (_check > diff)
        {
            _check -= diff;
            return;
        }

        _check = 1000;
        if (TempSummon* summon = me->ToTempSummon())
        {
            Player* player = ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID());
            if (!player || !me->IsWithinDistInMap(player, 100.0f) || !player->IsAlive())
                summon->UnSummon();
            else if (!NeedsCompanion(player) && player->GetQuestStatus(QUEST_SEEIN_RED) != QUEST_STATUS_COMPLETE)
            {
                // Allow time to pick up the follow-up from the moving questgiver.
                if (!player->GetQuestRewardStatus(QUEST_CRYIN) || !--_wait)
                    summon->UnSummon();
            }
        }
    }

private:
    uint32 _check = 1000;
    uint32 _wait = 120;
};

class npc_jade_zinjun : public CreatureScript
{
public:
    npc_jade_zinjun() : CreatureScript("npc_jade_zinjun") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!NeedsCompanion(player) || Companion(player))
            return false;

        player->PrepareQuestMenu(creature->GetGUID());
        AddGossipItemFor(player, 53000, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, 870000, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && NeedsCompanion(player) && !Companion(player))
            Line(player, Join(player, NPC_ZINJUN_RECOVERED), 53962, 500);
        return true;
    }
};

class quest_jade_zinjun : public QuestScript
{
public:
    quest_jade_zinjun() : QuestScript("quest_jade_zinjun") { }

    void OnQuestObjectiveChange(Player* player, Quest const* quest, QuestObjective const& objective, int32 oldAmount, int32 newAmount) override
    {
        if (quest->GetQuestId() != QUEST_CRYIN || newAmount <= oldAmount || objective.ObjectID < 74160 || objective.ObjectID > 74163)
            return;

        // Rifle, left eye, right eye and Snuff each have a distinct reaction.
        Line(player, Companion(player), 53964 + (objective.ObjectID - 74160), 300);
    }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus /*oldStatus*/, QuestStatus status) override
    {
        if (status == QUEST_STATUS_NONE)
        {
            if (TempSummon* follower = Companion(player))
                follower->UnSummon();
            return;
        }

        if (status == QUEST_STATUS_INCOMPLETE)
        {
            if (TempSummon* follower = Join(player, NPC_ZINJUN))
                Line(player, follower, quest->GetQuestId() == QUEST_CRYIN ? 53962 : 61001, 500);
            return;
        }

        if (quest->GetQuestId() != QUEST_SEEIN_RED)
            return;

        if (status == QUEST_STATUS_COMPLETE)
        {
            if (TempSummon* follower = Companion(player))
            {
                follower->GetMotionMaster()->Clear();
                follower->StopMoving();
                follower->SetStandState(UNIT_STAND_STATE_SLEEP);
                Talk(player, follower, 53969);
                follower->DespawnOrUnsummon(7500);
            }
        }
        else if (status == QUEST_STATUS_REWARDED)
        {
            for (uint32 entry : { NPC_ZINJUN_SPIRIT, NPC_SNUFF })
                if (TempSummon* spirit = player->SummonCreature(entry, player->GetNearPosition(3.0f, entry == NPC_SNUFF ? 1.6f : 1.0f),
                    TEMPSUMMON_TIMED_DESPAWN, 8500, 0, true))
                {
                    spirit->SetFacingToObject(player);
                    spirit->CastSpell(spirit, 9617, true);
                    if (entry == NPC_ZINJUN_SPIRIT)
                        Line(player, spirit, 53970, 800);
                }
        }
    }
};

class go_jade_statue : public GameObjectScript
{
public:
    go_jade_statue() : GameObjectScript("go_jade_statue") { }

    bool OnGossipHello(Player* player, GameObject* statue) override
    {
        if (Needs(player, QUEST_MONSTROSITY))
        {
            uint32 menu = statue->GetGOInfo()->goober.gossipID;
            if (!player->GetReqKillOrCastCurrentCount(QUEST_MONSTROSITY, Credit(statue)))
                AddGossipItemFor(player, menu, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);

            player->PlayerTalkClass->SendGossipMenu(player->GetGossipTextId(menu, statue), statue->GetGUID());
        }
        return true;
    }

    bool OnGossipSelect(Player* player, GameObject* statue, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && Needs(player, QUEST_MONSTROSITY))
            if (uint32 credit = Credit(statue))
                player->KilledMonsterCredit(credit);
        return true;
    }

private:
    static uint32 Credit(GameObject* statue)
    {
        switch (statue->GetEntry())
        {
            case 212182: return 55379;
            case 212183: return 55383;
            case 212184: return 55388;
            case 212186: return 55392;
            default:     return 0;
        }
    }
};

void AddSC_jade_forest_zinjun()
{
    new npc_jade_zinjun();
    RegisterCreatureAI(npc_jade_zinjun_follower);
    new quest_jade_zinjun();
    new go_jade_statue();
}
