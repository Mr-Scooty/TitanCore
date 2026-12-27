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
#include "Creature.h"
#include "CreatureAI.h"
#include "MotionMaster.h"
#include "PetDefines.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

namespace
{
enum UnholySpells : uint32
{
    SPELL_OUTBREAK_MIASMA           = 196782,
    SPELL_OUTBREAK_SPREAD           = 196780,
    SPELL_VIRULENT_PLAGUE           = 191587,
    SPELL_VIRULENT_ERUPTION         = 191685,
    SPELL_DEBILITATING_INFESTATION  = 207316,
    SPELL_INFESTATION_SLOW         = 208278,
    SPELL_EPIDEMIC_DAMAGE           = 212739,
    SPELL_EPIDEMIC_SPLASH           = 215969,
    SPELL_FESTERING_STRIKE          = 85948,
    SPELL_FESTERING_WOUND           = 194310,
    SPELL_FESTERING_WOUND_DAMAGE    = 194311,
    SPELL_FESTERING_WOUND_POWER     = 195757,
    SPELL_BURSTING_SORES            = 207264,
    SPELL_BURSTING_SORES_DAMAGE     = 207267,
    SPELL_PESTILENT_PUSTULES        = 194917,
    SPELL_PESTILENT_PUSTULES_RUNE   = 220211,
    SPELL_UNHOLY_FRENZY             = 207289,
    SPELL_UNHOLY_FRENZY_SPEED       = 207290,
    SPELL_SCOURGE_STRIKE            = 55090,
    SPELL_SCOURGE_STRIKE_SHADOW     = 70890,
    SPELL_DEATH_AND_DECAY           = 188290
};

// 77575 - Outbreak
class spell_dk_outbreak : public SpellScript
{
    PrepareSpellScript(spell_dk_outbreak);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_OUTBREAK_MIASMA });
    }

    void Apply(SpellEffIndex)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_OUTBREAK_MIASMA, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_outbreak::Apply, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 196782 - Miasma moves with the infected target. The client spell starts
// periodic effects on application.
class spell_dk_outbreak_miasma : public AuraScript
{
    PrepareAuraScript(spell_dk_outbreak_miasma);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_OUTBREAK_SPREAD });
    }

    void Spread(AuraEffect const* effect)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_OUTBREAK_SPREAD, true, nullptr, effect);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_outbreak_miasma::Spread, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 196780 - Each pulse can infect new enemies. Resetting the disease timer
