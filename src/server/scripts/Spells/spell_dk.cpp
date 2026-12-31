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

// Death Knight spells, area triggers and summoned creatures.

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Containers.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "EventProcessor.h"
#include "MotionMaster.h"
#include "MovementTypedefs.h"
#include "ObjectMgr.h"
#include "PetDefines.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "SpellTeleportStorage.h"
#include "TemporarySummon.h"
#include <memory>

enum DeathKnightSpells
{
    SPELL_DK_ABOMINATIONS_MIGHT_DAZE            = 211831,
    SPELL_DK_ABOMINATIONS_MIGHT_STUN            = 207165,
    SPELL_DK_ALL_WILL_SERVE                     = 194916,
    SPELL_DK_ANTI_MAGIC_BARRIER                 = 205727,
    SPELL_DK_ANTI_MAGIC_BARRIER_HEALTH          = 205725,
    SPELL_DK_ARMY_FLESH_BEAST_TRANSFORM         = 127533,
    SPELL_DK_ARMY_GEIST_TRANSFORM               = 127534,
    SPELL_DK_ARMY_NORTHREND_SKELETON_TRANSFORM  = 127528,
    SPELL_DK_ARMY_SKELETON_TRANSFORM            = 127527,
    SPELL_DK_ARMY_SPIKED_GHOUL_TRANSFORM        = 127525,
    SPELL_DK_ARMY_SUPER_ZOMBIE_TRANSFORM        = 127526,
    SPELL_DK_BLOOD                              = 137008,
    SPELL_DK_BLOODWORMS                         = 195679,
    SPELL_DK_BLOODWORM_HEAL                     = 197509,
    SPELL_DK_BLOODWORM_TIMER                    = 198494,
    SPELL_DK_BLOOD_BOIL                         = 50842,
    SPELL_DK_BLOOD_PLAGUE                       = 55078,
    SPELL_DK_BLOOD_SHIELD_ABSORB                = 77535,
    SPELL_DK_BLOOD_SHIELD_MASTERY               = 77513,
    SPELL_DK_BLOOD_TAP                          = 221699,
    SPELL_DK_BONE_SHIELD                        = 195181,
    SPELL_DK_BURSTING_SORES                     = 207264,
    SPELL_DK_BURSTING_SORES_DAMAGE              = 207267,
    SPELL_DK_CORPSE_EXPLOSION_TRIGGERED         = 43999,
    SPELL_DK_DANCING_RUNE_WEAPON                = 49028,
    SPELL_DK_DANCING_RUNE_WEAPON_PARRY          = 81256,
    SPELL_DK_DARK_SUCCOR                        = 101568,
    SPELL_DK_DARK_TRANSFORMATION                = 63560,
    SPELL_DK_DEATH_AND_DECAY_CLEAVE             = 188290,
    SPELL_DK_DEATH_AND_DECAY_DAMAGE             = 52212,
    SPELL_DK_DEATH_COIL_DAMAGE                  = 47632,
    SPELL_DK_DEATH_GRIP_DUMMY                   = 243912,
    SPELL_DK_DEATH_GRIP_JUMP                    = 49575,
    SPELL_DK_DEATH_GRIP_TAUNT                   = 51399,
    SPELL_DK_DEATH_STRIKE_HEAL                  = 45470,
    SPELL_DK_DEATH_STRIKE_OFFHAND               = 66188,
    SPELL_DK_DEBILITATING_INFESTATION           = 207316,
    SPELL_DK_EPIDEMIC_DAMAGE                    = 212739,
    SPELL_DK_EPIDEMIC_SPLASH                    = 215969,
    SPELL_DK_FESTERING_STRIKE                   = 85948,
    SPELL_DK_FESTERING_WOUND                    = 194310,
    SPELL_DK_FESTERING_WOUND_DAMAGE             = 194311,
    SPELL_DK_FESTERING_WOUND_POWER              = 195757,
    SPELL_DK_FLESH_HOOK_IMPACT                  = 212528,
    SPELL_DK_FLESH_HOOK_ROOT                    = 212540,
    SPELL_DK_FROST                              = 137006,
    SPELL_DK_FROST_FEVER                        = 55095,
    SPELL_DK_GLACIAL_ADVANCE_DAMAGE             = 195975,
    SPELL_DK_GLYPH_OF_FOUL_MENAGERIE            = 58642,
    SPELL_DK_GLYPH_OF_THE_GEIST                 = 58640,
    SPELL_DK_GLYPH_OF_THE_SKELETON              = 146652,
    SPELL_DK_HEARTBREAKER                       = 221536,
    SPELL_DK_HEARTBREAKER_ENERGIZE              = 210738,
    SPELL_DK_HEART_OF_ICE                       = 246426,
    SPELL_DK_HEART_STRIKE                       = 206930,
    SPELL_DK_HOOK_IMPACT                        = 212472,
    SPELL_DK_HOWLING_BLAST_SPLASH               = 237680,
    SPELL_DK_ICEBOUND_FORTITUDE                 = 48792,
    SPELL_DK_ICY_TALONS                         = 194878,
    SPELL_DK_ICY_TALONS_SPEED                   = 194879,
    SPELL_DK_INFESTATION_SLOW                   = 208278,
    SPELL_DK_KILLING_MACHINE                    = 51124,
    SPELL_DK_MARK_OF_BLOOD_HEAL                 = 206945,
    SPELL_DK_MURDEROUS_EFFICIENCY               = 207061,
    SPELL_DK_MURDEROUS_EFFICIENCY_GAIN          = 207062,
    SPELL_DK_NECROSIS_EFFECT                    = 216974,
    SPELL_DK_NORTHREND_WINDS                    = 204088,
    SPELL_DK_OSSUARY                            = 219786,
    SPELL_DK_OSSUARY_COST                       = 219788,
    SPELL_DK_OUTBREAK_MIASMA                    = 196782,
    SPELL_DK_OUTBREAK_SPREAD                    = 196780,
    SPELL_DK_PESTILENT_PUSTULES                 = 194917,
    SPELL_DK_PESTILENT_PUSTULES_RUNE            = 220211,
    SPELL_DK_PILLAR_OF_FROST                    = 51271,
    SPELL_DK_RAISE_DEAD_SUMMON                  = 52150,
    SPELL_DK_RAISE_SKULKER                      = 196910,
    SPELL_DK_RAPID_DECOMPOSITION                = 194662,
    SPELL_DK_RAPID_DECOMPOSITION_POWER          = 255203,
    SPELL_DK_RAZORICE                           = 51714,
    SPELL_DK_RECENTLY_USED_DEATH_STRIKE         = 180612,
    SPELL_DK_RED_THIRST                         = 205723,
    SPELL_DK_REMORSELESS_WINTER_SLOW            = 211793,
    SPELL_DK_RIME                               = 59052,
    SPELL_DK_RUNIC_CORRUPTION                   = 51462,
    SPELL_DK_RUNIC_CORRUPTION_REGEN             = 51460,
    SPELL_DK_RUNIC_EMPOWERMENT                  = 81229,
    SPELL_DK_RUNIC_EMPOWERMENT_RUNE             = 193486,
    SPELL_DK_RUNIC_POWER_ENERGIZE               = 49088,
    SPELL_DK_RUNIC_RETURN                       = 61258,
    SPELL_DK_SCOURGE_STRIKE                     = 55090,
    SPELL_DK_SCOURGE_STRIKE_SHADOW              = 70890,
    SPELL_DK_SHATTERING_STRIKES                 = 207057,
    SPELL_DK_SKULKER_SHOT                       = 212423,
    SPELL_DK_SLUDGE_BELCHER                     = 207313,
    SPELL_DK_SLUDGE_BELCHER_SUMMON              = 212027,
    SPELL_DK_SPECTRAL_DEFLECTION                = 211078,
    SPELL_DK_TIGHTENING_GRASP                   = 206970,
    SPELL_DK_TIGHTENING_GRASP_SLOW              = 143375,
    SPELL_DK_UNHOLY                             = 137007,
    SPELL_DK_UNHOLY_FRENZY                      = 207289,
    SPELL_DK_UNHOLY_FRENZY_SPEED                = 207290,
    SPELL_DK_UNHOLY_VIGOR                       = 196263,
    SPELL_DK_VAMPIRIC_BLOOD                     = 55233,
    SPELL_DK_VIRULENT_ERUPTION                  = 191685,
    SPELL_DK_VIRULENT_PLAGUE                    = 191587,
    SPELL_DK_VOLATILE_SHIELDING                 = 207188,
    SPELL_DK_VOLATILE_SHIELDING_DAMAGE          = 207194,
    SPELL_DK_WINTER_IS_COMING                   = 207170,
    SPELL_DK_WINTER_IS_COMING_COUNT             = 211794,
    SPELL_DK_WINTER_IS_COMING_STUN              = 207171
};

