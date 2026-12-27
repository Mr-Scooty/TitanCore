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

/*
 * Scripts for spells with SPELLFAMILY_MONK and SPELLFAMILY_GENERIC spells used by monk players.
 * Scriptnames of files in this file should be prefixed with "spell_monk_".
 */

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "GridNotifiersImpl.h"
#include "MapManager.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "Unit.h"
#include <cmath>

enum MonkSpells
{
    SPELL_MONK_BLACKOUT_KICK                            = 100784,
    SPELL_MONK_BLACKOUT_KICK_EXTRA                      = 228649,
    SPELL_MONK_BREWMASTER                               = 137023,
    SPELL_MONK_CHI_BURST_DAMAGE                         = 148135,
    SPELL_MONK_CHI_BURST_HEAL                           = 130654,
    SPELL_MONK_CHI_WAVE_DAMAGE                          = 132467,
    SPELL_MONK_CHI_WAVE_HEAL                            = 132463,
    SPELL_MONK_CHI_WAVE_HEAL_MISSILE                    = 132464,
    SPELL_MONK_CHI_WAVE_SELECTOR                        = 132466,
    SPELL_MONK_COMBAT_CONDITIONING                      = 128595,
    SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHANNEL         = 117952,
    SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK       = 117962,
    SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD    = 117953,
    SPELL_MONK_DISABLE_ROOT                             = 116706,
    SPELL_MONK_FISTS_OF_FURY_DAMAGE                     = 117418,
    SPELL_MONK_IRONSKIN_BREW                            = 115308,
    SPELL_MONK_IRONSKIN_BREW_BUFF                       = 215479,
    SPELL_MONK_MORTAL_WOUNDS                            = 115804,
    SPELL_MONK_PROVOKE_AOE                              = 118635,
    SPELL_MONK_PROVOKE_SINGLE_TARGET                    = 116189,
    SPELL_MONK_RENEWING_MIST_HOT                        = 119611,
    SPELL_MONK_RISING_SUN_KICK                          = 107428,
    SPELL_MONK_ROLL_BACKWARD                            = 109131,
    SPELL_MONK_ROLL_FORWARD                             = 107427,
    SPELL_MONK_SOOTHING_MIST                            = 115175,
    SPELL_MONK_SOOTHING_MIST_PASSIVE                    = 193884,
    SPELL_MONK_STAGGER_DAMAGE                           = 124255,
    SPELL_MONK_STAGGER_HEAVY                            = 124273,
    SPELL_MONK_STAGGER_LIGHT                            = 124275,
    SPELL_MONK_STAGGER_MODERATE                         = 124274,
    SPELL_MONK_TEACHINGS                                = 116645,
    SPELL_MONK_TEACHINGS_STACK                          = 202090,
    SPELL_MONK_TIGER_PALM                               = 100780,
    SPELL_MONK_ZEN_PULSE_HEAL                           = 198487,
    SPELL_MONK_ZEN_RETURN                               = 126895,
    SPELL_MONK_ZEN_RETURN_AURA                          = 126896,
    SPELL_MONK_ZEN_STORAGE                              = 126893
};

