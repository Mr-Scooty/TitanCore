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
#include "ScriptedGossip.h"

using namespace JadeForest;

namespace
{
    enum Quests
    {
        QUEST_WHITE_PAWN      = 29555,
        QUEST_HOZEN_ENEMIES   = 29556,
        QUEST_MISSING_ADMIRAL = 29553
    };

    enum Creatures
    {
        NPC_NODD              = 54615,
        NPC_CLUE_CREDIT       = 55161,
        NPC_BOLD_KARASSHI     = 55196
    };

    struct Inspection
    {
        uint32 Entry;
        uint32 Text;
        bool Royal;
    };

    Inspection const Evidence[] =
    {
        { 55168, 870010, true  }, // Alliance Bodyguard
        { 55155, 870011, true  }, // Fine Leather Journal
        { 55167, 870012, true  }, // Alliance Banner
        { 55173, 870013, false }, // Horde Seadog
        { 55174, 870014, false }, // Naval Map
        { 55175, 870015, false }, // Alliance Cannon
        { 55176, 870016, false }  // Alliance Orders
    };
}

class npc_jade_vanguard_clue : public CreatureScript
{
public:
    npc_jade_vanguard_clue() : CreatureScript("npc_jade_vanguard_clue") { }

    bool OnGossipHello(Player* player, Creature* clue) override
    {
        for (Inspection const& item : Evidence)
            if (clue->GetEntry() == item.Entry)
            {
                SendGossipMenuFor(player, item.Text, clue);
                if (item.Royal && Needs(player, QUEST_WHITE_PAWN) && !player->GetReqKillOrCastCurrentCount(QUEST_WHITE_PAWN, item.Entry))
                {
                    player->KilledMonsterCredit(item.Entry);
                    player->KilledMonsterCredit(NPC_CLUE_CREDIT);
                }
                return true;
            }

        return false;
    }
};

class quest_jade_vanguard : public QuestScript
{
public:
    quest_jade_vanguard() : QuestScript("quest_jade_vanguard") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus /*oldStatus*/, QuestStatus status) override
    {
        if (player->GetMapId() != 870 || !player->IsInWorld())
            return;

        if (quest->GetQuestId() == QUEST_MISSING_ADMIRAL)
        {
            if (status == QUEST_STATUS_REWARDED)
                Line(player, player->FindNearestCreature(NPC_BOLD_KARASSHI, 20.0f), 57950, 700);
            return;
        }

        if (status == QUEST_STATUS_COMPLETE)
        {
            uint32 other = quest->GetQuestId() == QUEST_WHITE_PAWN ? QUEST_HOZEN_ENEMIES : QUEST_WHITE_PAWN;
            if (player->GetQuestStatus(other) == QUEST_STATUS_COMPLETE || player->GetQuestRewardStatus(other))
                Line(player, player->FindNearestCreature(NPC_NODD, 85.0f), 67491, 400);
        }
        else if (status == QUEST_STATUS_REWARDED && quest->GetQuestId() == QUEST_WHITE_PAWN)
            Line(player, player->FindNearestCreature(NPC_NODD, 20.0f), 58269, 400);
    }
};

void AddSC_jade_forest_vanguard()
{
    new npc_jade_vanguard_clue();
    new quest_jade_vanguard();
}
