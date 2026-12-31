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
#include "ConditionMgr.h"
#include "jade_forest.h"
#include "MotionMaster.h"
#include "PhasingHandler.h"
#include "SceneMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

using namespace JadeForest;

namespace
{
    enum Quests
    {
        QUEST_WELCOME_WAGONS     = 31734,
        QUEST_RIGHT_TOOL         = 31735,
        QUEST_ENVOY              = 31736,
        QUEST_FINISH_THEM        = 31767,
        QUEST_FIRE               = 31768,
        QUEST_FINAL_BLOW         = 31769,
        QUEST_WITH_US_OR         = 31770
    };

    enum Creatures
    {
        NPC_WAGON                = 66339,
        NPC_DOCK_FIRST           = 66383,
        NPC_DOCK_SECOND          = 66384,
        NPC_GATRUL               = 66396,
        NPC_RELL                 = 54617,
        NPC_TARAN_ZHU            = 66583,
        NPC_SUNKE_KHANG          = 65910,
        NPC_MUNITIONS            = 66308,
        NPC_HOLD_FIRST           = 66554,
        NPC_HOLD_SECOND          = 66555,
        NPC_HOLD_THIRD           = 66556,
        NPC_DOREN                = 66283,
        NPC_DOREN_FLEEING        = 66796,
        NPC_DOREN_GYROCOPTER     = 66798,
        NPC_NAZGRIM              = 66190,
        NPC_NAZGRIM_ROOF         = 66656,
        NPC_TARAN_ZHU_ROOF       = 66657,
        NPC_MAYOR_HONEYDEW       = 66220
    };

    enum Events
    {
        SPELL_WAGON_EXPLOSION    = 130445,
        SPELL_EXPLOSION          = 130423,
        SCENE_CRASH              = 96,
        PACKAGE_NAVAL_FINALE     = 241,
        PACKAGE_CRASH            = 251,
        PACKAGE_CONSEQUENCES     = 254
    };

    // The client scene has Nazgrim and the attack flight, but no Doren.
    // Keep the jump and the pilot personal so other parties can start their own escape.
    void EscapeThunderHold(Player* player)
    {
        Creature* doren = Actor(player, NPC_DOREN_FLEEING, { 3158.06f, -894.28f, 324.695f, 4.676f }, 14000);
        if (!doren)
            return;

        Creature* gyro = Actor(player, NPC_DOREN_GYROCOPTER, { 3155.18f, -884.69f, 328.60f, 1.9f }, 14000, 2458);
        JadeForest::Talk(player, doren, 67885, CHAT_MSG_MONSTER_YELL);
        if (!gyro)
            return;

        gyro->SetCanFly(true);
        gyro->SetDisableGravity(true);
        gyro->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        Perform(player, doren, 2200, [landing = gyro->GetPosition()](Player*, Creature* captain)
        {
            captain->GetMotionMaster()->MoveJump(landing, 11.0f, 11.0f);
        });
        Perform(player, doren, 3300, [guid = gyro->GetGUID()](Player*, Creature* captain)
        {
            if (Creature* aircraft = ObjectAccessor::GetCreature(*captain, guid))
                captain->EnterVehicle(aircraft, 0);
        });
        Perform(player, gyro, 3800, [](Player*, Creature* aircraft)
        {
            Position const path[] =
            {
                aircraft->GetPosition(), { 3146.0f, -850.0f, 342.0f }, { 3105.0f, -795.0f, 360.0f },
                { 3022.0f, -769.0f, 371.0f }, { 2914.14f, -804.09f, 380.0f }
            };
            aircraft->SetSpeedRate(MOVE_FLIGHT, 4.5f);
            aircraft->SetSpeedRate(MOVE_RUN, 4.5f);
            aircraft->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path), false, true);
        });
    }
}

// Each scene supplies its own actors. The 7.3.5 client can leave a matching
// world NPC hidden at the end if it remained in sight throughout playback.
class condition_jade_beachhead : public ConditionScript
{
public:
    condition_jade_beachhead() : ConditionScript("condition_jade_beachhead") { }

    bool OnConditionCheck(Condition const* condition, ConditionSourceInfo& info) override
    {
        Player* player = info.mConditionTargets[0]->ToPlayer();
        if (!player)
            return false;

        switch (condition->SourceGroup)
        {
            case 827: // Rell, Garrosh'ar Point
                return !player->GetSceneMgr().GetActiveSceneCount(PACKAGE_NAVAL_FINALE);
            case 833: // Doren and Dubs, Thunder Hold
                return !player->GetSceneMgr().GetActiveSceneCount(PACKAGE_CRASH);
            case 834: // Nazgrim
            case 974: // Taran Zhu and the Kor'kron
                return !player->GetSceneMgr().GetActiveSceneCount(PACKAGE_CONSEQUENCES);
            default:
                return true;
        }
    }
};