// 117959 - Crackling Jade Lightning
class spell_monk_crackling_jade_lightning_knockback_proc_aura : public AuraScript
{
    PrepareAuraScript(spell_monk_crackling_jade_lightning_knockback_proc_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK,
            SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD
        });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (GetTarget()->HasAura(SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD))
            return false;

        if (eventInfo.GetActor()->HasAura(SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHANNEL, GetTarget()->GetGUID()))
            return false;

        Spell* currentChanneledSpell = GetTarget()->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!currentChanneledSpell || currentChanneledSpell->GetSpellInfo()->Id != SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHANNEL)
            return false;

        return true;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        GetTarget()->CastSpell(eventInfo.GetActor(), SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK, TRIGGERED_FULL_MASK);
        GetTarget()->CastSpell(GetTarget(), SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_crackling_jade_lightning_knockback_proc_aura::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_crackling_jade_lightning_knockback_proc_aura::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 115546 - Provoke
class spell_monk_provoke : public SpellScript
{
    PrepareSpellScript(spell_monk_provoke);

    static uint32 const BlackOxStatueEntry = 61146;

    bool Validate(SpellInfo const* spellInfo) override
    {
        if (!(spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK)) // ensure GetExplTargetUnit() will return something meaningful during CheckCast
            return false;
        return ValidateSpellInfo(
        {
            SPELL_MONK_PROVOKE_SINGLE_TARGET,
            SPELL_MONK_PROVOKE_AOE
        });
    }

    SpellCastResult CheckExplicitTarget()
    {
        if (!GetExplTargetUnit())
            return SPELL_FAILED_BAD_TARGETS;

        if (GetExplTargetUnit()->GetEntry() != BlackOxStatueEntry)
        {
            SpellInfo const* singleTarget = sSpellMgr->AssertSpellInfo(SPELL_MONK_PROVOKE_SINGLE_TARGET);
            SpellCastResult singleTargetExplicitResult = singleTarget->CheckExplicitTarget(GetCaster(), GetExplTargetUnit());
            if (singleTargetExplicitResult != SPELL_CAST_OK)
                return singleTargetExplicitResult;
        }
        else if (GetExplTargetUnit()->GetOwnerGUID() != GetCaster()->GetGUID())
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (GetHitUnit()->GetEntry() != BlackOxStatueEntry)
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_PROVOKE_SINGLE_TARGET, true);
        else
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_PROVOKE_AOE, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_monk_provoke::CheckExplicitTarget);
        OnEffectHitTarget += SpellEffectFn(spell_monk_provoke::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 109132 - Roll. The client supplies direction and handles movement for aura 373.
class spell_monk_roll : public SpellScript
{
    PrepareSpellScript(spell_monk_roll);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ROLL_FORWARD, SPELL_MONK_ROLL_BACKWARD });
    }

    SpellCastResult CheckRoot()
    {
        return GetCaster()->HasUnitState(UNIT_STATE_ROOT) ? SPELL_FAILED_ROOTED : SPELL_CAST_OK;
    }

    void HandleRoll(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, caster->HasUnitMovementFlag(MOVEMENTFLAG_BACKWARD) ?
            SPELL_MONK_ROLL_BACKWARD : SPELL_MONK_ROLL_FORWARD, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_monk_roll::CheckRoot);
        OnEffectHitTarget += SpellEffectFn(spell_monk_roll::HandleRoll, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 126892 - Zen Pilgrimage. Keep the origin in the client's storage aura.
// Both base and current effect amounts are persisted, including across logout.
class spell_monk_zen_pilgrimage : public SpellScript
{
    PrepareSpellScript(spell_monk_zen_pilgrimage);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ZEN_STORAGE, SPELL_MONK_ZEN_RETURN_AURA });
    }

    SpellCastResult CheckLocation()
    {
        if (GetCaster()->GetTransport() || GetCaster()->GetVehicle())
            return SPELL_FAILED_NOT_ON_TRANSPORT;
        return SPELL_CAST_OK;
    }

    void SavePosition(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->RemoveAurasDueToSpell(SPELL_MONK_ZEN_STORAGE);
        int32 map = caster->GetMapId();
        int32 facing = int32(std::round(caster->GetOrientation() * 1000));
        caster->CastCustomSpell(caster, SPELL_MONK_ZEN_STORAGE, &map, &facing, nullptr, true);
        if (Aura* storage = caster->GetAura(SPELL_MONK_ZEN_STORAGE))
        {
            storage->GetEffect(EFFECT_0)->SetAmount(int32(std::round(caster->GetPositionX() * 100)));
            storage->GetEffect(EFFECT_1)->SetAmount(int32(std::round(caster->GetPositionY() * 100)));
            storage->GetEffect(EFFECT_2)->SetAmount(int32(std::round(caster->GetPositionZ() * 100)));
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_monk_zen_pilgrimage::CheckLocation);
        OnEffectHitTarget += SpellEffectFn(spell_monk_zen_pilgrimage::SavePosition, EFFECT_0, SPELL_EFFECT_TELEPORT_UNITS);
    }
};

// 126896 - Only active in the Peak of Serenity while an origin is stored.
class spell_monk_zen_pilgrimage_aura : public AuraScript
{
    PrepareAuraScript(spell_monk_zen_pilgrimage_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ZEN_RETURN, SPELL_MONK_ZEN_STORAGE });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
            player->AddTemporarySpell(SPELL_MONK_ZEN_RETURN);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            player->RemoveTemporarySpell(SPELL_MONK_ZEN_RETURN);
            player->RemoveAurasDueToSpell(SPELL_MONK_ZEN_STORAGE);
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_monk_zen_pilgrimage_aura::OnApply, EFFECT_0, SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_zen_pilgrimage_aura::OnRemove, EFFECT_0, SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS, AURA_EFFECT_HANDLE_REAL);
    }
};