enum DeathKnightCreatures
{
    NPC_BLOODWORM      = 99773,
    NPC_RISEN_SKULKER  = 99541,
    NPC_RUNE_WEAPON    = 27893
};

// 70656 - Advantage (T10 4P Melee Bonus)
class spell_dk_advantage_t10_4p : public SpellScriptLoader
{
public:
    spell_dk_advantage_t10_4p() : SpellScriptLoader("spell_dk_advantage_t10_4p") { }

    class spell_dk_advantage_t10_4p_AuraScript : public AuraScript
    {
        PrepareAuraScript(spell_dk_advantage_t10_4p_AuraScript);

        bool CheckProc(ProcEventInfo& eventInfo)
        {
            if (Unit* caster = eventInfo.GetActor())
            {
                Player* player = caster->ToPlayer();
                if (!player  || caster->getClass() != CLASS_DEATH_KNIGHT)
                    return false;

                for (uint8 i = 0; i < player->GetMaxPower(POWER_RUNES); ++i)
                    if (player->GetRuneCooldown(i) == 0)
                        return false;

                return true;
            }

            return false;
        }

        void Register() override
        {
            DoCheckProc += AuraCheckProcFn(spell_dk_advantage_t10_4p_AuraScript::CheckProc);
        }
    };

    AuraScript* GetAuraScript() const override
    {
        return new spell_dk_advantage_t10_4p_AuraScript();
    }
};

// 48707 - Anti-Magic Shell
class spell_dk_anti_magic_shell : public SpellScriptLoader
{
    public:
        spell_dk_anti_magic_shell() : SpellScriptLoader("spell_dk_anti_magic_shell") { }

        class spell_dk_anti_magic_shell_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_dk_anti_magic_shell_AuraScript);

        public:
            spell_dk_anti_magic_shell_AuraScript()
            {
                absorbPct = 0;
                maxHealth = 0;
                absorbedAmount = 0;
            }

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_DK_RUNIC_POWER_ENERGIZE, SPELL_DK_VOLATILE_SHIELDING,
                    SPELL_DK_ANTI_MAGIC_BARRIER, SPELL_DK_ANTI_MAGIC_BARRIER_HEALTH });
            }

            bool Load() override
            {
                absorbPct = GetSpellInfo()->GetEffect(EFFECT_1)->CalcValue(GetCaster());
                maxHealth = GetUnitOwner()->GetMaxHealth();
                absorbedAmount = 0;
                return true;
            }

            void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
            {
                amount = CalculatePct(maxHealth, absorbPct);
                if (Player* player = GetUnitOwner()->ToPlayer())
                    AddPct(amount, player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY));
            }

            void ApplyBarrier(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
            {
                Unit* target = GetTarget();
                if (target->HasSpell(SPELL_DK_ANTI_MAGIC_BARRIER))
                {
                    int32 pct = sSpellMgr->AssertSpellInfo(SPELL_DK_ANTI_MAGIC_BARRIER)->GetEffect(EFFECT_0)->CalcValue(target);
                    target->CastCustomSpell(SPELL_DK_ANTI_MAGIC_BARRIER_HEALTH, SPELLVALUE_BASE_POINT0,
                        CalculatePct(maxHealth, pct), target, TRIGGERED_FULL_MASK, nullptr, aurEff);
                }
            }

            void Trigger(AuraEffect* aurEff, DamageInfo& /*dmgInfo*/, uint32& absorbAmount)
            {
                absorbedAmount += absorbAmount;

                if (maxHealth && !GetTarget()->HasAura(SPELL_DK_VOLATILE_SHIELDING))
                {
                    // Two Runic Power per percent absorbed. Accumulate sub-point
                    // hits and convert to the core's tenths of a point.
                    int32 bp = int32(uint64(absorbedAmount) * 2000 / maxHealth) - int32(uint64(absorbedAmount - absorbAmount) * 2000 / maxHealth);
                    if (bp)
                        GetTarget()->CastCustomSpell(SPELL_DK_RUNIC_POWER_ENERGIZE, SPELLVALUE_BASE_POINT0, bp, GetTarget(), true, nullptr, aurEff);
                }
            }

            void HandleEffectRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
            {
                if (AuraEffect const* volatileShielding = GetTarget()->GetAuraEffect(SPELL_DK_VOLATILE_SHIELDING, EFFECT_1))
                {
                    int32 damage = CalculatePct(absorbedAmount, volatileShielding->GetAmount());
                    GetTarget()->CastCustomSpell(SPELL_DK_VOLATILE_SHIELDING_DAMAGE, SPELLVALUE_BASE_POINT0, damage, nullptr, TRIGGERED_FULL_MASK, nullptr, volatileShielding);
                }
            }

            void Register() override
            {
                DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_anti_magic_shell_AuraScript::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
                AfterEffectApply += AuraEffectApplyFn(spell_dk_anti_magic_shell_AuraScript::ApplyBarrier, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
                AfterEffectAbsorb += AuraEffectAbsorbFn(spell_dk_anti_magic_shell_AuraScript::Trigger, EFFECT_0);
                AfterEffectRemove += AuraEffectRemoveFn(spell_dk_anti_magic_shell_AuraScript::HandleEffectRemove, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
            }

        private:
            int32 absorbPct;
            int32 maxHealth;
            uint32 absorbedAmount;
        };

        AuraScript* GetAuraScript() const override
        {
            return new spell_dk_anti_magic_shell_AuraScript();
        }
};

static uint32 const ArmyTransforms[]
{
    SPELL_DK_ARMY_FLESH_BEAST_TRANSFORM,
    SPELL_DK_ARMY_GEIST_TRANSFORM,
    SPELL_DK_ARMY_NORTHREND_SKELETON_TRANSFORM,
    SPELL_DK_ARMY_SKELETON_TRANSFORM,
    SPELL_DK_ARMY_SPIKED_GHOUL_TRANSFORM,
    SPELL_DK_ARMY_SUPER_ZOMBIE_TRANSFORM
};

// 127517 - Army Transform
/// 6.x, does this belong here or in spell_generic? where do we cast this? sniffs say this is only cast when caster has glyph of foul menagerie.
class spell_dk_army_transform : public SpellScriptLoader
{
    public:
        spell_dk_army_transform() : SpellScriptLoader("spell_dk_army_transform") { }

        class spell_dk_army_transform_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_dk_army_transform_SpellScript);

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_DK_GLYPH_OF_FOUL_MENAGERIE });
            }

            bool Load() override
            {
                return GetCaster()->IsGuardian();
            }

            SpellCastResult CheckCast()
            {
                if (Unit* owner = GetCaster()->GetOwner())
                    if (owner->HasAura(SPELL_DK_GLYPH_OF_FOUL_MENAGERIE))
                        return SPELL_CAST_OK;

                return SPELL_FAILED_SPELL_UNAVAILABLE;
            }

            void HandleDummy(SpellEffIndex /*effIndex*/)
            {
                GetCaster()->CastSpell(GetCaster(), Trinity::Containers::SelectRandomContainerElement(ArmyTransforms), true);
            }

            void Register() override
            {
                OnCheckCast += SpellCheckCastFn(spell_dk_army_transform_SpellScript::CheckCast);
                OnEffectHitTarget += SpellEffectFn(spell_dk_army_transform_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_dk_army_transform_SpellScript();
        }
};

// 50842 - Blood Boil
class spell_dk_blood_boil : public SpellScriptLoader
{
    public:
        spell_dk_blood_boil() : SpellScriptLoader("spell_dk_blood_boil") { }

