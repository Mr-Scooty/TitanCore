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

#include "broken_shore.h"
#include "legion_scenario.h"
#include "Creature.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "Vehicle.h"

using namespace BrokenShore;
using namespace LegionIntro;

namespace
{
    enum CombatSpells : uint32
    {
        SPELL_THROW_WATER_BUCKET = 217784,
        SPELL_EMPOWER_SPIRE    = 185257,
        SPELL_LEAPING_RUSH     = 131942,
        SPELL_FEL_SMASH        = 218620,
        SPELL_FEL_ERUPTION     = 218621,
        SPELL_FEL_WHIRLWIND    = 218622,
        SPELL_FEL_CRACK        = 200465,
        SPELL_SUMMON_INFERNAL  = 183956,
        SPELL_CHAOS_SHIELD     = 181545,
        SPELL_BEAM_TO_PORTAL   = 182435,
        SPELL_CHAOS_BOLT       = 211571,
        SPELL_ERUPTING_SLAM    = 183707,
        SPELL_FELFIRE_BOLT     = 180327,
        SPELL_FEL_STOMP        = 213279,
        SPELL_FEL_IMMOLATION   = 218765,
        SPELL_SHADOW_TORRENT   = 183378,
        SPELL_SHADOW_REND      = 203109,
        SPELL_FEL_RAIN         = 218760,
        SPELL_SHADOW_VOLLEY    = 207422,
        SPELL_SLUMBER_FOG      = 217003,
        SPELL_CARRION_SWARM    = 224981,
        SPELL_FEL_SLAGBLAST    = 181947,
        SPELL_IMMOLATING_BLAST = 203609,
        SPELL_ARCANE_BITE      = 182566,
        SPELL_MANA_RAGE        = 204337,
        SPELL_SHADOW_BOLT      = 183345,
        SPELL_CORRUPTION       = 202833,
        SPELL_UNHOLY_FRENZY    = 202419,
        SPELL_DEFILED_CONSECRATION = 202703,
        SPELL_SHADOWSTRIKE     = 202821,
        SPELL_BROKEN_MIND      = 219963,
        SPELL_THE_MAW_MUST_FEED = 215377,
        SPELL_WHIRLWIND        = 41056,
        SPELL_THUNDERCLAP      = 84622,
        SPELL_ZAPMASTER        = 183621,
        SPELL_SHOOT            = 185857,
        SPELL_ARCANE_MISSILES  = 191293,
        SPELL_FROSTFIRE_BOLT   = 199219,
        SPELL_GILNEAN_RUSH     = 200396,
        SPELL_SHIELD_BLOCK     = 32587,
        SPELL_GLACIAL_SPIKE    = 199509,
        SPELL_SWIPE            = 200397,
        SPELL_WORGEN_FORM      = 199256,
        SPELL_THREAT_5000      = 222584,
        SPELL_FOR_THE_ALLIANCE = 185265
    };

    enum CombatEvents : uint32
    {
        EVENT_ATTACK = 1,
        EVENT_RALLY,
        EVENT_RUSH,
        EVENT_FROSTFIRE_BOLT
    };

    Position const FlightPath[] =
    {
        { 597.365f, 2124.12f, 47.3725f },
        { 568.061f, 2160.46f, 46.8529f },
        { 540.606f, 2192.85f, 46.1805f },
        { 517.568f, 2205.12f, 42.3262f },
        { 535.924f, 2202.01f, 50.6781f },
        { 613.179f, 2085.18f, 43.0993f }
    };
    Position const ArganothLanding = { 499.253f, 2078.93f, 0.845f, 3.89f };

    // NPCs can skirmish while the expedition is elsewhere, but the player
    // (or a controlled unit) must be involved to finish any encounter.
    void LimitSkirmishDamage(Creature* victim, Unit* attacker, uint32& damage)
    {
        if (attacker && !attacker->GetCharmerOrOwnerPlayerOrPlayerItself() && victim->HealthBelowPctDamaged(15, damage))
            damage = 0;
    }
}

// Only the survivors on the wreck use this script. The same officers
// aboard the moving ship are still directing the landing.
struct npc_broken_shore_crew : public NullCreatureAI
{
    explicit npc_broken_shore_crew(Creature* creature) : NullCreatureAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        if (me->GetEntry() == NPC_ANGELICA || me->GetEntry() == NPC_TIDESONG)
        {
            DoCastSelf(SPELL_THROW_WATER_BUCKET);
            _timer = urand(3500, 5500);
            return;
        }

