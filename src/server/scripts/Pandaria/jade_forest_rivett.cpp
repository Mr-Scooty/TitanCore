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
#include "PassiveAI.h"

using namespace JadeForest;

namespace
{
    constexpr uint32 SPELL_RIVETT_IN_FIELD = 113016;
    Position const RivettFieldPosition = { 1219.48f, -698.08f, 325.1f };

    // Out of the Dookin' Grounds, up the slope and back to the grill.
    Position const ToGrookinHill[] =
    {
        { 1216.0f, -699.0f, 325.01f }, { 1224.0f, -699.0f, 325.0f }, { 1224.0f, -678.0f, 326.1f },
        { 1224.0f, -657.0f, 327.2f }, { 1224.0f, -645.0f, 327.3f },
        { 1224.0f, -636.0f, 328.4f }, { 1230.0f, -615.0f, 327.4f },
        { 1239.0f, -606.0f, 326.7f }, { 1257.0f, -588.0f, 331.4f },
        { 1266.0f, -579.0f, 334.9f }, { 1278.0f, -567.0f, 337.0f },
        { 1281.0f, -564.0f, 338.1f }, { 1281.0f, -561.0f, 339.9f },
        { 1281.0f, -558.0f, 340.6f }, { 1278.0f, -555.0f, 341.2f },
        { 1278.0f, -549.0f, 342.8f }, { 1278.0f, -543.0f, 344.8f },
        { 1275.0f, -534.0f, 344.6f }, { 1275.0f, -528.0f, 343.8f },
        { 1275.0f, -516.0f, 345.5f }, { 1272.0f, -510.0f, 345.8f },
        { 1272.0f, -498.0f, 344.7f }, { 1272.0f, -480.0f, 345.3f },
        { 1272.0f, -474.0f, 343.6f }, { 1272.0f, -468.0f, 344.7f },
        { 1281.0f, -459.0f, 345.1f }, { 1288.0f, -451.3f, 344.15f }
    };
}

class quest_jade_green_energy : public QuestScript
{
public:
    quest_jade_green_energy() : QuestScript("quest_jade_green_energy") { }

    void OnQuestStatusChange(Player* player, Quest const*, QuestStatus oldStatus, QuestStatus status) override
    {
        if (status == QUEST_STATUS_NONE)
        {
            if (TempSummon* rivett = FindCompanion(player, 59025))
                rivett->UnSummon();
        }
        else if (status == QUEST_STATUS_INCOMPLETE && oldStatus == QUEST_STATUS_NONE &&
            player->GetMapId() == 870 && player->IsWithinDist3d(&RivettFieldPosition, 10.0f))
            player->CastSpell(player, SPELL_RIVETT_IN_FIELD, true);
    }
};

struct npc_jade_rivett_collect : public PassiveAI
{
    explicit npc_jade_rivett_collect(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (Player* player = summoner->ToPlayer())
        {
            Line(player, me, 57961, 500);
            me->GetMotionMaster()->MovePoint(1, 1216.0f, -699.0f, 325.01f);
            Perform(player, me, 1400, [](Player*, Creature* rivett)
            {
                rivett->HandleEmoteCommand(EMOTE_ONESHOT_LOOT);
            });
            Perform(player, me, 3600, [](Player*, Creature* rivett)
            {
                rivett->SetWalk(false);
                rivett->GetMotionMaster()->MoveSmoothPath(2, ToGrookinHill, std::size(ToGrookinHill));
            });
        }

        me->DespawnOrUnsummon(50000);
    }

    void MovementInform(uint32 /*type*/, uint32 id) override
    {
        if (id == 2)
            me->DespawnOrUnsummon(100);
    }
};

void AddSC_jade_forest_rivett()
{
    new quest_jade_green_energy();
    RegisterCreatureAI(npc_jade_rivett_collect);
}