// every second would prevent damage for the entire lifetime of the miasma.
class spell_dk_outbreak_spread : public SpellScript
{
    PrepareSpellScript(spell_dk_outbreak_spread);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_VIRULENT_PLAGUE, SPELL_DEBILITATING_INFESTATION, SPELL_INFESTATION_SLOW });
    }

    void Infect(SpellEffIndex)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        caster->CastSpell(target, SPELL_VIRULENT_PLAGUE, TriggerCastFlags(TRIGGERED_FULL_MASK | TRIGGERED_DONT_RESET_PERIODIC_TIMER));
        if (caster->HasAura(SPELL_DEBILITATING_INFESTATION))
        {
            int32 slow = sSpellMgr->AssertSpellInfo(SPELL_INFESTATION_SLOW)->GetEffect(EFFECT_0)->CalcValue(caster);
            caster->CastCustomSpell(SPELL_INFESTATION_SLOW, SPELLVALUE_BASE_POINT0, -std::abs(slow), target, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_outbreak_spread::Infect, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 191587 - Virulent Plague
class spell_dk_virulent_plague : public AuraScript
{
    PrepareAuraScript(spell_dk_virulent_plague);

    bool Validate(SpellInfo const* info) override
    {
        return info->GetEffect(EFFECT_1) && ValidateSpellInfo({ SPELL_VIRULENT_ERUPTION });
    }

    void Tick(AuraEffect const* effect)
    {
        if (Unit* caster = GetCaster())
            if (roll_chance_i(GetSpellInfo()->GetEffect(EFFECT_1)->CalcValue(caster)))
                caster->CastSpell(GetTarget(), SPELL_VIRULENT_ERUPTION, true, nullptr, effect);
    }

    void Death(AuraEffect const* effect, AuraEffectHandleModes)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            if (Unit* caster = GetCaster())
                caster->CastSpell(GetTarget(), SPELL_VIRULENT_ERUPTION, true, nullptr, effect);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_virulent_plague::Tick, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_virulent_plague::Death, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 191685 - Virulent Eruption has zero base points. Divide after the core
// adds attack power, since dividing just the base points has no effect.
class spell_dk_virulent_eruption : public SpellScript
{
    PrepareSpellScript(spell_dk_virulent_eruption);

    void Count(std::list<WorldObject*>& targets)
    {
        _targets = targets.size();
    }

    void Split()
    {
        if (_targets > 1)
            SetHitDamage(GetHitDamage() / _targets);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_virulent_eruption::Count, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnHit += SpellHitFn(spell_dk_virulent_eruption::Split);
    }

    int32 _targets = 0;
};

// 207317 - Epidemic
class spell_dk_epidemic : public SpellScript
{
    PrepareSpellScript(spell_dk_epidemic);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_VIRULENT_PLAGUE, SPELL_EPIDEMIC_DAMAGE, SPELL_EPIDEMIC_SPLASH });
    }

    void Flare(SpellEffIndex)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (target->HasAura(SPELL_VIRULENT_PLAGUE, caster->GetGUID()))
        {
            caster->CastSpell(target, SPELL_EPIDEMIC_SPLASH, true);
            caster->CastSpell(target, SPELL_EPIDEMIC_DAMAGE, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_epidemic::Flare, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 215969 - Epidemic, 207267 - Bursting Sores
class spell_dk_unholy_splash : public SpellScript
{
    PrepareSpellScript(spell_dk_unholy_splash);

    void Filter(std::list<WorldObject*>& targets)
    {
        ObjectGuid primary = GetSpell()->m_targets.GetOrigUnitTargetGUID();
        targets.remove_if([primary](WorldObject const* target) { return target->GetGUID() == primary; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_unholy_splash::Filter, EFFECT_ALL, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 194917 - Keep progress on the talent, across targets and casts.
class spell_dk_pestilent_pustules : public AuraScript
{
    PrepareAuraScript(spell_dk_pestilent_pustules);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_PESTILENT_PUSTULES_RUNE });
    }

    void Register() override { }

    int32 _bursts = 0;

public:
    void CountBurst()
    {
        if (++_bursts >= GetEffect(EFFECT_0)->GetAmount())
        {
            _bursts = 0;
            GetUnitOwner()->CastSpell(GetUnitOwner(), SPELL_PESTILENT_PUSTULES_RUNE, true);
        }
    }
};

void AddWounds(Unit* caster, Unit* target, int32 count)
{
    // Recasting a stackable aura already adds one stack in the core.
    if (Aura* wounds = target->GetAura(SPELL_FESTERING_WOUND, caster->GetGUID()))
        wounds->ModStackAmount(count);
    else
        caster->CastCustomSpell(SPELL_FESTERING_WOUND, SPELLVALUE_AURA_STACK, count, target, true);
}

void BurstWounds(Unit* caster, Unit* target, uint8 count, bool onDeath = false)
{
    if (!onDeath)
    {
        Aura* wounds = target->GetAura(SPELL_FESTERING_WOUND, caster->GetGUID());
        if (!wounds)
            return;

        // Consume first. A killing blow may also burst the remaining stacks.
        count = std::min(count, wounds->GetStackAmount());
        wounds->ModStackAmount(-count);
    }

    for (uint8 i = 0; i < count; ++i)
    {
        if (caster->HasAura(SPELL_BURSTING_SORES))
            caster->CastSpell(target, SPELL_BURSTING_SORES_DAMAGE, true);

        // A live target triggers 197147 from the wound damage. On death
        // there is no damage event to trigger the resource gain.
        if (target->IsAlive())
            caster->CastSpell(target, SPELL_FESTERING_WOUND_DAMAGE, true);
        else
            caster->CastSpell(caster, SPELL_FESTERING_WOUND_POWER, true);

        if (Aura* talent = caster->GetAura(SPELL_PESTILENT_PUSTULES))
            if (auto* progress = talent->GetScript<spell_dk_pestilent_pustules>("spell_dk_pestilent_pustules"))
                progress->CountBurst();

        if (caster->HasAura(SPELL_UNHOLY_FRENZY))
        {
            if (Aura* frenzy = caster->GetAura(SPELL_UNHOLY_FRENZY_SPEED))
                frenzy->SetDuration(std::min(25 * IN_MILLISECONDS, frenzy->GetDuration() + frenzy->GetMaxDuration()));
            else
                caster->CastSpell(caster, SPELL_UNHOLY_FRENZY_SPEED, true);
        }
    }
}

// 194310 - Festering Wound
class spell_dk_festering_wound : public AuraScript
{
    PrepareAuraScript(spell_dk_festering_wound);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_FESTERING_WOUND_DAMAGE, SPELL_FESTERING_WOUND_POWER,
            SPELL_BURSTING_SORES, SPELL_BURSTING_SORES_DAMAGE, SPELL_PESTILENT_PUSTULES,
            SPELL_UNHOLY_FRENZY, SPELL_UNHOLY_FRENZY_SPEED });
    }

    void Death(AuraEffect const*, AuraEffectHandleModes)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            if (Unit* caster = GetCaster())
                BurstWounds(caster, GetTarget(), GetStackAmount(), true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_festering_wound::Death, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 85948 - Festering Strike, 195758 - Blighted Rune Weapon
class spell_dk_festering_strike : public SpellScript
{
    PrepareSpellScript(spell_dk_festering_strike);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_FESTERING_WOUND });
    }

    void Wound(SpellEffIndex)
    {
        AddWounds(GetCaster(), GetHitUnit(), GetSpellInfo()->Id == SPELL_FESTERING_STRIKE ? GetEffectValue() : 2);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_festering_strike::Wound, EFFECT_FIRST_FOUND, SPELL_EFFECT_DUMMY);
    }
};

