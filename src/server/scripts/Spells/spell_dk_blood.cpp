/*
 * Copyright (C) 2008-2018 TrinityCore <https://www.trinitycore.org/>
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
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace
{
enum BloodSpells
{
    SPELL_BLOOD_BOIL                = 50842,
    SPELL_BLOOD_TAP                 = 221699,
    SPELL_BLOODWORMS                = 195679,
    SPELL_BLOODWORM_TIMER           = 198494,
    SPELL_BLOODWORM_HEAL            = 197509,
    SPELL_BONE_SHIELD               = 195181,
    SPELL_DANCING_RUNE_WEAPON       = 49028,
    SPELL_DANCING_RUNE_WEAPON_PARRY = 81256,
    SPELL_DEATH_AND_DECAY_CLEAVE    = 188290,
    SPELL_HEART_STRIKE              = 206930,
    SPELL_HEARTBREAKER              = 221536,
    SPELL_HEARTBREAKER_ENERGIZE     = 210738,
    SPELL_HEART_OF_ICE              = 246426,
    SPELL_ICEBOUND_FORTITUDE        = 48792,
    SPELL_OSSUARY                   = 219786,
    SPELL_OSSUARY_COST              = 219788,
    SPELL_RAPID_DECOMPOSITION       = 194662,
    SPELL_RAPID_DECOMPOSITION_POWER = 255203,
    SPELL_SPECTRAL_DEFLECTION       = 211078
};

enum BloodCreatures
{
    NPC_RUNE_WEAPON = 27893,
    NPC_BLOODWORM   = 99773
};

void UpdateOssuary(Unit* owner)
{
    AuraEffect const* threshold = owner->GetAuraEffect(SPELL_OSSUARY, EFFECT_0);
    Aura const* shield = owner->GetAura(SPELL_BONE_SHIELD);
    if (threshold && shield && shield->GetStackAmount() >= threshold->GetAmount())
    {
        if (!owner->HasAura(SPELL_OSSUARY_COST))
            owner->CastSpell(owner, SPELL_OSSUARY_COST, true);
    }
    else
        owner->RemoveAurasDueToSpell(SPELL_OSSUARY_COST);
}

void ConsumeBones(Unit* owner, uint8 count)
{
    Aura* shield = owner->GetAura(SPELL_BONE_SHIELD);
    if (!shield || !count)
        return;

    count = std::min(count, shield->GetStackAmount());
    shield->ModStackAmount(-int32(count));
    if (owner->HasSpell(SPELL_BLOOD_TAP))
    {
        SpellInfo const* tap = sSpellMgr->AssertSpellInfo(SPELL_BLOOD_TAP);
        owner->GetSpellHistory()->ReduceChargeCooldown(tap->ChargeCategoryId,
            std::chrono::seconds(count * tap->GetEffect(EFFECT_1)->CalcValue(owner)));
    }
}

Creature* GetRuneWeapon(Unit* owner)
{
    for (Unit* controlled : owner->m_Controlled)
        if (controlled->GetEntry() == NPC_RUNE_WEAPON && controlled->IsAlive() && controlled->IsInWorld())
            return controlled->ToCreature();
    return nullptr;
}

// 195182 - Marrowrend
class spell_dk_marrowrend : public SpellScript
{
    PrepareSpellScript(spell_dk_marrowrend);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BONE_SHIELD });
    }

    void ApplyBones(SpellEffIndex /*index*/)
    {
        Unit* caster = GetCaster();
        if (!caster->IsPlayer())
            return;

        int32 count = GetEffectValue();
        // In Legion a mirrored Marrowrend generates two extra sets of bones.
        if (GetRuneWeapon(caster))
            count *= 3;

        if (Aura* shield = caster->GetAura(SPELL_BONE_SHIELD))
            shield->ModStackAmount(count);
        else if (Aura* newShield = caster->AddAura(SPELL_BONE_SHIELD, caster))
            newShield->SetStackAmount(uint8(std::min(count, int32(newShield->GetSpellInfo()->StackAmount))));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_marrowrend::ApplyBones, EFFECT_2, SPELL_EFFECT_DUMMY);
    }
};

// 195181 - Bone Shield. Only auto attacks start its two-second charge
// cooldown. Other damage is still reduced and can trigger Spectral Deflection.
class spell_dk_bone_shield : public AuraScript
{
    PrepareAuraScript(spell_dk_bone_shield);

