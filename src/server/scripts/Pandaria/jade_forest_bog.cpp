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
#include "ScriptedCreature.h"
#include "SpellScript.h"

using namespace JadeForest;

namespace
{
    enum Bog
    {
        QUEST_POTENCY     = 29891,
        QUEST_HUE         = 29893,
        NPC_CREEPER       = 56304,
        NPC_HORROR        = 56310,
        NPC_MIST          = 56330,
        NPC_AMBERFLY      = 54559,
        ITEM_HEART        = 76129,
        ITEM_WING         = 76115,
        SPELL_GATHERING   = 105781,
        SPELL_DENSE_MIST  = 105782,
        SPELL_MIST_SCREEN = 105783,
        SPELL_SWAMP_GAS   = 116560,
        SPELL_WING        = 106219
    };

    bool Ready(Player* player)
    {
        return Needs(player, QUEST_POTENCY) && player->IsAlive() && player->HasAura(SPELL_GATHERING) &&
            player->GetReqKillOrCastCurrentCount(QUEST_POTENCY, NPC_CREEPER) >= 8 && !player->HasItemCount(ITEM_HEART, 1) &&
            !FindCompanion(player, NPC_HORROR);
    }

    void Gather(Player* player)
    {
        if (!Needs(player, QUEST_POTENCY) || !player->HasAura(SPELL_GATHERING))
            return;

        uint32 count = player->GetReqKillOrCastCurrentCount(QUEST_POTENCY, NPC_CREEPER);
        if (count >= 4 && !player->HasAura(SPELL_DENSE_MIST))
            player->CastSpell(player, SPELL_DENSE_MIST, true);
        if (count >= 6 && !player->HasAura(SPELL_MIST_SCREEN))
            player->CastSpell(player, SPELL_MIST_SCREEN, true);
    }

    // If the encounter was missed, the player can call the Horror back
    // from the cloud on returning to the bog, without abandoning the quest.
    void Mist(Player* player)
    {
        Gather(player);
        if (Ready(player) && !FindCompanion(player, NPC_MIST))
            if (TempSummon* cloud = Actor(player, NPC_MIST, player->GetNearPosition(3.0f, 2.5f), 300000))
            {
                cloud->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                cloud->GetMotionMaster()->MoveFollow(player, 2.5f, 2.5f);
            }
    }

    void Emerge(Player* player)
    {
        if (!Ready(player))
            return;

        Position position = player->GetFirstCollisionPosition(7.0f, 3.14f);
        if (TempSummon* horror = player->SummonCreature(NPC_HORROR, position, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 300000, 0, true))
        {
            if (TempSummon* cloud = FindCompanion(player, NPC_MIST))
                cloud->UnSummon();

            JadeForest::Talk(player, horror, 54892, CHAT_MSG_RAID_BOSS_EMOTE);
            JadeForest::Talk(player, horror, 55203, CHAT_MSG_MONSTER_YELL);
            horror->AI()->AttackStart(player);
        }
        else
            Mist(player);
    }
}

class quest_jade_potency : public QuestScript
{
public:
    quest_jade_potency() : QuestScript("quest_jade_potency") { }

    void OnQuestObjectiveChange(Player* player, Quest const*, QuestObjective const& objective, int32 oldCount, int32 count) override
    {
        if (objective.ObjectID != NPC_CREEPER || count <= oldCount)
            return;

        switch (count)
        {
            case 1: JadeForest::Talk(player, nullptr, 54888, CHAT_MSG_RAID_BOSS_EMOTE); break;
            case 2: JadeForest::Talk(player, nullptr, 54889, CHAT_MSG_RAID_BOSS_EMOTE); break;
            case 4: JadeForest::Talk(player, nullptr, 54890, CHAT_MSG_RAID_BOSS_EMOTE); break;
            case 6: JadeForest::Talk(player, nullptr, 54891, CHAT_MSG_RAID_BOSS_EMOTE); break;
            case 8: After(player, 800, Emerge); break;
            default: return;
        }

        After(player, 250, Gather);
    }
};