// 126895 - Zen Pilgrimage: Return
class spell_monk_zen_pilgrimage_return : public SpellScript
{
    PrepareSpellScript(spell_monk_zen_pilgrimage_return);

    SpellCastResult CheckOrigin()
    {
        Unit* caster = GetCaster();
        Aura const* storage = caster->GetAura(SPELL_MONK_ZEN_STORAGE, caster->GetGUID());
        if (!storage || !caster->HasAura(SPELL_MONK_ZEN_RETURN_AURA) ||
            !storage->HasEffect(EFFECT_0) || !storage->HasEffect(EFFECT_1) || !storage->HasEffect(EFFECT_2))
            return SPELL_FAILED_NOT_HERE;

        _origin = WorldLocation(storage->GetEffect(EFFECT_0)->GetBaseAmount(),
            storage->GetEffect(EFFECT_0)->GetAmount() / 100.0f, storage->GetEffect(EFFECT_1)->GetAmount() / 100.0f,
            storage->GetEffect(EFFECT_2)->GetAmount() / 100.0f, storage->GetEffect(EFFECT_1)->GetBaseAmount() / 1000.0f);
        return MapManager::IsValidMapCoord(_origin) ? SPELL_CAST_OK : SPELL_FAILED_NOT_HERE;
    }

    void HandleReturn(SpellEffIndex /*effIndex*/)
    {
        if (Player* player = GetCaster()->ToPlayer())
            if (player->TeleportTo(_origin, TELE_TO_SPELL))
                player->RemoveAurasDueToSpell(SPELL_MONK_ZEN_RETURN_AURA);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_monk_zen_pilgrimage_return::CheckOrigin);
        OnEffectHitTarget += SpellEffectFn(spell_monk_zen_pilgrimage_return::HandleReturn, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }

    WorldLocation _origin;
};

// 116095 - Disable
class spell_monk_disable : public SpellScript
{
    PrepareSpellScript(spell_monk_disable);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_DISABLE_ROOT });
    }

    void CheckSnare(SpellMissInfo /*missInfo*/)
    {
        _snared = GetHitUnit()->HasAuraType(SPELL_AURA_MOD_DECREASE_SPEED);
    }

    void HandleSnare()
    {
        if (_snared)
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_DISABLE_ROOT, true);
    }

    void Register() override
    {
        BeforeHit += BeforeSpellHitFn(spell_monk_disable::CheckSnare);
        AfterHit += SpellHitFn(spell_monk_disable::HandleSnare);
    }

    bool _snared = false;
};

// 116095 - Only the monk who applied Disable can refresh it with melee attacks.
class spell_monk_disable_aura : public AuraScript
{
    PrepareAuraScript(spell_monk_disable_aura);

    void RefreshOnHit(ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        if (eventInfo.GetActor()->GetGUID() == GetCasterGUID())
            GetAura()->RefreshDuration();
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_monk_disable_aura::RefreshOnHit);
    }
};

// 185099 - Rising Sun Kick (damage)
class spell_monk_rising_sun_kick : public SpellScript
{
    PrepareSpellScript(spell_monk_rising_sun_kick);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_COMBAT_CONDITIONING, SPELL_MONK_MORTAL_WOUNDS });
    }

    void HandleHit()
    {
        if (GetCaster()->HasAura(SPELL_MONK_COMBAT_CONDITIONING))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_MORTAL_WOUNDS, true);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_rising_sun_kick::HandleHit);
    }
};