    uint64 _nextMelee = 0;
    uint8 _consume = 0;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BLOOD_TAP, SPELL_OSSUARY, SPELL_OSSUARY_COST, SPELL_SPECTRAL_DEFLECTION });
    }

    void SetAmount(AuraEffect const* /*effect*/, int32& amount, bool& /*recalculate*/)
    {
        amount = -1;
    }

    void Absorb(AuraEffect* /*effect*/, DamageInfo& damage, uint32& absorbed)
    {
        Unit* owner = GetTarget();
        _consume = 0;
        if (damage.GetDamageType() == DIRECT_DAMAGE && damage.GetAttackType() != RANGED_ATTACK &&
            owner->m_Events.CalculateTime(0) >= _nextMelee)
        {
            _nextMelee = owner->m_Events.CalculateTime(2 * IN_MILLISECONDS);
            ++_consume;
        }

        int32 reduction = GetEffect(EFFECT_4)->GetAmount();
        if (AuraEffect const* spectral = owner->GetAuraEffect(SPELL_SPECTRAL_DEFLECTION, EFFECT_0))
            if (GetStackAmount() > _consume && damage.GetDamage() > owner->CountPctFromMaxHealth(spectral->GetAmount()))
            {
                reduction *= 2;
                ++_consume;
            }
        absorbed = CalculatePct(damage.GetDamage(), reduction);
    }

    void Consume(AuraEffect* /*effect*/, DamageInfo& /*damage*/, uint32& /*absorbed*/)
    {
        ConsumeBones(GetTarget(), _consume);
    }

    void Update(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        UpdateOssuary(GetTarget());
    }

    void RemoveCost(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_OSSUARY_COST);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_bone_shield::SetAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dk_bone_shield::Absorb, EFFECT_0);
        AfterEffectAbsorb += AuraEffectAbsorbFn(spell_dk_bone_shield::Consume, EFFECT_0);
        AfterEffectApply += AuraEffectApplyFn(spell_dk_bone_shield::Update, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_bone_shield::RemoveCost, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

// 219786 - Ossuary. Handle learning or replacing the talent with bones active.
class spell_dk_ossuary : public AuraScript
{
    PrepareAuraScript(spell_dk_ossuary);

    void Apply(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        UpdateOssuary(GetTarget());
    }

    void RemoveCost(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_OSSUARY_COST);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dk_ossuary::Apply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_ossuary::RemoveCost, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 219809 - Tombstone
class spell_dk_tombstone : public SpellScript
{
    PrepareSpellScript(spell_dk_tombstone);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BONE_SHIELD, SPELL_BLOOD_TAP });
    }

    SpellCastResult CheckBones()
    {
        return GetCaster()->HasAura(SPELL_BONE_SHIELD) ? SPELL_CAST_OK : SPELL_FAILED_CASTER_AURASTATE;
    }

    void ConvertBones()
    {
        Unit* owner = GetCaster();
        if (Aura const* shield = owner->GetAura(SPELL_BONE_SHIELD))
        {
            int32 count = std::min(int32(shield->GetStackAmount()), GetEffectInfo(EFFECT_4)->CalcValue(owner));
            GetSpell()->SetSpellValue(SPELLVALUE_BASE_POINT0, owner->CountPctFromMaxHealth(count * GetEffectInfo(EFFECT_3)->CalcValue(owner)));
            GetSpell()->SetSpellValue(SPELLVALUE_BASE_POINT1, count * GetEffectInfo(EFFECT_2)->CalcValue(owner) * 10);
            ConsumeBones(owner, uint8(count));
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dk_tombstone::CheckBones);
        OnCast += SpellCastFn(spell_dk_tombstone::ConvertBones);
    }
};

// 43265 - Death and Decay (both Blood and Unholy). Only the caster
// gains the cleave effect and only while standing on their own ground.
struct at_dk_death_and_decay : AreaTriggerAI
{
    explicit at_dk_death_and_decay(AreaTrigger* trigger) : AreaTriggerAI(trigger) { }

    uint32 _nextPower = 0;

    void OnUnitEnter(Unit* unit) override
    {
        if (unit->GetGUID() != at->GetCasterGuid())
            return;

        unit->CastSpell(unit, SPELL_DEATH_AND_DECAY_CLEAVE, true);
        _nextPower = at->GetTimeSinceCreated() + IN_MILLISECONDS;
    }

