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
#include "SceneMgr.h"
#include "Vehicle.h"

using namespace JadeForest;

namespace
{
    enum Meditation
    {
        QUEST_FINDING_CENTER = 29890,
        NPC_WALKING_CHO      = 64492,
        NPC_MEDITATING       = 56268,
        NPC_TEACHER          = 56269,
        NPC_GONG             = 64285,
        SPELL_MEDITATION     = 105113,
        SPELL_MIST           = 105716,
        SPELL_STRIKE         = 105153,
        SPELL_FRYING_PAN     = 125494,
        SPELL_RING_GONG      = 125917,
        SPELL_FIREWORKS      = 125923,
        SPELL_DOZE           = 105280,
        SPELL_WATER          = 105719,
        SPELL_CREDIT         = 105675,
        SPELL_VISION         = 132401
    };

    // The seats, Cho and the gong use the positions of the original
    // summons (105664, 105667 and 125515).
    Position const Seat = { -624.063f, -2358.86f, 22.8657f, 3.91f };
    Position const Teacher = { -630.465f, -2366.95f, 22.9746f, 0.90f };
    Position const Gong = { -626.964f, -2361.55f, 22.8657f, 3.89f };

    // Climb the slope from the table, then pass between the pillars and
    // the row of candles. A straight line cuts across the meditation seat.
    Position const ToPagoda[] =
    {
        { -565.94f, -2302.01f, 18.47f, 3.75f }, { -585.00f, -2321.00f, 18.46f },
        { -592.00f, -2327.80f, 18.46f }, { -597.00f, -2332.80f, 19.48f },
        { -604.00f, -2339.80f, 22.10f }, { -607.00f, -2342.80f, 22.87f },
        { -618.50f, -2354.25f, 22.87f }, { -621.15f, -2355.56f, 22.87f },
        { -624.50f, -2355.70f, 22.87f }, { -626.18f, -2356.75f, 22.87f },
        { -626.45f, -2359.80f, 22.87f }, { -627.92f, -2362.86f, 22.87f },
        Teacher
    };

    struct Distraction
    {
        uint32 Time;
        Position Approach;
        uint32 Spell;
        int32 Power;
        uint32 Line;
    };

    Distraction const Lesson[] =
    {
        {  8000, { -625.60f, -2360.65f, 22.87f, 0.86f }, SPELL_STRIKE,     22, 64128 },
        { 13300, { -621.26f, -2361.05f, 22.87f, 2.48f }, SPELL_STRIKE,     22, 0     },
        { 19400, { -621.12f, -2356.72f, 22.87f, 3.77f }, SPELL_FRYING_PAN, 32, 64129 },
        { 26400, { -626.00f, -2355.94f, 22.87f, 5.30f }, SPELL_STRIKE,     22, 0     },
        { 36300, { -628.40f, -2362.90f, 22.87f, 0.74f }, SPELL_RING_GONG,  42, 64131 }
    };

    void ClearLesson(Player* player)
    {
        player->RemoveAurasDueToSpell(SPELL_MEDITATION);
        player->RemoveAurasDueToSpell(SPELL_MIST);
        if (TempSummon* gong = FindCompanion(player, NPC_GONG))
            gong->UnSummon();
    }

    void EndVision(Player* player)
    {
        player->RemoveAurasDueToSpell(SPELL_VISION);
        if (player->GetQuestStatus(QUEST_FINDING_CENTER) == QUEST_STATUS_COMPLETE)
            if (Creature* cho = Actor(player, NPC_TEACHER, Teacher, 11000))
                Line(player, cho, 64690, 600);
    }
}

class quest_jade_finding_center : public QuestScript
{
public:
    quest_jade_finding_center() : QuestScript("quest_jade_finding_center") { }