struct npc_jade_dubs : public ScriptedAI
{
    explicit npc_jade_dubs(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (Needs(player, QUEST_FINAL_BLOW) && me->IsWithinDistInMap(player, 16.0f) &&
            player->GetReqKillOrCastCurrentCount(QUEST_FINAL_BLOW, NPC_HOLD_THIRD) && _greeted.insert(player->GetGUID()).second)
            JadeForest::Talk(player, me, 68290);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer <= diff)
        {
            _greeted.clear();
            _timer = 60000;
        }
        else
            _timer -= diff;
    }

private:
    uint32 _timer = 60000;
    GuidSet _greeted;
};

// The flares have TARGET_UNIT_NEARBY_ENTRY. Spell conditions select the
// right type at client spell range. Barricades change phase for one player,
// while a supply wagon or munitions stack is destroyed in the shared world.
class spell_jade_signal_flare : public SpellScript
{
    PrepareSpellScript(spell_jade_signal_flare);

    void HandleFlare(SpellEffIndex /*index*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* target = GetHitCreature();
        if (!player || !target || player->GetMapId() != 870 || !player->IsInPhase(target))
            return;

        uint32 entry = target->GetEntry();
        uint32 quest;
        uint32 previous = 0;
        switch (entry)
        {
            case NPC_WAGON:       quest = QUEST_WELCOME_WAGONS; break;
            case NPC_MUNITIONS:   quest = QUEST_FIRE;           break;
            case NPC_DOCK_FIRST:  quest = QUEST_RIGHT_TOOL;     break;
            case NPC_DOCK_SECOND: quest = QUEST_RIGHT_TOOL; previous = NPC_DOCK_FIRST; break;
            case NPC_HOLD_FIRST:  quest = QUEST_FINAL_BLOW;     break;
            case NPC_HOLD_SECOND: quest = QUEST_FINAL_BLOW; previous = NPC_HOLD_FIRST; break;
            case NPC_HOLD_THIRD:  quest = QUEST_FINAL_BLOW; previous = NPC_HOLD_SECOND; break;
            default: return;
        }

        if (!Needs(player, quest) || (previous && !player->GetReqKillOrCastCurrentCount(quest, previous)))
            return;

        bool supplies = entry == NPC_WAGON || entry == NPC_MUNITIONS;
        if (supplies && target->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE))
            return;

        target->CastSpell(target, entry == NPC_WAGON ? SPELL_WAGON_EXPLOSION : SPELL_EXPLOSION, true);
        if (supplies)
        {
            target->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            target->DespawnOrUnsummon(1000);
        }

        player->KilledMonsterCredit(entry, target->GetGUID());
        if (!supplies)
            PhasingHandler::OnConditionChange(player);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_signal_flare::HandleFlare, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

struct npc_jade_beachhead : public ScriptedAI
{
    explicit npc_jade_beachhead(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 10.0f))
            return;

        switch (me->GetEntry())
        {
            case NPC_GATRUL:
                if (Needs(player, QUEST_RIGHT_TOOL) && player->GetReqKillOrCastCurrentCount(QUEST_RIGHT_TOOL, NPC_DOCK_SECOND))
                {
                    JadeForest::Talk(player, me, 67592);
                    player->KilledMonsterCredit(NPC_GATRUL);
                    Line(player, me->FindNearestCreature(NPC_RELL, 20.0f), 67593, 3500);
                }
                break;
            case NPC_DOREN:
                if (Needs(player, QUEST_FINAL_BLOW) && player->GetReqKillOrCastCurrentCount(QUEST_FINAL_BLOW, NPC_HOLD_THIRD) &&
                    !player->GetSceneMgr().GetActiveSceneCount(PACKAGE_CRASH))
                    player->GetSceneMgr().PlayScene(SCENE_CRASH);
                break;
            case NPC_SUNKE_KHANG:
                if (Needs(player, QUEST_ENVOY))
                    player->KilledMonsterCredit(NPC_SUNKE_KHANG);
                break;
            case NPC_MAYOR_HONEYDEW:
                if (Needs(player, QUEST_WITH_US_OR))
                    player->KilledMonsterCredit(NPC_MAYOR_HONEYDEW);
                break;
        }
    }
};

class scene_jade_beachhead : public SceneScript
{
public:
    scene_jade_beachhead() : SceneScript("scene_jade_beachhead") { }

    void OnSceneStart(Player* player, uint32 /*instanceId*/, SceneTemplate const* scene) override
    {
        if (player->GetMapId() != 870)
            return;

        PhasingHandler::OnConditionChange(player);
        if (scene->ScenePackageId == PACKAGE_CRASH)
            EscapeThunderHold(player);
    }

