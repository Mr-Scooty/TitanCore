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
#include "SpellAuraEffects.h"
#include "SpellScript.h"

using namespace JadeForest;

namespace
{
    enum ScenicOverlook
    {
        QUEST_GUERRILLAS      = 29943,
        QUEST_BURNING_DOWN    = 29966,
        NPC_NAZGRIM           = 56339,
        NPC_INFILTRATOR       = 56303,
        NPC_COMPANION         = 56490,
        NPC_CAMP              = 56509,
        SPELL_SUMMON          = 106181,
        SPELL_NAZGRIM_NEAR    = 106188,
        SPELL_AXE_SWING       = 106203,
        SPELL_AXE_CHOP        = 106209,
        SPELL_BURN_CAMP       = 106245,
        SPELL_REPLACE_GROG    = 106256,
        ITEM_GROG             = 76336,
        ACTION_FIRE           = 1
    };

    bool Hunting(Player const* player)
    {
        QuestStatus camp = player->GetQuestStatus(QUEST_BURNING_DOWN);
        return player->GetQuestStatus(QUEST_GUERRILLAS) != QUEST_STATUS_NONE &&
            (camp == QUEST_STATUS_NONE || camp == QUEST_STATUS_INCOMPLETE);
    }

    bool NeedsGrog(Player const* player)
    {
        return Needs(player, QUEST_BURNING_DOWN) && !player->HasItemCount(ITEM_GROG, 1, true);
    }
}

// 106188 is an area aura from the companion. When he is out of range or
// dismissed, the player must be able to speak to Nazgrim at Grookin again.
class spell_jade_near_nazgrim : public AuraScript
{
    PrepareAuraScript(spell_jade_near_nazgrim);

    void Refresh(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* owner = GetTarget()->ToPlayer())
            After(owner, 100, [](Player* player) { PhasingHandler::OnConditionChange(player); });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_jade_near_nazgrim::Refresh, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_near_nazgrim::Refresh, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class npc_jade_nazgrim : public CreatureScript
{
public:
    npc_jade_nazgrim() : CreatureScript("npc_jade_nazgrim") { }

    bool OnQuestAccept(Player* player, Creature*, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_GUERRILLAS)
            After(player, 800, [](Player* owner) { Talk(owner, FindCompanion(owner, NPC_COMPANION), 55185); });
        return false;
    }

    bool OnGossipHello(Player* player, Creature* general) override
    {
        if (!Hunting(player))
            return false;

        player->PrepareQuestMenu(general->GetGUID());
        if (general->GetEntry() == NPC_NAZGRIM && !player->HasAura(SPELL_NAZGRIM_NEAR))
            AddGossipItemFor(player, 53027, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        if (NeedsGrog(player))
            AddGossipItemFor(player, 53027, 1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        SendGossipMenuFor(player, 870068, general);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* general, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && general->GetEntry() == NPC_NAZGRIM &&
            Hunting(player) && !player->HasAura(SPELL_NAZGRIM_NEAR))
            player->CastSpell(player, SPELL_SUMMON, true);
        else if (action == GOSSIP_ACTION_INFO_DEF + 1 && NeedsGrog(player))
            player->CastSpell(player, SPELL_REPLACE_GROG, true);
        return true;
    }

    struct Companion : public ScriptedAI
    {
        explicit Companion(Creature* creature) : ScriptedAI(creature) { }

        void IsSummonedBy(Unit* owner) override
        {
            me->SetReactState(REACT_PASSIVE);
            me->setActive(true);
            me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER | UNIT_NPC_FLAG_GOSSIP);
            me->CastSpell(me, SPELL_NAZGRIM_NEAR, true);
            me->GetMotionMaster()->MoveFollow(owner, 2.6f, 2.6f);
        }

        void MoveInLineOfSight(Unit* /*who*/) override { }

        void EnterEvadeMode(EvadeReason /*why*/) override
        {
            me->CombatStop(true);
            if (Unit* owner = me->GetOwner())
                me->GetMotionMaster()->MoveFollow(owner, 2.6f, 2.6f);
        }

        void DoAction(int32 action) override
        {
            if (action != ACTION_FIRE || _leaving)
                return;

            if (Player* owner = me->GetOwner() ? me->GetOwner()->ToPlayer() : nullptr)
            {
                _leaving = true;
                me->CombatStop(true);
                me->GetMotionMaster()->MoveIdle();
                me->SetFacingToObject(owner);
                Line(owner, me, 55280, 700);
                Line(owner, me, 55317, 4700);
                me->DespawnOrUnsummon(9500);
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (_leaving)
                return;
            Unit* owner = me->GetOwner();
            if (!owner || !owner->IsAlive() || !owner->HasAura(SPELL_SUMMON))
            {
                me->DespawnOrUnsummon();
                return;
            }

            if (IsStranded(me, owner, diff, _behind))
            {
                me->CombatStop(true);
                // A cross-cell relocation is queued until the end of the
                // map update. Resume following from the new cell next tick.
                me->GetMotionMaster()->Clear(false);
                me->NearTeleportTo(owner->GetFirstCollisionPosition(2.6f, 2.6f));
                return;
            }

            // Only assist against the infiltrators that the player is fighting.
            Unit* target = owner->GetVictim();
            if (!target || target->GetEntry() != NPC_INFILTRATOR || !target->IsAlive() ||
                !owner->IsWithinDistInMap(target, 40.0f) || !me->IsValidAttackTarget(target))
            {
                if (me->GetVictim() || !me->HasUnitState(UNIT_STATE_FOLLOW))
                    EnterEvadeMode(EVADE_REASON_NO_HOSTILES);
                return;
            }

            if (me->GetVictim() != target)
                AttackStart(target);
            if (_swing > diff)
                _swing -= diff;
            else if (me->IsWithinMeleeRange(target))
            {
                me->SetFacingToObject(target);
                if (target->HealthBelowPct(15))
                    DoCast(target, SPELL_AXE_SWING);
                else
                    DoCastSelf(SPELL_AXE_CHOP);
                _swing = 4800;
            }

            DoMeleeAttackIfReady();
        }

    private:
        uint32 _swing = 1300;
        uint32 _behind = 0;
        bool _leaving = false;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->GetEntry() == NPC_COMPANION)
            return new Companion(creature);
        return nullptr;
    }
};

class spell_jade_nazgrim_grog : public SpellScript
{
    PrepareSpellScript(spell_jade_nazgrim_grog);

    SpellCastResult Check()
    {
        if (!Needs(GetCaster()->ToPlayer(), QUEST_BURNING_DOWN))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        return SPELL_CAST_OK;
    }

    void Ignite(SpellEffIndex /*index*/)
    {
        if (Creature* camp = GetHitCreature())
            if (camp->GetEntry() == NPC_CAMP)
                camp->CastSpell(GetCaster(), SPELL_BURN_CAMP, true);
    }

    void Recall(SpellEffIndex /*index*/)
    {
        if (Creature* general = GetHitCreature())
            if (general->GetEntry() == NPC_COMPANION && general->GetOwner() == GetCaster())
                general->AI()->DoAction(ACTION_FIRE);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_nazgrim_grog::Check);
        OnEffectHitTarget += SpellEffectFn(spell_jade_nazgrim_grog::Ignite, EFFECT_1, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_jade_nazgrim_grog::Recall, EFFECT_2, SPELL_EFFECT_DUMMY);
    }
};

void AddSC_jade_forest_overlook()
{
    RegisterAuraScript(spell_jade_near_nazgrim);
    new npc_jade_nazgrim();
    RegisterSpellScript(spell_jade_nazgrim_grog);
}