        class spell_dk_blood_boil_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_dk_blood_boil_SpellScript);

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_DK_BLOOD_PLAGUE });
            }

            void HandleEffect()
            {
                GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_BLOOD_PLAGUE, true);
            }

            void Register() override
            {
                OnHit += SpellHitFn(spell_dk_blood_boil_SpellScript::HandleEffect);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_dk_blood_boil_SpellScript();
        }
};

// 43265 - Death and Decay
class spell_dk_death_and_decay : public SpellScriptLoader
{
    public:
        spell_dk_death_and_decay() : SpellScriptLoader("spell_dk_death_and_decay") { }

        class spell_dk_death_and_decay_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_dk_death_and_decay_SpellScript);

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_DK_TIGHTENING_GRASP, SPELL_DK_TIGHTENING_GRASP_SLOW });
            }

            void HandleDummy()
            {
                if (GetCaster()->HasAura(SPELL_DK_TIGHTENING_GRASP))
                    if (WorldLocation const* pos = GetExplTargetDest())
                        GetCaster()->CastSpell(pos->GetPositionX(), pos->GetPositionY(), pos->GetPositionZ(), SPELL_DK_TIGHTENING_GRASP_SLOW, true);
            }

            void Register() override
            {
                OnCast += SpellCastFn(spell_dk_death_and_decay_SpellScript::HandleDummy);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_dk_death_and_decay_SpellScript();
        }

        class spell_dk_death_and_decay_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_dk_death_and_decay_AuraScript);

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_DK_DEATH_AND_DECAY_DAMAGE });
            }

            void HandleDummyTick(AuraEffect const* aurEff)
            {
                if (Unit* caster = GetCaster())
                    if (AreaTrigger* ground = caster->GetAreaTrigger(GetId()))
                        caster->CastSpell(ground->GetPositionX(), ground->GetPositionY(), ground->GetPositionZ(),
                            SPELL_DK_DEATH_AND_DECAY_DAMAGE, true, nullptr, aurEff);
            }

            void Register() override
            {
                OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_death_and_decay_AuraScript::HandleDummyTick, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
            }
        };

        AuraScript* GetAuraScript() const override
        {
            return new spell_dk_death_and_decay_AuraScript();
        }
};

// 47541 - Death Coil
class spell_dk_death_coil : public SpellScriptLoader
{
    public:
        spell_dk_death_coil() : SpellScriptLoader("spell_dk_death_coil") { }

        class spell_dk_death_coil_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_dk_death_coil_SpellScript);

            bool Validate(SpellInfo const* /*spell*/) override
            {
                return ValidateSpellInfo({ SPELL_DK_DEATH_COIL_DAMAGE, SPELL_DK_UNHOLY, SPELL_DK_UNHOLY_VIGOR });
            }

            void HandleDummy(SpellEffIndex /*effIndex*/)
            {
                Unit* caster = GetCaster();
                caster->CastSpell(GetHitUnit(), SPELL_DK_DEATH_COIL_DAMAGE, true);
                if (AuraEffect const* unholyAura = caster->GetAuraEffect(SPELL_DK_UNHOLY, EFFECT_6)) // can be any effect, just here to send SPELL_FAILED_DONT_REPORT on failure
                    caster->CastSpell(caster, SPELL_DK_UNHOLY_VIGOR, true, nullptr, unholyAura);
            }

            void Register() override
            {
                OnEffectHitTarget += SpellEffectFn(spell_dk_death_coil_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_dk_death_coil_SpellScript();
        }
};

// 52751 - Death Gate
class spell_dk_death_gate : public SpellScriptLoader
{
    public:
        spell_dk_death_gate() : SpellScriptLoader("spell_dk_death_gate") { }

        class spell_dk_death_gate_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_dk_death_gate_SpellScript);

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SpellTeleportStorage::StorageAura, 53822 });
            }

            SpellCastResult CheckClass()
            {
                if (GetCaster()->getClass() != CLASS_DEATH_KNIGHT)
                {
                    SetCustomCastResultMessage(SPELL_CUSTOM_ERROR_MUST_BE_DEATH_KNIGHT);
                    return SPELL_FAILED_CUSTOM_ERROR;
                }

                return SPELL_CAST_OK;
            }

            void HandleScript(SpellEffIndex effIndex)
            {
                PreventHitDefaultEffect(effIndex);
                Player* player = GetHitPlayer();
                if (!player || player->getClass() != CLASS_DEATH_KNIGHT)
                    return;

                // Acherus in the Eastern Plaguelands and its phased copy in
                // the Scarlet Enclave are on different maps.
                if (player->GetMapId() == 0 && player->GetAreaId() == 4281)
                {
                    WorldLocation origin;
                    if (SpellTeleportStorage::Load(player, origin) && origin.GetMapId() != 609)
                    {
                        if (player->TeleportTo(origin, TELE_TO_SPELL))
                            player->RemoveAurasDueToSpell(SpellTeleportStorage::StorageAura);
                        return;
                    }
                }
                else if (player->GetMapId() != 609 && !player->GetTransport() && !player->GetVehicle() && !player->GetMap()->Instanceable())
                    SpellTeleportStorage::Save(player);
                else
                    player->RemoveAurasDueToSpell(SpellTeleportStorage::StorageAura);

                player->CastSpell(player, GetEffectValue(), true);
            }

            void Register() override
            {
                OnCheckCast += SpellCheckCastFn(spell_dk_death_gate_SpellScript::CheckClass);
                OnEffectHitTarget += SpellEffectFn(spell_dk_death_gate_SpellScript::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_dk_death_gate_SpellScript();
        }
};

// 49576 - Death Grip Initial
class spell_dk_death_grip_initial : public SpellScriptLoader
{
    public:
        spell_dk_death_grip_initial() : SpellScriptLoader("spell_dk_death_grip_initial") { }

        class spell_dk_death_grip_initial_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_dk_death_grip_initial_SpellScript);

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo(
                {
                    SPELL_DK_DEATH_GRIP_DUMMY,
                    SPELL_DK_DEATH_GRIP_JUMP,
                    SPELL_DK_BLOOD,
                    SPELL_DK_DEATH_GRIP_TAUNT
                });
            }

            SpellCastResult CheckCast()
            {
                Unit* caster = GetCaster();
                // Death Grip should not be castable while jumping/falling
                if (caster->HasUnitState(UNIT_STATE_JUMPING) || caster->HasUnitMovementFlag(MOVEMENTFLAG_FALLING))
                    return SPELL_FAILED_MOVING;

                return SPELL_CAST_OK;
            }

            void HandleDummy(SpellEffIndex /*effIndex*/)
            {
                Unit* victim = GetHitUnit();
                if (!victim)
                    return;
                GetCaster()->CastSpell(victim, SPELL_DK_DEATH_GRIP_DUMMY, true);
                victim->CastSpell(GetCaster(), SPELL_DK_DEATH_GRIP_JUMP, true);
                if (GetCaster()->HasAura(SPELL_DK_BLOOD))
                    GetCaster()->CastSpell(victim, SPELL_DK_DEATH_GRIP_TAUNT, true);
            }

            void Register() override
            {
                OnCheckCast += SpellCheckCastFn(spell_dk_death_grip_initial_SpellScript::CheckCast);
                OnEffectHitTarget += SpellEffectFn(spell_dk_death_grip_initial_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_dk_death_grip_initial_SpellScript();
        }
};

// 49575 - The victim casts the jump at the unit pulling it. Effect 213
// uses the horizontal speed from the effect, unlike the legacy jump handler.
class spell_dk_death_grip_jump : public SpellScript
{
    PrepareSpellScript(spell_dk_death_grip_jump);

    void Jump(SpellEffIndex index)
    {
        Unit* victim = GetCaster();
        WorldLocation const* dest = GetExplTargetDest();
        if (!dest || victim->IsInFlight() || victim->GetVehicle() || victim->HasUnitState(UNIT_STATE_ROOT) ||
            victim->HasAura(SPELL_DK_PILLAR_OF_FROST) ||
            victim->IsImmunedToSpellEffect(GetSpellInfo(), index, GetExplTargetUnit()))
            return;
        if (Creature* creature = victim->ToCreature())
            if (creature->isWorldBoss() || creature->IsDungeonBoss())
                return;

        float distance = victim->GetExactDist2d(dest);
        float speed = GetSpellInfo()->GetEffect(index)->Amplitude;
        if (distance >= 0.1f && speed > 0.0f)
            victim->GetMotionMaster()->MoveJump(*dest, speed, 0.5f * Movement::gravity * distance / speed);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_dk_death_grip_jump::Jump, EFFECT_0, SPELL_EFFECT_213);
    }
};

