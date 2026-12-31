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
#include "CreatureAI.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "SceneMgr.h"
#include "TemporarySummon.h"
#include "Transport.h"
#include "TransportMgr.h"

using namespace BrokenShore;
using namespace LegionIntro;

namespace
{
    enum BridgeVisuals : uint32
    {
        SPELL_VISUAL_ICE_BRIDGE   = 60487,
        SPELL_VISUAL_EARTH_BRIDGE = 60510
    };

    enum StoryEvents : uint32
    {
        EVENT_APPROACH_BEACH     = 44127, // TaxiPath 5698, node 9
        CONVERSATION_INTRO       = 923,
        CONVERSATION_GUNS        = 924,
        CONVERSATION_IMPACT      = 925,
        EVENT_INCOMING_FIRE      = 1,
        EVENT_CHARGE_BEACH,
        EVENT_CLIMB,
        EVENT_CLIFF_SCENE,
        EVENT_DESCEND,
        EVENT_BOMBARDMENT,
        EVENT_REINFORCEMENTS,
        EVENT_TO_THE_CRUSADE,
        EVENT_RESCUE,
        EVENT_MEKKATORQUE,
        EVENT_FREEZE,
        EVENT_BRIDGE,
        EVENT_TO_TIRION,
        EVENT_SECOND_BRIDGE,
        EVENT_HORDE_CROSSING,
        EVENT_DEFEND_RIDGE,
        EVENT_CROSS_THE_CHASM,
        EVENT_RIDGE,
        EVENT_APPROACH_TOMB,
        EVENT_READY_TO_FIGHT
    };

    Position const Portal = { 1241.09f, 2442.19f, 44.02f, 3.002f };
    Position const King = { 1120.41f, 2484.16f, 38.64f, 5.737f };

    Position const UpTheHill[] =
    {
        { 500.000f, 2080.000f, 0.824f },
        { 512.000f, 2068.000f, 0.829f },
        { 545.882f, 2068.000f, 1.357f },
        { 576.000f, 2068.000f, 5.214f },
        { 604.000f, 2056.000f, 10.402f },
        { 621.895f, 2056.000f, 15.452f },
        { 639.789f, 2056.000f, 23.660f },
        { 672.000f, 2056.000f, 34.736f },
        { 692.000f, 2068.000f, 42.134f },
        { 737.333f, 2070.667f, 55.229f },
        { 760.000f, 2072.000f, 59.526f },
        { 774.000f, 2082.000f, 61.321f },
        { 780.000f, 2089.000f, 64.607f },
        { 786.000f, 2097.000f, 66.449f },
        { 793.000f, 2106.000f, 68.048f },
        { 802.000f, 2120.000f, 71.494f },
        { 807.000f, 2136.000f, 77.249f },
        { 811.000f, 2150.000f, 82.465f },
        { 816.000f, 2172.000f, 86.084f }
    };

    Position const DownToVarian[] =
    {
        { 816.000f, 2172.000f, 86.084f },
        { 833.231f, 2191.385f, 85.569f },
        { 848.000f, 2208.000f, 79.994f },
        { 856.000f, 2225.000f, 75.091f },
        { 868.000f, 2242.000f, 69.212f },
        { 878.000f, 2257.000f, 67.326f },
        { 885.000f, 2270.000f, 65.184f },
        { 892.000f, 2284.000f, 61.566f },
        { 898.000f, 2298.000f, 58.246f },
        { 908.000f, 2308.000f, 56.788f },
        { 908.000f, 2324.000f, 55.857f },
        { 924.000f, 2340.000f, 52.796f },
        { 924.000f, 2352.000f, 50.821f },
        { 960.000f, 2388.000f, 45.678f },
        { 996.000f, 2388.000f, 39.432f },
        { 1011.000f, 2399.667f, 35.639f },
        { 1032.000f, 2416.000f, 32.681f },
        { 1044.000f, 2416.000f, 30.598f },
        { 1058.400f, 2428.800f, 30.471f },
        { 1087.200f, 2454.400f, 35.693f },
        { 1098.720f, 2464.640f, 35.417f },
        { 1116.000f, 2480.000f, 38.116f }
    };

    Position const ToTheCrusade[] =
    {
        { 1116.000f, 2480.000f, 38.116f },
        { 1140.000f, 2461.000f, 34.408f },
        { 1153.000f, 2448.000f, 33.163f },
        { 1157.870f, 2416.565f, 32.591f },
        { 1155.000f, 2385.000f, 27.645f },
        { 1128.120f, 2353.080f, 20.971f },
        { 1107.000f, 2328.000f, 20.142f }
    };

    Position const ToTheHighlord[] =
    {
        { 1411.494f, 2138.072f, 21.879f },
        { 1413.248f, 2132.334f, 22.399f },
        { 1414.710f, 2127.552f, 22.999f },
        { 1416.464f, 2121.815f, 25.389f },
        { 1418.219f, 2116.077f, 28.809f },
        { 1419.973f, 2110.339f, 31.609f },
        { 1421.727f, 2104.601f, 33.509f },
        { 1424.358f, 2095.994f, 35.809f },
        { 1426.990f, 2087.388f, 37.209f },
        { 1428.744f, 2081.650f, 37.609f },
        { 1427.000f, 2074.000f, 37.132f },
        { 1426.000f, 2061.000f, 34.480f },
        { 1423.000f, 2048.000f, 30.396f },
        { 1422.000f, 2038.000f, 28.465f },
        { 1422.000f, 2024.000f, 26.966f },
        { 1423.000f, 2020.000f, 25.871f },
        { 1425.000f, 2000.000f, 26.076f },
        { 1431.000f, 1986.000f, 26.076f },
        { 1437.000f, 1975.000f, 26.217f },
        { 1440.000f, 1968.000f, 27.063f },
        { 1491.000f, 1917.000f, 35.472f },
        { 1503.000f, 1896.000f, 38.407f },
        { 1503.000f, 1887.000f, 39.031f },
        { 1494.000f, 1878.000f, 37.904f },
        { 1491.000f, 1821.000f, 37.398f },
        { 1487.000f, 1807.000f, 37.345f }
    };

