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
}

void AddSC_kezan()
{
    RegisterSpellScript(spell_kezan_hot_rod);
    RegisterCreatureAI(npc_kezan_hot_rod);
}