        // Run buckets along the deck. This ship is a game object above
        // the beach, so the terrain underneath is not a valid path.
        if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() == POINT_MOTION_TYPE)
            return;

        if (_atFire)
            DoCastSelf(SPELL_THROW_WATER_BUCKET);

        Position const water = { 441.903f, 2010.69f, 4.233f };
        Position const fire = { 430.415f, 2032.63f, 4.506f };
        me->GetMotionMaster()->MovePoint(1, _atFire ? water : fire, false);
        _atFire = !_atFire;
        _timer = 5000;
    }

private:
    uint32 _timer = urand(300, 1400);
    bool _atFire = true;
};

struct npc_broken_shore_casualty : public NullCreatureAI
{
    explicit npc_broken_shore_casualty(Creature* creature) : NullCreatureAI(creature)
    {
        me->SetStandState(UNIT_STAND_STATE_DEAD);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
        me->SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH);
    }
};

struct npc_broken_shore_crystal : public NullCreatureAI
{
    explicit npc_broken_shore_crystal(Creature* creature) : NullCreatureAI(creature) { }

    void Reset() override
    {
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
        _check = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* vehicle = me->GetVehicleBase();
        if (!vehicle)
            return;

        // The next area can already be loaded during the previous step.
        if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC))
        {
            if (_check <= diff)
            {
                _check = 500;
                if (InstanceScript* script = me->GetInstanceScript())
                    if (FindAnchorObjective(vehicle, script->GetData(DATA_STORY_STEP)))
                        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
            }
            else
                _check -= diff;
        }

        // The visual's periodic trigger needs a channel caster. Applying
        // the aura directly does not start the channel.
        if (!me->HasUnitState(UNIT_STATE_CASTING))
            me->CastSpell(me, SPELL_EMPOWER_SPIRE, false);
    }

private:
    uint32 _check = 0;
};

struct npc_broken_shore_spire : public NullCreatureAI
{
    explicit npc_broken_shore_spire(Creature* creature) : NullCreatureAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (_rotate <= diff)
        {
            me->GetMotionMaster()->MoveRotate(20000, ROTATE_DIRECTION_LEFT);
            _rotate = 30000;
        }
        else
            _rotate -= diff;

        if (me->HasUnitState(UNIT_STATE_ROTATING))
            if (Vehicle* vehicle = me->GetVehicleKit())
                vehicle->RelocatePassengers();
    }

private:
    uint32 _rotate = 500;
};

struct npc_broken_shore_shielded_anchor : public NullCreatureAI
{
    explicit npc_broken_shore_shielded_anchor(Creature* creature) : NullCreatureAI(creature) { }

    void Reset() override
    {
        _guard.Clear();
        _linked = false;
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        _timer = 200;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        _timer = 500;

        InstanceScript* script = me->GetInstanceScript();
        if (!script)
            return;

        // Each guard channels only into the adjacent anchor. Killing a
        // different guard must not make all four anchors vulnerable.
        if (!_linked)
        {
            _linked = true;
            if (Creature* guard = me->FindNearestCreature(NPC_EREDAR_CHAOS_GUARD, 12.0f))
            {
                _guard = guard->GetGUID();
                guard->AddAura(SPELL_CHAOS_SHIELD, me);
            }
            if (Creature* portal = me->FindNearestCreature(NPC_PORTAL_FOCUS, 65.0f))
                me->CastSpell(portal, SPELL_BEAM_TO_PORTAL, true);
        }

        uint32 step = script->GetData(DATA_STORY_STEP);
        if (step != (me->GetPositionY() > 2400.0f ? DESTROY_THE_PORTAL : RAZE_THE_BLACK_CITY))
            return;

        if (Creature* guard = ObjectAccessor::GetCreature(*me, _guard))
            if (guard->IsAlive())
                return;

        me->RemoveAurasDueToSpell(SPELL_CHAOS_SHIELD);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
    }

private:
    ObjectGuid _guard;
    bool _linked = false;
    uint32 _timer = 200;
};

struct npc_broken_shore_demon : public ScriptedAI
{
    explicit npc_broken_shore_demon(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _rotation = 0;
        if (me->GetEntry() == NPC_ENSLAVED_DAWNBRINGER)
            DoCastSelf(SPELL_BROKEN_MIND, true);
    }

    bool CanAIAttack(Unit const* target) const override
    {
        return !target->HasAura(SPELL_STAGE_TWO_SCENE) && !target->HasAura(SPELL_STAGE_THREE_SCENE);
    }

