/*
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 3 of the License, or (at your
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
#include "CombatAI.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
enum KezanQuests
{
    QUEST_ROLLING_WITH_MY_HOMIES = 14071,
    QUEST_ROBBING_HOODS          = 14121
};

struct FriendPickup
{
    uint32 Waiting;
    uint32 Passenger;
    int8 Seat;
};

FriendPickup const Friends[] =
{
    { 34892, 34957, 1 }, // Ace
    { 34954, 34958, 2 }, // Gobber
    { 34890, 34959, 3 }  // Izzy
};

// Summon at the driver's feet. The random offset can put the car on
// the other side of a wall and break the triggered ride spell.
class spell_kezan_hot_rod : public SpellScript
{
    PrepareSpellScript(spell_kezan_hot_rod);

    void SetDestination(SpellDestination& dest)
    {
        dest.Relocate(GetCaster()->GetPosition());
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_kezan_hot_rod::SetDestination, EFFECT_0, TARGET_DEST_CASTER_RADIUS);
    }
};

struct npc_kezan_hot_rod : VehicleAI
{
    explicit npc_kezan_hot_rod(Creature* creature) : VehicleAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        if (Creature* rider = passenger->ToCreature())
        {
            if (!apply)
                rider->DespawnOrUnsummon();
            else if (Player* driver = ObjectAccessor::GetPlayer(*me, _driver))
                for (FriendPickup const& pickup : Friends)
                    if (pickup.Seat == seat && pickup.Passenger == rider->GetEntry())
                        driver->KilledMonsterCredit(pickup.Passenger);
            return;
        }

        if (seat != 0)
            return;

        if (apply)
            _driver = passenger->GetGUID();
        else
        {
            _driver.Clear();
            me->DespawnOrUnsummon(Milliseconds(100));
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 250;
        Player* driver = ObjectAccessor::GetPlayer(*me, _driver);
        if (!driver || driver->GetVehicleBase() != me)
        {
            me->DespawnOrUnsummon();
            return;
        }

        // Restore the seats from the driver's quest log when the keys are reused.
        QuestStatus status = driver->GetQuestStatus(QUEST_ROLLING_WITH_MY_HOMIES);
        for (FriendPickup const& rider : Friends)
        {
            if (me->GetVehicleKit()->GetPassenger(rider.Seat))
                continue;

            bool pickedUp = status == QUEST_STATUS_REWARDED || driver->GetReqKillOrCastCurrentCount(QUEST_ROLLING_WITH_MY_HOMIES, rider.Passenger);
            if (!pickedUp && (status != QUEST_STATUS_INCOMPLETE || !me->FindNearestCreature(rider.Waiting, 10.0f)))
                continue;

            if (Creature* passenger = me->SummonCreature(rider.Passenger, me->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN))
            {
                passenger->SetReactState(REACT_PASSIVE);
                passenger->EnterVehicle(me, rider.Seat);
            }
        }
    }

private:
    ObjectGuid _driver;
    uint32 _timer = 1000;
};
enum Footbomb
{
    QUEST_NECESSARY_ROUGHNESS = 24502,
    QUEST_FOURTH_AND_GOAL     = 24503,
    QUEST_FOURTH_AND_GOAL_ALT = 28414,

    NPC_BUCCANEER             = 37179,
    NPC_SHARK                 = 37114,
    NPC_GOAL                  = 37203,
    NPC_DEATHWING             = 48572,

    SPELL_THROW_IMPACT        = 69993,
    SPELL_KICK_IMPACT         = 70052,
    SPELL_EARTHQUAKE          = 90615,
    SOUND_DEATHWING           = 23230
};

struct npc_kezan_buccaneer : VehicleAI
{
    explicit npc_kezan_buccaneer(Creature* creature) : VehicleAI(creature), _sharks(me) { }

    void IsSummonedBy(Unit* summoner) override
    {
        me->SetControlled(true, UNIT_STATE_ROOT);
        me->SetFacingTo(float(M_PI));
        // Only the first summon spell has a built-in control vehicle effect.
        if (me->GetEntry() != NPC_BUCCANEER)
            summoner->EnterVehicle(me);
    }

    void PassengerBoarded(Unit*, int8 seat, bool apply) override
    {
        if (!apply && seat == 0)
        {
            _sharks.DespawnAll();
            me->DespawnOrUnsummon(Milliseconds(100));
        }
    }

    Player* GetDriver() const
    {
        if (Unit* driver = me->GetVehicleKit()->GetPassenger(0))
            return driver->ToPlayer();
        return nullptr;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 1000;
        Player* player = GetDriver();
        bool throwing = me->GetEntry() == NPC_BUCCANEER;
        if (!player || (throwing ? player->GetQuestStatus(QUEST_NECESSARY_ROUGHNESS) != QUEST_STATUS_INCOMPLETE :
            player->GetQuestStatus(QUEST_FOURTH_AND_GOAL) != QUEST_STATUS_INCOMPLETE && player->GetQuestStatus(QUEST_FOURTH_AND_GOAL_ALT) != QUEST_STATUS_INCOMPLETE))
        {
            _sharks.DespawnAll();
            me->DespawnOrUnsummon();
            return;
        }

        if (!throwing)
            return;

        // Replenish the eight lanes. A missed throw must never strand the driver.
        for (uint8 lane = 0; lane < 8; ++lane)
        {
            if (Creature* shark = ObjectAccessor::GetCreature(*me, _lanes[lane]))
            {
                if (shark->GetPositionX() < -8255.0f)
                    continue;

                shark->DespawnOrUnsummon();
            }

            float y = 1466.0f + 5.0f * lane;
            if (Creature* shark = me->SummonCreature(NPC_SHARK, -8318.0f, y, 45.7f, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 40000))
            {
                _lanes[lane] = shark->GetGUID();
                _sharks.Summon(shark);
                shark->SetReactState(REACT_PASSIVE);
                shark->SetWalk(true);
                shark->GetMotionMaster()->MovePoint(1, -8253.0f, y, 41.6f, false);
            }
        }
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _sharks.Despawn(summon);
    }

    void SpellHitTarget(Unit* target, SpellInfo const* spell) override
    {
        Player* player = GetDriver();
        if (!player)
            return;

        if (spell->Id == SPELL_THROW_IMPACT && target->GetEntry() == NPC_SHARK)
        {
            // Adjacent players may be playing on the same field.
            for (ObjectGuid& lane : _lanes)
                if (lane == target->GetGUID())
                {
                    lane.Clear();
                    target->ToCreature()->DespawnOrUnsummon();
                    player->KilledMonsterCredit(NPC_SHARK);
                    break;
                }
        }
        else if (spell->Id == SPELL_KICK_IMPACT && target->GetEntry() == NPC_GOAL && !_scored)
        {
            _scored = true;
            player->KilledMonsterCredit(NPC_GOAL);
            if (Creature* dragon = player->SummonCreature(NPC_DEATHWING, -8400.0f, 1482.0f, 146.0f, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 10000, true))
            {
                dragon->SetReactState(REACT_PASSIVE);
                dragon->SetDisableGravity(true);
                dragon->SetCanFly(true);
                dragon->SetSpeedRate(MOVE_FLIGHT, 4.0f);
                dragon->GetMotionMaster()->MovePoint(1, -8170.0f, 1482.0f, 73.0f, false);
                dragon->PlayDirectSound(SOUND_DEATHWING, player);
            }
            player->CastSpell(player, SPELL_EARTHQUAKE, true);
            _timer = 8000;
        }
    }

private:
    SummonList _sharks;
    ObjectGuid _lanes[8];
    uint32 _timer = 1000;
    bool _scored = false;
};
struct PartyFavor
{
    uint32 Request;
    uint32 Spell;
    SpellCustomErrors Error;
    uint8 Response;
};

PartyFavor const PartyFavors[] =
{
    { 75042, 66909, SPELL_CUSTOM_ERROR_PARTYGOER_MORE_BUBBLY,    5 },
    { 75044, 66910, SPELL_CUSTOM_ERROR_PARTYGOER_NEED_BUCKET,    6 },
    { 75046, 66911, SPELL_CUSTOM_ERROR_PARTYGOER_WANT_TO_DANCE,  7 },
    { 75048, 66912, SPELL_CUSTOM_ERROR_PARTYGOER_WANT_FIREWORKS, 8 },
    { 75050, 66913, SPELL_CUSTOM_ERROR_PARTYGOER_WANT_APPETIZER, 9 }
};

class spell_kezan_party_favor : public SpellScript
{
    PrepareSpellScript(spell_kezan_party_favor);

    enum Party
    {
        NPC_PARTYGOER        = 35175,
        NPC_PARTYGOER_TALK   = 35186,
        SPELL_PARTY_ENSEMBLE = 66908,
        SPELL_HAPPY          = 66916
    };

    SpellCastResult CheckGuest()
    {
        Unit* guest = GetExplTargetUnit();
        if (!GetCaster()->IsPlayer() || !GetCaster()->HasAura(SPELL_PARTY_ENSEMBLE) || !guest ||
            (guest->GetEntry() != NPC_PARTYGOER && guest->GetEntry() != NPC_PARTYGOER_TALK) ||
            guest->HasAura(SPELL_HAPPY, GetCaster()->GetGUID()))
            return SPELL_FAILED_BAD_TARGETS;

        for (PartyFavor const& favor : PartyFavors)
            if (guest->HasAura(favor.Request))
            {
                if (GetSpellInfo()->Id == favor.Spell)
                    return SPELL_CAST_OK;

                SetCustomCastResultMessage(favor.Error);
                return SPELL_FAILED_CUSTOM_ERROR;
            }

        return SPELL_FAILED_BAD_TARGETS;
    }

    void Entertain(SpellEffIndex)
    {
        Creature* guest = GetHitCreature();
        Player* player = GetCaster()->ToPlayer();
        if (!guest || !player || guest->HasAura(SPELL_HAPPY, player->GetGUID()))
            return;

        for (PartyFavor const& favor : PartyFavors)
            if (favor.Spell == GetSpellInfo()->Id && guest->HasAura(favor.Request))
            {
                // The request belongs to the spawn. Remember the response per host.
                if (Aura* happy = player->AddAura(SPELL_HAPPY, guest))
                    happy->SetDuration(60000);

                if (guest->GetEntry() == NPC_PARTYGOER_TALK)
                    guest->AI()->Talk(favor.Response, player);
                guest->HandleEmoteCommand(EMOTE_ONESHOT_CHEER);
                player->KilledMonsterCredit(NPC_PARTYGOER);
                break;
            }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_kezan_party_favor::CheckGuest);
        OnEffectHitTarget += SpellEffectFn(spell_kezan_party_favor::Entertain, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
}

void AddSC_kezan()
{
    RegisterSpellScript(spell_kezan_hot_rod);
    RegisterCreatureAI(npc_kezan_hot_rod);
    RegisterCreatureAI(npc_kezan_buccaneer);
    RegisterSpellScript(spell_kezan_party_favor);
}