// 113656 - Fists of Fury
class spell_monk_fists_of_fury : public AuraScript
{
    PrepareAuraScript(spell_monk_fists_of_fury);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_FISTS_OF_FURY_DAMAGE });
    }

    void CalculatePeriod(AuraEffect const* /*aurEff*/, bool& /*isPeriodic*/, int32& period)
    {
        // The 166 ms period in the DB2 is the visual cadence. The five damage
        // pulses start on application and follow the hasted channel duration.
        period = GetSpellInfo()->GetDuration() / 4;
    }

    void HandleTick(AuraEffect const* aurEff)
    {
        if (aurEff->GetTickNumber() <= 5)
            GetTarget()->CastSpell(nullptr, SPELL_MONK_FISTS_OF_FURY_DAMAGE, true, nullptr, aurEff);
    }

    void Register() override
    {
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_monk_fists_of_fury::CalculatePeriod, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_fists_of_fury::HandleTick, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 100780 - Tiger Palm, 121253 - Keg Smash
class spell_monk_brew_cooldown : public SpellScript
{
    PrepareSpellScript(spell_monk_brew_cooldown);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_BREWMASTER, SPELL_MONK_IRONSKIN_BREW });
    }

    void ReduceCooldown(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_MONK_BREWMASTER))
        {
            uint32 category = sSpellMgr->AssertSpellInfo(SPELL_MONK_IRONSKIN_BREW)->ChargeCategoryId;
            caster->GetSpellHistory()->ReduceChargeCooldown(category, Seconds(GetEffectValue()));
        }
    }

    void Register() override
    {
        // Keg Smash applies this effect to the caster once, regardless of how many enemies it hits.
        OnEffectHitTarget += SpellEffectFn(spell_monk_brew_cooldown::ReduceCooldown,
            m_scriptSpellId == SPELL_MONK_TIGER_PALM ? EFFECT_2 : EFFECT_3, SPELL_EFFECT_DUMMY);
    }
};