    void EnterCombat(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ATTACK, me->GetEntry() == NPC_DREADHOUND ? 500 : 5500);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        LimitSkirmishDamage(me, attacker, damage);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_ATTACK)
        {
            ++_rotation;
            switch (me->GetEntry())
            {
                case NPC_DREADHOUND:
                case NPC_BURNING_TERRORHOUND:
                    DoCastVictim(SPELL_LEAPING_RUSH);
                    break;
                case NPC_FEL_LORD_KURDUZ:
                case NPC_FEL_LORD_DUKAZ:
                case NPC_FEL_LORD_ZARNOZ:
                case NPC_FEL_LORD_RAKAZ:
                    DoCastAOE(SPELL_FEL_SMASH);
                    break;
                case NPC_FEL_LORD_RAKKAN:
                    DoCastAOE(SPELL_FEL_WHIRLWIND);
                    break;
                case NPC_FEL_LORD_ZARDAK:
                case NPC_BURNING_SENTRY:
                case NPC_KROSUS_SENTRY:
                    DoCastAOE(SPELL_FEL_ERUPTION);
                    break;
                case NPC_EREDAR_CHAOS_GUARD:
                    DoCastVictim(SPELL_CHAOS_BOLT);
                    break;
                case NPC_MOARG_PAINBRINGER:
                case NPC_CITY_PAINBRINGER:
                case NPC_SPINEBREAKER:
                    DoCastAOE(SPELL_ERUPTING_SLAM);
                    break;
                case NPC_FELFIRE_IMP:
                    DoCastVictim(SPELL_FELFIRE_BOLT);
                    break;
                case NPC_FELGUARD_INVADER:
                    DoCastAOE(SPELL_FEL_STOMP);
                    break;
                case NPC_INFERNAL_SIEGEBREAKER:
                    DoCastSelf(SPELL_FEL_IMMOLATION);
                    break;
                case NPC_SOULBOUND_DESTRUCTOR:
                    DoCastSelf(_rotation % 2 ? SPELL_SHADOW_REND : SPELL_SHADOW_TORRENT);
                    break;
                case NPC_MOTHER_VIRILA:
                    DoCastSelf(SPELL_FEL_RAIN);
                    break;
                case NPC_BAELINAR:
                case NPC_ANOSTRONOTH:
                case NPC_VARUDIS:
                case NPC_MALIFICUS:
                    DoCastAOE(_rotation % 3 == 0 ? SPELL_SLUMBER_FOG : _rotation % 3 == 1 ? SPELL_SHADOW_VOLLEY : SPELL_CARRION_SWARM);
                    break;
                case NPC_FELSLAG_IMP:
                    DoCastVictim(_rotation % 2 ? SPELL_IMMOLATING_BLAST : SPELL_FEL_SLAGBLAST);
                    break;
                case NPC_GRINNING_SHADOWSTALKER:
                    if (_rotation % 2)
                        DoCastVictim(SPELL_ARCANE_BITE);
                    else
                        DoCastSelf(SPELL_MANA_RAGE);
                    break;
                case NPC_SHADOWSTALKER:
                    DoCastVictim(SPELL_ARCANE_BITE);
                    break;
                case NPC_FELSTALKER_DREADHOUND:
                    DoCastVictim(SPELL_THE_MAW_MUST_FEED);
                    break;
                case NPC_DARK_WORSHIPPER:
                    DoCastVictim(_rotation % 3 ? SPELL_SHADOW_BOLT : SPELL_CORRUPTION);
                    break;
                case NPC_SHADOWSWORN_HARBINGER:
                    if (_rotation % 3 == 1)
                        DoCastSelf(SPELL_DEFILED_CONSECRATION);
                    else if (_rotation % 3 == 2)
                        DoCastAOE(SPELL_SHADOWSTRIKE);
                    else
                        DoCastSelf(SPELL_UNHOLY_FRENZY);
                    break;
                default:
                    break;
            }
            bool caster = me->GetEntry() == NPC_EREDAR_CHAOS_GUARD || me->GetEntry() == NPC_FELFIRE_IMP ||
                me->GetEntry() == NPC_DARK_WORSHIPPER || me->GetEntry() == NPC_FELSLAG_IMP;
            _events.ScheduleEvent(EVENT_ATTACK, caster ? 4000 : urand(9000, 14000));
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    uint32 _rotation = 0;
};

struct npc_broken_shore_alliance : public ScriptedAI
{
    explicit npc_broken_shore_alliance(Creature* creature) : ScriptedAI(creature) { }

    bool CanAIAttack(Unit const* target) const override
    {
        // The leaders hold Krosus at the water's edge. Keep the infantry
        // free to defend the bank against the sentries and felblazes.
        return target->GetEntry() != NPC_KROSUS || me->GetEntry() == NPC_VARIAN || me->GetEntry() == NPC_GENN ||
            me->GetEntry() == NPC_JAINA || me->GetEntry() == NPC_MEKKATORQUE;
    }

