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

#include "legion_intro.h"
#include "Creature.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"

namespace
{
    enum Defenders : uint32
    {
        NPC_FROST_GUARDIAN          = 113528,
        NPC_SUNREAVER_MAGE          = 113530,
        NPC_SILVER_COVENANT_MAGE    = 113531,
        NPC_VIOLET_HOLD_GUARD       = 113558,
        NPC_FIRE_GUARDIAN           = 114325,
        NPC_ARCANE_GUARDIAN         = 114326,

        SPELL_FIREBALL              = 171764,
        SPELL_FROSTBOLT             = 183081,
        SPELL_CONE_OF_COLD          = 79571,
        SPELL_GUARDIAN_FIREBALL     = 79854,
        SPELL_BLAST_WAVE            = 79857,
        SPELL_ARCANE_MISSILES       = 183075,
        SPELL_ARCANE_BARRAGE        = 224564,
        SPELL_ARCANE_EXPLOSION      = 32614
    };

    enum Invaders : uint32
    {
        NPC_DOOMGUARD_DESTROYER     = 114398,
        NPC_DOOMBRINGER             = 114400,
        NPC_DOOMGUARD_FIREBRAND     = 114401,
        NPC_FELFIRE_IMP             = 114403,
        NPC_BLAZING_IMP             = 114404,
        NPC_SHADOWFLAME_IMP         = 114405,
        NPC_SPELLFIEND_DEVOURER     = 114406,
        NPC_SPELLSTALKER            = 114407,
        NPC_ABYSSAL_RIFTBREAKER     = 114409,
        NPC_HELLFIRE_INFERNAL       = 114410,
        NPC_INFERNAL_SIEGEBREAKER   = 114411,

        SPELL_FELFIRE_BOLT          = 180327,
        SPELL_FIRE_BOLT             = 203368,
        SPELL_SHADOWFLAME_BOLT      = 182172,
        SPELL_SHADOW_BOLT           = 204682,
        SPELL_SHADOW_BOLT_VOLLEY    = 204686,
        SPELL_CRIPPLE               = 185493,
        SPELL_WAR_STOMP             = 185492,
        SPELL_SPELL_LOCK            = 204884,
        SPELL_DRAIN_LIFE            = 204896,
        SPELL_DEVOUR_MAGIC          = 204885,
        SPELL_ABYSSAL_SMASH         = 185764,
        SPELL_BLAZING_HELLFIRE      = 205259,
        SPELL_INFERNAL_HELLFIRE     = 218625,
        SPELL_FELFLAME_SHIELD       = 205826
    };
}

struct npc_dalaran_legion_ship : public NullCreatureAI
{
    explicit npc_dalaran_legion_ship(Creature* creature) : NullCreatureAI(creature)
    {
        me->SetPvP(false);
        me->SetDisableGravity(true);
        me->SetCanFly(true);
        me->setActive(true);
    }
};

struct npc_siege_of_dalaran_guardian : public ScriptedAI
{
    explicit npc_siege_of_dalaran_guardian(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (me->GetVictim() || who->getFaction() != LegionIntro::FACTION_LEGION_INVADERS || who->IsControlledByPlayer())
            return;

        if (me->IsWithinDistInMap(who, me->GetEntry() == NPC_VIOLET_HOLD_GUARD ? 5.0f : 26.0f) &&
            me->IsValidAttackTarget(who) && me->IsWithinLOSInMap(who))
            AttackStart(who);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (attacker && !attacker->GetCharmerOrOwnerPlayerOrPlayerItself() && me->HealthBelowPctDamaged(20, damage))
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        // The combatants are already at their posts when the grid loads.
        // Neither side has to move through the other's sight radius.
        if (!me->IsInCombat())
        {
            if (_lookout <= diff)
            {
                if (Unit* target = me->SelectNearestTarget(26.0f))
                    MoveInLineOfSight(target);
                _lookout = urand(2500, 4500);
            }
            else
                _lookout -= diff;
        }

        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_cast <= diff)
        {
            bool close = me->IsWithinMeleeRange(me->GetVictim()) && roll_chance_i(35);
            switch (me->GetEntry())
            {
                case NPC_FROST_GUARDIAN:
                    DoCastVictim(close ? SPELL_CONE_OF_COLD : SPELL_FROSTBOLT);
                    break;
                case NPC_SUNREAVER_MAGE:
                case NPC_SILVER_COVENANT_MAGE:
                    DoCastVictim(SPELL_FIREBALL);
                    break;
                case NPC_FIRE_GUARDIAN:
                    if (close)
                        DoCastAOE(SPELL_BLAST_WAVE);
                    else
                        DoCastVictim(SPELL_GUARDIAN_FIREBALL);
                    break;
                case NPC_ARCANE_GUARDIAN:
                    if (close)
                        DoCastAOE(SPELL_ARCANE_EXPLOSION);
                    else
                        DoCastVictim(urand(0, 1) ? SPELL_ARCANE_MISSILES : SPELL_ARCANE_BARRAGE);
                    break;
                default:
                    break;
            }
            _cast = urand(2400, 4500);
        }
        else
            _cast -= diff;

