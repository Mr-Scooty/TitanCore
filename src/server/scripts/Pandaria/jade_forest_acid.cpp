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
#include "Map.h"
#include "MotionMaster.h"
#include "PhasingHandler.h"
#include "MoveSpline.h"
#include "ScriptedCreature.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "Vehicle.h"

using namespace JadeForest;

namespace
{
    enum AcidRain
    {
        QUEST_ACID_RAIN    = 29827,
        NPC_CLUTCHPOP      = 55521,
        NPC_GYROCOPTER     = 55676,
        NPC_NIBSTABBER     = 55701,
        NPC_GUTRIPPER      = 55707,
        SPELL_INITIALIZE   = 104362,
        SPELL_FADE         = 104363,
        SPELL_FLIGHT       = 104364,
        SPELL_EJECT        = 104411,
        SPELL_ROPE         = 63413,
        SPELL_POISON       = 104236,
        SPELL_RETURN       = 104548,
        SEAT_THROWER       = 1,
        SEAT_PILOT         = 3
    };

    uint32 const Blossom[] = { 104529, 104530, 104531, 104532, 104533, 104535, 104536, 104538, 104539 };

    // Fly over the north slope, across the ridge and back along the Hozu camp.
    Position const Circuit[] =
    {
        { }, // MoveSplineInit replaces the first point with the current position on every loop.
        { 2426.2f, -548.2f, 374.0f }, { 2404.4f, -579.5f, 379.5f },
        { 2402.8f, -624.2f, 384.5f }, { 2371.8f, -650.0f, 390.0f },
        { 2327.2f, -645.2f, 394.0f }, { 2282.8f, -611.9f, 395.0f },
        { 2298.5f, -580.4f, 391.0f }, { 2345.0f, -579.5f, 384.0f },
        { 2378.0f, -548.0f, 380.0f }, { 2342.8f, -501.0f, 375.0f },
        { 2364.5f, -482.7f, 373.0f }, { 2402.3f, -507.2f, 374.0f }
    };

    // Both buttons have SPELL_ATTR6_CAST_BY_CHARMER. Their impact spells
    // therefore come from the passenger, even though the bar is the aircraft's.
    Player* Thrower(Unit* caster)
    {
        Unit* aircraft = caster->IsPlayer() ? caster->GetVehicleBase() : caster;
        if (aircraft && aircraft->GetEntry() == NPC_GYROCOPTER && aircraft->GetVehicleKit())
            if (Unit* passenger = aircraft->GetVehicleKit()->GetPassenger(SEAT_THROWER))
                return passenger->ToPlayer();

        return nullptr;
    }

    void ReturnToCamp(Player* player)
    {
        player->RemoveAurasDueToSpell(SPELL_ROPE);
        player->RemoveAurasDueToSpell(SPELL_FLIGHT);
        if (player->IsAlive() && player->GetMapId() == 870 && player->GetZoneId() == 5785 && !player->GetVehicle())
            player->CastSpell(player, SPELL_RETURN, true);
    }
}

struct npc_jade_recovered_gyrocopter : public ScriptedAI
{
    npc_jade_recovered_gyrocopter(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        me->SetReactState(REACT_PASSIVE);
    }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        if (!Needs(player, QUEST_ACID_RAIN) || !player->IsAlive() || player->GetVehicle() || player->IsInCombat() ||
            !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || player->HasAura(SPELL_INITIALIZE) || player->HasAura(SPELL_FLIGHT))
            return;

        player->RemoveAurasByType(SPELL_AURA_MOUNTED);
        player->CastSpell(player, SPELL_INITIALIZE, true);
        JadeForest::Talk(player, me->FindNearestCreature(NPC_CLUTCHPOP, 15.0f), 68165);
        Perform(player, me, 2600, [](Player* rider, Creature* parked)
        {
            if (!Needs(rider, QUEST_ACID_RAIN) || !rider->IsAlive() || rider->GetVehicle() || rider->IsInCombat() ||
                !rider->HasAura(SPELL_INITIALIZE) || !rider->IsWithinDistInMap(parked, INTERACTION_DISTANCE))
                return;

            rider->CastSpell(rider, SPELL_FADE, true);
            rider->CastSpell(rider, SPELL_FLIGHT, true);
            After(rider, 1800, [](Player* passenger)
            {
                passenger->RemoveAurasDueToSpell(SPELL_FADE);
                if (passenger->HasAura(SPELL_FLIGHT) && !passenger->GetVehicle())
                    ReturnToCamp(passenger);
            });
        });
        result = true;
    }
};

struct npc_jade_acid_rain : public ScriptedAI
{
    npc_jade_acid_rain(Creature* creature) : ScriptedAI(creature) { }

    void OnCharmed(bool /*apply*/) override { }