    void OnQuestStatusChange(Player* player, Quest const*, QuestStatus, QuestStatus status) override
    {
        if (status == QUEST_STATUS_NONE)
        {
            if (Unit* seat = player->GetVehicleBase())
                if (seat->GetEntry() == NPC_MEDITATING)
                    player->ExitVehicle();

            for (uint32 entry : { NPC_WALKING_CHO, NPC_TEACHER })
                if (TempSummon* cho = FindCompanion(player, entry))
                    cho->UnSummon();
            ClearLesson(player);
            return;
        }

        if (status == QUEST_STATUS_INCOMPLETE)
            if (Creature* guide = Actor(player, NPC_WALKING_CHO, ToPagoda[0], 180000))
            {
                Line(player, guide, 64697, 200);
                Perform(player, guide, 2100, [](Player*, Creature* cho)
                {
                    cho->SetWalk(false);
                    cho->GetMotionMaster()->MoveSmoothPath(1, ToPagoda, std::size(ToPagoda));
                });
                Line(player, guide, 64699, 16300);
                Line(player, guide, 64702, 25700);
            }
    }
};

class go_jade_potent_dream_brew : public GameObjectScript
{
public:
    go_jade_potent_dream_brew() : GameObjectScript("go_jade_potent_dream_brew") { }

    bool OnGossipHello(Player* player, GameObject*) override
    {
        if (!Needs(player, QUEST_FINDING_CENTER) || !player->IsAlive() || player->IsInCombat() ||
            player->GetVehicle() || player->HasAura(SPELL_DOZE) || FindCompanion(player, NPC_MEDITATING))
            return true;

        if (TempSummon* seat = Actor(player, NPC_MEDITATING, Seat, 90000))
        {
            for (uint32 entry : { NPC_WALKING_CHO, NPC_TEACHER })
                if (TempSummon* guide = FindCompanion(player, entry))
                    guide->UnSummon();
            player->EnterVehicle(seat, 1);
        }
        return true;
    }
};

struct npc_jade_meditation : public PassiveAI
{
    npc_jade_meditation(Creature* creature) : PassiveAI(creature) { }

    void OnCharmed(bool /*apply*/) override { }

    void PassengerBoarded(Unit* who, int8 /*seat*/, bool apply) override
    {
        Player* player = who->ToPlayer();
        if (!player)
            return;

        if (!apply)
        {
            ClearLesson(player);
            if (!_finished)
                if (Creature* guide = ObjectAccessor::GetCreature(*me, _teacher))
                    guide->DespawnOrUnsummon();
            _finished = true;
            me->DespawnOrUnsummon(200);
            return;
        }

        _student = player->GetGUID();
        me->SetControlled(true, UNIT_STATE_ROOT);
        if (Creature* guide = Actor(player, NPC_TEACHER, Teacher, 82000))
        {
            _teacher = guide->GetGUID();
            guide->SetWalk(true);
            JadeForest::Talk(player, guide, 64687, CHAT_MSG_RAID_BOSS_EMOTE);
            Line(player, guide, 64127, 600);
            guide->Whisper(58157, player);
        }
        player->CastSpell(player, SPELL_MEDITATION, true);
        player->SetPower(POWER_ALTERNATE_POWER, 50);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_finished)
            return;

        _elapsed += diff;
        Player* player = ObjectAccessor::GetPlayer(*me, _student);
        if (!player || player->GetVehicleBase() != me)
        {
            if (_elapsed >= 5000)
                me->DespawnOrUnsummon();
            return;
        }

        Creature* cho = ObjectAccessor::GetCreature(*me, _teacher);
        if (!cho || !Needs(player, QUEST_FINDING_CENTER) || !player->HasAura(SPELL_MEDITATION))
        {
            player->ExitVehicle();
            return;
        }

        // The two vehicle abilities energize seat 1 directly. Relax pulls
        // the spark left and Focus pushes it right. Drift and Cho's
        // distractions continue even while both actions are on cooldown.
        int32 power = player->GetPower(POWER_ALTERNATE_POWER);
        bool failed = power <= 0 || power >= player->GetMaxPower(POWER_ALTERNATE_POWER);
        if (!failed && _elapsed >= _nextTick)
        {
            _nextTick += 500;
            player->ModifyPower(POWER_ALTERNATE_POWER, -1);
        }