// 115308 - Ironskin Brew
class spell_monk_ironskin_brew : public SpellScript
{
    PrepareSpellScript(spell_monk_ironskin_brew);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_IRONSKIN_BREW_BUFF });
    }

    void HandleBrew(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (Aura* brew = caster->GetAura(SPELL_MONK_IRONSKIN_BREW_BUFF))
        {
            int32 duration = brew->GetMaxDuration();
            int32 limit = duration * brew->GetEffect(EFFECT_1)->GetAmount();
            brew->SetDuration(std::min(brew->GetDuration() + duration, limit));
        }
        else
            caster->CastSpell(caster, SPELL_MONK_IRONSKIN_BREW_BUFF, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_ironskin_brew::HandleBrew, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

namespace
{
    // Round cumulative damage instead of each individual tick. For example,
    // a ten-point pool spread over twenty ticks deals one every other tick.
    int32 StaggerTick(int32 total, int32 remaining, int32 ticksLeft, int32 ticks)
    {
        int32 after = int32((int64(total) * (ticksLeft - 1) + ticks / 2) / ticks);
        return std::max(0, remaining - after);
    }

    // The client displays one of three debuffs, with the next tick and total
    // remaining in effects 0 and 1. The hidden damage aura owns the pool.
    void UpdateStaggerDisplay(Unit* monk, int32 remaining, int32 tick, int32 duration)
    {
        uint32 severity = 0;
        if (remaining > 0)
        {
            uint64 scaled = uint64(remaining) * 3;
            severity = scaled >= uint64(monk->GetMaxHealth()) * 2 ? SPELL_MONK_STAGGER_HEAVY :
                scaled >= monk->GetMaxHealth() ? SPELL_MONK_STAGGER_MODERATE : SPELL_MONK_STAGGER_LIGHT;
        }

        for (uint32 id : { SPELL_MONK_STAGGER_LIGHT, SPELL_MONK_STAGGER_MODERATE, SPELL_MONK_STAGGER_HEAVY })
            if (id != severity)
                monk->RemoveAurasDueToSpell(id);

        if (!severity)
            return;

        Aura* display = monk->GetAura(severity);
        if (!display)
            display = monk->AddAura(severity, monk);

        if (display)
        {
            display->GetEffect(EFFECT_0)->ChangeAmount(tick);
            display->GetEffect(EFFECT_1)->ChangeAmount(remaining);
            display->SetDuration(duration);
        }
    }
}

// 115069 - Stagger
class spell_monk_stagger : public AuraScript
{
    PrepareAuraScript(spell_monk_stagger);

    bool Validate(SpellInfo const* spellInfo) override
    {
        return spellInfo->GetEffect(EFFECT_8) && ValidateSpellInfo({ SPELL_MONK_IRONSKIN_BREW_BUFF,
            SPELL_MONK_STAGGER_DAMAGE, SPELL_MONK_STAGGER_LIGHT, SPELL_MONK_STAGGER_MODERATE, SPELL_MONK_STAGGER_HEAVY });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        // These absorbs are permanent, not two shields worth ten hit points.
        amount = -1;
    }

    void Absorb(AuraEffect* aurEff, DamageInfo& damage, uint32& absorbAmount)
    {
        if (damage.GetSpellInfo() && damage.GetSpellInfo()->Id == SPELL_MONK_STAGGER_DAMAGE)
            return;

        // A mixed physical/magic school can match both absorb masks.
        if (aurEff->GetEffIndex() == EFFECT_3 && (damage.GetSchoolMask() & SPELL_SCHOOL_MASK_NORMAL))
            return;

        Unit* monk = GetTarget();
        int32 percent = GetSpellInfo()->GetEffect(EFFECT_8)->CalcValue(monk);
        if (AuraEffect const* brew = monk->GetAuraEffect(SPELL_MONK_IRONSKIN_BREW_BUFF, EFFECT_0))
            percent += brew->GetAmount();

        if (aurEff->GetEffIndex() == EFFECT_3)
            percent = CalculatePct(percent, GetEffect(EFFECT_0)->GetAmount());

        uint32 deferred = CalculatePct(damage.GetDamage(), std::min(percent, 100));
        if (!deferred)
            return;

        Aura* pool = monk->GetAura(SPELL_MONK_STAGGER_DAMAGE);
        if (!pool)
            pool = monk->AddAura(SPELL_MONK_STAGGER_DAMAGE, monk);
        if (!pool)
            return;

        AuraEffect* remaining = pool->GetEffect(EFFECT_1);
        AuraEffect* periodic = pool->GetEffect(EFFECT_0);
        absorbAmount = std::min<uint32>(deferred, INT32_MAX - remaining->GetAmount());
        int32 total = remaining->GetAmount() + absorbAmount;
        remaining->SetAmount(total);

        // Spread all outstanding damage over the new ten seconds, preserving
        // the pending half-second tick even if the monk is hit continuously.
        int32 duration = sSpellMgr->AssertSpellInfo(SPELL_MONK_STAGGER_LIGHT)->GetDuration();
        pool->SetMaxDuration(duration);
        pool->SetDuration(duration);
        periodic->ResetPeriodic();
        periodic->SetAmount(total);
        int32 ticks = std::max(1, periodic->GetTotalTicks());
        UpdateStaggerDisplay(monk, total, StaggerTick(total, total, ticks, ticks), duration);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_MONK_STAGGER_DAMAGE);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_stagger::CalculateAmount, EFFECT_ALL, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_stagger::Absorb, EFFECT_2);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_stagger::Absorb, EFFECT_3);
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_stagger::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 124255 - Stagger (delayed damage)
class spell_monk_stagger_damage : public AuraScript
{
    PrepareAuraScript(spell_monk_stagger_damage);

    void HandleTick(AuraEffect const* periodic)
    {
        AuraEffect* pool = GetEffect(EFFECT_1);
        int32 remaining = pool->GetAmount();
        if (remaining <= 0)
        {
            PreventDefaultAction();
            Remove();
            return;
        }

        int32 ticks = std::max(1, periodic->GetTotalTicks());
        int32 ticksLeft = std::max(1, ticks - int32(periodic->GetTickNumber()) + 1);
        int32 amount = StaggerTick(periodic->GetAmount(), remaining, ticksLeft, ticks);
        GetEffect(EFFECT_0)->SetDamage(amount);
        GetEffect(EFFECT_0)->SetCritChance(0.0f);
        remaining -= amount;
        pool->SetAmount(remaining);
        if (!remaining)
            SetDuration(0);
        else
            UpdateStaggerDisplay(GetTarget(), remaining, StaggerTick(periodic->GetAmount(), remaining, ticksLeft - 1, ticks), GetDuration());
        if (!amount)
            PreventDefaultAction();
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        UpdateStaggerDisplay(GetTarget(), 0, 0, 0);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_stagger_damage::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_stagger_damage::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

namespace
{
    // The monk's event queue owns this event. A target can leave the map or
    // die between successive kicks, so look it up again before each cast.
    class MonkFollowupCast : public BasicEvent
    {
    public:
        MonkFollowupCast(Unit* caster, Unit* target, uint32 spell) :
            _caster(caster), _target(target->GetGUID()), _spell(spell) { }

        bool Execute(uint64 /*time*/, uint32 /*diff*/) override
        {
            if (!_caster->IsInWorld() || !_caster->IsAlive())
                return true;

            Unit* target = ObjectAccessor::GetUnit(*_caster, _target);
            if (!target || !target->IsAlive() || !_caster->IsWithinLOSInMap(target))
                return true;

            if (_spell == SPELL_MONK_SOOTHING_MIST)
            {
                if (!_caster->HasAura(SPELL_MONK_SOOTHING_MIST_PASSIVE) || !_caster->IsValidAssistTarget(target) ||
                    _caster->IsNonMeleeSpellCast(false) || _caster->isMoving())
                    return true;
            }
            else if (!_caster->IsValidAttackTarget(target) || !_caster->IsWithinMeleeRange(target))
                return true;

            _caster->CastSpell(target, _spell, true);
            return true;
        }

    private:
        Unit* _caster;
        ObjectGuid _target;
        uint32 _spell;
    };
}

// 193884 - Soothing Mist follows a successful single-target heal.
class spell_monk_soothing_mist : public SpellScript
{
    PrepareSpellScript(spell_monk_soothing_mist);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SOOTHING_MIST_PASSIVE, SPELL_MONK_SOOTHING_MIST });
    }

    void StartChannel()
    {
        Unit* caster = GetCaster();
        if (GetHitUnit() == GetExplTargetUnit() && caster->HasAura(SPELL_MONK_SOOTHING_MIST_PASSIVE))
        {
            // Starting a new channel inside the original cast would interrupt it.
            caster->m_Events.AddEvent(new MonkFollowupCast(caster, GetHitUnit(), SPELL_MONK_SOOTHING_MIST),
                caster->m_Events.CalculateTime(1));
        }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_soothing_mist::StartChannel);
    }
};