// 48743 - Death Pact
class spell_dk_death_pact : public SpellScriptLoader
{
    public:
        spell_dk_death_pact() : SpellScriptLoader("spell_dk_death_pact") { }

        class spell_dk_death_pact_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_dk_death_pact_AuraScript);

            void HandleCalcAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
            {
                if (Unit* caster = GetCaster())
                    amount = int32(caster->CountPctFromMaxHealth(amount));
            }

            void Register() override
            {
                DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_death_pact_AuraScript::HandleCalcAmount, EFFECT_1, SPELL_AURA_SCHOOL_HEAL_ABSORB);
            }
        };

        AuraScript* GetAuraScript() const override
        {
            return new spell_dk_death_pact_AuraScript();
        }
};

// 49998 - Death Strike
class spell_dk_death_strike : public SpellScriptLoader
{
    public:
        spell_dk_death_strike() : SpellScriptLoader("spell_dk_death_strike") { }

        class spell_dk_death_strike_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_dk_death_strike_SpellScript);

            bool Load() override
            {
                // The mirrored weapon attack has no independent self-heal.
                return GetCaster()->IsPlayer();
            }

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo(
                {
                    SPELL_DK_DARK_SUCCOR,
                    SPELL_DK_DEATH_STRIKE_HEAL,
                    SPELL_DK_BLOOD_SHIELD_MASTERY,
                    SPELL_DK_BLOOD_SHIELD_ABSORB,
                    SPELL_DK_RECENTLY_USED_DEATH_STRIKE,
                    SPELL_DK_FROST,
                    SPELL_DK_DEATH_STRIKE_OFFHAND
                });
            }

            void HandleHeal(SpellEffIndex /*effIndex*/)
            {
                Unit* caster = GetCaster();
                int32 heal = CalculatePct(caster->GetMaxHealth(), GetSpellInfo()->GetEffect(EFFECT_4)->CalcValue(caster));
                if (Player* player = caster->ToPlayer())
                {
                    uint32 window = GetSpellInfo()->GetEffect(EFFECT_3)->CalcValue(player) * IN_MILLISECONDS;
                    uint64 recent = player->GetRecentDamageTaken(window);
                    heal = std::max(heal, int32(CalculatePct(recent, GetSpellInfo()->GetEffect(EFFECT_2)->CalcValue(player))));
                }
                // 45470 is a fixed heal without a damage class. It bypasses
                // the ordinary spell-damage modifier and charge handling.
                if (AuraEffect const* succor = caster->GetAuraEffect(SPELL_DK_DARK_SUCCOR, EFFECT_0))
                {
                    AddPct(heal, succor->GetAmount());
                    caster->RemoveAurasDueToSpell(SPELL_DK_DARK_SUCCOR);
                }
                caster->CastCustomSpell(SPELL_DK_DEATH_STRIKE_HEAL, SPELLVALUE_BASE_POINT0, heal, caster, true);

                if (AuraEffect const* aurEff = caster->GetAuraEffect(SPELL_DK_BLOOD_SHIELD_MASTERY, EFFECT_0))
                    caster->CastCustomSpell(SPELL_DK_BLOOD_SHIELD_ABSORB, SPELLVALUE_BASE_POINT0, CalculatePct(heal, aurEff->GetAmount()), caster);

                if (caster->HasAura(SPELL_DK_FROST))
                    caster->CastSpell(GetHitUnit(), SPELL_DK_DEATH_STRIKE_OFFHAND, true);
            }

            void TriggerRecentlyUsedDeathStrike()
            {
                GetCaster()->CastSpell(GetCaster(), SPELL_DK_RECENTLY_USED_DEATH_STRIKE, true);
            }

            void Register() override
            {
                OnEffectHitTarget += SpellEffectFn(spell_dk_death_strike_SpellScript::HandleHeal, EFFECT_1, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
                AfterCast += SpellCastFn(spell_dk_death_strike_SpellScript::TriggerRecentlyUsedDeathStrike);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_dk_death_strike_SpellScript();
        }
};

// 47496 - Explode, Ghoul spell for Corpse Explosion
class spell_dk_ghoul_explode : public SpellScriptLoader
{
    public:
        spell_dk_ghoul_explode() : SpellScriptLoader("spell_dk_ghoul_explode") { }

        class spell_dk_ghoul_explode_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_dk_ghoul_explode_SpellScript);

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_DK_CORPSE_EXPLOSION_TRIGGERED });
            }

            void HandleDamage(SpellEffIndex /*effIndex*/)
            {
                SetHitDamage(GetCaster()->CountPctFromMaxHealth(GetEffectInfo(EFFECT_2)->CalcValue(GetCaster())));
            }

            void Suicide(SpellEffIndex /*effIndex*/)
            {
                if (Unit* unitTarget = GetHitUnit())
                {
                    // Corpse Explosion (Suicide)
                    unitTarget->CastSpell(unitTarget, SPELL_DK_CORPSE_EXPLOSION_TRIGGERED, true);
                }
            }

            void Register() override
            {
                OnEffectHitTarget += SpellEffectFn(spell_dk_ghoul_explode_SpellScript::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
                OnEffectHitTarget += SpellEffectFn(spell_dk_ghoul_explode_SpellScript::Suicide, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_dk_ghoul_explode_SpellScript();
        }
};

// 206940 - Mark of Blood
class spell_dk_mark_of_blood : public SpellScriptLoader
{
    public:
        spell_dk_mark_of_blood() : SpellScriptLoader("spell_dk_mark_of_blood") { }

        class spell_dk_mark_of_blood_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_dk_mark_of_blood_AuraScript);

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_DK_MARK_OF_BLOOD_HEAL });
            }

            void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
            {
                PreventDefaultAction();
                if (Unit* caster = GetCaster())
                    caster->CastSpell(eventInfo.GetProcTarget(), SPELL_DK_MARK_OF_BLOOD_HEAL, true);
            }

            void Register() override
            {
                OnEffectProc += AuraEffectProcFn(spell_dk_mark_of_blood_AuraScript::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
            }
        };

        AuraScript* GetAuraScript() const override
        {
            return new spell_dk_mark_of_blood_AuraScript();
        }
};

// 207346 - Necrosis
class spell_dk_necrosis : public SpellScriptLoader
{
    public:
        spell_dk_necrosis() : SpellScriptLoader("spell_dk_necrosis") { }

        class spell_dk_necrosis_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_dk_necrosis_AuraScript);

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_DK_NECROSIS_EFFECT });
            }

            void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
            {
                PreventDefaultAction();
                GetTarget()->CastSpell(eventInfo.GetProcTarget(), SPELL_DK_NECROSIS_EFFECT, true);
            }

            void Register() override
            {
                OnEffectProc += AuraEffectProcFn(spell_dk_necrosis_AuraScript::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
            }
        };

        AuraScript* GetAuraScript() const override
        {
            return new spell_dk_necrosis_AuraScript();
        }
};

// 121916 - Glyph of the Geist (Unholy)
/// 6.x, does this belong here or in spell_generic? apply this in creature_template_addon? sniffs say this is always cast on raise dead.
class spell_dk_pet_geist_transform : public SpellScriptLoader
{
    public:
        spell_dk_pet_geist_transform() : SpellScriptLoader("spell_dk_pet_geist_transform") { }

        class spell_dk_pet_geist_transform_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_dk_pet_geist_transform_SpellScript);

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_DK_GLYPH_OF_THE_GEIST });
            }

            bool Load() override
            {
                return GetCaster()->IsPet();
            }

            SpellCastResult CheckCast()
            {
                if (Unit* owner = GetCaster()->GetOwner())
                    if (owner->HasAura(SPELL_DK_GLYPH_OF_THE_GEIST))
                        return SPELL_CAST_OK;

                return SPELL_FAILED_SPELL_UNAVAILABLE;
            }

            void Register() override
            {
                OnCheckCast += SpellCheckCastFn(spell_dk_pet_geist_transform_SpellScript::CheckCast);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_dk_pet_geist_transform_SpellScript();
        }
};