    void AttackStart(Unit* target) override
    {
        if (target && target->GetEntry() == NPC_KROSUS)
            AttackStartNoMove(target);
        else if (IsRanged())
            AttackStartCaster(target, 18.0f);
        else
            ScriptedAI::AttackStart(target);
    }

    void Reset() override
    {
        _events.Reset();
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        LimitSkirmishDamage(me, attacker, damage);
    }

    void EnterCombat(Unit* /*who*/) override
    {
        _events.Reset();
        switch (me->GetEntry())
        {
            case NPC_JAINA:
                DoCastSelf(SPELL_THREAT_5000, true);
                _events.ScheduleEvent(EVENT_ATTACK, 3000);
                break;
            case NPC_GENN:
                if (!me->HasAura(SPELL_WORGEN_FORM))
                    DoCastSelf(SPELL_WORGEN_FORM, true);
                DoCastSelf(SPELL_THREAT_5000, true);
                _events.ScheduleEvent(EVENT_ATTACK, 11000);
                _events.ScheduleEvent(EVENT_RALLY, 8000);
                break;
            case NPC_KIRIN_TOR_MAGE:
            case NPC_KIRIN_TOR_MAGE_2:
                _events.ScheduleEvent(EVENT_ATTACK, 1000);
                _events.ScheduleEvent(EVENT_FROSTFIRE_BOLT, 6000);
                break;
            case NPC_GILNEAN_GUARD:
            case NPC_GILNEAN_GUARD_2:
            case NPC_GILNEAN_GUARD_3:
            case NPC_GILNEAN_GUARD_4:
                _events.ScheduleEvent(EVENT_RUSH, 500);
                _events.ScheduleEvent(EVENT_ATTACK, 1500);
                break;
            case NPC_GNOMEREGAN_TINKERER:
            case NPC_GNOMEREGAN_TINKERER_2:
                _events.ScheduleEvent(EVENT_ATTACK, 2000);
                break;
            case NPC_VARIAN:
            case NPC_MEKKATORQUE:
            case NPC_STORMWIND_KNIGHT:
            case NPC_STORMWIND_KNIGHT_2:
                _events.ScheduleEvent(EVENT_ATTACK, urand(2500, 5000));
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_RALLY:
                DoCastSelf(SPELL_FOR_THE_ALLIANCE);
                _events.ScheduleEvent(EVENT_RALLY, 30000);
                break;
            case EVENT_RUSH:
                DoCastVictim(SPELL_GILNEAN_RUSH);
                _events.ScheduleEvent(EVENT_RUSH, urand(10000, 20000));
                break;
            case EVENT_FROSTFIRE_BOLT:
                DoCastVictim(SPELL_FROSTFIRE_BOLT);
                _events.ScheduleEvent(EVENT_FROSTFIRE_BOLT, 8000);
                break;
            case EVENT_ATTACK:
                switch (me->GetEntry())
                {
                    case NPC_GENN:
                        DoCastVictim(SPELL_SWIPE);
                        _events.ScheduleEvent(EVENT_ATTACK, 11000);
                        break;
                    case NPC_JAINA:
                        DoCastVictim(SPELL_GLACIAL_SPIKE);
                        _events.ScheduleEvent(EVENT_ATTACK, 3000);
                        break;
                    case NPC_KIRIN_TOR_MAGE:
                    case NPC_KIRIN_TOR_MAGE_2:
                        DoCastVictim(SPELL_ARCANE_MISSILES);
                        _events.ScheduleEvent(EVENT_ATTACK, 8000);
                        break;
                    case NPC_GILNEAN_GUARD:
                    case NPC_GILNEAN_GUARD_2:
                    case NPC_GILNEAN_GUARD_3:
                    case NPC_GILNEAN_GUARD_4:
                        DoCastVictim(SPELL_SWIPE);
                        _events.ScheduleEvent(EVENT_ATTACK, urand(5000, 8000));
                        break;
                    case NPC_VARIAN:
                        DoCastSelf(SPELL_WHIRLWIND);
                        _events.ScheduleEvent(EVENT_ATTACK, 6000);
                        break;
                    case NPC_MEKKATORQUE:
                        DoCastAOE(SPELL_THUNDERCLAP);
                        _events.ScheduleEvent(EVENT_ATTACK, 6000);
                        break;
                    case NPC_GNOMEREGAN_TINKERER:
                    case NPC_GNOMEREGAN_TINKERER_2:
                        DoCastVictim(SPELL_ZAPMASTER);
                        _events.ScheduleEvent(EVENT_ATTACK, urand(2000, 3000));
                        break;
                    case NPC_STORMWIND_KNIGHT:
                    case NPC_STORMWIND_KNIGHT_2:
                        DoCastSelf(SPELL_SHIELD_BLOCK);
                        _events.ScheduleEvent(EVENT_ATTACK, 6000);
                        break;
                    default:
                        break;
                }
                break;
            default:
                break;
        }
        if (me->GetEntry() == NPC_IRONFORGE_CANNONEER)
            DoSpellAttackIfReady(SPELL_SHOOT);
        else if (!IsRanged())
            DoMeleeAttackIfReady();
    }

private:
    bool IsRanged() const
    {
        switch (me->GetEntry())
        {
            case NPC_KIRIN_TOR_MAGE:
            case NPC_KIRIN_TOR_MAGE_2:
            case NPC_IRONFORGE_CANNONEER:
            case NPC_GNOMEREGAN_TINKERER:
            case NPC_GNOMEREGAN_TINKERER_2:
                return true;
            default:
                return false;
        }
    }