// 55090, 70890 - Scourge Strike (physical and shadow), 207311 - Clawing Shadows
class spell_dk_scourge_strike : public SpellScript
{
    PrepareSpellScript(spell_dk_scourge_strike);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_DEATH_AND_DECAY, SPELL_FESTERING_WOUND });
    }

    void RestrictCleave(std::list<WorldObject*>& targets)
    {
        if (GetCaster()->HasAura(SPELL_DEATH_AND_DECAY))
            return;

        ObjectGuid primary = GetSpell()->m_targets.GetOrigUnitTargetGUID();
        targets.remove_if([primary](WorldObject const* target) { return target->GetGUID() != primary; });
    }

    void Burst()
    {
        if (GetSpellInfo()->Id != SPELL_SCOURGE_STRIKE_SHADOW && GetHitUnit())
            BurstWounds(GetCaster(), GetHitUnit(), 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_scourge_strike::RestrictCleave, EFFECT_ALL, TARGET_UNIT_DEST_AREA_ENEMY);
        OnHit += SpellHitFn(spell_dk_scourge_strike::Burst);
    }
};

// 207305 - Castigator. Each half of Scourge Strike rolls its own critical.
class spell_dk_castigator : public AuraScript
{
    PrepareAuraScript(spell_dk_castigator);