// 147157 Glyph of the Skeleton (Unholy)
/// 6.x, does this belong here or in spell_generic? apply this in creature_template_addon? sniffs say this is always cast on raise dead.
class spell_dk_pet_skeleton_transform : public SpellScriptLoader
{
    public:
        spell_dk_pet_skeleton_transform() : SpellScriptLoader("spell_dk_pet_skeleton_transform") { }

        class spell_dk_pet_skeleton_transform_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_dk_pet_skeleton_transform_SpellScript);

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_DK_GLYPH_OF_THE_SKELETON });
            }

            SpellCastResult CheckCast()
            {
                if (Unit* owner = GetCaster()->GetOwner())
                    if (owner->HasAura(SPELL_DK_GLYPH_OF_THE_SKELETON))
                        return SPELL_CAST_OK;

                return SPELL_FAILED_SPELL_UNAVAILABLE;
            }

            void Register() override
            {
                OnCheckCast += SpellCheckCastFn(spell_dk_pet_skeleton_transform_SpellScript::CheckCast);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_dk_pet_skeleton_transform_SpellScript();
        }
};

// 61257 - Runic Power Back on Snare/Root
/// 7.1.5
class spell_dk_pvp_4p_bonus : public SpellScriptLoader
{
    public:
        spell_dk_pvp_4p_bonus() : SpellScriptLoader("spell_dk_pvp_4p_bonus") { }

        class spell_dk_pvp_4p_bonus_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_dk_pvp_4p_bonus_AuraScript);

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_DK_RUNIC_RETURN });
            }

            bool CheckProc(ProcEventInfo& eventInfo)
            {
                SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
                if (!spellInfo)
                    return false;

                return (spellInfo->GetAllEffectsMechanicMask() & ((1 << MECHANIC_ROOT) | (1 << MECHANIC_SNARE))) != 0;
            }

            void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
            {
                PreventDefaultAction();
                eventInfo.GetActionTarget()->CastSpell((Unit*)nullptr, SPELL_DK_RUNIC_RETURN, true);
            }

            void Register() override
            {
                DoCheckProc += AuraCheckProcFn(spell_dk_pvp_4p_bonus_AuraScript::CheckProc);
                OnEffectProc += AuraEffectProcFn(spell_dk_pvp_4p_bonus_AuraScript::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
            }
        };

        AuraScript* GetAuraScript() const override
        {
            return new spell_dk_pvp_4p_bonus_AuraScript();
        }
};

// 46584 - Raise Dead
class spell_dk_raise_dead : public SpellScriptLoader
{
    public:
        spell_dk_raise_dead() : SpellScriptLoader("spell_dk_raise_dead") { }

        class spell_dk_raise_dead_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_dk_raise_dead_SpellScript);

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_DK_RAISE_DEAD_SUMMON, SPELL_DK_SLUDGE_BELCHER, SPELL_DK_SLUDGE_BELCHER_SUMMON });
            }

            void HandleDummy(SpellEffIndex /*effIndex*/)
            {
                uint32 spellId = SPELL_DK_RAISE_DEAD_SUMMON;
                if (GetCaster()->HasAura(SPELL_DK_SLUDGE_BELCHER))
                    spellId = SPELL_DK_SLUDGE_BELCHER_SUMMON;

                GetCaster()->CastSpell((Unit*)nullptr, spellId, true);
            }

            void Register() override
            {
                OnEffectHitTarget += SpellEffectFn(spell_dk_raise_dead_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_dk_raise_dead_SpellScript();
        }
};

// 115994 - Unholy Blight
class spell_dk_unholy_blight : public SpellScriptLoader
{
    public:
        spell_dk_unholy_blight() : SpellScriptLoader("spell_dk_unholy_blight") { }

        class spell_dk_unholy_blight_SpellScript : public SpellScript
        {
            PrepareSpellScript(spell_dk_unholy_blight_SpellScript);

            bool Validate(SpellInfo const* /*spellInfo*/) override
            {
                return ValidateSpellInfo({ SPELL_DK_FROST_FEVER, SPELL_DK_BLOOD_PLAGUE });
            }

            void HandleDummy(SpellEffIndex /*effIndex*/)
            {
                GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_FROST_FEVER, true);
                GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_BLOOD_PLAGUE, true);
            }

            void Register() override
            {
                OnEffectHitTarget += SpellEffectFn(spell_dk_unholy_blight_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
            }
        };

        SpellScript* GetSpellScript() const override
        {
            return new spell_dk_unholy_blight_SpellScript();
        }
};

// 49143, 49998, 47541, 206940 - use the cost after spell modifiers exactly once
// per cast, even when a strike deals damage with both weapons.
class spell_dk_runic_power_spent : public SpellScript
{
    PrepareSpellScript(spell_dk_runic_power_spent);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_RUNIC_EMPOWERMENT, SPELL_DK_RUNIC_EMPOWERMENT_RUNE,
            SPELL_DK_RUNIC_CORRUPTION, SPELL_DK_RUNIC_CORRUPTION_REGEN, SPELL_DK_RED_THIRST, SPELL_DK_VAMPIRIC_BLOOD });
    }

    void AfterSpend()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        int32 cost = 0;
        for (SpellPowerCost const& power : GetSpell()->GetPowerCost())
            if (power.Power == POWER_RUNIC_POWER && power.Amount > 0)
                cost += power.Amount;
        if (!cost)
            return;

        if (AuraEffect const* empowerment = player->GetAuraEffect(SPELL_DK_RUNIC_EMPOWERMENT, EFFECT_0))
            if (roll_chance_f(empowerment->GetAmount() * cost / 100.0f))
                player->CastSpell(player, SPELL_DK_RUNIC_EMPOWERMENT_RUNE, true);

        if (AuraEffect const* corruption = player->GetAuraEffect(SPELL_DK_RUNIC_CORRUPTION, EFFECT_1))
            if (roll_chance_f(corruption->GetAmount() * cost / 1000.0f))
            {
                int32 duration = int32(sSpellMgr->AssertSpellInfo(SPELL_DK_RUNIC_CORRUPTION_REGEN)->GetDuration() *
                    player->GetFloatValue(UNIT_FIELD_MOD_HASTE_REGEN));
                if (Aura* regen = player->GetAura(SPELL_DK_RUNIC_CORRUPTION_REGEN))
                    regen->SetDuration(regen->GetDuration() + duration);
                else if (Aura* buff = player->AddAura(SPELL_DK_RUNIC_CORRUPTION_REGEN, player))
                    buff->SetDuration(duration);
            }

        if (player->HasSpell(SPELL_DK_RED_THIRST))
        {
            SpellInfo const* talent = sSpellMgr->AssertSpellInfo(SPELL_DK_RED_THIRST);
            int32 per = talent->GetEffect(EFFECT_1)->CalcValue(player);
            if (per > 0)
                player->GetSpellHistory()->ModifyCooldown(SPELL_DK_VAMPIRIC_BLOOD, -100 * cost * talent->GetEffect(EFFECT_0)->CalcValue(player) / per);
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_runic_power_spent::AfterSpend);
    }
};

// 55233 - Vampiric Blood
class spell_dk_vampiric_blood : public SpellScriptLoader
{
    public:
        spell_dk_vampiric_blood() : SpellScriptLoader("spell_dk_vampiric_blood") { }

        class spell_dk_vampiric_blood_AuraScript : public AuraScript
        {
            PrepareAuraScript(spell_dk_vampiric_blood_AuraScript);

            void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
            {
                amount = GetUnitOwner()->CountPctFromMaxHealth(amount);
            }

            void Register() override
            {
                DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_vampiric_blood_AuraScript::CalculateAmount, EFFECT_1, SPELL_AURA_MOD_INCREASE_HEALTH_2);
            }
        };

        AuraScript* GetAuraScript() const override
        {
            return new spell_dk_vampiric_blood_AuraScript();
        }
};

