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
#include "ScriptedCreature.h"
#include "SpellScript.h"

using namespace JadeForest;

namespace
{
    enum Stones
    {
        QUEST_STONES          = 31134,
        NPC_CHO               = 63217,
        NPC_SAUROK            = 63279,
        CREDIT_FIRST          = 63235,
        CREDIT_SECOND         = 63236,
        CREDIT_THIRD          = 63237,
        SPELL_FIRST           = 123589,
        SPELL_SECOND          = 123544,
        SPELL_THIRD           = 123590,
        SPELL_DECRYPT_FIRST   = 123542,
        SPELL_DECRYPT_SECOND  = 123602,
        SPELL_DECRYPT_THIRD   = 123545,
        SPELL_SAUROK_JUMP     = 123603,
        SPELL_SECOND_CREDIT   = 123546,
        SPELL_PING_CHO        = 123623,
        SPELL_CALL_LIGHTNING  = 123938,
        SPELL_SCENT_OF_BLOOD  = 124389,
        SPELL_SCENT_DAMAGE    = 124390,
        SPELL_SCENT_AURA      = 124434
    };

    uint32 NextStone(Player* player)
    {
        if (!Needs(player, QUEST_STONES))
            return 0;

        if (!player->GetReqKillOrCastCurrentCount(QUEST_STONES, CREDIT_FIRST))
            return SPELL_FIRST;
        if (!player->GetReqKillOrCastCurrentCount(QUEST_STONES, CREDIT_SECOND))
            return SPELL_SECOND;
        if (!player->GetReqKillOrCastCurrentCount(QUEST_STONES, CREDIT_THIRD))
            return SPELL_THIRD;
        return 0;
    }
}

class spell_jade_monolith : public SpellScript
{
    PrepareSpellScript(spell_jade_monolith);

    SpellCastResult CheckStone()
    {
        Player* player = GetCaster()->ToPlayer();
        if (NextStone(player) != GetSpellInfo()->Id)
            return SPELL_FAILED_BAD_TARGETS;
        if (FindCompanion(player, NPC_SAUROK))
            return SPELL_FAILED_SPELL_IN_PROGRESS;
        return SPELL_CAST_OK;
    }