    void Critical(AuraEffect const* effect, ProcEventInfo& event)
    {
        PreventDefaultAction();
        if (!event.GetSpellInfo() || !event.GetActionTarget())
            return;

        switch (event.GetSpellInfo()->Id)
        {
            case SPELL_FESTERING_STRIKE:
                AddWounds(GetTarget(), event.GetActionTarget(), effect->GetAmount());
                break;
            case SPELL_SCOURGE_STRIKE:
            case SPELL_SCOURGE_STRIKE_SHADOW:
                BurstWounds(GetTarget(), event.GetActionTarget(), GetEffect(EFFECT_1)->GetAmount());
                break;
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_castigator::Critical, EFFECT_0, SPELL_AURA_DUMMY);
    }
};
enum UnholyPetSpells : uint32
{
    SPELL_DARK_TRANSFORMATION      = 63560,
    SPELL_HOOK_IMPACT             = 212472,
    SPELL_FLESH_HOOK_IMPACT       = 212528,
    SPELL_FLESH_HOOK_ROOT         = 212540,
    SPELL_DEATH_GRIP_JUMP         = 49575,
    SPELL_PILLAR_OF_FROST         = 51271,
    SPELL_ALL_WILL_SERVE          = 194916,
    SPELL_RAISE_SKULKER           = 196910,
    SPELL_SKULKER_SHOT            = 212423,
    NPC_RISEN_SKULKER             = 99541
};

struct PetCommand
{
    uint32 Button;
    uint32 Normal;
    uint32 Transformed;
};

constexpr PetCommand UnholyCommands[] =
{
    {  47468,  91776,  91778 }, // Claw
    {  47481,  91800,  91797 }, // Gnaw
    {  47482,  91809,  91802 }, // Leap
    {  47484,  91838,  91837 }, // Huddle
    { 212333, 212335, 212338 }, // Cleaver
    { 212336, 212332, 212337 }, // Smash
    { 212468, 212469, 212470 }, // Hook
    { 212384, 212385, 212383 }  // Protective Bile
};

// The button pays the cost and starts the cooldown. The triggered spell
// supplies the hit, movement, stun or defensive aura.
class spell_dk_pet_command : public SpellScript
{
    PrepareSpellScript(spell_dk_pet_command);

    bool Validate(SpellInfo const* info) override
    {
        for (PetCommand const& command : UnholyCommands)
            if (info->Id == command.Button)
                return ValidateSpellInfo({ command.Normal, command.Transformed, SPELL_DARK_TRANSFORMATION });

        return false;
    }

