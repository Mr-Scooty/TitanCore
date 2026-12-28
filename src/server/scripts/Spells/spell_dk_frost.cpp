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
#include "EventProcessor.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include <memory>

namespace
{
enum FrostSpells
{
    SPELL_FROST_FEVER              = 55095,
    SPELL_HOWLING_BLAST_SPLASH     = 237680,
    SPELL_NORTHREND_WINDS          = 204088,
    SPELL_RIME                     = 59052,
    SPELL_KILLING_MACHINE          = 51124,
    SPELL_MURDEROUS_EFFICIENCY     = 207061,
    SPELL_MURDEROUS_EFFICIENCY_GAIN = 207062,
    SPELL_PILLAR_OF_FROST          = 51271,
    SPELL_RAZORICE                 = 51714,
    SPELL_SHATTERING_STRIKES       = 207057,
    SPELL_ICY_TALONS               = 194878,
    SPELL_ICY_TALONS_SPEED         = 194879,
    SPELL_REMORSELESS_WINTER_SLOW  = 211793,
    SPELL_WINTER_IS_COMING         = 207170,
    SPELL_WINTER_IS_COMING_COUNT   = 211794,
    SPELL_WINTER_IS_COMING_STUN    = 207171,
    SPELL_ABOMINATIONS_MIGHT_STUN  = 207165,
    SPELL_ABOMINATIONS_MIGHT_DAZE  = 211831,
    SPELL_GLACIAL_ADVANCE_DAMAGE   = 195975
};

// 49184 - Howling Blast
class spell_dk_howling_blast : public SpellScript
{
    PrepareSpellScript(spell_dk_howling_blast);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FROST_FEVER, SPELL_HOWLING_BLAST_SPLASH, SPELL_RIME });
    }

    void Blast(SpellEffIndex /*index*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        caster->CastSpell(target, SPELL_FROST_FEVER, true);
        if (!caster->HasAura(SPELL_NORTHREND_WINDS))
        {
            SpellCastTargets targets;
            targets.SetUnitTarget(target);
            targets.SetDst(*target);
            caster->CastSpell(targets, sSpellMgr->AssertSpellInfo(SPELL_HOWLING_BLAST_SPLASH), nullptr, TRIGGERED_FULL_MASK);
        }
        caster->RemoveAurasDueToSpell(SPELL_RIME);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_howling_blast::Blast, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 237680 - Hit all other enemies around the original target just once.
class spell_dk_howling_blast_splash : public SpellScript
{
    PrepareSpellScript(spell_dk_howling_blast_splash);

    void RemovePrimary(std::list<WorldObject*>& targets)
    {
        ObjectGuid primary = GetSpell()->m_targets.GetOrigUnitTargetGUID();
        targets.remove_if([primary](WorldObject const* target) { return target->GetGUID() == primary; });
    }

    void Infect(SpellEffIndex /*index*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_FROST_FEVER, true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_howling_blast_splash::RemovePrimary, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_dk_howling_blast_splash::Infect, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 49020 - Both weapon effects need to see the same Killing Machine charge.
class spell_dk_obliterate : public SpellScript
{
    PrepareSpellScript(spell_dk_obliterate);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_KILLING_MACHINE, SPELL_MURDEROUS_EFFICIENCY, SPELL_MURDEROUS_EFFICIENCY_GAIN });
    }

    void Consume()
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(SPELL_KILLING_MACHINE))
            return;

        caster->RemoveAurasDueToSpell(SPELL_KILLING_MACHINE);
        if (AuraEffect const* talent = caster->GetAuraEffect(SPELL_MURDEROUS_EFFICIENCY, EFFECT_0))
            if (roll_chance_i(talent->GetAmount()))
                caster->CastSpell(caster, SPELL_MURDEROUS_EFFICIENCY_GAIN, true);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_obliterate::Consume);
    }
};

// 49143 - Frost Strike
class spell_dk_frost_strike : public SpellScript
{
    PrepareSpellScript(spell_dk_frost_strike);

    int32 _shatter = 0;

    bool Validate(SpellInfo const* info) override
    {
        return ValidateSpellInfo({ SPELL_RAZORICE, SPELL_SHATTERING_STRIKES, SPELL_ICY_TALONS_SPEED,
            info->GetEffect(EFFECT_1)->TriggerSpell, info->GetEffect(EFFECT_2)->TriggerSpell });
    }

    void CheckRazorice()
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        AuraEffect const* talent = caster->GetAuraEffect(SPELL_SHATTERING_STRIKES, EFFECT_0);
        if (!target || !talent)
            return;

        // Consume this Death Knight's stacks before the two weapon hits
        // can apply new ones. A second Death Knight keeps their own stacks.
        if (Aura* razorice = target->GetAura(SPELL_RAZORICE, caster->GetGUID()))
            if (razorice->GetStackAmount() == razorice->GetSpellInfo()->StackAmount)
            {
                _shatter = talent->GetAmount();
                razorice->Remove();
            }
    }

    void Shatter(SpellEffIndex index)
    {
        if (!_shatter)
            return;
        PreventHitDefaultEffect(index);
        SpellInfo const* hit = sSpellMgr->AssertSpellInfo(GetEffectInfo(index)->TriggerSpell);
        int32 bonus = hit->GetEffect(EFFECT_1)->CalcValue(GetCaster());
        AddPct(bonus, _shatter);
        GetCaster()->CastCustomSpell(hit->Id, SPELLVALUE_BASE_POINT1, bonus, GetHitUnit(), true);
    }

    void Talons()
    {
        if (GetCaster()->HasSpell(SPELL_ICY_TALONS))
            GetCaster()->CastSpell(GetCaster(), SPELL_ICY_TALONS_SPEED, true);
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_dk_frost_strike::CheckRazorice);
        OnEffectLaunchTarget += SpellEffectFn(spell_dk_frost_strike::Shatter, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectLaunchTarget += SpellEffectFn(spell_dk_frost_strike::Shatter, EFFECT_2, SPELL_EFFECT_TRIGGER_SPELL);
        AfterCast += SpellCastFn(spell_dk_frost_strike::Talons);
    }
};

// 59057 - Rime rolls once per attack, not once per weapon.
class spell_dk_rime : public AuraScript
{
    PrepareAuraScript(spell_dk_rime);

    bool Check(ProcEventInfo& event)
    {
        SpellInfo const* spell = event.GetSpellInfo();
        if (!spell)
            return false;

        float chance = GetEffect(EFFECT_1)->GetAmount();
        switch (spell->Id)
        {
            case 49020:  return roll_chance_f(chance);         // Obliterate
            case 207230: return roll_chance_f(chance / 2.0f);  // Frostscythe
            default:     return false;
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_rime::Check);
    }
};

// 207126 - Icecap. The half-second recovery in SpellAuraOptions prevents
// simultaneous main-hand and off-hand criticals from reducing it twice.
class spell_dk_icecap : public AuraScript
{
    PrepareAuraScript(spell_dk_icecap);

    void Reduce(AuraEffect const* effect, ProcEventInfo& /*event*/)
    {
        PreventDefaultAction();
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_PILLAR_OF_FROST, -100 * effect->GetAmount());
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_icecap::Reduce, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 207142 - Avalanche
class spell_dk_avalanche : public AuraScript
{
    PrepareAuraScript(spell_dk_avalanche);