    void Translate(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        if (NextStone(player) != GetSpellInfo()->Id)
            return;

        Creature* cho = player->FindNearestCreature(NPC_CHO, 65.0f);
        switch (GetSpellInfo()->Id)
        {
            case SPELL_FIRST:
                player->CastSpell(player, SPELL_DECRYPT_FIRST, true);
                Line(player, cho, 62703);
                break;
            case SPELL_SECOND:
                // The deciphering cast can be interrupted. Killing the
                // raider supplies credit for the second inscription.
                After(player, 100, [](Player* reader)
                {
                    if (NextStone(reader) == SPELL_SECOND && !FindCompanion(reader, NPC_SAUROK))
                        reader->CastSpell(reader, SPELL_DECRYPT_SECOND, false);
                });
                break;
            case SPELL_THIRD:
                player->CastSpell(player, SPELL_DECRYPT_THIRD, true);
                Line(player, cho, 62716);
                break;
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_monolith::CheckStone);
        OnEffectHitTarget += SpellEffectFn(spell_jade_monolith::Translate, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

struct npc_jade_bloodthirsty_saurok : public ScriptedAI
{
    npc_jade_bloodthirsty_saurok(Creature* creature) : ScriptedAI(creature) { }

    enum Events
    {
        EVENT_JUMP_IN = 1,
        EVENT_ATTACK,
        EVENT_LIGHTNING,
        EVENT_CHARGE_IN,
        EVENT_END_CHARGE
    };

    void IsSummonedBy(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (NextStone(player) != SPELL_SECOND)
        {
            me->DespawnOrUnsummon(100);
            return;
        }

        me->ToTempSummon()->SetVisibleBySummonerOnly(true);
        me->SetReactState(REACT_PASSIVE);
        Line(player, player->FindNearestCreature(NPC_CHO, 65.0f), 62705);
        Line(player, me, 62704, 1600);
        _events.ScheduleEvent(EVENT_JUMP_IN, 1100);
        _events.ScheduleEvent(EVENT_ATTACK, 2300);
        me->DespawnOrUnsummon(120000);
    }

    void JustDied(Unit*) override
    {
        if (Player* owner = Summoner())
            if (owner->IsAlive() && NextStone(owner) == SPELL_SECOND && me->IsWithinDistInMap(owner, 60.0f))
            {
                me->CastSpell(me, SPELL_SECOND_CREDIT, true);
                owner->CastSpell(owner, SPELL_PING_CHO, true);
            }
        me->DespawnOrUnsummon(5000);
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = Summoner();
        if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 65.0f) || !Needs(player, QUEST_STONES))
        {
            me->DespawnOrUnsummon();
            return;
        }
        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_JUMP_IN:
                DoCastSelf(SPELL_SAUROK_JUMP, true);
                break;
            case EVENT_ATTACK:
                AttackStart(player);
                _events.ScheduleEvent(EVENT_LIGHTNING, urand(5000, 10000));
                _events.ScheduleEvent(EVENT_CHARGE_IN, urand(10000, 15000));
                break;
            case EVENT_LIGHTNING:
                DoCastSelf(SPELL_CALL_LIGHTNING);
                _events.ScheduleEvent(EVENT_LIGHTNING, 10000);
                break;
            case EVENT_CHARGE_IN:
                me->SetFacingToObject(player);
                DoCastSelf(SPELL_SCENT_OF_BLOOD);
                _events.ScheduleEvent(EVENT_END_CHARGE, 750);
                _events.ScheduleEvent(EVENT_CHARGE_IN, urand(15000, 20000));
                break;
            case EVENT_END_CHARGE:
                me->RemoveAurasDueToSpell(SPELL_SCENT_AURA);
                AttackStart(player);
                break;
            default:
                break;
        }

        if (me->GetVictim())
            DoMeleeAttackIfReady();
    }

private:
    Player* Summoner() const
    {
        if (TempSummon* saurok = me->ToTempSummon())
            return ObjectAccessor::GetPlayer(*me, saurok->GetSummonerGUID());
        return nullptr;
    }

    EventMap _events;
};

// The attacker is a personal ambush. Its charge must not hit bystanders.
class spell_jade_scent_of_blood : public SpellScript
{
    PrepareSpellScript(spell_jade_scent_of_blood);

    void SelectVictims(std::list<WorldObject*>& targets)
    {
        if (GetCaster()->GetEntry() != NPC_SAUROK)
            return;

        if (TempSummon* saurok = GetCaster()->ToTempSummon())
            targets.remove_if([saurok](WorldObject* target)
            {
                return target->GetGUID() != saurok->GetSummonerGUID() || target->ToUnit()->HasAura(SPELL_SCENT_DAMAGE);
            });
    }

    void KnockBack(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (caster->GetEntry() == NPC_SAUROK)
            if (Player* victim = GetHitPlayer())
                victim->KnockbackFrom(caster->GetPositionX(), caster->GetPositionY(), 4.0f, 3.0f);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_jade_scent_of_blood::SelectVictims, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_jade_scent_of_blood::SelectVictims, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_jade_scent_of_blood::KnockBack, EFFECT_0, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

class spell_jade_stones_read : public SpellScript
{
    PrepareSpellScript(spell_jade_stones_read);

    void Respond(SpellEffIndex /*effIndex*/)
    {
        if (Player* player = GetCaster()->ToPlayer())
            Line(player, GetHitCreature(), 62712, 500);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_stones_read::Respond, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

void AddSC_jade_forest_bones()
{
    RegisterSpellScript(spell_jade_monolith);
    RegisterCreatureAI(npc_jade_bloodthirsty_saurok);
    RegisterSpellScript(spell_jade_scent_of_blood);
    RegisterSpellScript(spell_jade_stones_read);
}