namespace
{
// Blood

void UpdateOssuary(Unit* owner)
{
    AuraEffect const* threshold = owner->GetAuraEffect(SPELL_DK_OSSUARY, EFFECT_0);
    Aura const* shield = owner->GetAura(SPELL_DK_BONE_SHIELD);
    if (threshold && shield && shield->GetStackAmount() >= threshold->GetAmount())
    {
        if (!owner->HasAura(SPELL_DK_OSSUARY_COST))
            owner->CastSpell(owner, SPELL_DK_OSSUARY_COST, true);
    }
    else
        owner->RemoveAurasDueToSpell(SPELL_DK_OSSUARY_COST);
}

void ConsumeBones(Unit* owner, uint8 count)
{
    Aura* shield = owner->GetAura(SPELL_DK_BONE_SHIELD);
    if (!shield || !count)
        return;

    count = std::min(count, shield->GetStackAmount());
    shield->ModStackAmount(-int32(count));
    if (owner->HasSpell(SPELL_DK_BLOOD_TAP))
    {
        SpellInfo const* tap = sSpellMgr->AssertSpellInfo(SPELL_DK_BLOOD_TAP);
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
        return ValidateSpellInfo({ SPELL_DK_BONE_SHIELD });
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

        if (Aura* shield = caster->GetAura(SPELL_DK_BONE_SHIELD))
            shield->ModStackAmount(count);
        else if (Aura* newShield = caster->AddAura(SPELL_DK_BONE_SHIELD, caster))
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
        return ValidateSpellInfo({ SPELL_DK_BLOOD_TAP, SPELL_DK_OSSUARY, SPELL_DK_OSSUARY_COST, SPELL_DK_SPECTRAL_DEFLECTION });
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
        if (AuraEffect const* spectral = owner->GetAuraEffect(SPELL_DK_SPECTRAL_DEFLECTION, EFFECT_0))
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
        GetTarget()->RemoveAurasDueToSpell(SPELL_DK_OSSUARY_COST);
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
        GetTarget()->RemoveAurasDueToSpell(SPELL_DK_OSSUARY_COST);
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
        return ValidateSpellInfo({ SPELL_DK_BONE_SHIELD, SPELL_DK_BLOOD_TAP });
    }

    SpellCastResult CheckBones()
    {
        return GetCaster()->HasAura(SPELL_DK_BONE_SHIELD) ? SPELL_CAST_OK : SPELL_FAILED_CASTER_AURASTATE;
    }

    void ConvertBones()
    {
        Unit* owner = GetCaster();
        if (Aura const* shield = owner->GetAura(SPELL_DK_BONE_SHIELD))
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

        unit->CastSpell(unit, SPELL_DK_DEATH_AND_DECAY_CLEAVE, true);
        _nextPower = at->GetTimeSinceCreated() + IN_MILLISECONDS;
    }

    void GainPower(Unit* caster)
    {
        if (!_nextPower)
            return;
        while (at->GetTimeSinceCreated() >= _nextPower)
        {
            if (caster->HasAura(SPELL_DK_RAPID_DECOMPOSITION))
                caster->CastSpell(caster, SPELL_DK_RAPID_DECOMPOSITION_POWER, true);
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
        unit->RemoveAurasDueToSpell(SPELL_DK_DEATH_AND_DECAY_CLEAVE, unit->GetGUID());
    }
};

// 206930 - Heartbreaker awards extra power per target of Heart Strike.
class spell_dk_heart_strike : public SpellScript
{
    PrepareSpellScript(spell_dk_heart_strike);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_HEARTBREAKER, SPELL_DK_HEARTBREAKER_ENERGIZE });
    }

    void Heartbreaker(SpellEffIndex /*index*/)
    {
        if (GetCaster()->HasAura(SPELL_DK_HEARTBREAKER))
            GetCaster()->CastSpell(GetCaster(), SPELL_DK_HEARTBREAKER_ENERGIZE, true);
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
        return ValidateSpellInfo({ SPELL_DK_HEART_OF_ICE, SPELL_DK_ICEBOUND_FORTITUDE });
    }

    void Extend()
    {
        if (AuraEffect const* talent = GetCaster()->GetAuraEffect(SPELL_DK_HEART_OF_ICE, EFFECT_0))
            if (Aura* fortitude = GetCaster()->GetAura(SPELL_DK_ICEBOUND_FORTITUDE))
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
            ValidateSpellInfo({ SPELL_DK_DANCING_RUNE_WEAPON_PARRY, SPELL_DK_HEART_STRIKE });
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
        if (GetSpellInfo()->Id == SPELL_DK_DANCING_RUNE_WEAPON)
        {
            owner->CastSpell(owner, SPELL_DK_DANCING_RUNE_WEAPON_PARRY, true);
            weapon->SetBaseAttackTime(BASE_ATTACK, 3500);
            weapon->SetInt32Value(UNIT_FIELD_ATTACK_POWER, int32(owner->GetTotalAttackPowerValue(BASE_ATTACK) / 3));
            weapon->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, 1);
            weapon->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, 1);
            weapon->UpdateDamagePhysical(BASE_ATTACK);
            if (target && weapon->IsValidAttackTarget(target))
                weapon->AI()->AttackStart(target);
            return;
        }

        if (!owner->HasAura(SPELL_DK_DANCING_RUNE_WEAPON_PARRY))
            return;

        if (GetSpellInfo()->Id == SPELL_DK_BLOOD_BOIL)
            target = weapon;
        else if (!target || !weapon->IsValidAttackTarget(target))
            return;
        else if (weapon->GetVictim() != target)
            weapon->AI()->AttackStart(target);

        weapon->CastSpell(target, GetSpellInfo(), true);
        if (GetSpellInfo()->Id == SPELL_DK_HEART_STRIKE)
            owner->EnergizeBySpell(owner, SPELL_DK_HEART_STRIKE, GetEffectInfo(EFFECT_2)->CalcValue(owner) * 10, POWER_RUNIC_POWER);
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
        _remaining = sSpellMgr->AssertSpellInfo(SPELL_DK_BLOODWORM_TIMER)->GetDuration();
    }

    void DoAction(int32 /*action*/) override
    {
        if (_burst)
            return;

        _burst = true;
        me->CastSpell(me, SPELL_DK_BLOODWORM_HEAL, true);
        me->DespawnOrUnsummon(1);
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* owner = me->GetOwner();
        if (!owner || !owner->IsAlive() || _burst)
            return;

        if (AuraEffect const* talent = owner->GetAuraEffect(SPELL_DK_BLOODWORMS, EFFECT_1))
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
        return ValidateSpellInfo({ SPELL_DK_BLOODWORMS, SPELL_DK_BLOODWORM_TIMER });
    }

    void Heal(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        Unit* owner = GetHitUnit();
        int32 pct = sSpellMgr->AssertSpellInfo(SPELL_DK_BLOODWORMS)->GetEffect(EFFECT_2)->CalcValue(owner);
        uint32 amount = CalculatePct(owner->GetMaxHealth() - owner->GetHealth(), pct);
        SetHitHeal(owner->SpellHealingBonusTaken(GetCaster(), GetSpellInfo(), amount, HEAL, GetEffectInfo(index)));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_bloodworm_heal::Heal, EFFECT_1, SPELL_EFFECT_HEAL_PCT);
    }
};

// Frost