// 116645 - Teachings of the Monastery
class spell_monk_teachings_of_the_monastery : public SpellScript
{
    PrepareSpellScript(spell_monk_teachings_of_the_monastery);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_TEACHINGS, SPELL_MONK_TEACHINGS_STACK, SPELL_MONK_BLACKOUT_KICK_EXTRA,
            SPELL_MONK_RISING_SUN_KICK });
    }

    void HandleHit()
    {
        Unit* caster = GetCaster();
        AuraEffect const* teachings = caster->GetAuraEffect(SPELL_MONK_TEACHINGS, EFFECT_0);
        if (!teachings)
            return;

        if (GetSpellInfo()->Id == SPELL_MONK_TIGER_PALM)
        {
            caster->CastSpell(caster, SPELL_MONK_TEACHINGS_STACK, true);
            return;
        }

        if (GetSpellInfo()->Id == SPELL_MONK_BLACKOUT_KICK)
        {
            if (Aura* stacks = caster->GetAura(SPELL_MONK_TEACHINGS_STACK))
            {
                for (uint32 i = 1; i <= stacks->GetStackAmount(); ++i)
                    caster->m_Events.AddEvent(new MonkFollowupCast(caster, GetHitUnit(), SPELL_MONK_BLACKOUT_KICK_EXTRA),
                        caster->m_Events.CalculateTime(i * 100));
                stacks->Remove();
            }
        }

        // The initial kick and each additional hit roll separately.
        if (roll_chance_i(teachings->GetAmount()))
            caster->GetSpellHistory()->ResetCharges(sSpellMgr->AssertSpellInfo(SPELL_MONK_RISING_SUN_KICK)->ChargeCategoryId);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_teachings_of_the_monastery::HandleHit);
    }
};

namespace
{
    bool TransferRenewingMist(Unit* caster, Unit* from, Aura* mist)
    {
        if (mist->GetDuration() <= 0)
            return false;

        float const range = 20.0f;
        std::list<Unit*> allies;
        Trinity::AnyFriendlyUnitInObjectRangeCheck check(from, caster, range);
        Trinity::UnitListSearcher<Trinity::AnyFriendlyUnitInObjectRangeCheck> searcher(from, allies, check);
        Cell::VisitAllObjects(from, searcher, range);

        Unit* next = nullptr;
        for (Unit* ally : allies)
        {
            if (ally == from || ally->IsFullHealth() || ally->HasAura(SPELL_MONK_RENEWING_MIST_HOT, caster->GetGUID()) ||
                !caster->IsValidAssistTarget(ally) || !from->IsWithinLOSInMap(ally))
                continue;

            if (!next || ally->GetHealthPct() < next->GetHealthPct())
                next = ally;
        }

        if (!next)
            return false;

        caster->CastSpell(next, SPELL_MONK_RENEWING_MIST_HOT, true);
        if (Aura* transferred = next->GetAura(SPELL_MONK_RENEWING_MIST_HOT, caster->GetGUID()))
        {
            transferred->SetDuration(mist->GetDuration());
            transferred->GetEffect(EFFECT_0)->SetPeriodicTimer(mist->GetEffect(EFFECT_0)->GetPeriodicTimer());
            mist->Remove();
            return true;
        }

        return false;
    }
}