    Position const AcrossTheChasm[] =
    {
        { 1486.000f, 1814.000f, 37.400f },
        { 1502.000f, 1809.000f, 37.380f },
        { 1522.076f, 1805.655f, 37.483f },
        { 1524.736f, 1800.277f, 38.003f },
        { 1526.952f, 1795.795f, 38.603f },
        { 1529.611f, 1790.416f, 40.993f },
        { 1532.271f, 1785.038f, 44.413f },
        { 1534.930f, 1779.659f, 47.213f },
        { 1537.590f, 1774.281f, 49.113f },
        { 1541.579f, 1766.213f, 51.413f },
        { 1545.568f, 1758.145f, 52.813f },
        { 1548.227f, 1752.767f, 53.213f }
    };

    Position const ToTheTomb[] =
    {
        { 1548.227f, 1752.767f, 52.564f },
        { 1557.000f, 1751.000f, 55.141f },
        { 1568.000f, 1749.000f, 60.684f },
        { 1577.000f, 1747.000f, 65.527f },
        { 1586.000f, 1744.000f, 70.723f },
        { 1594.000f, 1738.000f, 75.427f },
        { 1600.000f, 1728.000f, 77.375f },
        { 1612.035f, 1706.058f, 77.443f }
    };

    Position const HordeCrossing[] =
    {
        { 1427.270f, 1776.180f, 34.220f },
        { 1422.500f, 1746.800f, 34.220f },
        { 1432.336f, 1715.508f, 34.470f },
        { 1438.787f, 1709.233f, 35.600f },
        { 1447.389f, 1700.865f, 41.380f },
        { 1455.990f, 1692.498f, 46.150f },
        { 1464.592f, 1684.131f, 49.180f },
        { 1473.194f, 1675.764f, 51.940f },
        { 1475.000f, 1660.000f, 56.400f },
        { 1472.800f, 1611.700f, 71.200f },
        { 1469.800f, 1549.200f, 88.100f },
        { 1467.000f, 1497.000f, 105.200f },
        { 1476.400f, 1487.600f, 110.700f },
        { 1482.000f, 1482.000f, 112.300f },
        { 1503.000f, 1482.000f, 118.400f },
        { 1510.500f, 1489.500f, 123.100f },
        { 1518.000f, 1497.000f, 126.100f },
        { 1527.000f, 1536.000f, 132.300f },
        { 1554.000f, 1556.000f, 144.500f },
        { 1563.000f, 1563.000f, 145.900f }
    };

    ObjectData const Actors[] =
    {
        { NPC_FEL_LORD_KURDUZ, NPC_FEL_LORD_KURDUZ },
        { NPC_FEL_LORD_RAKKAN, NPC_FEL_LORD_RAKKAN },
        { NPC_FEL_LORD_ZARDAK, NPC_FEL_LORD_ZARDAK },
        { NPC_ARGANOTH, NPC_ARGANOTH },
        { NPC_GENN, NPC_GENN },
        { NPC_JAINA, NPC_JAINA },
        { NPC_VARIAN, NPC_VARIAN },
        { NPC_MEKKATORQUE, NPC_MEKKATORQUE },
        { NPC_SYLVANAS, NPC_SYLVANAS },
        { NPC_THRALL, NPC_THRALL },
        { NPC_TIRION, NPC_TIRION },
        { NPC_KROSUS, NPC_KROSUS },
        { NPC_LORD_JARAXXUS, NPC_LORD_JARAXXUS },
        { NPC_BRUTALLUS, NPC_BRUTALLUS },
        { NPC_TICHONDRIUS, NPC_TICHONDRIUS },
        { NPC_GULDAN, NPC_GULDAN },
        { 0, 0 }
    };

    ObjectData const Objects[] =
    {
        { GO_WRECK, GO_WRECK },
        { 0, 0 }
    };
}

class instance_broken_shore : public InstanceMapScript
{
public:
    instance_broken_shore() : InstanceMapScript("instance_broken_shore", MAP_BROKEN_SHORE) { }

    bool GetScenarioExit(Player const* player, WorldLocation& location) const override
    {
        if (AssaultComplete(player))
            return ExitAtSpellTarget(location, SPELL_RETURN_TO_SKYFIRE);
        if (!OnMission(player))
            return false;

        location.WorldRelocate(0, -8336.25f, 1376.66f, 9.12f, 3.14f);
        return true;
    }

    void OnPlayerLeave(InstanceMap* /*map*/, Player* player) override
    {
        player->RemoveAurasDueToSpell(SPELL_INTRO_SKYBOX);
        player->GetSceneMgr().CancelSceneByPackageId(PACKAGE_TOMB_OF_SARGERAS);
        player->GetSceneMgr().CancelSceneByPackageId(PACKAGE_CANNONBALLS);
        player->GetSceneMgr().CancelSceneByPackageId(PACKAGE_CLIFF);
        player->GetSceneMgr().CancelSceneByPackageId(PACKAGE_BLACK_CITY);
        player->RemoveDynObject(SPELL_STAGE_TWO_SIGHT);
        player->RemoveAurasDueToSpell(SPELL_STAGE_TWO_SIGHT);
    }

    struct instance_broken_shore_InstanceMapScript : public StoryScenario
    {
        explicit instance_broken_shore_InstanceMapScript(InstanceMap* map) : StoryScenario(map)
        {
            LoadObjectData(Actors, Objects);
        }