// 49184 - Howling Blast
class spell_dk_howling_blast : public SpellScript
{
    PrepareSpellScript(spell_dk_howling_blast);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_FROST_FEVER, SPELL_DK_HOWLING_BLAST_SPLASH, SPELL_DK_RIME });
    }

    void Blast(SpellEffIndex /*index*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        caster->CastSpell(target, SPELL_DK_FROST_FEVER, true);
        if (!caster->HasAura(SPELL_DK_NORTHREND_WINDS))
        {
            SpellCastTargets targets;
            targets.SetUnitTarget(target);
            targets.SetDst(*target);
            caster->CastSpell(targets, sSpellMgr->AssertSpellInfo(SPELL_DK_HOWLING_BLAST_SPLASH), nullptr, TRIGGERED_FULL_MASK);
        }
        caster->RemoveAurasDueToSpell(SPELL_DK_RIME);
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
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_FROST_FEVER, true);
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
        return ValidateSpellInfo({ SPELL_DK_KILLING_MACHINE, SPELL_DK_MURDEROUS_EFFICIENCY, SPELL_DK_MURDEROUS_EFFICIENCY_GAIN });
    }

    void Consume()
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(SPELL_DK_KILLING_MACHINE))
            return;

        caster->RemoveAurasDueToSpell(SPELL_DK_KILLING_MACHINE);
        if (AuraEffect const* talent = caster->GetAuraEffect(SPELL_DK_MURDEROUS_EFFICIENCY, EFFECT_0))
            if (roll_chance_i(talent->GetAmount()))
                caster->CastSpell(caster, SPELL_DK_MURDEROUS_EFFICIENCY_GAIN, true);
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
        return ValidateSpellInfo({ SPELL_DK_RAZORICE, SPELL_DK_SHATTERING_STRIKES, SPELL_DK_ICY_TALONS_SPEED,
            info->GetEffect(EFFECT_1)->TriggerSpell, info->GetEffect(EFFECT_2)->TriggerSpell });
    }

    void CheckRazorice()
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        AuraEffect const* talent = caster->GetAuraEffect(SPELL_DK_SHATTERING_STRIKES, EFFECT_0);
        if (!target || !talent)
            return;

        // Consume this Death Knight's stacks before the two weapon hits
        // can apply new ones. A second Death Knight keeps their own stacks.
        if (Aura* razorice = target->GetAura(SPELL_DK_RAZORICE, caster->GetGUID()))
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
        if (GetCaster()->HasSpell(SPELL_DK_ICY_TALONS))
            GetCaster()->CastSpell(GetCaster(), SPELL_DK_ICY_TALONS_SPEED, true);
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
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_DK_PILLAR_OF_FROST, -100 * effect->GetAmount());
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
        return GetTarget()->HasAura(SPELL_DK_PILLAR_OF_FROST);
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
        return ValidateSpellInfo({ SPELL_DK_ABOMINATIONS_MIGHT_STUN, SPELL_DK_ABOMINATIONS_MIGHT_DAZE });
    }

    void KnockDown(AuraEffect const* /*effect*/, ProcEventInfo& event)
    {
        PreventDefaultAction();
        if (Unit* victim = event.GetProcTarget())
        {
            if (Creature* creature = victim->ToCreature())
                if (creature->isWorldBoss() || creature->IsDungeonBoss())
                    return;
            GetTarget()->CastSpell(victim, victim->IsPlayer() ? SPELL_DK_ABOMINATIONS_MIGHT_DAZE : SPELL_DK_ABOMINATIONS_MIGHT_STUN, true);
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
        return ValidateSpellInfo({ SPELL_DK_REMORSELESS_WINTER_SLOW, SPELL_DK_WINTER_IS_COMING,
            SPELL_DK_WINTER_IS_COMING_COUNT, SPELL_DK_WINTER_IS_COMING_STUN });
    }

    void Slow()
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DK_REMORSELESS_WINTER_SLOW, true);
    }

    void Count(SpellEffIndex /*index*/)
    {
        Unit* caster = GetCaster();
        AuraEffect const* required = caster->GetAuraEffect(SPELL_DK_WINTER_IS_COMING, EFFECT_0);
        if (!required || !caster->HasAura(SPELL_DK_PILLAR_OF_FROST))
            return;

        Unit* target = GetHitUnit();
        if (target->HasAura(SPELL_DK_WINTER_IS_COMING_STUN, caster->GetGUID()))
            return;

        caster->CastSpell(target, SPELL_DK_WINTER_IS_COMING_COUNT, true);
        if (Aura* count = target->GetAura(SPELL_DK_WINTER_IS_COMING_COUNT, caster->GetGUID()))
            if (count->GetStackAmount() >= required->GetAmount())
            {
                count->Remove();
                caster->CastSpell(target, SPELL_DK_WINTER_IS_COMING_STUN, true);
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
            _caster->CastSpell(targets, sSpellMgr->AssertSpellInfo(SPELL_DK_GLACIAL_ADVANCE_DAMAGE), nullptr, TRIGGERED_FULL_MASK);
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
        return info->GetEffect(EFFECT_0)->MaxRadiusEntry && ValidateSpellInfo({ SPELL_DK_GLACIAL_ADVANCE_DAMAGE });
    }

    void Advance(SpellEffIndex /*index*/)
    {
        Unit* caster = GetCaster();
        float spacing = sSpellMgr->AssertSpellInfo(SPELL_DK_GLACIAL_ADVANCE_DAMAGE)->GetEffect(EFFECT_0)->CalcRadius(caster);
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

// Unholy

// 77575 - Outbreak
class spell_dk_outbreak : public SpellScript
{
    PrepareSpellScript(spell_dk_outbreak);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_DK_OUTBREAK_MIASMA });
    }

    void Apply(SpellEffIndex)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_OUTBREAK_MIASMA, true);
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
        return ValidateSpellInfo({ SPELL_DK_OUTBREAK_SPREAD });
    }

    void Spread(AuraEffect const* effect)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_DK_OUTBREAK_SPREAD, true, nullptr, effect);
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
        return ValidateSpellInfo({ SPELL_DK_VIRULENT_PLAGUE, SPELL_DK_DEBILITATING_INFESTATION, SPELL_DK_INFESTATION_SLOW });
    }

    void Infect(SpellEffIndex)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        caster->CastSpell(target, SPELL_DK_VIRULENT_PLAGUE, TriggerCastFlags(TRIGGERED_FULL_MASK | TRIGGERED_DONT_RESET_PERIODIC_TIMER));
        if (caster->HasAura(SPELL_DK_DEBILITATING_INFESTATION))
        {
            int32 slow = sSpellMgr->AssertSpellInfo(SPELL_DK_INFESTATION_SLOW)->GetEffect(EFFECT_0)->CalcValue(caster);
            caster->CastCustomSpell(SPELL_DK_INFESTATION_SLOW, SPELLVALUE_BASE_POINT0, -std::abs(slow), target, true);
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
        return info->GetEffect(EFFECT_1) && ValidateSpellInfo({ SPELL_DK_VIRULENT_ERUPTION });
    }

    void Tick(AuraEffect const* effect)
    {
        if (Unit* caster = GetCaster())
            if (roll_chance_i(GetSpellInfo()->GetEffect(EFFECT_1)->CalcValue(caster)))
                caster->CastSpell(GetTarget(), SPELL_DK_VIRULENT_ERUPTION, true, nullptr, effect);
    }

    void Death(AuraEffect const* effect, AuraEffectHandleModes)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH)
            if (Unit* caster = GetCaster())
                caster->CastSpell(GetTarget(), SPELL_DK_VIRULENT_ERUPTION, true, nullptr, effect);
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
        return ValidateSpellInfo({ SPELL_DK_VIRULENT_PLAGUE, SPELL_DK_EPIDEMIC_DAMAGE, SPELL_DK_EPIDEMIC_SPLASH });
    }

    void Flare(SpellEffIndex)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (target->HasAura(SPELL_DK_VIRULENT_PLAGUE, caster->GetGUID()))
        {
            caster->CastSpell(target, SPELL_DK_EPIDEMIC_SPLASH, true);
            caster->CastSpell(target, SPELL_DK_EPIDEMIC_DAMAGE, true);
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
        return ValidateSpellInfo({ SPELL_DK_PESTILENT_PUSTULES_RUNE });
    }

    void Register() override { }

    int32 _bursts = 0;

public:
    void CountBurst()
    {
        if (++_bursts >= GetEffect(EFFECT_0)->GetAmount())
        {
            _bursts = 0;
            GetUnitOwner()->CastSpell(GetUnitOwner(), SPELL_DK_PESTILENT_PUSTULES_RUNE, true);
        }
    }
};

void AddWounds(Unit* caster, Unit* target, int32 count)
{
    // Recasting a stackable aura already adds one stack in the core.
    if (Aura* wounds = target->GetAura(SPELL_DK_FESTERING_WOUND, caster->GetGUID()))
        wounds->ModStackAmount(count);
    else
        caster->CastCustomSpell(SPELL_DK_FESTERING_WOUND, SPELLVALUE_AURA_STACK, count, target, true);
}