// 115151 - Renewing Mist
class spell_monk_renewing_mist : public SpellScript
{
    PrepareSpellScript(spell_monk_renewing_mist);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_RENEWING_MIST_HOT });
    }

    void HandleMist(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (Aura* mist = target->GetAura(SPELL_MONK_RENEWING_MIST_HOT, caster->GetGUID()))
            TransferRenewingMist(caster, target, mist);

        caster->CastSpell(target, SPELL_MONK_RENEWING_MIST_HOT, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_renewing_mist::HandleMist, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 119611 - Renewing Mist. Check effective healing after absorbs and crits.
class spell_monk_renewing_mist_hot : public AuraScript
{
    PrepareAuraScript(spell_monk_renewing_mist_hot);

    bool CheckOverheal(ProcEventInfo& eventInfo)
    {
        HealInfo const* heal = eventInfo.GetHealInfo();
        return heal && heal->GetSpellInfo() == GetSpellInfo() && heal->GetHealer()->GetGUID() == GetCasterGUID() &&
            heal->GetHeal() > heal->GetEffectiveHeal();
    }

    void HandleOverheal(ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        TransferRenewingMist(eventInfo.GetActor(), GetTarget(), GetAura());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_renewing_mist_hot::CheckOverheal);
        OnProc += AuraProcFn(spell_monk_renewing_mist_hot::HandleOverheal);
    }
};

// 124081 - Zen Pulse
class spell_monk_zen_pulse : public SpellScript
{
    PrepareSpellScript(spell_monk_zen_pulse);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ZEN_PULSE_HEAL });
    }

    void HealAlly()
    {
        Unit* ally = GetExplTargetUnit();
        if (ally && ally->IsAlive() && GetHitDamage() > 0 && GetHitUnit() != ally)
            GetCaster()->CastSpell(ally, SPELL_MONK_ZEN_PULSE_HEAL, true);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_zen_pulse::HealAlly);
    }
};

// 115098 - Chi Wave. Carry the number of remaining bounces on the missile,
// so simultaneous waves and multiple monks never share a counter.
class spell_monk_chi_wave : public SpellScript
{
    PrepareSpellScript(spell_monk_chi_wave);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_CHI_WAVE_HEAL_MISSILE, SPELL_MONK_CHI_WAVE_DAMAGE });
    }

    void Launch(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (caster->IsValidAttackTarget(target))
            caster->CastCustomSpell(SPELL_MONK_CHI_WAVE_DAMAGE, SPELLVALUE_BASE_POINT1, GetEffectValue(), target, true);
        else if (caster->IsValidAssistTarget(target))
            caster->CastCustomSpell(SPELL_MONK_CHI_WAVE_HEAL_MISSILE, SPELLVALUE_BASE_POINT1, GetEffectValue(), target, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_chi_wave::Launch, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 132464, 132467 - Chi Wave missiles
class spell_monk_chi_wave_missile : public SpellScript
{
    PrepareSpellScript(spell_monk_chi_wave_missile);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_CHI_WAVE_HEAL, SPELL_MONK_CHI_WAVE_SELECTOR,
            SPELL_MONK_CHI_WAVE_DAMAGE, SPELL_MONK_CHI_WAVE_HEAL_MISSILE });
    }

    void Bounce()
    {
        Unit* monk = GetOriginalCaster();
        Unit* current = GetHitUnit();
        if (!monk || !monk->IsAlive())
            return;

        bool healed = GetSpellInfo()->Id == SPELL_MONK_CHI_WAVE_HEAL_MISSILE;
        if (healed)
            monk->CastSpell(current, SPELL_MONK_CHI_WAVE_HEAL, true);

        int32 remaining = GetSpellValue()->EffectBasePoints[EFFECT_1];
        if (remaining <= 0)
            return;

        float radius = sSpellMgr->AssertSpellInfo(SPELL_MONK_CHI_WAVE_SELECTOR)->GetEffect(EFFECT_1)->CalcRadius(monk);
        std::list<Unit*> nearby;
        Trinity::AnyUnitInObjectRangeCheck check(current, radius);
        Trinity::UnitListSearcher<Trinity::AnyUnitInObjectRangeCheck> searcher(current, nearby, check);
        Cell::VisitAllObjects(current, searcher, radius);

        Unit* next = nullptr;
        for (Unit* unit : nearby)
        {
            if (unit == current || !unit->IsAlive() || !current->IsWithinLOSInMap(unit))
                continue;

            if (healed)
            {
                if (monk->IsValidAttackTarget(unit) && (!next || current->GetDistance(unit) < current->GetDistance(next)))
                    next = unit;
            }
            else if (monk->IsFriendlyTo(unit) && monk->IsValidAssistTarget(unit) && (!next || unit->GetHealthPct() < next->GetHealthPct()))
                next = unit;
        }

        if (next)
            current->CastCustomSpell(healed ? SPELL_MONK_CHI_WAVE_DAMAGE : SPELL_MONK_CHI_WAVE_HEAL_MISSILE,
                SPELLVALUE_BASE_POINT1, remaining - 1, next, true, nullptr, nullptr, monk->GetGUID());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_chi_wave_missile::Bounce);
    }
};