        void OnGameObjectCreate(GameObject* object) override
        {
            StoryScenario::OnGameObjectCreate(object);

            // Both bridges use the same invisible collision model. The client
            // builds the surface from the spell visual on the game object.
            if (object->GetEntry() == GO_ICE_BRIDGE)
                object->SetUInt32Value(GAMEOBJECT_SPELL_VISUAL_ID, SPELL_VISUAL_ICE_BRIDGE);
            else if (object->GetEntry() == GO_HORDE_BRIDGE)
                object->SetUInt32Value(GAMEOBJECT_SPELL_VISUAL_ID, SPELL_VISUAL_EARTH_BRIDGE);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            StoryScenario::OnCreatureCreate(creature);
            switch (creature->GetEntry())
            {
                case NPC_DREADHOUND:
                case NPC_LEGIONNAIRE_KURDUZ:
                case NPC_LEGIONNAIRE_RAKKAN:
                case NPC_LEGIONNAIRE_ZARDAK:
                    _beachDemons.insert(creature->GetGUID());
                    break;
                case NPC_KIRIN_TOR_MAGE:
                case NPC_KIRIN_TOR_MAGE_2:
                case NPC_IRONFORGE_CANNONEER:
                case NPC_GILNEAN_GUARD:
                case NPC_GILNEAN_GUARD_2:
                case NPC_GILNEAN_GUARD_3:
                case NPC_GILNEAN_GUARD_4:
                    creature->setActive(true);
                    _troops.insert(creature->GetGUID());
                    break;
                case NPC_GNOMEREGAN_TINKERER:
                case NPC_GNOMEREGAN_TINKERER_2:
                case NPC_STORMWIND_KNIGHT:
                case NPC_STORMWIND_KNIGHT_2:
                    creature->setActive(true);
                    _kingsGuard.insert(creature->GetGUID());
                    break;
                case NPC_ANCHOR_VEHICLE:
                case NPC_ARGANOTH:
                case NPC_GENN:
                case NPC_JAINA:
                case NPC_VARIAN:
                case NPC_MEKKATORQUE:
                case NPC_TIRION:
                case NPC_KROSUS:
                case NPC_GULDAN:
                    creature->setActive(true);
                    break;
                case NPC_SYLVANAS:
                case NPC_THRALL:
                case NPC_BAINE:
                case NPC_VOLJIN:
                case NPC_EARTHEN_RING_SHAMAN:
                case NPC_DARK_RANGER:
                case NPC_DARKSPEAR_HEADHUNTER:
                case NPC_THUNDER_BLUFF_BRAVE:
                    creature->setActive(true);
                    _horde.insert(creature->GetGUID());
                    break;
                case NPC_COMMAND_SHIP:
                    creature->SetReactState(REACT_PASSIVE);
                    if (creature->GetPositionY() > 2200.0f)
                    {
                        creature->setActive(true);
                        _commandShip = creature->GetGUID();
                    }
                    break;
                default:
                    break;
            }

            // The same event can start with a single hero or a full raid.
            // Scale the encounter pool separately from TDB's per-level scaling.
            if (creature->getFaction() == FACTION_LEGION_INVADERS)
            {
                float scale = InvaderHealthScale(instance->GetPlayersCountExceptGMs());
                creature->SetModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT, creature->GetModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT) * scale);
                creature->UpdateMaxHealth();
                creature->SetFullHealth();
                creature->ResetPlayerDamageReq();
            }
        }

        void OnUnitDeath(Unit* unit) override
        {
            if (!_started || !Participant())
                return;

            switch (Step())
            {
                case STORM_THE_BEACH:
                    switch (unit->GetEntry())
                    {
                        case NPC_DREADHOUND:
                        case NPC_LEGIONNAIRE_KURDUZ:
                        case NPC_LEGIONNAIRE_RAKKAN:
                        case NPC_LEGIONNAIRE_ZARDAK:
                            Credit(KILL_DEMON);
                            break;
                        case NPC_FEL_LORD_KURDUZ:
                        case NPC_FEL_LORD_RAKKAN:
                        case NPC_FEL_LORD_ZARDAK:
                            Credit(KILL_FEL_LORD);
                            break;
                        case NPC_ANCHORING_CRYSTAL:
                            BreakAnchor(unit);
                            break;
                        default:
                            break;
                    }
                    break;
                case DEFEAT_COMMANDER:
                    if (unit->GetEntry() == NPC_ARGANOTH)
                    {
                        // There are more demons on the beach than the 33
                        // required. Survivors cannot pursue the party through
                        // the camera pan while players have no control.
                        for (ObjectGuid guid : _beachDemons)
                            if (Creature* demon = instance->GetCreature(guid))
                                if (demon->IsAlive())
                                    demon->DespawnOrUnsummon();
                        _beachDemons.clear();
                        _story.Reset();
                        Dialogue(CONVERSATION_DEFEATED);
                        Credit(KILL_ARGANOTH);
                        _story.ScheduleEvent(EVENT_CLIMB, 23000);
                    }
                    break;
                case DESTROY_THE_PORTAL:
                    if (unit->GetEntry() == NPC_SHIELDED_ANCHOR && unit->IsWithinDist3d(&Portal, 60.0f))
                    {
                        Credit(SHATTER_ANCHOR);
                        if (Step() == RAZE_THE_BLACK_CITY)
                            CollapsePortal(unit);
                    }
                    break;
                case RAZE_THE_BLACK_CITY:
                    if (unit->GetPositionY() < 2380.0f)
                        RazeCity(unit);
                    break;
                case KROSUS:
                    if (unit->GetEntry() == NPC_KROSUS)
                    {
                        _story.Reset();
                        Credit(KILL_KROSUS);
                        Dialogue(CONVERSATION_KROSUS_DIES);
                        _story.ScheduleEvent(EVENT_HORDE_CROSSING, 3500);
                        _story.ScheduleEvent(EVENT_SECOND_BRIDGE, 11687);
                    }
                    break;
                case STOP_GULDAN:
                    if (Creature* guldan = GetCreature(NPC_GULDAN))
                        guldan->AI()->SetGUID(unit->GetGUID(), DATA_DEMON_SLAIN);
                    break;
                default:
                    break;
            }
        }

        void ChargeBeach()
        {
            // Parties can clear the spires in any order. Let the leaders
            // pick up the next surviving Fel Lord once their pack is dead.
            Creature* target = nullptr;
            if (Step() == STORM_THE_BEACH)
            {
                for (uint32 entry : { NPC_FEL_LORD_KURDUZ, NPC_FEL_LORD_RAKKAN, NPC_FEL_LORD_ZARDAK })
                    if (Creature* lord = GetCreature(entry))
                        if (lord->IsAlive())
                        {
                            target = lord;
                            break;
                        }
            }
            else if (Step() == DEFEAT_COMMANDER)
                target = GetCreature(NPC_ARGANOTH);
            else
                return;

            _story.ScheduleEvent(EVENT_CHARGE_BEACH, 2000);
            if (!target || target->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC))
                return;

            auto engage = [](Creature* ally, Creature* enemy)
            {
                if (ally && !ally->GetVictim() && !ally->IsInEvadeMode())
                {
                    ally->SetHomePosition(enemy->GetHomePosition());
                    ally->AI()->AttackStart(enemy);
                }
            };
            engage(GetCreature(NPC_GENN), target);
            engage(GetCreature(NPC_JAINA), target);

            // The leaders tank the Fel Lord while the troops take on the
            // demons around his spire. Don't pull the next pack downhill.
            std::vector<Creature*> defenders;
            if (Step() == STORM_THE_BEACH)
                for (ObjectGuid const& guid : _beachDemons)
                    if (Creature* demon = instance->GetCreature(guid))
                        if (demon->IsAlive() && demon->GetHomePosition().IsInDist(&target->GetHomePosition(), 28.0f))
                            defenders.push_back(demon);

            uint32 index = 0;
            for (ObjectGuid const& guid : _troops)
                engage(instance->GetCreature(guid), defenders.empty() ? target : defenders[index++ % defenders.size()]);
        }

        void BreakAnchor(Unit* unit)
        {
            // Death already unseats the passenger. A missing passenger alone
            // is not proof of a kill (e.g. while a vehicle is being installed).
            TempSummon* crystal = unit->ToTempSummon();
            Creature* anchor = crystal ? crystal->GetSummonerCreatureBase() : nullptr;
            if (!anchor || anchor->GetEntry() != NPC_ANCHOR_VEHICLE)
                return;

            GameObject* spire = FindAnchorObjective(anchor, Step());
            if (!spire || !spire->isSpawned())
                return;

            bool siegeCannon = spire->GetEntry() == GO_SIEGE_CANNON;
            // In the city each crystal counts. The beach requires a whole spire.
            if (siegeCannon)
                Credit(CITY_ONE);

            if (++_crystals[anchor->GetGUID()] != 3)
                return;

            spire->SetGoState(GO_STATE_ACTIVE);
            spire->SetRespawnTime(DAY);
            spire->UpdateObjectVisibility();
            anchor->DespawnOrUnsummon(1000);
            if (siegeCannon)
                return;

            switch (++_spires)
            {
                case 1:
                    Dialogue(CONVERSATION_FIRST_SPIRE);
                    _story.ScheduleEvent(CONVERSATION_ARGANOTH, 8000);
                    break;
                case 2:
                    Dialogue(CONVERSATION_NEXT_SPIRE);
                    _story.ScheduleEvent(CONVERSATION_SECOND_SPIRE, 3000);
                    break;
                case 3:
                    Dialogue(CONVERSATION_LAST_SPIRE);
                    break;
                default:
                    break;
            }
            Credit(DESTROY_SPIRE);
        }

        void OnPreparePlayerEnter(Player* player) override
        {
            if (Step() != THE_BROKEN_SHORE || !OnMission(player) || player->IsGameMaster() || player->GetTransport())
                return;

            if (!_started)
                StartVoyage();

            Transport* ship = instance->GetTransport(_ship);
            WorldSafeLocsEntry const* start = sWorldSafeLocsStore.LookupEntry(4981);
            if (!ship || !start)
                return;

            // The LFG entrance is relative to the moving deck. Relocate
            // before grid insertion so late arrivals start on the same ship.
            float x = start->Loc.X, y = start->Loc.Y, z = start->Loc.Z, o = start->Facing * float(M_PI) / 180.0f;
            player->m_movementInfo.transport.pos.Relocate(x, y, z, o);
            ship->AddPassenger(player);
            ship->CalculatePassengerPosition(x, y, z, &o);
            player->Relocate(x, y, z, o);
        }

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
                }

                _boarding.insert(player->GetGUID());
            }
            else if (WorldSafeLocsEntry const* checkpoint = scenario->GetCheckpoint())
            {
                // The other players can pass a one-way scene while this
                // character is offline. Only move players left behind it.
                bool missedLanding = player->GetPositionX() < 400.0f;
                bool missedCliff = (Step() == DESTROY_THE_PORTAL || Step() == RAZE_THE_BLACK_CITY) &&
                    (!_cliffArrivals.count(player->GetGUID()) || player->GetPositionX() < 650.0f);
                bool missedChasm = (Step() == KROSUS || Step() == STOP_GULDAN) &&
                    (!_cityArrivals.count(player->GetGUID()) || player->GetPositionX() < 1300.0f);
                if (missedLanding || missedCliff || missedChasm)
                    player->TeleportTo(MAP_BROKEN_SHORE, checkpoint->Loc.X, checkpoint->Loc.Y, checkpoint->Loc.Z,
                        checkpoint->Facing * float(M_PI) / 180.0f);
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

        void ProcessEvent(WorldObject* object, uint32 eventId) override
        {
            if (eventId == EVENT_APPROACH_BEACH && object && object->GetGUID() == _ship)
                _approachingBeach = true;
        }

        void PrepareWreck()
        {
            // At the first shell the wreck is still about 380 yards away.
            // Stream its collision before the movie and the teleport. If it
            // arrives on the teleport ACK the player can fall a deck below.
            instance->LoadGrid(441.2f, 2023.75f);
            if (GameObject* wreck = GetGameObject(GO_WRECK))
            {
                wreck->setActive(true);
                ForParticipants([wreck](Player* player) { player->UpdateVisibilityOf(wreck); });
            }
        }

        void Land()
        {
            _voyage.Reset();
            _boarding.clear();
            if (!GetGameObject(GO_WRECK))
                PrepareWreck();
            ForParticipants([](Player* player)
            {
                player->GetSceneMgr().CancelSceneByPackageId(PACKAGE_CANNONBALLS);
                player->RemoveAurasDueToSpell(SPELL_INTRO_SKYBOX);
                player->CastSpell(player, SPELL_SHIPWRECK, true);
                player->CastSpell(player, SPELL_STAGE_ONE_PORT, true);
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
                ForParticipants([this](Player* player)
                {
                    if (!player->IsBeingTeleported() && _boarding.erase(player->GetGUID()))
                    {
                        player->CastSpell(player, SPELL_INTRO_SKYBOX, true);
                        player->GetSceneMgr().PlayScene(SCENE_TOMB_OF_SARGERAS);
                    }
                });
            }

            _voyage.Update(diff);
            while (uint32 eventId = _voyage.ExecuteEvent())
            {
                if (eventId == EVENT_INCOMING_FIRE)
                {
                    PrepareWreck();
                    ForParticipants([](Player* player) { player->GetSceneMgr().PlayScene(SCENE_CANNONBALLS); });
                }
                else
                    Dialogue(eventId);
            }
        }

        static void Halt(Creature* leader)
        {
            leader->SetReactState(REACT_PASSIVE);
            leader->CombatStop(true);
            leader->DeleteThreatList();
            leader->GetMotionMaster()->Clear();
            // Cancelling a return home skips HomeMovementGenerator's arrival.
            leader->ClearUnitState(UNIT_STATE_EVADE);
            leader->SetCannotReachTarget(false);
            // A delayed restore of the caster's old facing starts a new,
            // stationary spline and would interrupt the march over the ice.
            leader->DoNotReacquireTarget();
        }

        template<std::size_t N>
        void March(Creature* actor, Position const (&route)[N], float column, float behind = 0.0f)
        {
            if (!actor)
                return;

            // Offset each file perpendicular to the march. A fixed offset
            // on the map would move the outer files off the sides of the ice.
            std::array<Position, N> path;
            for (std::size_t i = 0; i < N; ++i)
            {
                float angle = route[i ? i - 1 : i].GetAngle(route[i + 1 < N ? i + 1 : i]);
                path[i] = route[i];
                path[i].m_positionX -= column * std::sin(angle);
                path[i].m_positionY += column * std::cos(angle);
            }

            // Stop each row behind the leaders. If a rank falls on the
            // ramp, interpolate its height as well as its position.
            std::size_t end = N - 1;
            while (end > 1 && behind > 0.0f)
            {
                Position& to = path[end];
                Position const& from = path[end - 1];
                float distance = from.GetExactDist(to);
                if (distance > behind + 0.1f)
                {
                    float t = behind / distance;
                    to.m_positionX += t * (from.m_positionX - to.m_positionX);
                    to.m_positionY += t * (from.m_positionY - to.m_positionY);
                    to.m_positionZ += t * (from.m_positionZ - to.m_positionZ);
                    break;
                }
                behind = std::max(0.0f, behind - distance);
                --end;
            }

            Halt(actor);
            path[0] = actor->GetPosition();
            actor->SetHomePosition(path[end]);
            SoldierAI::ProtectMarch(actor, true);
            actor->GetMotionMaster()->MoveSmoothPath(SoldierAI::PointMarch, path.data(), end + 1);
        }

        template<std::size_t N>
        void MarchTroops(Position const (&route)[N])
        {
            uint32 index = 0;
            for (ObjectGuid const& guid : _troops)
                if (Creature* soldier = instance->GetCreature(guid))
                {
                    March(soldier, route, 1.5f * (index % 5) - 3.0f, 1.8f * (1 + index / 5));
                    ++index;
                }
        }

        static void Rally(Creature* soldier)
        {
            // Soldiers can still take hits on the march. Discard that
            // threat before they pick targets at their new position, or
            // the Mo'arg at the gateway can pull them back from the scouts.
            // Leave the last ranks' movement splines intact.
            if (soldier->HasReactState(REACT_PASSIVE) && soldier->IsInCombat())
            {
                soldier->CombatStop(true);
                soldier->DeleteThreatList();
            }
            soldier->SetReactState(REACT_AGGRESSIVE);
        }

        void RallyTroops()
        {
            for (ObjectGuid const& guid : _troops)
                if (Creature* soldier = instance->GetCreature(guid))
                    Rally(soldier);
        }

        void PresentCliff(Player* player)
        {
            if (!player->IsAlive() || !OnMission(player) || player->IsBeingTeleported())
                return;

            if (_cliffArrivals.count(player->GetGUID()))
            {
                if (player->GetPositionX() < 650.0f)
                    player->CastSpell(player, SPELL_STAGE_TWO_PORT, true);
            }
            else if (!player->GetSceneMgr().GetActiveSceneCount(PACKAGE_CLIFF))
            {
                player->CombatStopWithPets(true);
                player->CastSpell(player, SPELL_STAGE_TWO_SCENE, true);
            }
        }

        void SetGuidData(uint32 type, ObjectGuid guid) override
        {
            Player* player = ObjectAccessor::GetPlayer(instance, guid);
            if (!player || !player->IsAlive() || !OnMission(player))
                return;

            if (type == DATA_CITY_ARRIVAL && _showingCity && _cityArrivals.insert(guid).second)
            {
                player->CastSpell(player, SPELL_STAGE_THREE_PORT, true);
                if (!_atChasm)
                    ReachChasm();
                return;
            }

            // One player may have skipped the pan and reached Varian before
            // the others have received their scene's teleport trigger.
            if (type == DATA_CLIFF_ARRIVAL && (_showingCliff || _descending) && _cliffArrivals.insert(guid).second)
            {
                player->CastSpell(player, SPELL_STAGE_TWO_PORT, true);
                if (!_descending)
                {
                    _descending = true;
                    _story.ScheduleEvent(EVENT_DESCEND, 2000);
                }
            }
        }

        void ReachVarian(Player* player)
        {
            _story.Reset();
            _showingCliff = false;
            instance->GetInstanceScenario()->SetCheckpoint(5024);
            Credit(LOCATE_VARIAN, player);
            Dialogue(CONVERSATION_PORTAL);
            _story.ScheduleEvent(CONVERSATION_ANCHORS, 36000);
            _story.ScheduleEvent(EVENT_REINFORCEMENTS, 18000);

            _troops.insert(_kingsGuard.begin(), _kingsGuard.end());
            RallyTroops();
            for (uint32 entry : { NPC_JAINA, NPC_GENN, NPC_VARIAN, NPC_MEKKATORQUE })
                if (Creature* hero = GetCreature(entry))
                {
                    Rally(hero);
                    if (Creature* enemy = hero->FindNearestCreature(NPC_MOARG_PAINBRINGER, 60.0f))
                        hero->AI()->AttackStart(enemy);
                }
        }

        void SendReinforcement()
        {
            if (Step() != DESTROY_THE_PORTAL)
                return;

            Creature* moarg = instance->GetCreature(_reinforcement);
            if (!moarg || !moarg->IsAlive())
            {
                if (Creature* varian = GetCreature(NPC_VARIAN))
                    if (Creature* enemy = varian->SummonCreature(NPC_MOARG_PAINBRINGER, Portal, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5000))
                    {
                        _reinforcement = enemy->GetGUID();
                        enemy->AI()->AttackStart(varian);
                    }
            }
            _story.ScheduleEvent(EVENT_REINFORCEMENTS, 20000);
        }

        void CollapsePortal(Unit* lastAnchor)
        {
            _story.Reset();
            if (Creature* focus = lastAnchor->FindNearestCreature(NPC_PORTAL_FOCUS, 65.0f))
                focus->CastSpell(focus, SPELL_PORTAL_DESPAWN, true);

            if (GameObject* portal = lastAnchor->FindNearestGameObject(GO_LEGION_GATEWAY, 65.0f))
            {
                portal->SetRespawnTime(DAY);
                portal->UpdateObjectVisibility();
            }

            Dialogue(CONVERSATION_REGROUP);
            _story.ScheduleEvent(EVENT_TO_THE_CRUSADE, 39500);
            _story.ScheduleEvent(EVENT_RESCUE, 62000);
        }

        void SetData(uint32 type, uint32 value) override
        {
            if (type == DATA_PRISONER_RESCUED)
            {
                if (Step() == RAZE_THE_BLACK_CITY)
                    Credit(CITY_TWO);
            }
            else if (type == DATA_DEFEND_BANK && Step() == KROSUS)
                RallyTroops();
            else if (type == DATA_EXTRACT_SURVIVORS && Step() == STOP_GULDAN && _confronted)
            {
                Credit(CONFRONT_GULDAN);
                if (!instance->GetInstanceScenario()->IsComplete())
                    return;

                ForParticipants([](Player* player)
                {
                    // The spell shares credit with party members, but each
                    // viewer must get their own movie and transfer.
                    if (!OnMission(player) && !AssaultComplete(player))
                        return;

                    if (!player->IsAlive())
                    {
                        player->ResurrectPlayer(1.0f);
                        player->SpawnCorpseBones();
                    }
                    player->ExitVehicle();
                    player->CombatStopWithPets(true);
                    player->CastSpell(player, SPELL_BROKEN_SHORE_END, true);
                });
            }
            else
                StoryScenario::SetData(type, value);
        }

        void RazeCity(Unit* unit)
        {
            // CriteriaTreeXEffect links the targets to the four weighted
            // children of tree 42770 (42771, 49627, 49628 and 49629).
            switch (unit->GetEntry())
            {
                case NPC_ANCHORING_CRYSTAL:
                    BreakAnchor(unit);
                    break;
                case NPC_SHIELDED_ANCHOR:
                    for (uint32 entry : { GO_PORTAL_ONE, GO_PORTAL_TWO, GO_PORTAL_THREE, GO_PORTAL_FOUR })
                        if (GameObject* portal = unit->FindNearestGameObject(entry, 18.0f))
                        {
                            portal->SetGoState(GO_STATE_ACTIVE);
                            portal->SetRespawnTime(DAY);
                            portal->UpdateObjectVisibility();
                            break;
                        }
                    Credit(CITY_TWO);
                    break;
                case NPC_FELGUARD_INVADER:
                case NPC_FELFIRE_IMP:
                case NPC_WRATHGUARD_DREADBLADE:
                case NPC_BURNING_TERRORHOUND:
                case NPC_FELSLAG_IMP:
                case NPC_GRINNING_SHADOWSTALKER:
                case NPC_EREDAR_CHAOS_GUARD:
                    Credit(CITY_ONE);
                    break;
                case NPC_LIVING_FELBLAZE:
                case NPC_DARK_WORSHIPPER:
                case NPC_SHADOWSWORN_HARBINGER:
                case NPC_SOULBOUND_DESTRUCTOR:
                    Credit(CITY_TWO);
                    break;
                case NPC_ENSLAVED_DAWNBRINGER:
                case NPC_CITY_PAINBRINGER:
                case NPC_MOTHER_VIRILA:
                case NPC_BURNING_SENTRY:
                    Credit(CITY_FIVE);
                    break;
                case NPC_BAELINAR:
                case NPC_ANOSTRONOTH:
                case NPC_VARUDIS:
                case NPC_MALIFICUS:
                case NPC_FEL_LORD_ZARNOZ:
                case NPC_FEL_LORD_RAKAZ:
                case NPC_FEL_LORD_DUKAZ:
                case NPC_INFERNAL_SIEGEBREAKER:
                    Credit(CITY_TEN);
                    break;
                default:
                    break;
            }
        }

        void FreeScouts()
        {
            instance->GetInstanceScenario()->SetCheckpoint(5025);
            if (Creature* varian = GetCreature(NPC_VARIAN))
            {
                std::list<GameObject*> cages;
                varian->GetGameObjectListWithEntryInGrid(cages, GO_LEGION_CAGE_PATH, 50.0f);
                for (GameObject* cage : cages)
                    cage->AI()->DoAction(ACTION_RESCUE);
            }

            Dialogue(CONVERSATION_CRUSADE);
            RallyTroops();
            for (uint32 entry : { NPC_VARIAN, NPC_JAINA, NPC_GENN, NPC_MEKKATORQUE })
                if (Creature* leader = GetCreature(entry))
                    Rally(leader);
        }

        void PresentCity(Player* player)
        {
            if (!player->IsAlive() || !OnMission(player) || player->IsBeingTeleported() ||
                player->GetSceneMgr().GetActiveSceneCount(PACKAGE_BLACK_CITY))
                return;

            if (_cityArrivals.count(player->GetGUID()))
            {
                // A death before crossing the bridge still releases at 5025.
                if (player->IsWithinDist3d(1094.9f, 2350.73f, 19.96f, 5.0f))
                    player->CastSpell(player, SPELL_STAGE_THREE_PORT, true);
                return;
            }

            player->ExitVehicle();
            player->CombatStopWithPets(true);
            player->CastSpell(player, SPELL_STAGE_THREE_SCENE, true);
        }

        void ReachChasm()
        {
            _atChasm = true;
            instance->LoadGrid(1411.5f, 2138.0f);
            instance->LoadGrid(1494.6f, 1750.5f);
            instance->LoadGrid(1427.3f, 1776.2f);
            uint32 rank = 0;
            for (uint32 entry : { NPC_JAINA, NPC_MEKKATORQUE, NPC_VARIAN, NPC_GENN })
                if (Creature* leader = GetCreature(entry))
                {
                    Halt(leader);
                    Position start(1409.0f + rank * 2.0f, 2143.0f + rank, 21.8f, 5.0f);
                    leader->SetHomePosition(start);
                    leader->NearTeleportTo(start);
                    ++rank;
                }

            rank = 0;
            for (ObjectGuid const& guid : _troops)
                if (Creature* soldier = instance->GetCreature(guid))
                {
                    Halt(soldier);
                    Position start(1407.0f + (rank % 6) * 1.5f, 2148.0f + (rank / 6) * 1.5f, 21.8f, 5.0f);
                    soldier->SetHomePosition(start);
                    soldier->NearTeleportTo(start);
                    ++rank;
                }

            if (Creature* guldan = GetCreature(NPC_GULDAN))
                if (Creature* tirion = GetCreature(NPC_TIRION))
                    guldan->CastSpell(tirion, SPELL_FEL_CHAINS, true);

            _story.ScheduleEvent(EVENT_MEKKATORQUE, 3200);
            _story.ScheduleEvent(EVENT_FREEZE, 5200);
            _story.ScheduleEvent(EVENT_BRIDGE, 11200);
            _story.ScheduleEvent(EVENT_TO_TIRION, 14200);
        }

        void CreateBridge(Position const& location)
        {
            if (Creature* jaina = GetCreature(NPC_JAINA))
            {
                jaina->RemoveAurasDueToSpell(SPELL_SUMMON_ICE);
                jaina->SummonGameObject(GO_ICE_BRIDGE, location,
                    QuaternionData::fromEulerAnglesZYX(location.GetOrientation(), 0.0f, 0.0f), DAY);
            }
        }

        void FindTirion(Player* player)
        {
            if (!player->IsAlive() || !_cityArrivals.count(player->GetGUID()))
                return;

            if (player->GetPositionY() < 2078.0f && player->GetPositionZ() > 18.0f)
                instance->GetInstanceScenario()->SetCheckpoint(5026);

            if (!player->IsWithinDist3d(1485.0f, 1815.0f, 37.34f, 37.0f))
                return;

            if (Creature* krosus = GetCreature(NPC_KROSUS))
            {
                Credit(LOCATE_TIRION, player);
                Dialogue(CONVERSATION_THE_HIGHLORD);
                krosus->AI()->DoAction(ACTION_TIRION);
            }
        }

        void ApproachTomb()
        {
            March(GetCreature(NPC_VARIAN), ToTheTomb, 0.0f);
            March(GetCreature(NPC_JAINA), ToTheTomb, 1.5f);
            March(GetCreature(NPC_GENN), ToTheTomb, -1.5f);
            March(GetCreature(NPC_MEKKATORQUE), ToTheTomb, 3.0f);
            MarchTroops(ToTheTomb);
            _story.ScheduleEvent(EVENT_READY_TO_FIGHT, 13000);
        }

        void UpdateTomb(Player* player)
        {
            if (!player->IsAlive() || !OnMission(player))
                return;

            if (Creature* guldan = GetCreature(NPC_GULDAN))
            {
                // The portal remains lethal during both waves. Keep the
                // boundary inside the nearest attacker spawn (16.6 yards).
                if (player->IsInDist(guldan, 15.0f))
                {
                    player->CastSpell(player, SPELL_GAZE_OF_SARGERAS, true);
                    guldan->Whisper(123033, player, true);
                    return;
                }

                if (_confronted || !player->IsWithinDist3d(1612.04f, 1706.06f, 77.56f, 48.0f))
                    return;

                _confronted = true;
                RallyTroops();
                for (uint32 entry : { NPC_VARIAN, NPC_JAINA, NPC_GENN, NPC_MEKKATORQUE })
                    if (Creature* leader = GetCreature(entry))
                        Rally(leader);
                guldan->AI()->DoAction(ACTION_CONFRONT_GULDAN);
            }
        }

        void HandleStoryEvent(uint32 eventId)
        {
            switch (eventId)
            {
                case EVENT_CHARGE_BEACH:
                    ChargeBeach();
                    break;
                case EVENT_CLIMB:
                    March(GetCreature(NPC_GENN), UpTheHill, 0.0f);
                    March(GetCreature(NPC_JAINA), UpTheHill, 2.0f);
                    MarchTroops(UpTheHill);
                    _story.ScheduleEvent(CONVERSATION_CLIFF, 38000);
                    _story.ScheduleEvent(EVENT_CLIFF_SCENE, 67000);
                    break;
                case EVENT_CLIFF_SCENE:
                    _showingCliff = true;
                    instance->LoadGrid(1075.81f, 2291.56f); // Command ship above the descent
                    instance->LoadGrid(King.GetPositionX(), King.GetPositionY());
                    break;
                case EVENT_DESCEND:
                    Dialogue(CONVERSATION_ADVANCE);
                    March(GetCreature(NPC_GENN), DownToVarian, 0.0f);
                    March(GetCreature(NPC_JAINA), DownToVarian, 2.0f);
                    MarchTroops(DownToVarian);
                    _story.ScheduleEvent(EVENT_BOMBARDMENT, 3000);
                    break;
                case EVENT_BOMBARDMENT:
                    if (Creature* ship = instance->GetCreature(_commandShip))
                    {
                        // One shot per volley, even in a full raid. Snapshot the
                        // impact point so the player can run out of the blast.
                        Player* target = nullptr;
                        uint32 count = 0;
                        ForParticipants([&](Player* player)
                        {
                            if (player->IsAlive() && OnMission(player) && player->IsWithinDist3d(950.0f, 2325.0f, 45.0f, 140.0f))
                                if (urand(1, ++count) == 1)
                                    target = player;
                        });

                        Position const& impact = target ? target->GetPosition() : DownToVarian[urand(4, 16)];
                        ship->CastSpell(impact.GetPositionX(), impact.GetPositionY(), impact.GetPositionZ(), SPELL_FEL_ARTILLERY, true);
                    }

                    _story.ScheduleEvent(EVENT_BOMBARDMENT, 6000);
                    break;
                case EVENT_REINFORCEMENTS:
                    SendReinforcement();
                    break;
                case EVENT_TO_THE_CRUSADE:
                    March(GetCreature(NPC_VARIAN), ToTheCrusade, 0.0f);
                    March(GetCreature(NPC_JAINA), ToTheCrusade, 2.0f);
                    March(GetCreature(NPC_GENN), ToTheCrusade, -2.0f);
                    March(GetCreature(NPC_MEKKATORQUE), ToTheCrusade, 4.0f);
                    MarchTroops(ToTheCrusade);
                    break;
                case EVENT_RESCUE:
                    FreeScouts();
                    break;
                case EVENT_MEKKATORQUE:
                    if (Creature* mekkatorque = GetCreature(NPC_MEKKATORQUE))
                        mekkatorque->Say(99233);
                    break;
                case EVENT_FREEZE:
                    if (Creature* jaina = GetCreature(NPC_JAINA))
                    {
                        jaina->Say(99234);
                        jaina->CastSpell(jaina, SPELL_SUMMON_ICE, true);
                    }
                    break;
                case EVENT_BRIDGE:
                    CreateBridge({ 1420.85f, 2107.47f, 21.659f, 1.8675f });
                    break;
                case EVENT_TO_TIRION:
                    March(GetCreature(NPC_VARIAN), ToTheHighlord, 0.0f);
                    March(GetCreature(NPC_JAINA), ToTheHighlord, 1.5f);
                    March(GetCreature(NPC_GENN), ToTheHighlord, -1.5f);
                    March(GetCreature(NPC_MEKKATORQUE), ToTheHighlord, 3.0f);
                    MarchTroops(ToTheHighlord);
                    break;
                case EVENT_SECOND_BRIDGE:
                    if (Creature* jaina = GetCreature(NPC_JAINA))
                    {
                        jaina->SetFacingTo(5.17f);
                        jaina->CastSpell(jaina, SPELL_SUMMON_ICE, true);
                    }
                    _story.ScheduleEvent(EVENT_CROSS_THE_CHASM, 6000);
                    break;
                case EVENT_HORDE_CROSSING:
                {
                    if (Creature* thrall = GetCreature(NPC_THRALL))
                        thrall->SummonGameObject(GO_HORDE_BRIDGE, 1453.84f, 1694.59f, 34.25f, 2.37f,
                            QuaternionData::fromEulerAnglesZYX(2.37f, 0.0f, 0.0f), DAY);
                    uint32 index = 0;
                    for (ObjectGuid const& guid : _horde)
                    {
                        March(instance->GetCreature(guid), HordeCrossing, 1.5f * (index % 5) - 3.0f, 2.0f * (index / 5));
                        ++index;
                    }
                    _story.ScheduleEvent(EVENT_DEFEND_RIDGE, 67500);
                    break;
                }
                case EVENT_DEFEND_RIDGE:
                {
                    // The Horde is fighting on higher ground. These deaths
                    // must never count towards the Alliance's two waves.
                    for (ObjectGuid const& guid : _horde)
                        if (Creature* guard = instance->GetCreature(guid))
                            Rally(guard);
                    std::list<TempSummon*> flank;
                    instance->SummonCreatureGroup(8, &flank);
                    if (Creature* sylvanas = GetCreature(NPC_SYLVANAS))
                        for (TempSummon* demon : flank)
                            demon->AI()->AttackStart(sylvanas);
                    break;
                }
                case EVENT_CROSS_THE_CHASM:
                    CreateBridge({ 1536.26f, 1776.97f, 37.263f, 2.03f });
                    March(GetCreature(NPC_VARIAN), AcrossTheChasm, 0.0f);
                    March(GetCreature(NPC_JAINA), AcrossTheChasm, 1.5f);
                    March(GetCreature(NPC_GENN), AcrossTheChasm, -1.5f);
                    March(GetCreature(NPC_MEKKATORQUE), AcrossTheChasm, 3.0f);
                    MarchTroops(AcrossTheChasm);
                    _story.ScheduleEvent(EVENT_RIDGE, 20500);
                    break;
                case EVENT_RIDGE:
                    Dialogue(CONVERSATION_THE_RIDGE);
                    _story.ScheduleEvent(EVENT_APPROACH_TOMB, 13839);
                    break;
                case EVENT_APPROACH_TOMB:
                    ApproachTomb();
                    break;
                case EVENT_READY_TO_FIGHT:
                    _atTomb = true;
                    instance->GetInstanceScenario()->SetCheckpoint(5027);
                    break;
                default:
                    Dialogue(eventId);
                    break;
            }
        }

        void Update(uint32 diff) override
        {
            if (!_started || !Participant())
                return;

            if (Step() == THE_BROKEN_SHORE)
            {
                UpdateVoyage(diff);
                return;
            }

            _story.Update(diff);
            while (uint32 eventId = _story.ExecuteEvent())
                HandleStoryEvent(eventId);

            switch (Step())
            {
                case STORM_THE_BEACH:
                    if (!_explained && !Participant()->GetMovie())
                    {
                        _explained = true;
                        _story.ScheduleEvent(EVENT_CHARGE_BEACH, 8000);
                        _story.ScheduleEvent(CONVERSATION_CRYSTALS, 19000);
                    }
                    break;
                case DEFEAT_COMMANDER:
                    if (!_landing)
                        if (Creature* arganoth = GetCreature(NPC_ARGANOTH))
                        {
                            _landing = true;
                            arganoth->AI()->DoAction(ACTION_LAND);
                        }
                    break;
                case FIND_VARIAN:
                    if (_showingCliff)
                        ForParticipants([this](Player* player) { PresentCliff(player); });
                    if (_descending)
                        ForParticipants([this](Player* player)
                        {
                            if (Step() == FIND_VARIAN && player->IsAlive() && player->IsWithinDist3d(&King, 30.0f))
                                ReachVarian(player);
                        });
                    break;
                case THE_HIGHLORD:
                    if (!_showingCity)
                    {
                        _story.Reset();
                        _showingCity = true;
                        instance->GetInstanceScenario()->SetCheckpoint(5025);
                    }
                    ForParticipants([this](Player* player)
                    {
                        PresentCity(player);
                        if (_atChasm && Step() == THE_HIGHLORD)
                            FindTirion(player);
                    });
                    break;
                case STOP_GULDAN:
                    if (_atTomb)
                        ForParticipants([this](Player* player) { UpdateTomb(player); });
                    break;
                default:
                    break;
            }
        }

    private:
        bool _started = false;
        bool _approachingBeach = false;
        ObjectGuid _ship;
        GuidUnorderedSet _boarding;
        EventMap _voyage;
        EventMap _story;
        std::map<ObjectGuid, uint8> _crystals;
        uint8 _spires = 0;
        bool _explained = false;
        bool _landing = false;
        bool _showingCliff = false;
        bool _descending = false;
        GuidUnorderedSet _beachDemons;
        GuidSet _troops;
        GuidSet _kingsGuard;
        GuidUnorderedSet _horde;
        GuidUnorderedSet _cliffArrivals;
        bool _showingCity = false;
        bool _atChasm = false;
        bool _atTomb = false;
        bool _confronted = false;
        GuidUnorderedSet _cityArrivals;
        ObjectGuid _commandShip;
        ObjectGuid _reinforcement;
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