    void GainPower(Unit* caster)
    {
        if (!_nextPower)
            return;
        while (at->GetTimeSinceCreated() >= _nextPower)
        {
            if (caster->HasAura(SPELL_RAPID_DECOMPOSITION))
                caster->CastSpell(caster, SPELL_RAPID_DECOMPOSITION_POWER, true);
            _nextPower += IN_MILLISECONDS;
        }
    }

    void OnUpdate(uint32 /*diff*/) override
    {
        if (Unit* caster = at->GetCaster())
            GainPower(caster);
    }

    void OnUnitExit(Unit* unit) override
    {
        if (unit->GetGUID() != at->GetCasterGuid())
            return;

        GainPower(unit);
        _nextPower = 0;
        for (AreaTrigger* other : unit->GetAreaTriggers(at->GetSpellId()))
            if (other != at && other->GetInsideUnits().count(unit->GetGUID()))
                return;
        unit->RemoveAurasDueToSpell(SPELL_DEATH_AND_DECAY_CLEAVE, unit->GetGUID());
    }
};

// 206930 - Heartbreaker awards extra power per target of Heart Strike.
class spell_dk_heart_strike : public SpellScript
{
    PrepareSpellScript(spell_dk_heart_strike);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HEARTBREAKER, SPELL_HEARTBREAKER_ENERGIZE });
    }

    void Heartbreaker(SpellEffIndex /*index*/)
    {
        if (GetCaster()->HasAura(SPELL_HEARTBREAKER))
            GetCaster()->CastSpell(GetCaster(), SPELL_HEARTBREAKER_ENERGIZE, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_heart_strike::Heartbreaker, EFFECT_1, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

// 49998 - Death Strike extends an active Icebound Fortitude.
class spell_dk_heart_of_ice : public SpellScript
{
    PrepareSpellScript(spell_dk_heart_of_ice);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HEART_OF_ICE, SPELL_ICEBOUND_FORTITUDE });
    }

    void Extend()
    {
        if (AuraEffect const* talent = GetCaster()->GetAuraEffect(SPELL_HEART_OF_ICE, EFFECT_0))
            if (Aura* fortitude = GetCaster()->GetAura(SPELL_ICEBOUND_FORTITUDE))
                fortitude->SetDuration(fortitude->GetDuration() + talent->GetAmount() * 100);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_heart_of_ice::Extend);
    }
};

// 49028 - Dancing Rune Weapon. Mirror the original attack once per cast,
// including its own weapon damage and disease, without recursively mirroring
// the weapon's attacks or charging the player for them.
class spell_dk_dancing_rune_weapon : public SpellScript
{
    PrepareSpellScript(spell_dk_dancing_rune_weapon);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return sObjectMgr->GetCreatureTemplate(NPC_RUNE_WEAPON) &&
            ValidateSpellInfo({ SPELL_DANCING_RUNE_WEAPON_PARRY, SPELL_HEART_STRIKE });
    }

    bool Load() override
    {
        return GetCaster()->IsPlayer();
    }

    void Mirror()
    {
        Unit* owner = GetCaster();
        Creature* weapon = GetRuneWeapon(owner);
        if (!weapon)
            return;

        Unit* target = GetExplTargetUnit();
        if (GetSpellInfo()->Id == SPELL_DANCING_RUNE_WEAPON)
        {
            owner->CastSpell(owner, SPELL_DANCING_RUNE_WEAPON_PARRY, true);
            weapon->SetBaseAttackTime(BASE_ATTACK, 3500);
            weapon->SetInt32Value(UNIT_FIELD_ATTACK_POWER, int32(owner->GetTotalAttackPowerValue(BASE_ATTACK) / 3));
            weapon->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, 1);
            weapon->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, 1);
            weapon->UpdateDamagePhysical(BASE_ATTACK);
            if (target && weapon->IsValidAttackTarget(target))
                weapon->AI()->AttackStart(target);
            return;
        }

        if (!owner->HasAura(SPELL_DANCING_RUNE_WEAPON_PARRY))
            return;

        if (GetSpellInfo()->Id == SPELL_BLOOD_BOIL)
            target = weapon;
        else if (!target || !weapon->IsValidAttackTarget(target))
            return;
        else if (weapon->GetVictim() != target)
            weapon->AI()->AttackStart(target);

        weapon->CastSpell(target, GetSpellInfo(), true);
        if (GetSpellInfo()->Id == SPELL_HEART_STRIKE)
            owner->EnergizeBySpell(owner, SPELL_HEART_STRIKE, GetEffectInfo(EFFECT_2)->CalcValue(owner) * 10, POWER_RUNIC_POWER);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_dancing_rune_weapon::Mirror);
    }
};