    void IsSummonedBy(Unit* who) override
    {
        Player* rider = who->ToPlayer();
        if (!Needs(rider, QUEST_ACID_RAIN) || !me->GetVehicleKit())
        {
            me->DespawnOrUnsummon(100);
            return;
        }

        me->ToTempSummon()->SetVisibleBySummonerOnly(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetSpeed(MOVE_FLIGHT, 15.0f);
        me->SetSpeed(MOVE_RUN, 15.0f);
        Perform(rider, me, 200, [](Player* player, Creature* aircraft)
        {
            if (player->IsAlive() && !player->GetVehicle() && player->HasAura(SPELL_FLIGHT) && Needs(player, QUEST_ACID_RAIN))
            {
                // The summon effect runs before the phase aura on the same spell.
                PhasingHandler::InheritPhaseShift(aircraft, player);
                aircraft->UpdateObjectVisibility();
                if (Creature* pilot = Actor(player, NPC_CLUTCHPOP, aircraft->GetPosition(), 1200000))
                    pilot->EnterVehicle(aircraft, SEAT_PILOT);
                player->EnterVehicle(aircraft, SEAT_THROWER);
            }
        });
    }

    void GetPassengerSavePosition(Player const* /*passenger*/, Position& position) const override
    {
        if (SpellTargetPosition const* landing = sSpellMgr->GetSpellTargetPosition(SPELL_RETURN, EFFECT_0))
            position.Relocate(landing->target_X, landing->target_Y, landing->target_Z, landing->target_Orientation);
    }

    void PassengerBoarded(Unit* who, int8 seat, bool apply) override
    {
        Player* rider = who->ToPlayer();
        if (seat != SEAT_THROWER || !rider)
            return;

        if (apply)
        {
            // Vehicle 1801 has separate seats for the pilot and the player
            // hanging below the fuselage. Only the latter has the action bar.
            me->CastSpell(rider, SPELL_ROPE, true);
            if (TempSummon* pilot = FindCompanion(rider, NPC_CLUTCHPOP))
            {
                Line(rider, pilot, 68166, 2900);
                Line(rider, pilot, 68167, 8700);
            }
            return;
        }

        if (rider->IsInWorld() && !rider->IsBeingTeleported())
        {
            me->CastSpell(me, SPELL_EJECT, true);
            After(rider, 200, ReturnToCamp);
        }
        Cleanup();
    }

    void Cleanup()
    {
        // Logout can remove the vehicle kit before the last AI update.
        if (Vehicle* vehicle = me->GetVehicleKit())
            if (Unit* pilot = vehicle->GetPassenger(SEAT_PILOT))
                if (Creature* rivett = pilot->ToCreature())
                    rivett->DespawnOrUnsummon(100);
        me->DespawnOrUnsummon(300);
    }

    void UpdateAI(uint32 diff) override
    {
        if (diff < _check)
        {
            _check -= diff;
            return;
        }

        _check = 500;
        Player* rider = Thrower(me);
        if (!rider)
        {
            Cleanup();
            return;
        }

        if (!Needs(rider, QUEST_ACID_RAIN) || !rider->HasAura(SPELL_FLIGHT) || !rider->IsAlive())
        {
            rider->ExitVehicle();
            return;
        }

        if (me->movespline->Finalized())
            me->GetMotionMaster()->MoveSmoothPath(1, Circuit, std::size(Circuit), false, true);
    }

private:
    uint32 _check = 1500;
};

class spell_jade_poison_blossom : public SpellScript
{
    PrepareSpellScript(spell_jade_poison_blossom);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo(Blossom);
    }

    void Throw(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (Needs(Thrower(caster), QUEST_ACID_RAIN))
            for (uint32 star : Blossom)
                caster->CastSpell(caster, star, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_poison_blossom::Throw, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// The client supplies a different direction and radius for each star.
// Project them onto the sloping hillside below the moving aircraft.
class spell_jade_blossom_destination : public SpellScript
{
    PrepareSpellScript(spell_jade_blossom_destination);

    void Aim(SpellDestination& destination)
    {
        Unit* aircraft = GetCaster();
        Position pos = destination._position;
        float floor = aircraft->GetMap()->GetHeight(aircraft->GetPhaseShift(), pos.GetPositionX(),
            pos.GetPositionY(), aircraft->GetPositionZ(), true, 80.0f);
        if (floor > INVALID_HEIGHT)
        {
            pos.m_positionZ = floor;
            destination.Relocate(pos);
        }
    }

    void Register() override
    {
        uint32 direction = sSpellMgr->GetSpellInfo(m_scriptSpellId)->GetEffect(EFFECT_0)->TargetA.GetTarget();
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_jade_blossom_destination::Aim, EFFECT_0, direction);
    }
};

class spell_jade_poisoned_star : public SpellScript
{
    PrepareSpellScript(spell_jade_poisoned_star);

    void Hit(SpellEffIndex /*effIndex*/)
    {
        Player* player = Thrower(GetCaster());
        Creature* target = GetHitCreature();
        if (!Needs(player, QUEST_ACID_RAIN) || !target || !target->IsAlive() ||
            (target->GetEntry() != NPC_GUTRIPPER && target->GetEntry() != NPC_NIBSTABBER))
            return;

        target->CastSpell(target, SPELL_POISON, true);
        player->DealDamage(target, target->GetHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NATURE, GetSpellInfo(), false);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_poisoned_star::Hit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class player_jade_acid_rain : public PlayerScript
{
public:
    player_jade_acid_rain() : PlayerScript("player_jade_acid_rain") { }

    void OnLogin(Player* player, bool /*first*/) override
    {
        if (player->HasAura(SPELL_FLIGHT) && !player->GetVehicle())
            ReturnToCamp(player);
    }
};

void AddSC_jade_forest_acid()
{
    RegisterCreatureAI(npc_jade_recovered_gyrocopter);
    RegisterCreatureAI(npc_jade_acid_rain);
    RegisterSpellScript(spell_jade_poison_blossom);
    RegisterSpellScript(spell_jade_blossom_destination);
    RegisterSpellScript(spell_jade_poisoned_star);
    new player_jade_acid_rain();
}
