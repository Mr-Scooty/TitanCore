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
#include "Containers.h"
#include "GameObject.h"
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"

using namespace JadeForest;

namespace
{
    enum Quests
    {
        QUEST_ENVOY              = 31736,
        QUEST_COST_OF_WAR        = 31737,
        QUEST_CRITICAL_CONDITION = 29552,
        QUEST_PRIORITIES         = 31739
    };

    enum Creatures
    {
        NPC_SULLY                 = 66919,
        NPC_MARINE                = 66300,
        NPC_DEFENDER              = 66666,
        NPC_KHANG                 = 65910,
        NPC_ZHU                   = 66296,
        NPC_MISHKA                = 54614,
        NPC_DANIEL                = 65911,
        NPC_STANTON               = 65912,
        NPC_TENG                  = 64596,
        NPC_PILOT                 = 61492,
        NPC_TERRIBLY_WOUNDED      = 66564,
        NPC_CRITICALLY_WOUNDED    = 66565,
        NPC_MORTALLY_WOUNDED      = 66567,
        NPC_SAVED_PILOT           = 54929,
        NPC_TENG_FOLLOWER         = 66209,
        NPC_CIDER                 = 64354
    };

    enum Spells
    {
        SPELL_WOUNDED             = 130851,
        SPELL_TERRIBLY_WOUNDED    = 130852,
        SPELL_CRITICALLY_WOUNDED  = 130854,
        SPELL_MORTALLY_WOUNDED    = 130855,
        SPELL_FEIGN_DEATH         = 130865,
        SPELL_FIRST_AID           = 131845,
        SPELL_FIRST_KEG           = 131855
    };

    uint32 const Wounds[] = { SPELL_WOUNDED, SPELL_TERRIBLY_WOUNDED, SPELL_CRITICALLY_WOUNDED, SPELL_MORTALLY_WOUNDED };
    uint32 const Thanks[] = { 61007, 53195, 61003, 53197, 61004, 61006, 53196, 61005 };
}

struct npc_jade_village_greeting : public ScriptedAI
{
    explicit npc_jade_village_greeting(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!Needs(player, QUEST_ENVOY) || !me->IsWithinDistInMap(player, 28.0f) || !_greeted.insert(player->GetGUID()).second)
            return;

        if (me->GetEntry() == NPC_SULLY)
        {
            JadeForest::Talk(player, me, 67661);
            Line(player, me, 67656, 6000);
            Line(player, me, 67662, 11000);
            Line(player, me, 67660, 19000);
        }
        else if (me->GetEntry() == NPC_DEFENDER)
            JadeForest::Talk(player, me, 68561);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_reset <= diff)
        {
            _greeted.clear();
            _reset = 60000;
        }
        else
            _reset -= diff;
    }

private:
    GuidSet _greeted;
    uint32 _reset = 60000;
};

// First Aid, bandages and players' own healing spells all go through HealReceived.
struct npc_jade_wounded_pilot : public PassiveAI
{
    explicit npc_jade_wounded_pilot(Creature* creature) : PassiveAI(creature) { }

    void Reset() override
    {
        _rescued = false;
        _timer = 20000;
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        me->SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH);
        me->CastSpell(me, SPELL_FEIGN_DEATH, true);

        switch (me->GetEntry())
        {
            case NPC_TERRIBLY_WOUNDED:   _stage = 1; break;
            case NPC_CRITICALLY_WOUNDED: _stage = 2; break;
            case NPC_MORTALLY_WOUNDED:   _stage = 3; break;
            default:                     _stage = 0; break;
        }
        ApplyWound();
    }

    void HealReceived(Unit* healer, uint32& heal) override
    {
        if (_rescued || !healer || !heal)
            return;

        Player* player = healer->ToPlayer();
        if (!Needs(player, QUEST_CRITICAL_CONDITION) || !player->IsInPhase(me))
        {
            heal = 0;
            return;
        }

        if (heal < me->GetMaxHealth() - me->GetHealth())
            return;

        _rescued = true;
        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        me->RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH);
        me->RemoveAurasDueToSpell(SPELL_FEIGN_DEATH);
        me->RemoveAurasDueToSpell(Wounds[_stage]);
        player->KilledMonsterCredit(NPC_SAVED_PILOT);
        JadeForest::Talk(player, me, Trinity::Containers::SelectRandomContainerElement(Thanks));
        _timer = 3000;
        me->DespawnOrUnsummon(9500);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_timer || me->HasAura(SPELL_FIRST_AID))
            return;
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 0;
        if (_rescued)
        {
            me->SetWalk(false);
            me->GetMotionMaster()->MovePoint(1, me->GetFirstCollisionPosition(25.0f, me->GetAngle(-290.0f, -1777.0f) - me->GetOrientation()));
            return;
        }

        me->RemoveAurasDueToSpell(Wounds[_stage]);
        if (++_stage == 4)
        {
            me->DespawnOrUnsummon();
            return;
        }
        ApplyWound();
        _timer = 20000;
    }

private:
    void ApplyWound()
    {
        me->CastSpell(me, Wounds[_stage], true);
        me->SetHealth(std::max<uint32>(1, me->CountPctFromMaxHealth(_stage == 3 ? 1 : 75 - 25 * _stage)));
    }

    bool _rescued = false;
    uint32 _timer = 0;
    uint8 _stage = 0;
};

namespace
{
    bool EscortingTeng(Player* player)
    {
        return player && player->GetMapId() == 870 && player->IsAlive() &&
            (Needs(player, QUEST_PRIORITIES) || player->GetQuestStatus(QUEST_PRIORITIES) == QUEST_STATUS_COMPLETE);
    }

