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
#include "GameObject.h"
#include "ObjectMgr.h"
#include "SceneMgr.h"
#include "Transport.h"
#include "TransportMgr.h"

using namespace BrokenShore;
using namespace LegionIntro;

namespace
{
    enum Voyage : uint32
    {
        EVENT_APPROACH_BEACH     = 44127, // TaxiPath 5698, node 9
        CONVERSATION_INTRO       = 923,
        CONVERSATION_GUNS        = 924,
        CONVERSATION_IMPACT      = 925,
        EVENT_INCOMING_FIRE      = 1
    };

    Position const Landing = { 441.2f, 2023.75f, 4.44f, 0.459545f }; // 199358
}

class instance_broken_shore : public InstanceMapScript
{
public:
    instance_broken_shore() : InstanceMapScript("instance_broken_shore", MAP_BROKEN_SHORE) { }

    void OnPlayerLeave(InstanceMap* /*map*/, Player* player) override
    {
        player->GetSceneMgr().CancelSceneByPackageId(PACKAGE_TOMB_OF_SARGERAS);
        player->GetSceneMgr().CancelSceneByPackageId(PACKAGE_CANNONBALLS);
    }

    struct instance_broken_shore_InstanceMapScript : public StoryScenario
    {
        explicit instance_broken_shore_InstanceMapScript(InstanceMap* map) : StoryScenario(map) { }

        void OnPlayerEnter(Player* player) override
        {
            InstanceScenario* scenario = instance->GetInstanceScenario();
            if (!scenario || !OnMission(player) || player->IsGameMaster())
                return;

            player->CastSpell(player, SPELL_ENTER_SCENARIO, true);
            if (Step() == THE_BROKEN_SHORE)
            {
                if (!_started)
                {
                    _started = true;
                    scenario->OpenMatchmaking(player, 20, 20 * IN_MILLISECONDS);
                    scenario->SetCheckpoint(5021);
                    StartVoyage();
                }

                _boarding.insert(player->GetGUID());
            }
        }

        void StartVoyage()
        {
            // Transports are also looked up globally when a passenger relogs.
            // Concurrent runs must never share the same ship GUID.
            Transport* ship = sTransportMgr->CreateTransport(GO_BATTLESHIP, sObjectMgr->GetGenerator<HighGuid::Transport>().Generate(), instance);
            if (!ship)
            {
                _approachingBeach = true;
                return;
            }

            _ship = ship->GetGUID();
            ship->SummonPassenger(NPC_ANGELICA, { -3.0f, 1.2f, 5.3f, 3.15f }, TEMPSUMMON_MANUAL_DESPAWN);
            ship->SummonPassenger(NPC_TIDESONG, { -3.0f, -1.2f, 5.3f, 3.15f }, TEMPSUMMON_MANUAL_DESPAWN);

            _voyage.ScheduleEvent(CONVERSATION_INTRO, 5000);
            _voyage.ScheduleEvent(CONVERSATION_GUNS, 20000);
            _voyage.ScheduleEvent(CONVERSATION_IMPACT, 33100);
            // The scene shells land at (80, 2010), just before node 9.
            _voyage.ScheduleEvent(EVENT_INCOMING_FIRE, 70000);
        }

        void Board(Player* player, Transport* ship)
        {
            if (Transport* current = player->GetTransport())
                current->RemovePassenger(player);

            WorldSafeLocsEntry const* start = sWorldSafeLocsStore.LookupEntry(4981);
            if (!start)
                return;

            float x = start->Loc.X, y = start->Loc.Y, z = start->Loc.Z, o = start->Facing * float(M_PI) / 180.0f;
            player->m_movementInfo.transport.pos.Relocate(x, y, z, o);
            ship->AddPassenger(player);
            ship->CalculatePassengerPosition(x, y, z, &o);
            player->NearTeleportTo(x, y, z, o);
            player->GetSceneMgr().PlayScene(SCENE_TOMB_OF_SARGERAS);
        }

        void ProcessEvent(WorldObject* object, uint32 eventId) override
        {
            if (eventId == EVENT_APPROACH_BEACH && object && object->GetGUID() == _ship)
                _approachingBeach = true;
        }

        void Land()
        {
            _voyage.Reset();
            _boarding.clear();
            instance->LoadGrid(Landing.GetPositionX(), Landing.GetPositionY());
            ForParticipants([](Player* player)
            {
                player->GetSceneMgr().CancelSceneByPackageId(PACKAGE_CANNONBALLS);
                player->CastSpell(player, SPELL_SHIPWRECK, true);
                player->TeleportTo(MAP_BROKEN_SHORE, Landing.GetPositionX(), Landing.GetPositionY(),
                    Landing.GetPositionZ(), Landing.GetOrientation());
            });

            if (Transport* ship = instance->GetTransport(_ship))
            {
                ship->CleanupsBeforeDelete();
                instance->RemoveFromMap(ship, true);
            }
            _ship.Clear();
            Credit(REACH_THE_SHORE);
        }

        void UpdateVoyage(uint32 diff)
        {
            Transport* ship = instance->GetTransport(_ship);
            if (!ship || _approachingBeach)
            {
                Land();
                return;
            }

            if (!_boarding.empty())
            {
                ForParticipants([this, ship](Player* player)
                {
                    if (!player->IsBeingTeleported() && _boarding.erase(player->GetGUID()))
                        Board(player, ship);
                });
            }

            _voyage.Update(diff);
            while (uint32 eventId = _voyage.ExecuteEvent())
            {
                if (eventId == EVENT_INCOMING_FIRE)
                    ForParticipants([](Player* player) { player->GetSceneMgr().PlayScene(SCENE_CANNONBALLS); });
                else
                    Dialogue(eventId);
            }
        }

        void Update(uint32 diff) override
        {
            if (!_started || !Participant())
                return;

            if (Step() == THE_BROKEN_SHORE)
                UpdateVoyage(diff);
        }

    private:
        bool _started = false;
        bool _approachingBeach = false;
        ObjectGuid _ship;
        GuidUnorderedSet _boarding;
        EventMap _voyage;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_broken_shore_InstanceMapScript(map);
    }
};

void AddSC_instance_broken_shore()
{
    new instance_broken_shore();
}