        DoMeleeAttackIfReady();
    }

private:
    uint32 _lookout = 1000;
    uint32 _cast = 500;
};

struct npc_siege_of_dalaran_demon : public ScriptedAI
{
    explicit npc_siege_of_dalaran_demon(Creature* creature) : ScriptedAI(creature)
    {
        me->SetPvP(false);

        // The imps fire from the edge of the raised platforms. A melee
        // approach across the gaps would put them in the Underbelly.
        switch (me->GetEntry())
        {
            case NPC_FELFIRE_IMP:
            case NPC_BLAZING_IMP:
            case NPC_SHADOWFLAME_IMP:
            case NPC_DOOMGUARD_DESTROYER:
                SetCombatMovement(false);
                break;
            default:
                break;
        }

        if (me->GetEntry() == NPC_DOOMGUARD_DESTROYER)
        {
            me->SetDisableGravity(true);
            me->SetCanFly(true);
        }
    }

    void Reset() override
    {
        _cast = urand(1000, 2200);
        _alternate = false;
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        // A skirmish cannot clear the street before the player arrives.
        if (!attacker || !attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
        {
            if (me->HealthBelowPctDamaged(20, damage))
                damage = 0;
        }
        else if (!me->GetVictim() || !me->GetVictim()->IsControlledByPlayer())
            AttackStart(attacker);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_cast > diff)
            _cast -= diff;
        else
        {
            _cast = urand(6800, 10400);
            switch (me->GetEntry())
            {
                case NPC_FELFIRE_IMP:
                case NPC_BLAZING_IMP:
                case NPC_SHADOWFLAME_IMP:
                    DoCastVictim(me->GetEntry() == NPC_FELFIRE_IMP ? SPELL_FELFIRE_BOLT :
                        (me->GetEntry() == NPC_BLAZING_IMP ? SPELL_FIRE_BOLT : SPELL_SHADOWFLAME_BOLT));
                    _cast = urand(2300, 3500);
                    break;
                case NPC_DOOMGUARD_DESTROYER:
                case NPC_DOOMGUARD_FIREBRAND:
                    DoCastVictim(_alternate ? SPELL_CRIPPLE : SPELL_SHADOW_BOLT);
                    break;
                case NPC_DOOMBRINGER:
                    DoCastAOE(_alternate ? SPELL_WAR_STOMP : SPELL_SHADOW_BOLT_VOLLEY);
                    break;
                case NPC_SPELLFIEND_DEVOURER:
                case NPC_SPELLSTALKER:
                    if (me->GetVictim()->HasUnitState(UNIT_STATE_CASTING))
                        DoCastVictim(SPELL_SPELL_LOCK);
                    else
                        DoCastVictim(me->GetEntry() == NPC_SPELLFIEND_DEVOURER ? SPELL_DRAIN_LIFE : SPELL_DEVOUR_MAGIC);
                    break;
                case NPC_ABYSSAL_RIFTBREAKER:
                    me->CastSpell(me->GetVictim()->GetPositionX(), me->GetVictim()->GetPositionY(),
                        me->GetVictim()->GetPositionZ(), SPELL_ABYSSAL_SMASH, false);
                    break;
                case NPC_HELLFIRE_INFERNAL:
                    DoCastSelf(SPELL_BLAZING_HELLFIRE);
                    break;
                case NPC_INFERNAL_SIEGEBREAKER:
                    DoCastSelf(_alternate ? SPELL_INFERNAL_HELLFIRE : SPELL_FELFLAME_SHIELD);
                    break;
                default:
                    break;
            }
            _alternate = !_alternate;
        }

        DoMeleeAttackIfReady();
    }

private:
    uint32 _cast = 0;
    bool _alternate = false;
};

void AddSC_dalaran_siege()
{
    RegisterCreatureAI(npc_dalaran_legion_ship);
    RegisterCreatureAI(npc_siege_of_dalaran_guardian);
    RegisterCreatureAI(npc_siege_of_dalaran_demon);
}