    void SetKegs(Creature* teng, uint32 count)
    {
        for (uint32 i = 0; i < 6; ++i)
            teng->RemoveAurasDueToSpell(SPELL_FIRST_KEG + i);

        if (count && count <= 6)
            teng->CastSpell(teng, SPELL_FIRST_KEG + count - 1, true);
    }

    TempSummon* GetTeng(Player* player)
    {
        TempSummon* teng = FindCompanion(player, NPC_TENG_FOLLOWER);
        if (!teng && EscortingTeng(player))
        {
            teng = player->SummonCreature(NPC_TENG_FOLLOWER, player->GetNearPosition(2.0f, 2.4f), TEMPSUMMON_MANUAL_DESPAWN, 0, 0, true);
            if (teng)
            {
                teng->GetMotionMaster()->MoveFollow(player, 2.0f, 2.4f);
                SetKegs(teng, player->GetReqKillOrCastCurrentCount(QUEST_PRIORITIES, NPC_CIDER));
            }
        }

        return teng;
    }
}

struct npc_jade_teng : public PassiveAI
{
    explicit npc_jade_teng(Creature* creature) : PassiveAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsSummon())
            return;
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        _timer = 1000;

        Unit* owner = me->ToTempSummon()->GetSummoner();
        if (!owner || !EscortingTeng(owner->ToPlayer()) || !me->IsWithinDistInMap(owner, 100.0f))
            me->DespawnOrUnsummon();
    }

private:
    uint32 _timer = 1000;
};

class go_jade_applebloom_cider : public GameObjectScript
{
public:
    go_jade_applebloom_cider() : GameObjectScript("go_jade_applebloom_cider") { }

    bool OnGossipHello(Player* player, GameObject* barrel) override
    {
        if (barrel->getLootState() != GO_READY || !Needs(player, QUEST_PRIORITIES) || !EscortingTeng(player))
            return true;

        if (TempSummon* teng = GetTeng(player))
        {
            uint32 count = player->GetReqKillOrCastCurrentCount(QUEST_PRIORITIES, NPC_CIDER);
            if (count < 6)
            {
                barrel->SetLootState(GO_JUST_DEACTIVATED);
                teng->SetFacingToObject(barrel);
                teng->HandleEmoteCommand(EMOTE_ONESHOT_LOOT);
                player->KilledMonsterCredit(NPC_CIDER);
                SetKegs(teng, count + 1);
                JadeForest::Talk(player, teng, 67351 + count);
            }
        }
        return true;
    }
};

class player_jade_pawdon : public PlayerScript
{
public:
    player_jade_pawdon() : PlayerScript("player_jade_pawdon") { }

    void OnLogin(Player* player, bool /*first*/) override { RestoreTeng(player); }
    void OnMapChanged(Player* player) override { RestoreTeng(player); }

    void OnQuestStatusChange(Player* player, uint32 quest) override
    {
        if (!player->IsInWorld() || player->GetMapId() != 870)
            return;

        switch (quest)
        {
            case QUEST_ENVOY:
                if (player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE)
                {
                    Line(player, player->FindNearestCreature(NPC_TENG, 25.0f), 67702, 100);
                    Line(player, player->FindNearestCreature(NPC_KHANG, 25.0f), 67703, 3900);
                }
                else if (player->GetQuestRewardStatus(quest))
                    After(player, 300, &TreatMarines);
                break;
            case QUEST_COST_OF_WAR:
                if (Needs(player, quest))
                    Line(player, player->FindNearestCreature(NPC_MARINE, 25.0f), 67651, 1000);
                else if (player->GetQuestRewardStatus(quest))
                {
                    Line(player, player->FindNearestCreature(NPC_ZHU, 20.0f), 68152, 2000);
                    After(player, 1000, [](Player* visitor)
                    {
                        if (TempSummon* rell = FindCompanion(visitor, 66603))
                        {
                            rell->GetMotionMaster()->MovePoint(1, -294.26f, -1778.09f, 61.62f);
                            rell->DespawnOrUnsummon(15000);
                        }
                    });
                }
                break;
            case QUEST_PRIORITIES:
                if (Needs(player, quest))
                    Line(player, GetTeng(player), 67365, 500);
                else if (!EscortingTeng(player))
                    if (TempSummon* teng = FindCompanion(player, NPC_TENG_FOLLOWER))
                        teng->DespawnOrUnsummon();
                break;
        }
    }

private:
    static void RestoreTeng(Player* player)
    {
        if (EscortingTeng(player))
            After(player, 500, [](Player* owner) { GetTeng(owner); });
    }

    static void TreatMarines(Player* player)
    {
        if (TempSummon* controller = FindCompanion(player, 66573))
            controller->DespawnOrUnsummon();

        Creature* mishka = player->FindNearestCreature(NPC_MISHKA, 30.0f);
        Creature* daniel = player->FindNearestCreature(NPC_DANIEL, 30.0f);
        Creature* stanton = player->FindNearestCreature(NPC_STANTON, 30.0f);

        Line(player, mishka, 67715, 100);
        Line(player, mishka, 67716, 3300);
        Line(player, mishka, 67719, 6800);
        Line(player, stanton, 67720, 11200);
        Line(player, mishka, 67717, 13200);
        Line(player, daniel, 67718, 19400);
        Line(player, stanton, 67777, 26000);
        Line(player, daniel, 67776, 31000);
    }
};

void AddSC_jade_forest_pawdon()
{
    RegisterCreatureAI(npc_jade_village_greeting);
    RegisterCreatureAI(npc_jade_wounded_pilot);
    RegisterCreatureAI(npc_jade_teng);
    new go_jade_applebloom_cider();
    new player_jade_pawdon();
}