    bool Check(ProcEventInfo& /*event*/)
    {
        return GetTarget()->HasAura(SPELL_PILLAR_OF_FROST);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_avalanche::Check);
    }
};

// 207161 - Abomination's Might
class spell_dk_abominations_might : public AuraScript
{
    PrepareAuraScript(spell_dk_abominations_might);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ABOMINATIONS_MIGHT_STUN, SPELL_ABOMINATIONS_MIGHT_DAZE });
    }

    void KnockDown(AuraEffect const* /*effect*/, ProcEventInfo& event)
    {
        PreventDefaultAction();
        if (Unit* victim = event.GetProcTarget())
        {
            if (Creature* creature = victim->ToCreature())
                if (creature->isWorldBoss() || creature->IsDungeonBoss())
                    return;
            GetTarget()->CastSpell(victim, victim->IsPlayer() ? SPELL_ABOMINATIONS_MIGHT_DAZE : SPELL_ABOMINATIONS_MIGHT_STUN, true);
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_abominations_might::KnockDown, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 196771 - Remorseless Winter already strikes once per second. The
// slow is an area spell, while Winter is Coming counts hits per enemy.
class spell_dk_remorseless_winter : public SpellScript
{
    PrepareSpellScript(spell_dk_remorseless_winter);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_REMORSELESS_WINTER_SLOW, SPELL_WINTER_IS_COMING,
            SPELL_WINTER_IS_COMING_COUNT, SPELL_WINTER_IS_COMING_STUN });
    }

    void Slow()
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_REMORSELESS_WINTER_SLOW, true);
    }

    void Count(SpellEffIndex /*index*/)
    {
        Unit* caster = GetCaster();
        AuraEffect const* required = caster->GetAuraEffect(SPELL_WINTER_IS_COMING, EFFECT_0);
        if (!required || !caster->HasAura(SPELL_PILLAR_OF_FROST))
            return;

        Unit* target = GetHitUnit();
        if (target->HasAura(SPELL_WINTER_IS_COMING_STUN, caster->GetGUID()))
            return;

        caster->CastSpell(target, SPELL_WINTER_IS_COMING_COUNT, true);
        if (Aura* count = target->GetAura(SPELL_WINTER_IS_COMING_COUNT, caster->GetGUID()))
            if (count->GetStackAmount() >= required->GetAmount())
            {
                count->Remove();
                caster->CastSpell(target, SPELL_WINTER_IS_COMING_STUN, true);
            }
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_dk_remorseless_winter::Slow);
        OnEffectHitTarget += SpellEffectFn(spell_dk_remorseless_winter::Count, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 194913 - Glacial Advance. Snapshot the line and stop at terrain
// collision, so turning after the cast does not steer the spikes.
class GlacialSpikeEvent : public BasicEvent
{
public:
    GlacialSpikeEvent(Unit* caster, Position const& location, std::shared_ptr<GuidUnorderedSet> const& hitTargets) :
        _caster(caster), _location(caster->GetMapId(), location), _hitTargets(hitTargets) { }

    bool Execute(uint64 /*time*/, uint32 /*diff*/) override
    {
        if (_caster->IsInWorld() && _caster->IsAlive() && _caster->GetMapId() == _location.GetMapId())
        {
            SpellCastTargets targets;
            targets.SetDst(_location);
            targets.SetSharedHitTargets(_hitTargets);
            _caster->CastSpell(targets, sSpellMgr->AssertSpellInfo(SPELL_GLACIAL_ADVANCE_DAMAGE), nullptr, TRIGGERED_FULL_MASK);
        }
        return true;
    }

private:
    Unit* _caster;
    WorldLocation _location;
    std::shared_ptr<GuidUnorderedSet> _hitTargets;
};

class spell_dk_glacial_advance : public SpellScript
{
    PrepareSpellScript(spell_dk_glacial_advance);

    bool Validate(SpellInfo const* info) override
    {
        return info->GetEffect(EFFECT_0)->MaxRadiusEntry && ValidateSpellInfo({ SPELL_GLACIAL_ADVANCE_DAMAGE });
    }

    void Advance(SpellEffIndex /*index*/)
    {
        Unit* caster = GetCaster();
        float spacing = sSpellMgr->AssertSpellInfo(SPELL_GLACIAL_ADVANCE_DAMAGE)->GetEffect(EFFECT_0)->CalcRadius(caster);
        if (spacing <= 0.0f)
            return;

        Position end = caster->GetFirstCollisionPosition(GetEffectInfo()->MaxRadiusEntry->RadiusMax, 0.0f);
        float distance = caster->GetExactDist2d(&end);
        auto hitTargets = std::make_shared<GuidUnorderedSet>();
        for (uint32 step = 1; step * spacing <= distance + 0.01f; ++step)
        {
            Position point = caster->GetPosition();
            caster->MovePosition(point, step * spacing, 0.0f);
            caster->m_Events.AddEvent(new GlacialSpikeEvent(caster, point, hitTargets), caster->m_Events.CalculateTime(step * 50));
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dk_glacial_advance::Advance, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 195975 - Adjacent spike areas overlap. Only the nearest section of
// the line deals damage, independent of the enemy's combat reach.
class spell_dk_glacial_spike : public SpellScript
{
    PrepareSpellScript(spell_dk_glacial_spike);

    void Filter(std::list<WorldObject*>& targets)
    {
        WorldLocation const* point = GetExplTargetDest();
        if (!point)
            return;

        float half = GetEffectInfo(EFFECT_0)->CalcRadius(GetCaster()) * 0.5f;
        float dx = std::cos(point->GetOrientation());
        float dy = std::sin(point->GetOrientation());
        GuidUnorderedSet const* hitTargets = GetSpell()->m_targets.GetSharedHitTargets();
        targets.remove_if([=](WorldObject const* target)
        {
            float offset = (target->GetPositionX() - point->GetPositionX()) * dx + (target->GetPositionY() - point->GetPositionY()) * dy;
            return offset < -half || offset >= half || (hitTargets && hitTargets->count(target->GetGUID()));
        });
    }

    // A moving enemy can reach a later section. Only record hits after immunity and miss checks.
    void RecordHit(SpellEffIndex /*index*/)
    {
        if (GuidUnorderedSet* hitTargets = GetSpell()->m_targets.GetSharedHitTargets())
            hitTargets->insert(GetHitUnit()->GetGUID());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_glacial_spike::Filter, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_dk_glacial_spike::RecordHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};
}

void AddSC_deathknight_frost_spell_scripts()
{
    RegisterSpellScript(spell_dk_howling_blast);
    RegisterSpellScript(spell_dk_howling_blast_splash);
    RegisterSpellScript(spell_dk_obliterate);
    RegisterSpellScript(spell_dk_frost_strike);
    RegisterAuraScript(spell_dk_rime);
    RegisterAuraScript(spell_dk_icecap);
    RegisterAuraScript(spell_dk_avalanche);
    RegisterAuraScript(spell_dk_abominations_might);
    RegisterSpellScript(spell_dk_remorseless_winter);
    RegisterSpellScript(spell_dk_glacial_advance);
    RegisterSpellScript(spell_dk_glacial_spike);
}