    void Command(SpellEffIndex)
    {
        Unit* pet = GetCaster();
        for (PetCommand const& command : UnholyCommands)
            if (GetSpellInfo()->Id == command.Button)
            {
                pet->CastSpell(GetHitUnit(), pet->HasAura(SPELL_DARK_TRANSFORMATION) ? command.Transformed : command.Normal, true);
                return;
            }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_pet_command::Command, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 212472, 212528 - Hook and Flesh Hook missile impacts
class spell_dk_abomination_hook : public SpellScript
{
    PrepareSpellScript(spell_dk_abomination_hook);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_DEATH_GRIP_JUMP, SPELL_FLESH_HOOK_ROOT, SPELL_PILLAR_OF_FROST });
    }

    void Pull(SpellEffIndex)
    {
        Unit* pet = GetCaster();
        Unit* target = GetHitUnit();
        Creature* creature = target->ToCreature();
        if (target->IsInFlight() || target->GetVehicle() || target->HasUnitState(UNIT_STATE_ROOT) ||
            target->HasAura(SPELL_PILLAR_OF_FROST) || (creature && (creature->isWorldBoss() || creature->IsDungeonBoss())) ||
            target->IsImmunedToSpellEffect(sSpellMgr->AssertSpellInfo(SPELL_DEATH_GRIP_JUMP), EFFECT_0, pet))
        {
            pet->CastSpell(target, SPELL_DEATH_GRIP_JUMP, true);
            return;
        }

        target->CastSpell(pet, SPELL_DEATH_GRIP_JUMP, true);
        if (GetSpellInfo()->Id == SPELL_FLESH_HOOK_IMPACT)
            pet->CastSpell(target, SPELL_FLESH_HOOK_ROOT, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_abomination_hook::Pull, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 194916 - A player can change talents with a living ghoul in the world.
// Pet::CastPetAuras handles subsequently summoned or restored pets.
class spell_dk_all_will_serve : public AuraScript
{
    PrepareAuraScript(spell_dk_all_will_serve);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_RAISE_SKULKER });
    }

    void Learn(AuraEffect const*, AuraEffectHandleModes)
    {
        Unit* owner = GetTarget();
        if (Guardian* pet = owner->GetGuardianPet())
            if (pet->IsAlive() && (pet->IsPetGhoul() || pet->IsPetAbomination()))
                owner->CastSpell(owner, SPELL_RAISE_SKULKER, true);
    }

    void Unlearn(AuraEffect const*, AuraEffectHandleModes)
    {
        GetTarget()->RemoveAllMinionsByEntry(NPC_RISEN_SKULKER);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dk_all_will_serve::Learn, EFFECT_0, SPELL_AURA_ADD_FLAT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_all_will_serve::Unlearn, EFFECT_0, SPELL_AURA_ADD_FLAT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 99541 - Risen Skulker follows its owner and assists the permanent pet.
// It does not take over the pet action bar or acquire unrelated enemies.
struct npc_dk_risen_skulker : CreatureAI
{
    explicit npc_dk_risen_skulker(Creature* creature) : CreatureAI(creature) { }

    uint32 _shotTimer = 0;

    void IsSummonedBy(Unit* owner) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, -PET_FOLLOW_ANGLE);
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* owner = me->GetOwner();
        Guardian* pet = owner ? owner->GetGuardianPet() : nullptr;
        if (!pet || !pet->IsAlive() || !(pet->IsPetGhoul() || pet->IsPetAbomination()) ||
            !owner->IsAlive() || !owner->HasAura(SPELL_ALL_WILL_SERVE))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (_shotTimer > diff)
        {
            _shotTimer -= diff;
            return;
        }

        _shotTimer = 0;
        Unit* target = pet->GetVictim();
        if (!target)
            target = owner->GetVictim();

        if (!target || !me->IsValidAttackTarget(target) || !me->IsWithinLOSInMap(target) ||
            !me->IsWithinDistInMap(target, sSpellMgr->AssertSpellInfo(SPELL_SKULKER_SHOT)->GetMaxRange()))
            return;

        // Guardians normally only calculate a melee weapon. Skulker Shot
        // uses the ranged weapon and inherits attack power from the knight.
        _shotTimer = me->GetCreatureTemplate()->RangeAttackTime;
        float damage = owner->GetTotalAttackPowerValue(BASE_ATTACK) * 2.3f / 3.5f * _shotTimer / IN_MILLISECONDS;
        me->SetFloatValue(UNIT_FIELD_MINRANGEDDAMAGE, damage);
        me->SetFloatValue(UNIT_FIELD_MAXRANGEDDAMAGE, damage);
        me->SetFacingToObject(target);
        me->CastSpell(target, SPELL_SKULKER_SHOT, false);
    }
};

// 212423 - Skulker Shot
class spell_dk_skulker_shot : public SpellScript
{
    PrepareSpellScript(spell_dk_skulker_shot);

    void Splash()
    {
        if (GetHitUnit() && GetHitUnit()->GetGUID() != GetSpell()->m_targets.GetOrigUnitTargetGUID())
            SetHitDamage(GetHitDamage() / 2);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_dk_skulker_shot::Splash);
    }
};
}

void AddSC_deathknight_unholy_spell_scripts()
{
    RegisterSpellScript(spell_dk_outbreak);
    RegisterAuraScript(spell_dk_outbreak_miasma);
    RegisterSpellScript(spell_dk_outbreak_spread);
    RegisterAuraScript(spell_dk_virulent_plague);
    RegisterSpellScript(spell_dk_virulent_eruption);
    RegisterSpellScript(spell_dk_epidemic);
    RegisterSpellScript(spell_dk_unholy_splash);
    RegisterAuraScript(spell_dk_pestilent_pustules);
    RegisterAuraScript(spell_dk_festering_wound);
    RegisterSpellScript(spell_dk_festering_strike);
    RegisterSpellScript(spell_dk_scourge_strike);
    RegisterAuraScript(spell_dk_castigator);
    RegisterSpellScript(spell_dk_pet_command);
    RegisterSpellScript(spell_dk_abomination_hook);
    RegisterAuraScript(spell_dk_all_will_serve);
    RegisterCreatureAI(npc_dk_risen_skulker);
    RegisterSpellScript(spell_dk_skulker_shot);
}