    EventMap _events;
};

struct npc_broken_shore_arganoth : public ScriptedAI
{
    explicit npc_broken_shore_arganoth(Creature* creature) : ScriptedAI(creature), _summons(me)
    {
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->SetReactState(REACT_PASSIVE);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
    }

    enum Actions : uint32
    {
        EVENT_FLY = 1,
        POINT_PATROL,
        POINT_LAND,
        EVENT_CRACK,
        EVENT_INFERNALS,
        EVENT_TAUNT
    };

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
        _wounded = false;
        if (!_descending)
            _events.ScheduleEvent(EVENT_FLY, 500);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_LAND || _descending)
            return;

        _descending = true;
        _events.Reset();
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveLand(POINT_LAND, ArganothLanding);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_PATROL && !_descending)
            _events.ScheduleEvent(EVENT_FLY, 1);
        else if (type == EFFECT_MOTION_TYPE && id == POINT_LAND)
        {
            me->SetHomePosition(ArganothLanding);
            me->SetCanFly(false);
            me->SetDisableGravity(false);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            me->SetReactState(REACT_AGGRESSIVE);
            me->GetInstanceScript()->SetData(DATA_STORY_DIALOGUE, CONVERSATION_LANDING);
        }
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
        if (Unit* victim = me->GetVictim())
            summon->AI()->AttackStart(victim);
    }

    void EnterCombat(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_CRACK, 8000);
        _events.ScheduleEvent(EVENT_TAUNT, 9000);
        _events.ScheduleEvent(EVENT_INFERNALS, 13000);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        LimitSkirmishDamage(me, attacker, damage);
        if (!_wounded && damage < me->GetHealth() && me->HealthBelowPctDamaged(25, damage))
        {
            _wounded = true;
            me->GetInstanceScript()->SetData(DATA_STORY_DIALOGUE, CONVERSATION_WOUNDED);
        }
    }

    void JustDied(Unit* /*who*/) override
    {
        _summons.DespawnAll();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_descending && !UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_FLY:
                me->GetMotionMaster()->MovePoint(POINT_PATROL, FlightPath[_waypoint], false);
                _waypoint = (_waypoint + 1) % std::size(FlightPath);
                return;
            case EVENT_CRACK:
                DoCastAOE(SPELL_FEL_CRACK);
                _events.ScheduleEvent(EVENT_CRACK, 8000);
                break;
            case EVENT_TAUNT:
                me->GetInstanceScript()->SetData(DATA_STORY_DIALOGUE, CONVERSATION_INFERNALS);
                break;
            case EVENT_INFERNALS:
                DoCastSelf(SPELL_SUMMON_INFERNAL);
                _events.ScheduleEvent(EVENT_INFERNALS, 13000);
                break;
            default:
                break;
        }

        if (_descending)
            DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    SummonList _summons;
    bool _descending = false;
    bool _wounded = false;
    uint32 _waypoint = 0;
};

void AddSC_broken_shore_combat()
{
    RegisterCreatureAI(npc_broken_shore_crew);
    RegisterCreatureAI(npc_broken_shore_casualty);
    RegisterCreatureAI(npc_broken_shore_crystal);
    RegisterCreatureAI(npc_broken_shore_spire);
    RegisterCreatureAI(npc_broken_shore_shielded_anchor);
    RegisterCreatureAI(npc_broken_shore_demon);
    RegisterCreatureAI(npc_broken_shore_alliance);
    RegisterCreatureAI(npc_broken_shore_arganoth);
}
