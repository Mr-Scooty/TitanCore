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
#include "MoveSpline.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "SceneMgr.h"

using namespace JadeForest;

namespace
{
    enum ChoLesson
    {
        QUEST_STAY_A_WHILE  = 31121,
        QUEST_MILE          = 31132,
        CREDIT_LISTEN       = 63114,
        NPC_CHO_ON_THE_ROAD = 63193,
        SPELL_TEAPOT        = 123246,
        SPELL_LESSON        = 123312,
        SPELL_SUMMON_CHO    = 123464,
        SCENE_LESSON        = 147,
        MOUNT_DRAGON_TURTLE = 42250
    };

    // Start inside the cave. The road descends along the eastern face
    // before turning towards the standing stones.
    Position const ToCircleOfBone[] =
    {
        { 2130.74f, -474.68f, 392.95f }, { 2150.0f, -462.0f, 392.4f },
        { 2165.0f, -459.0f, 392.0f }, { 2168.0f, -459.0f, 392.1f },
        { 2171.0f, -459.0f, 391.4f }, { 2177.0f, -465.0f, 389.7f },
        { 2177.0f, -486.0f, 390.6f }, { 2177.0f, -507.0f, 392.7f },
        { 2177.0f, -528.0f, 393.2f }, { 2177.0f, -549.0f, 391.3f },
        { 2177.0f, -570.0f, 391.4f }, { 2168.0f, -591.0f, 391.0f },
        { 2153.0f, -606.0f, 389.1f }, { 2144.0f, -615.0f, 388.7f },
        { 2141.0f, -618.0f, 388.2f }, { 2135.0f, -624.0f, 384.0f },
        { 2129.0f, -630.0f, 381.3f }, { 2117.0f, -642.0f, 373.8f },
        { 2105.0f, -660.0f, 364.0f }, { 2099.0f, -666.0f, 363.5f },
        { 2093.0f, -672.0f, 361.0f }, { 2090.0f, -678.0f, 356.4f },
        { 2087.0f, -684.0f, 354.6f }, { 2067.9f, -701.1f, 354.6f }
    };

    void EndLesson(Player* player)
    {
        player->RemoveAurasDueToSpell(SPELL_TEAPOT);
        player->RemoveAurasDueToSpell(SPELL_LESSON);
        if (Needs(player, QUEST_STAY_A_WHILE))
            player->KilledMonsterCredit(CREDIT_LISTEN);
    }

    void EndRide(Player* player, TempSummon* guide)
    {
        if (guide)
            guide->DespawnOrUnsummon();
        player->RemoveAurasDueToSpell(SPELL_SUMMON_CHO);
        PhasingHandler::OnConditionChange(player);
    }
}

class go_jade_chos_teapot : public GameObjectScript
{
public:
    go_jade_chos_teapot() : GameObjectScript("go_jade_chos_teapot") { }

    bool OnGossipHello(Player* player, GameObject*) override
    {
        if (Needs(player, QUEST_STAY_A_WHILE) && !player->GetSceneMgr().GetActiveSceneCount(SCENE_LESSON))
        {
            player->CastSpell(player, SPELL_TEAPOT, true);
            player->CastSpell(player, SPELL_LESSON, true);
        }
        return true;
    }
};

// Cho, his dialogue and the visions of the mogu are part of the client scene.
class scene_jade_stay_a_while : public SceneScript
{
public:
    scene_jade_stay_a_while() : SceneScript("scene_jade_stay_a_while") { }

    void OnSceneComplete(Player* player, uint32, SceneTemplate const*) override { EndLesson(player); }
    void OnSceneCancel(Player* player, uint32, SceneTemplate const*) override { EndLesson(player); }
};

class quest_jade_lesson : public QuestScript
{
public:
    quest_jade_lesson() : QuestScript("quest_jade_lesson") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus, QuestStatus status) override
    {
        if (quest->GetQuestId() == QUEST_STAY_A_WHILE)
        {
            if (status == QUEST_STATUS_NONE)
            {
                player->GetSceneMgr().CancelSceneByPackageId(SCENE_LESSON);
                player->RemoveAurasDueToSpell(SPELL_LESSON);
                player->RemoveAurasDueToSpell(SPELL_TEAPOT);
            }
            return;
        }

        // A Mile in My Shoes is a delivery quest, complete on acceptance.
        if (status == QUEST_STATUS_COMPLETE)
            player->CastSpell(player, SPELL_SUMMON_CHO, true);
        else if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_REWARDED)
            EndRide(player, FindCompanion(player, NPC_CHO_ON_THE_ROAD));
    }
};

struct npc_jade_mile_in_my_shoes : public PassiveAI
{
    npc_jade_mile_in_my_shoes(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* who) override
    {
        if (Player* player = who->ToPlayer())
        {
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            Line(player, me, 62659, 500);
            Perform(player, me, 3400, [](Player*, Creature* cho)
            {
                cho->Mount(MOUNT_DRAGON_TURTLE);
                cho->SetSpeed(MOVE_RUN, 6.5f);
                cho->GetMotionMaster()->MoveSmoothPath(1, ToCircleOfBone, std::size(ToCircleOfBone));
            });
            Line(player, me, 62657, 6500);
            Line(player, me, 62662, 13300);
            Line(player, me, 62663, 22500);
            Line(player, me, 62670, 30200);
            Line(player, me, 62664, 42100);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_check > diff)
        {
            _check -= diff;
            return;
        }

        _check = 1000;
        TempSummon* guide = me->ToTempSummon();
        Player* player = guide ? ObjectAccessor::GetPlayer(*me, guide->GetSummonerGUID()) : nullptr;
        if (!player || !player->HasAura(SPELL_SUMMON_CHO))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (me->movespline->Finalized() || !me->IsWithinDistInMap(player, 95.0f))
        {
            if (me->IsWithinDistInMap(player, 50.0f))
                JadeForest::Talk(player, me, 62665);
            EndRide(player, guide);
        }
    }

private:
    uint32 _check = 5200;
};

void AddSC_jade_forest_lesson()
{
    new go_jade_chos_teapot();
    new scene_jade_stay_a_while();
    new quest_jade_lesson();
    RegisterCreatureAI(npc_jade_mile_in_my_shoes);
}