class spell_jade_gathering_mist : public AuraScript
{
    PrepareAuraScript(spell_jade_gathering_mist);

    void Enter(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
            After(player, 500, Mist);
    }

    void Leave(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            player->RemoveAurasDueToSpell(SPELL_DENSE_MIST);
            player->RemoveAurasDueToSpell(SPELL_MIST_SCREEN);
            if (TempSummon* cloud = FindCompanion(player, NPC_MIST))
                cloud->UnSummon();
            if (TempSummon* horror = FindCompanion(player, NPC_HORROR))
                horror->UnSummon();
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_jade_gathering_mist::Enter, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_gathering_mist::Leave, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

struct npc_jade_inconspicuous_mist : public PassiveAI
{
    npc_jade_inconspicuous_mist(Creature* creature) : PassiveAI(creature) { }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        if (player && me->IsSummon() && me->ToTempSummon()->GetSummonerGUID() == player->GetGUID() &&
            me->IsWithinDistInMap(player, 6.0f) && Ready(player))
        {
            result = true;
            Emerge(player);
        }
    }
};

struct npc_jade_mist_horror : public ScriptedAI
{
    npc_jade_mist_horror(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _breath = 3000;
    }

    void UpdateAI(uint32 diff) override
    {
        if (TempSummon* horror = me->ToTempSummon())
        {
            Unit* owner = horror->GetSummoner();
            if (!owner || !owner->HasAura(SPELL_GATHERING) || !me->IsWithinDistInMap(owner, 120.0f))
            {
                horror->UnSummon();
                return;
            }
        }

        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_breath <= diff)
        {
            me->SetFacingToObject(me->GetVictim());
            DoCast(me, SPELL_SWAMP_GAS);
            _breath = 11000;
        }
        else
            _breath -= diff;

        DoMeleeAttackIfReady();
    }

private:
    uint32 _breath = 3000;
};

// A corpse can supply one wing per eligible player. Do not consume it
// when the inventory is full or another member of the group loots it.
struct npc_jade_amberfly : public ScriptedAI
{
    npc_jade_amberfly(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override { Sheared.clear(); }

    GuidSet Sheared;
};

class spell_jade_shear_wings : public SpellScript
{
    PrepareSpellScript(spell_jade_shear_wings);

    npc_jade_amberfly* GetCorpse(Unit* target)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!Needs(player, QUEST_HUE) || !target || target->GetEntry() != NPC_AMBERFLY || target->IsAlive())
            return nullptr;

        Creature* fly = target->ToCreature();
        if (!fly || !fly->isTappedBy(player))
            return nullptr;

        npc_jade_amberfly* ai = CAST_AI(npc_jade_amberfly, fly->AI());
        if (!ai || ai->Sheared.count(player->GetGUID()))
            return nullptr;
        return ai;
    }

    SpellCastResult CheckTarget()
    {
        return GetCorpse(GetExplTargetUnit()) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Shear(SpellEffIndex /*index*/)
    {
        if (npc_jade_amberfly* fly = GetCorpse(GetHitUnit()))
        {
            Player* player = GetCaster()->ToPlayer();
            uint32 count = player->GetItemCount(ITEM_WING);
            player->CastSpell(player, SPELL_WING, true);
            if (player->GetItemCount(ITEM_WING) > count)
                fly->Sheared.insert(player->GetGUID());
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_shear_wings::CheckTarget);
        OnEffectHitTarget += SpellEffectFn(spell_jade_shear_wings::Shear, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

void AddSC_jade_forest_bog()
{
    new quest_jade_potency();
    RegisterAuraScript(spell_jade_gathering_mist);
    RegisterCreatureAI(npc_jade_inconspicuous_mist);
    RegisterCreatureAI(npc_jade_mist_horror);
    RegisterCreatureAI(npc_jade_amberfly);
    RegisterSpellScript(spell_jade_shear_wings);
}