// 123986 - Chi Burst creates two co-moving spheres, one for each effect.
struct at_monk_chi_burst : AreaTriggerAI
{
    explicit at_monk_chi_burst(AreaTrigger* trigger) : AreaTriggerAI(trigger), _origin(trigger->GetPosition()) { }

    void OnCreate() override
    {
        if (at->GetEntry() == 5300)
            if (Unit* caster = at->GetCaster())
                OnUnitEnter(caster);
    }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !unit->IsAlive() || _hit.count(unit->GetGUID()))
            return;

        // Keep the leading and trailing edges inside the forward path.
        if (unit != caster && (!_origin.HasInArc(float(M_PI), unit) || _origin.GetExactDist2d(unit) > 40.0f))
            return;

        if (at->GetEntry() == 5300)
        {
            if (caster->IsFriendlyTo(unit) && caster->IsValidAssistTarget(unit))
            {
                _hit.insert(unit->GetGUID());
                caster->CastSpell(unit, SPELL_MONK_CHI_BURST_HEAL, true);
            }
        }
        else if (caster->IsValidAttackTarget(unit))
        {
            _hit.insert(unit->GetGUID());
            caster->CastSpell(unit, SPELL_MONK_CHI_BURST_DAMAGE, true);
        }
    }

private:
    Position _origin;
    GuidUnorderedSet _hit;
};

void AddSC_monk_spell_scripts()
{
    RegisterAuraScript(spell_monk_crackling_jade_lightning_knockback_proc_aura);
    RegisterSpellScript(spell_monk_provoke);
    RegisterSpellScript(spell_monk_roll);
    RegisterSpellScript(spell_monk_zen_pilgrimage);
    RegisterAuraScript(spell_monk_zen_pilgrimage_aura);
    RegisterSpellScript(spell_monk_zen_pilgrimage_return);
    RegisterSpellScript(spell_monk_disable);
    RegisterAuraScript(spell_monk_disable_aura);
    RegisterSpellScript(spell_monk_rising_sun_kick);
    RegisterAuraScript(spell_monk_fists_of_fury);
    RegisterSpellScript(spell_monk_brew_cooldown);
    RegisterSpellScript(spell_monk_ironskin_brew);
    RegisterAuraScript(spell_monk_stagger);
    RegisterAuraScript(spell_monk_stagger_damage);
    RegisterSpellScript(spell_monk_soothing_mist);
    RegisterSpellScript(spell_monk_teachings_of_the_monastery);
    RegisterSpellScript(spell_monk_renewing_mist);
    RegisterAuraScript(spell_monk_renewing_mist_hot);
    RegisterSpellScript(spell_monk_zen_pulse);
    RegisterSpellScript(spell_monk_chi_wave);
    RegisterSpellScript(spell_monk_chi_wave_missile);
    RegisterAreaTriggerAI(at_monk_chi_burst);
}