void BurstWounds(Unit* caster, Unit* target, uint8 count, bool onDeath = false)
{
    if (!onDeath)
    {
        Aura* wounds = target->GetAura(SPELL_DK_FESTERING_WOUND, caster->GetGUID());
        if (!wounds)
            return;

        // Consume first. A killing blow may also burst the remaining stacks.
        count = std::min(count, wounds->GetStackAmount());
        wounds->ModStackAmount(-count);
    }

    for (uint8 i = 0; i < count; ++i)
    {
        if (caster->HasAura(SPELL_DK_BURSTING_SORES))
            caster->CastSpell(target, SPELL_DK_BURSTING_SORES_DAMAGE, true);

        // A live target triggers 197147 from the wound damage. On death
        // there is no damage event to trigger the resource gain.
        if (target->IsAlive())
            caster->CastSpell(target, SPELL_DK_FESTERING_WOUND_DAMAGE, true);
        else
            caster->CastSpell(caster, SPELL_DK_FESTERING_WOUND_POWER, true);

        if (Aura* talent = caster->GetAura(SPELL_DK_PESTILENT_PUSTULES))
            if (auto* progress = talent->GetScript<spell_dk_pestilent_pustules>("spell_dk_pestilent_pustules"))
                progress->CountBurst();

        if (caster->HasAura(SPELL_DK_UNHOLY_FRENZY))
        {
            if (Aura* frenzy = caster->GetAura(SPELL_DK_UNHOLY_FRENZY_SPEED))
                frenzy->SetDuration(std::min(25 * IN_MILLISECONDS, frenzy->GetDuration() + frenzy->GetMaxDuration()));
            else
                caster->CastSpell(caster, SPELL_DK_UNHOLY_FRENZY_SPEED, true);
        }
    }
}

// 194310 - Festering Wound
class spell_dk_festering_wound : public AuraScript
{
    PrepareAuraScript(spell_dk_festering_wound);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_DK_FESTERING_WOUND_DAMAGE, SPELL_DK_FESTERING_WOUND_POWER,
            SPELL_DK_BURSTING_SORES, SPELL_DK_BURSTING_SORES_DAMAGE, SPELL_DK_PESTILENT_PUSTULES,
            SPELL_DK_UNHOLY_FRENZY, SPELL_DK_UNHOLY_FRENZY_SPEED });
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
        return ValidateSpellInfo({ SPELL_DK_FESTERING_WOUND });
    }

    void Wound(SpellEffIndex)
    {
        AddWounds(GetCaster(), GetHitUnit(), GetSpellInfo()->Id == SPELL_DK_FESTERING_STRIKE ? GetEffectValue() : 2);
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
        return ValidateSpellInfo({ SPELL_DK_DEATH_AND_DECAY_CLEAVE, SPELL_DK_FESTERING_WOUND });
    }

    void RestrictCleave(std::list<WorldObject*>& targets)
    {
        if (GetCaster()->HasAura(SPELL_DK_DEATH_AND_DECAY_CLEAVE))
            return;

        ObjectGuid primary = GetSpell()->m_targets.GetOrigUnitTargetGUID();
        targets.remove_if([primary](WorldObject const* target) { return target->GetGUID() != primary; });
    }

    void Burst()
    {
        if (GetSpellInfo()->Id != SPELL_DK_SCOURGE_STRIKE_SHADOW && GetHitUnit())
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
            case SPELL_DK_FESTERING_STRIKE:
                AddWounds(GetTarget(), event.GetActionTarget(), effect->GetAmount());
                break;
            case SPELL_DK_SCOURGE_STRIKE:
            case SPELL_DK_SCOURGE_STRIKE_SHADOW:
                BurstWounds(GetTarget(), event.GetActionTarget(), GetEffect(EFFECT_1)->GetAmount());
                break;
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_castigator::Critical, EFFECT_0, SPELL_AURA_DUMMY);
    }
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
                return ValidateSpellInfo({ command.Normal, command.Transformed, SPELL_DK_DARK_TRANSFORMATION });

        return false;
    }

    void Command(SpellEffIndex)
    {
        Unit* pet = GetCaster();
        for (PetCommand const& command : UnholyCommands)
            if (GetSpellInfo()->Id == command.Button)
            {
                pet->CastSpell(GetHitUnit(), pet->HasAura(SPELL_DK_DARK_TRANSFORMATION) ? command.Transformed : command.Normal, true);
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
        return ValidateSpellInfo({ SPELL_DK_DEATH_GRIP_JUMP, SPELL_DK_FLESH_HOOK_ROOT, SPELL_DK_PILLAR_OF_FROST });
    }

    void Pull(SpellEffIndex)
    {
        Unit* pet = GetCaster();
        Unit* target = GetHitUnit();
        Creature* creature = target->ToCreature();
        if (target->IsInFlight() || target->GetVehicle() || target->HasUnitState(UNIT_STATE_ROOT) ||
            target->HasAura(SPELL_DK_PILLAR_OF_FROST) || (creature && (creature->isWorldBoss() || creature->IsDungeonBoss())) ||
            target->IsImmunedToSpellEffect(sSpellMgr->AssertSpellInfo(SPELL_DK_DEATH_GRIP_JUMP), EFFECT_0, pet))
        {
            pet->CastSpell(target, SPELL_DK_DEATH_GRIP_JUMP, true);
            return;
        }

        target->CastSpell(pet, SPELL_DK_DEATH_GRIP_JUMP, true);
        if (GetSpellInfo()->Id == SPELL_DK_FLESH_HOOK_IMPACT)
            pet->CastSpell(target, SPELL_DK_FLESH_HOOK_ROOT, true);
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
        return ValidateSpellInfo({ SPELL_DK_RAISE_SKULKER });
    }

    void Learn(AuraEffect const*, AuraEffectHandleModes)
    {
        Unit* owner = GetTarget();
        if (Guardian* pet = owner->GetGuardianPet())
            if (pet->IsAlive() && (pet->IsPetGhoul() || pet->IsPetAbomination()))
                owner->CastSpell(owner, SPELL_DK_RAISE_SKULKER, true);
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
            !owner->IsAlive() || !owner->HasAura(SPELL_DK_ALL_WILL_SERVE))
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
            !me->IsWithinDistInMap(target, sSpellMgr->AssertSpellInfo(SPELL_DK_SKULKER_SHOT)->GetMaxRange()))
            return;

        // Guardians normally only calculate a melee weapon. Skulker Shot
        // uses the ranged weapon and inherits attack power from the knight.
        _shotTimer = me->GetCreatureTemplate()->RangeAttackTime;
        float damage = owner->GetTotalAttackPowerValue(BASE_ATTACK) * 2.3f / 3.5f * _shotTimer / IN_MILLISECONDS;
        me->SetFloatValue(UNIT_FIELD_MINRANGEDDAMAGE, damage);
        me->SetFloatValue(UNIT_FIELD_MAXRANGEDDAMAGE, damage);
        me->SetFacingToObject(target);
        me->CastSpell(target, SPELL_DK_SKULKER_SHOT, false);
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

void AddSC_deathknight_spell_scripts()
{
    new spell_dk_advantage_t10_4p();
    new spell_dk_anti_magic_shell();
    new spell_dk_army_transform();
    new spell_dk_blood_boil();
    new spell_dk_death_and_decay();
    new spell_dk_death_coil();
    new spell_dk_death_gate();
    new spell_dk_death_grip_initial();
    RegisterSpellScript(spell_dk_death_grip_jump);
    RegisterSpellScript(spell_dk_runic_power_spent);
    new spell_dk_death_pact();
    new spell_dk_death_strike();
    new spell_dk_ghoul_explode();
    new spell_dk_mark_of_blood();
    new spell_dk_necrosis();
    new spell_dk_pet_geist_transform();
    new spell_dk_pet_skeleton_transform();
    new spell_dk_pvp_4p_bonus();
    new spell_dk_raise_dead();
    new spell_dk_unholy_blight();
    new spell_dk_vampiric_blood();

    // Blood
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

    // Unholy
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

    // Frost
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