    void OnSceneComplete(Player* player, uint32 /*sceneId*/, SceneTemplate const* scene) override
    {
        if (player->GetMapId() != 870)
            return;

        switch (scene->ScenePackageId)
        {
            case PACKAGE_CRASH:
                FinishCrash(player, false);
                break;
            case PACKAGE_CONSEQUENCES:
            {
                PhasingHandler::OnConditionChange(player);
                // The revised second scene ends with Nazgrim's question.
                Creature* zhu = player->FindNearestCreature(NPC_TARAN_ZHU_ROOF, 35.0f);
                Line(player, zhu, 67875, 800);
                Line(player, player->FindNearestCreature(NPC_NAZGRIM_ROOF, 35.0f), 67874, 10500);
                Line(player, zhu, 67876, 18300);
                break;
            }
            case PACKAGE_NAVAL_FINALE:
            {
                PhasingHandler::OnConditionChange(player);
                Creature* rell = player->FindNearestCreature(NPC_RELL, 30.0f);
                if (!rell || !player->GetQuestRewardStatus(QUEST_RIGHT_TOOL))
                    return;

                if (TempSummon* zhu = player->SummonCreature(NPC_TARAN_ZHU, { -834.06f, -1772.82f, 7.58f, 4.78f },
                    TEMPSUMMON_TIMED_DESPAWN, 42000, 0, true))
                {
                    zhu->GetMotionMaster()->MovePoint(1, -832.0f, -1789.1f, 5.9f, false);
                    Line(player, rell, 67741, 1000);
                    Line(player, zhu, 67742, 7000);
                    Line(player, rell, 67743, 17000);
                    Line(player, zhu, 67744, 22000);
                    After(player, 36000, [guid = zhu->GetGUID()](Player* observer)
                    {
                        if (Creature* actor = ObjectAccessor::GetCreature(*observer, guid))
                        {
                            actor->SetCanFly(true);
                            actor->SetDisableGravity(true);
                            actor->GetMotionMaster()->MovePoint(2, -740.0f, -1800.0f, 55.0f, false);
                        }
                    });
                }
                break;
            }
        }
    }

    void OnSceneCancel(Player* player, uint32 /*instanceId*/, SceneTemplate const* scene) override
    {
        if (player->GetMapId() != 870)
            return;

        // The crash precedes the turn-in. Skipping it still advances the encounter.
        if (scene->ScenePackageId == PACKAGE_CRASH)
            FinishCrash(player, true);
        else
            PhasingHandler::OnConditionChange(player);
    }

private:
    static void FinishCrash(Player* player, bool skipped)
    {
        if (TempSummon* captain = FindCompanion(player, NPC_DOREN_FLEEING))
            captain->DespawnOrUnsummon();
        if (TempSummon* gyro = FindCompanion(player, NPC_DOREN_GYROCOPTER))
            gyro->DespawnOrUnsummon();

        if (Needs(player, QUEST_FINAL_BLOW) && player->GetReqKillOrCastCurrentCount(QUEST_FINAL_BLOW, NPC_HOLD_THIRD))
            player->KilledMonsterCredit(NPC_DOREN);
        PhasingHandler::OnConditionChange(player);

        // Package 251 ends with the explosion. The quest giver reacts to the wreck.
        if (!skipped && player->GetQuestStatus(QUEST_FINAL_BLOW) == QUEST_STATUS_COMPLETE)
            JadeForest::Talk(player, player->FindNearestCreature(NPC_NAZGRIM_ROOF, 35.0f), 67871, CHAT_MSG_MONSTER_YELL);
    }
};

class player_jade_beachhead : public PlayerScript
{
public:
    player_jade_beachhead() : PlayerScript("player_jade_beachhead") { }

    void OnQuestStatusChange(Player* player, uint32 quest) override
    {
        if ((quest == QUEST_FINISH_THEM || quest == QUEST_FIRE) && player->IsInWorld() && Needs(player, quest) &&
            player->GetQuestStatus(quest == QUEST_FIRE ? QUEST_FINISH_THEM : QUEST_FIRE) == QUEST_STATUS_NONE)
            Line(player, player->FindNearestCreature(NPC_NAZGRIM, 15.0f), 67771, 500);
    }
};

void AddSC_jade_forest_beachhead()
{
    RegisterSpellScript(spell_jade_signal_flare);
    RegisterCreatureAI(npc_jade_beachhead);
    RegisterCreatureAI(npc_jade_dubs);
    new condition_jade_beachhead();
    new scene_jade_beachhead();
    new player_jade_beachhead();
}