        if (!failed && _step < std::size(Lesson))
        {
            Distraction const& action = Lesson[_step];
            if (!_moving && _elapsed + 4200 >= action.Time)
            {
                _moving = true;
                cho->GetMotionMaster()->MovePoint(_step + 1, action.Approach, false);
                if (action.Spell == SPELL_RING_GONG)
                {
                    Actor(player, NPC_GONG, Gong, 8200);
                    Line(player, cho, 64130, 1400);
                }
            }

            if (_elapsed >= action.Time)
            {
                cho->SetFacingToObject(player);
                cho->CastSpell(player, action.Spell, true);
                if (action.Spell == SPELL_RING_GONG)
                    cho->CastSpell(cho, SPELL_FIREWORKS, true);
                if (action.Line)
                    Line(player, cho, action.Line, 1300);
                player->ModifyPower(POWER_ALTERNATE_POWER, action.Power);
                ++_step;
                _moving = false;
            }
        }

        power = player->GetPower(POWER_ALTERNATE_POWER);
        if (failed || power <= 0 || power >= player->GetMaxPower(POWER_ALTERNATE_POWER))
        {
            _finished = true;
            player->ExitVehicle();
            player->CastSpell(player, SPELL_DOZE, true);
            Line(player, cho, 64686, 400);
            Perform(player, cho, 4800, [](Player* student, Creature* teacher)
            {
                teacher->CastSpell(student, SPELL_WATER, true);
                student->RemoveAurasDueToSpell(SPELL_DOZE);
                teacher->DespawnOrUnsummon(4900);
            });
        }
        else if (_elapsed >= 42500)
        {
            _finished = true;
            player->RemoveAurasDueToSpell(SPELL_MEDITATION);
            player->CastSpell(player, SPELL_CREDIT, true);
            Line(player, cho, 64146);
            Line(player, cho, 64148, 9200);
            Line(player, cho, 64459, 14800);
            Perform(player, cho, 9200, [](Player* student, Creature*)
            {
                if (Unit* seat = student->GetVehicleBase())
                    if (seat->GetEntry() == NPC_MEDITATING)
                        student->CastSpell(student, SPELL_MIST, true);
            });
            Perform(player, cho, 27800, [](Player* student, Creature* teacher)
            {
                if (Unit* seat = student->GetVehicleBase())
                    if (seat->GetEntry() == NPC_MEDITATING)
                        student->ExitVehicle();
                student->RemoveAurasDueToSpell(SPELL_MIST);
                teacher->DespawnOrUnsummon();
                if (student->IsAlive() && student->GetQuestStatus(QUEST_FINDING_CENTER) == QUEST_STATUS_COMPLETE &&
                    student->IsWithinDist3d(Seat.GetPositionX(), Seat.GetPositionY(), Seat.GetPositionZ(), 15.0f))
                    student->CastSpell(student, SPELL_VISION, true);
            });
        }
    }

private:
    ObjectGuid _student;
    ObjectGuid _teacher;
    uint32 _elapsed = 0;
    uint32 _nextTick = 500;
    uint32 _step = 0;
    bool _moving = false;
    bool _finished = false;
};

// The seat, the instructor and their timers are temporary. The client
// must not resume the power bar or the stun without the lesson.
class player_jade_meditation : public PlayerScript
{
public:
    player_jade_meditation() : PlayerScript("player_jade_meditation") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (player->GetMapId() != 870 || player->GetVehicle())
            return;

        player->RemoveAurasDueToSpell(SPELL_MEDITATION);
        player->RemoveAurasDueToSpell(SPELL_MIST);
        player->RemoveAurasDueToSpell(SPELL_DOZE);
    }
};

class scene_jade_anduin_vision : public SceneScript
{
public:
    scene_jade_anduin_vision() : SceneScript("scene_jade_anduin_vision") { }

    void OnSceneComplete(Player* player, uint32, SceneTemplate const*) override { EndVision(player); }
    void OnSceneCancel(Player* player, uint32, SceneTemplate const*) override { EndVision(player); }
};

void AddSC_jade_forest_center()
{
    new quest_jade_finding_center();
    new go_jade_potent_dream_brew();
    RegisterCreatureAI(npc_jade_meditation);
    new player_jade_meditation();
    new scene_jade_anduin_vision();
}