// 27893 is a non-selectable trigger in TDB. It needs a melee AI so the
// weapon can continue attacking between the player's casts.
struct npc_dk_rune_weapon : CreatureAI
{
    explicit npc_dk_rune_weapon(Creature* creature) : CreatureAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (Unit* owner = me->GetOwner())
            if (Unit* victim = owner->GetVictim())
                if (victim != me->GetVictim() && me->IsValidAttackTarget(victim))
                    AttackStart(victim);

        if (me->GetVictim())
            DoMeleeAttackIfReady();
    }
};

// 99773 - Bloodworm, summoned by a critical auto attack through 195679.
struct npc_dk_bloodworm : CreatureAI
{
    explicit npc_dk_bloodworm(Creature* creature) : CreatureAI(creature) { }

    uint32 _remaining = 0;
    bool _burst = false;

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        _remaining = sSpellMgr->AssertSpellInfo(SPELL_BLOODWORM_TIMER)->GetDuration();
    }

    void DoAction(int32 /*action*/) override
    {
        if (_burst)
            return;

        _burst = true;
        me->CastSpell(me, SPELL_BLOODWORM_HEAL, true);
        me->DespawnOrUnsummon(1);
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* owner = me->GetOwner();
        if (!owner || !owner->IsAlive() || _burst)
            return;

        if (AuraEffect const* talent = owner->GetAuraEffect(SPELL_BLOODWORMS, EFFECT_1))
        {
            if (owner->HealthBelowPct(talent->GetAmount()))
            {
                // All worms respond to the same threshold crossing, even
                // if the first heal takes the owner back above 50%.
                for (Unit* pet : owner->m_Controlled)
                    if (pet->GetEntry() == NPC_BLOODWORM && pet->IsAlive() && pet->IsAIEnabled)
                        pet->GetAI()->DoAction(1);
                return;
            }
        }

        if (_remaining <= diff)
        {
            DoAction(1);
            return;
        }
        _remaining -= diff;
        if (Unit* victim = owner->GetVictim())
            if (victim != me->GetVictim() && me->IsValidAttackTarget(victim))
                AttackStart(victim);
        if (me->GetVictim())
            DoMeleeAttackIfReady();
    }
};

// 197509 - Bloodworm heals for a percentage of missing health.
class spell_dk_bloodworm_heal : public SpellScript
{
    PrepareSpellScript(spell_dk_bloodworm_heal);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BLOODWORMS, SPELL_BLOODWORM_TIMER });
    }

    void Heal(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        Unit* owner = GetHitUnit();
        int32 pct = sSpellMgr->AssertSpellInfo(SPELL_BLOODWORMS)->GetEffect(EFFECT_2)->CalcValue(owner);
        uint32 amount = CalculatePct(owner->GetMaxHealth() - owner->GetHealth(), pct);
        SetHitHeal(owner->SpellHealingBonusTaken(GetCaster(), GetSpellInfo(), amount, HEAL, GetEffectInfo(index)));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_bloodworm_heal::Heal, EFFECT_1, SPELL_EFFECT_HEAL_PCT);
    }
};
}

void AddSC_deathknight_blood_spell_scripts()
{
    RegisterSpellScript(spell_dk_marrowrend);
    RegisterAuraScript(spell_dk_bone_shield);
    RegisterAuraScript(spell_dk_ossuary);
    RegisterSpellScript(spell_dk_tombstone);
    RegisterAreaTriggerAI(at_dk_death_and_decay);
    RegisterSpellScript(spell_dk_heart_strike);
    RegisterSpellScript(spell_dk_heart_of_ice);
    RegisterSpellScript(spell_dk_dancing_rune_weapon);
    RegisterCreatureAI(npc_dk_rune_weapon);
    RegisterCreatureAI(npc_dk_bloodworm);
    RegisterSpellScript(spell_dk_bloodworm_heal);
}
