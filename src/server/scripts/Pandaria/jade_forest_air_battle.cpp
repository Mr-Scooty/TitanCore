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
#include "GameObject.h"
#include "GameObjectModel.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "PhasingHandler.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "VMapFactory.h"
#include "World.h"
#include <G3D/Vector3.h>

using namespace JadeForest;

namespace
{
    enum Quests
    {
        QUEST_UNLEASH_HELL        = 31732,
        QUEST_ALLIANCE_LANDING    = 31733,
        QUEST_PAINT_IT_RED        = 31765,
        QUEST_HORDE_LANDING       = 31766
    };

    // Only the three idle, clickable gun emplacements use this phase.
    constexpr uint32 PHASE_GUNSHIP_EMPLACEMENTS = 817;

    enum Creatures
    {
        NPC_SKYFIRE_GYROCOPTER    = 66297,
        NPC_FLYING_GYROCOPTER    = 66295,
        NPC_GYROCOPTER_TURRET    = 66299,
        NPC_GUNSHIP_TURRET       = 66183,
        NPC_GRUNT                = 66398,
        NPC_SHREDDER             = 66397,
        NPC_REAPER_EXPLOSIVES    = 66530,
        NPC_SCAR_EXPLOSIVES      = 66559,
        NPC_SOLDIER              = 66200,
        NPC_LABORER              = 66202,
        NPC_CANNON               = 66203,
        NPC_PARACHUTE            = 66578,
        NPC_RAPPELLING_ROPE      = 66640,
        NPC_ROGERS               = 66292,
        NPC_RELL                 = 54617,
        NPC_SULLY                = 66510,
        NPC_NODD                 = 54615,
        NPC_NAZGRIM              = 55135,
        CREDIT_REAPER            = 66400,
        CREDIT_SCAR              = 66401,
        CREDIT_PARACHUTE         = 67061,
        CREDIT_RAPPEL            = 66646
    };

    enum Spells
    {
        SPELL_SHREDDER_ROUND     = 130162,
        SPELL_EXPLOSION          = 130423,
        SPELL_SHIP_EXPLOSION     = 130502,
        SPELL_SHIP_EXPLOSION_2   = 130532,
        SPELL_SHIP_EXPLOSION_3   = 130533,
        SPELL_SHIP_EXPLOSION_4   = 131189,
        SPELL_PARACHUTE_PACK     = 131129,
        SPELL_PARACHUTE          = 131372,
        SPELL_ROPE               = 130970
    };

    enum class Run
    {
        Base,
        Reaper,
        Scar,
        Return
    };

    // Positions on the two battlefields. Each group advances with the player,
    // so a second gunner can start a fresh run without resetting the first.
    Position const GarrosharPoint[] =
    {
        { -618.0f, -1698.0f, 13.2f }, { -615.0f, -1593.0f, 13.1f },
        { -596.0f, -1729.0f,  8.4f }, { -573.0f, -1579.0f, 13.7f },
        { -564.0f, -1722.0f,  8.7f }, { -548.0f, -1646.0f, 12.3f },
        { -743.0f, -1676.0f, 17.3f }, { -776.0f, -1766.0f, 10.9f },
        { -837.0f, -1752.0f,  9.1f }, { -764.0f, -1631.0f, 10.8f },
        { -681.0f, -1646.0f, 18.6f }, { -657.0f, -1580.0f, 11.2f }
    };

    Position const ThunderHold[] =
    {
        { 3109.1f, -883.0f, 268.3f }, { 3111.2f, -859.8f, 268.3f }, { 3111.2f, -874.0f, 268.3f },
        { 3121.8f, -849.0f, 268.3f }, { 3134.0f, -850.1f, 268.3f }, { 3143.0f, -842.2f, 268.3f },
        { 3151.0f, -834.8f, 268.3f }, { 3169.2f, -837.8f, 268.3f }, { 3177.0f, -845.4f, 268.3f },
        { 3196.1f, -850.0f, 268.3f }, { 3205.0f, -868.2f, 268.3f }, { 3207.0f, -884.9f, 268.3f },
        { 3218.0f, -894.1f, 268.3f }
    };

    Position const ThunderHoldReinforcements[] =
    {
        { 3132.0f, -868.0f, 268.3f }, { 3152.0f, -860.0f, 268.3f }, { 3169.0f, -865.0f, 268.3f },
        { 3189.0f, -872.0f, 268.3f }, { 3144.0f, -875.0f, 268.3f }, { 3122.0f, -890.0f, 270.8f },
        { 3065.0f, -820.0f, 228.7f }, { 3256.0f, -845.0f, 223.9f }, { 3087.0f, -838.0f, 221.0f }
    };

    Position const Patrol[] =
    {
        // The first two points are only needed for takeoff. Subsequent laps
        // start over the water, where the spline replaces the initial vertex.
        { -653.6f, -1482.5f, 130.5f }, { -649.0f, -1519.0f, 145.0f },
        { -612.0f, -1544.0f, 90.0f }, { -536.0f, -1631.0f, 77.0f },
        { -581.0f, -1751.0f, 68.0f }, { -720.0f, -1769.0f, 78.0f },
        { -830.0f, -1711.0f, 79.0f }, { -797.0f, -1582.0f, 71.0f },
        { -690.0f, -1550.0f, 81.0f }
    };

    Position const ReaperPowder[] =
    {
        { -976.0f, -1599.0f, 10.6f }, { -974.0f, -1599.0f, 10.6f }, { -976.0f, -1601.0f, 10.4f },
        { -964.0f, -1652.0f, 20.8f }, { -962.0f, -1652.0f, 20.3f }, { -964.0f, -1650.0f, 20.8f }
    };

    Position const ScarPowder[] =
    {
        { -976.0f, -1500.0f, 9.4f }, { -976.0f, -1502.0f, 9.7f }, { -978.0f, -1500.0f, 9.4f },
        { -974.0f, -1439.0f, 18.9f }, { -974.0f, -1437.0f, 18.7f }, { -976.0f, -1437.0f, 18.3f }
    };

    Position const SkyfireDeck = { -656.8f, -1482.4f, 130.25f, 0.0f };
    Position const SkyfireParachutes = { -666.8f, -1499.9f, 131.39f, 4.6f };
    Position const HellscreamsFistDeck = { 3153.4f, -742.7f, 301.0f, 4.6f };

    void Fly(Creature* vehicle)
    {
        vehicle->SetReactState(REACT_PASSIVE);
        vehicle->SetCanFly(true);
        vehicle->SetDisableGravity(true);
    }

    Player* Rider(Creature* vehicle)
    {
        if (Vehicle* kit = vehicle->GetVehicleKit())
            if (Unit* passenger = kit->GetPassenger(0))
                return passenger->ToPlayer();

        return nullptr;
    }
}

// A ground emplacement is shared. Board a personal copy so the next player
// can still click the gun, and keep the pilot's spline separate from aiming.
struct npc_jade_board_gun : public ScriptedAI
{
    explicit npc_jade_board_gun(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        bool skyfire = me->GetEntry() == NPC_SKYFIRE_GYROCOPTER;
        if (!Needs(player, skyfire ? QUEST_UNLEASH_HELL : QUEST_PAINT_IT_RED) || !player->IsAlive() ||
            player->GetVehicle() || player->IsInCombat() || !player->IsWithinDistInMap(me, INTERACTION_DISTANCE))
            return;

        player->RemoveAurasByType(SPELL_AURA_MOUNTED);
        TempSummon* gun = player->SummonCreature(skyfire ? NPC_GYROCOPTER_TURRET : NPC_GUNSHIP_TURRET,
            me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 600000, 0, true);
        if (!gun)
            return;

        gun->setFaction(player->getFaction());
        if (skyfire)
        {
            TempSummon* aircraft = player->SummonCreature(NPC_FLYING_GYROCOPTER, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 601000, 0, true);
            if (!aircraft)
            {
                gun->DespawnOrUnsummon();
                return;
            }

            Fly(aircraft);
            aircraft->SetSpeedRate(MOVE_FLIGHT, 3.5f);
            aircraft->SetSpeedRate(MOVE_RUN, 3.5f);
            gun->EnterVehicle(aircraft, 0);
        }
        else
            gun->SetControlled(true, UNIT_STATE_ROOT);

        player->EnterVehicle(gun, 0);
        result = true;
    }
};

struct npc_jade_gunner : public ScriptedAI
{
    explicit npc_jade_gunner(Creature* creature) : ScriptedAI(creature)
    {
        Fly(me);
    }

    void OnCharmed(bool /*apply*/) override { }

    void GetPassengerSavePosition(Player const* /*passenger*/, Position& position) const override
    {
        position = _deck;
    }

    void PassengerBoarded(Unit* who, int8 /*seat*/, bool apply) override
    {
        Player* player = who->ToPlayer();
        if (!player)
            return;

        if (!apply)
        {
            _scheduler.CancelAll();
            ClearTargets();
            if (player->IsAlive() && player->IsInWorld() && !player->IsBeingTeleported() && player->GetMapId() == 870)
                After(player, 100, [deck = _deck, gunship = me->GetEntry() == NPC_GUNSHIP_TURRET](Player* pilot)
                {
                    if (pilot->IsAlive() && !pilot->GetVehicle() && !pilot->IsBeingTeleported() && pilot->GetMapId() == 870)
                    {
                        if (gunship)
                            PhasingHandler::OnAreaChange(pilot);
                        pilot->NearTeleportTo(deck);
                    }
                });
            if (Unit* aircraft = me->GetVehicleBase())
                aircraft->ToCreature()->DespawnOrUnsummon(500);
            me->DespawnOrUnsummon(100);
            return;
        }

        if (me->GetEntry() == NPC_GUNSHIP_TURRET)
        {
            // Stand behind the particular gun the player used.
            _deck = me->GetPosition();
            _deck.m_positionX -= 3.0f * std::cos(_deck.GetOrientation());
            _deck.m_positionY -= 3.0f * std::sin(_deck.GetOrientation());
            PhasingHandler::RemovePhase(player, PHASE_GUNSHIP_EMPLACEMENTS, true);
            Speak(player, NPC_NAZGRIM, 68804);
            SpawnField(player, ThunderHold, NPC_CANNON);
            SpawnField(player, ThunderHoldReinforcements, NPC_SOLDIER);
        }
        else
        {
            if (NextRun(player) == Run::Base)
            {
                Speak(player, NPC_SULLY, 68005);
                QueueLine(3, NPC_RELL, 68006);
                QueueLine(7, NPC_ROGERS, 68007);
                QueueLine(10, NPC_RELL, 68008);
            }
            // The aircraft and its gun board on separate vehicle events.
            _scheduler.Schedule(Milliseconds(500), [this](TaskContext)
            {
                if (Player* pilot = Rider(me))
                    EnterRun(pilot, NextRun(pilot), true);
            });
        }
    }

    void Speak(Player* player, uint32 entry, uint32 line)
    {
        JadeForest::Talk(player, me->FindNearestCreature(entry, 500.0f), line);
    }

    void QueueLine(uint32 delay, uint32 entry, uint32 line)
    {
        _scheduler.Schedule(Seconds(delay), [this, entry, line](TaskContext)
        {
            if (Player* player = Rider(me))
                Speak(player, entry, line);
        });
    }

    void ClearTargets()
    {
        for (ObjectGuid const& guid : _targets)
            if (Creature* target = ObjectAccessor::GetCreature(*me, guid))
                target->DespawnOrUnsummon();

        _targets.clear();
    }

    void AddTarget(Player* player, uint32 entry, Position const& position)
    {
        if (TempSummon* target = player->SummonCreature(entry, position, TEMPSUMMON_TIMED_DESPAWN, 600000, 0, true))
        {
            target->SetReactState(REACT_PASSIVE);
            target->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            target->setActive(true);
            player->UpdateVisibilityOf(target);
            _targets.push_back(target->GetGUID());
        }
    }

    template<std::size_t N>
    void SpawnField(Player* player, Position const (&positions)[N], uint32 entry)
    {
        bool horde = entry != NPC_SHREDDER;
        for (Position const& pos : positions)
        {
            AddTarget(player, entry, pos);
            for (uint32 i = 0; i < 8; ++i)
            {
                Position dest = pos;
                float angle = i * M_PI / 4.0f;
                float distance = horde ? (i % 2 ? 4.0f : 3.0f) : (i % 2 ? 6.0f : 4.0f);
                dest.m_positionX += distance * std::cos(angle);
                dest.m_positionY += distance * std::sin(angle);
                dest.SetOrientation(angle);
                float floor = me->GetMap()->GetHeight(player->GetPhaseShift(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ() + 2.0f, true, 6.0f);
                if (std::abs(floor - pos.GetPositionZ()) > 4.0f)
                    continue;

                dest.m_positionZ = floor + 0.1f;
                AddTarget(player, horde ? (i % 3 ? NPC_SOLDIER : NPC_LABORER) : NPC_GRUNT, dest);
            }
        }
    }

    Run NextRun(Player* player) const
    {
        if (player->GetReqKillOrCastCurrentCount(QUEST_UNLEASH_HELL, NPC_GRUNT) < 60 ||
            player->GetReqKillOrCastCurrentCount(QUEST_UNLEASH_HELL, NPC_SHREDDER) < 8)
            return Run::Base;
        if (!player->GetReqKillOrCastCurrentCount(QUEST_UNLEASH_HELL, CREDIT_REAPER))
            return Run::Reaper;
        if (!player->GetReqKillOrCastCurrentCount(QUEST_UNLEASH_HELL, CREDIT_SCAR))
            return Run::Scar;
        return Run::Return;
    }

    // The pilot sets the centre of the turret's firing arc. Approach each
    // ship broadside, even when resuming directly from the Skyfire.
    void ApproachShip(Unit* aircraft, Run run, bool fromDeck)
    {
        float y = run == Run::Reaper ? -1622.0f : -1471.0f;
        std::vector<Position> path = { aircraft->GetPosition() };
        if (fromDeck)
            path.emplace_back(-723.0f, -1480.0f, 172.0f);
        else if (run == Run::Scar)
            path.emplace_back(-855.0f, -1540.0f, 98.0f);
        path.emplace_back(-842.0f, y, 90.0f);
        path.emplace_back(-885.0f, y, 74.0f);
        aircraft->GetMotionMaster()->MoveSmoothPath(run == Run::Reaper ? 2 : 3, path.data(), path.size(), false, true);
    }

    void EnterRun(Player* player, Run run, bool fromDeck = false)
    {
        Unit* aircraft = me->GetVehicleBase();
        if (!aircraft)
            return;

        ClearTargets();
        _run = run;
        switch (run)
        {
            case Run::Base:
                SpawnField(player, GarrosharPoint, NPC_SHREDDER);
                aircraft->GetMotionMaster()->MoveSmoothPath(1, Patrol, std::size(Patrol), false, true);
                break;
            case Run::Reaper:
                Speak(player, NPC_ROGERS, 68012);
                QueueLine(2, NPC_RELL, 68010);
                for (Position const& barrel : ReaperPowder)
                    AddTarget(player, NPC_REAPER_EXPLOSIVES, barrel);
                ApproachShip(aircraft, run, fromDeck);
                break;
            case Run::Scar:
                Speak(player, NPC_RELL, 68011);
                QueueLine(2, NPC_ROGERS, 68019);
                for (Position const& barrel : ScarPowder)
                    AddTarget(player, NPC_SCAR_EXPLOSIVES, barrel);
                ApproachShip(aircraft, run, fromDeck);
                break;
            case Run::Return:
            {
                Speak(player, NPC_ROGERS, 68013);
                QueueLine(2, NPC_ROGERS, 68014);
                QueueLine(5, NPC_RELL, 68015);
                QueueLine(9, NPC_ROGERS, 68020);
                Position const path[] =
                {
                    aircraft->GetPosition(), { -817.0f, -1430.0f, 148.0f }, { -733.0f, -1445.0f, 173.0f },
                    { -678.0f, -1478.0f, 151.0f }, { -657.0f, -1482.0f, 135.0f }
                };
                aircraft->GetMotionMaster()->MoveSmoothPath(4, path, std::size(path), false, true);
                break;
            }
        }
    }

    void FireRound(AuraEffect const* effect)
    {
        if (me->GetEntry() != NPC_GUNSHIP_TURRET || !Needs(Rider(me), QUEST_PAINT_IT_RED))
            return;

        // Full Autofire channels on the gun itself. Sample the mover's aim on
        // each round, so the player can sweep the fire across Thunder Hold.
        float yaw = me->GetOrientation();
        float pitch = me->m_movementInfo.pitch;
        if (!std::isfinite(pitch) || !std::isfinite(yaw))
            return;

        G3D::Vector3 muzzle(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 2.0f);
        G3D::Vector3 aim(std::cos(yaw) * std::cos(pitch), std::sin(yaw) * std::cos(pitch), std::sin(pitch));
        float range = sSpellMgr->AssertSpellInfo(SPELL_SHREDDER_ROUND)->GetMaxRange();
        G3D::Vector3 end = muzzle + aim * range;
        uint32 terrain = PhasingHandler::GetTerrainMapId(me->GetPhaseShift(), me->GetMap(), muzzle.x, muzzle.y);
        VMAP::VMapFactory::createOrGetVMapManager()->getObjectHitPos(terrain, muzzle.x, muzzle.y, muzzle.z,
            end.x, end.y, end.z, end.x, end.y, end.z, 0.0f);
        me->GetMap()->getObjectHitPos(me->GetPhaseShift(), muzzle.x, muzzle.y, muzzle.z,
            end.x, end.y, end.z, end.x, end.y, end.z, 0.0f);

        // A direct hit on a soldier or cannon can precede the deck impact.
        range = (end - muzzle).length();
        for (ObjectGuid const& guid : _targets)
            if (Creature* actor = ObjectAccessor::GetCreature(*me, guid))
            {
                G3D::Vector3 offset = G3D::Vector3(actor->GetPositionX(), actor->GetPositionY(), actor->GetPositionZ() + 1.0f) - muzzle;
                float along = aim.dot(offset);
                if (along > 0.0f && along < range && (offset - aim * along).squaredLength() < 2.25f)
                    range = along;
            }

        end = muzzle + aim * range;
        me->CastSpell(end.x, end.y, end.z, SPELL_SHREDDER_ROUND, true, nullptr, effect);
    }

    void Strike(Player* player, WorldLocation const& impact)
    {
        bool horde = me->GetEntry() == NPC_GUNSHIP_TURRET;
        if (Rider(me) != player || !Needs(player, horde ? QUEST_PAINT_IT_RED : QUEST_UNLEASH_HELL) ||
            me->GetExactDist(&impact) > 210.0f)
            return;

        float radius = horde ? sSpellMgr->AssertSpellInfo(SPELL_SHREDDER_ROUND)->GetEffect(EFFECT_0)->CalcRadius() : 10.0f;
        // A rocket touching any powder keg ignites the rest of that pile.
        Position blast = impact;
        if (_run == Run::Reaper || _run == Run::Scar)
            for (ObjectGuid const& guid : _targets)
                if (Creature* keg = ObjectAccessor::GetCreature(*me, guid))
                    if (keg->GetExactDist(&impact) <= radius)
                    {
                        blast = keg->GetPosition();
                        break;
                    }

        for (auto itr = _targets.begin(); itr != _targets.end();)
        {
            Creature* target = ObjectAccessor::GetCreature(*me, *itr);
            if (!target || target->GetExactDist(&blast) > radius)
            {
                ++itr;
                continue;
            }

            uint32 entry = target->GetEntry();
            target->CastSpell(target, SPELL_EXPLOSION, true);
            itr = _targets.erase(itr);
            if (entry == NPC_REAPER_EXPLOSIVES || entry == NPC_SCAR_EXPLOSIVES)
            {
                if (_targets.empty())
                {
                    ExplodeShip(player, entry == NPC_REAPER_EXPLOSIVES ? ReaperPowder : ScarPowder);
                    // Nearby pilots on this leg of the attack share the sinking.
                    uint32 credit = entry == NPC_REAPER_EXPLOSIVES ? CREDIT_REAPER : CREDIT_SCAR;
                    player->KilledMonsterCredit(credit);
                    std::list<Player*> pilots;
                    target->GetPlayerListInGrid(pilots, 150.0f);
                    for (Player* other : pilots)
                        if (other != player && Needs(other, QUEST_UNLEASH_HELL) && other->GetVehicleBase() &&
                            other->GetVehicleBase()->GetEntry() == NPC_GYROCOPTER_TURRET && NextRun(other) == _run)
                            other->KilledMonsterCredit(credit);
                }
            }
            else
                // Thunder Hold Laborers also credit the soldier objective through KillCredit1.
                player->KilledMonster(target->GetCreatureTemplate(), target->GetGUID());

            target->DespawnOrUnsummon(500);
        }
    }

    void ExplodeShip(Player* player, Position const* powder)
    {
        // Run the explosions down the deck without changing the hull under
        // another player's flight. The Reaper is part of the terrain.
        constexpr uint32 explosions[] = { SPELL_SHIP_EXPLOSION, SPELL_SHIP_EXPLOSION_2, SPELL_SHIP_EXPLOSION_3, SPELL_SHIP_EXPLOSION_4 };
        for (uint32 i = 0; i < std::size(explosions); ++i)
        {
            float t = float(i) / (std::size(explosions) - 1);
            Position point(powder[0].GetPositionX() * (1.0f - t) + powder[3].GetPositionX() * t,
                powder[0].GetPositionY() * (1.0f - t) + powder[3].GetPositionY() * t,
                powder[0].GetPositionZ() * (1.0f - t) + powder[3].GetPositionZ() * t);
            if (Creature* flare = Actor(player, WORLD_TRIGGER, point, 4500))
                Perform(player, flare, 100 + 400 * i, [spell = explosions[i]](Player*, Creature* trigger)
                {
                    trigger->CastSpell(trigger, spell, true);
                });
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
        if (_check > diff)
        {
            _check -= diff;
            return;
        }

        _check = 500;
        Player* player = Rider(me);
        if (!player)
        {
            me->DespawnOrUnsummon();
            return;
        }

        bool horde = me->GetEntry() == NPC_GUNSHIP_TURRET;
        uint32 quest = horde ? QUEST_PAINT_IT_RED : QUEST_UNLEASH_HELL;
        if (player->GetQuestStatus(quest) == QUEST_STATUS_NONE)
        {
            player->ExitVehicle();
            return;
        }

        if (horde)
        {
            if (player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE)
            {
                Speak(player, NPC_NAZGRIM, 68800);
                player->ExitVehicle();
            }
            return;
        }

        Unit* aircraft = me->GetVehicleBase();
        if (!aircraft)
        {
            player->ExitVehicle();
            return;
        }

        Run next = NextRun(player);
        if (next != _run)
            EnterRun(player, next);
        else if (aircraft->movespline->Finalized())
        {
            if (_run == Run::Base)
                aircraft->GetMotionMaster()->MoveSmoothPath(1, Patrol + 1, std::size(Patrol) - 1, false, true);
            else if (_run == Run::Return)
                player->ExitVehicle();
        }
    }

private:
    Position _deck = SkyfireDeck;
    std::vector<ObjectGuid> _targets;
    TaskScheduler _scheduler;
    Run _run = Run::Base;
    uint32 _check = 1500;
};

// 130163 - Full Autofire uses aura 48 with a 150 ms period in 7.3.5.
class spell_jade_full_autofire : public AuraScript
{
    PrepareAuraScript(spell_jade_full_autofire);

    bool Validate(SpellInfo const* info) override
    {
        return ValidateSpellInfo({ SPELL_SHREDDER_ROUND }) && info->GetEffect(EFFECT_0)->TriggerSpell == SPELL_SHREDDER_ROUND;
    }

    void CalculatePeriod(AuraEffect const* /*effect*/, bool& periodic, int32& /*period*/)
    {
        periodic = true;
    }

    void HandleTick(AuraEffect const* effect)
    {
        if (Creature* gun = GetTarget()->ToCreature())
            if (auto* ai = CAST_AI(npc_jade_gunner, gun->AI()))
                ai->FireRound(effect);
    }

    void Register() override
    {
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_jade_full_autofire::CalculatePeriod, EFFECT_0, SPELL_AURA_48);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_jade_full_autofire::HandleTick, EFFECT_0, SPELL_AURA_48);
    }
};

class spell_jade_bombardment : public SpellScript
{
    PrepareSpellScript(spell_jade_bombardment);

    void LaunchRocket(SpellEffIndex /*index*/)
    {
        // The projectile visual is on the triggered spell (130721), whose
        // unconditional kill credits are replaced by the hit test below.
        if (WorldLocation const* dest = GetHitDest())
            GetCaster()->SendPlaySpellVisual(*dest, GetCaster()->GetAngle(dest), 27973, 0, 0, GetSpellInfo()->Speed);
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Never apply the round's generic area damage to bystanders. Only
        // this gunner's personal battlefield participates in the hit.
        targets.clear();
    }

    void HandleMissile(SpellEffIndex index)
    {
        Creature* gun = GetCaster()->ToCreature();
        if (!gun || (gun->GetEntry() != NPC_GYROCOPTER_TURRET && gun->GetEntry() != NPC_GUNSHIP_TURRET))
            return;

        // The generic impact spells also contain unconditional credit effects.
        // Resolve the actual hit against this gunner's live targets instead.
        PreventHitDefaultEffect(index);
        if (Player* player = Rider(gun))
            if (WorldLocation const* dest = GetHitDest())
                if (auto* ai = CAST_AI(npc_jade_gunner, gun->AI()))
                    ai->Strike(player, *dest);
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_SHREDDER_ROUND)
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_jade_bombardment::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
            OnEffectHit += SpellEffectFn(spell_jade_bombardment::HandleMissile, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        }
        else
        {
            OnEffectLaunch += SpellEffectFn(spell_jade_bombardment::LaunchRocket, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
            OnEffectHit += SpellEffectFn(spell_jade_bombardment::HandleMissile, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
        }
    }
};

class go_jade_disembark : public GameObjectScript
{
public:
    go_jade_disembark() : GameObjectScript("go_jade_disembark") { }

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        bool parachute = go->GetEntry() == 215682;
        if (!Needs(player, parachute ? QUEST_ALLIANCE_LANDING : QUEST_HORDE_LANDING) ||
            player->GetVehicle() || player->IsInCombat() || !player->IsAlive())
            return true;

        player->RemoveAurasByType(SPELL_AURA_MOUNTED);
        if (TempSummon* ride = player->SummonCreature(parachute ? NPC_PARACHUTE : NPC_RAPPELLING_ROPE,
            go->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 30000, parachute ? 2476 : 2478, true))
            player->EnterVehicle(ride, 0);
        return true;
    }
};

struct npc_jade_descent : public ScriptedAI
{
    explicit npc_jade_descent(Creature* creature) : ScriptedAI(creature)
    {
        Fly(me);
    }

    void GetPassengerSavePosition(Player const* /*passenger*/, Position& position) const override
    {
        position = me->GetEntry() == NPC_PARACHUTE ? SkyfireParachutes : HellscreamsFistDeck;
    }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        if (!apply)
        {
            passenger->RemoveAurasDueToSpell(SPELL_ROPE);
            passenger->RemoveAurasDueToSpell(SPELL_PARACHUTE);
            passenger->RemoveAurasDueToSpell(SPELL_PARACHUTE_PACK);
            me->DespawnOrUnsummon(500);
            return;
        }

        if (me->GetEntry() == NPC_PARACHUTE)
        {
            passenger->CastSpell(passenger, SPELL_PARACHUTE_PACK, true);
            passenger->CastSpell(passenger, SPELL_PARACHUTE, true);
        }
        else
            passenger->CastSpell(passenger, SPELL_ROPE, true);

        _start = 600;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_start)
            return;
        if (_start > diff)
        {
            _start -= diff;
            return;
        }

        _start = 0;
        me->SetSpeedRate(MOVE_FLIGHT, 1.7f);
        if (me->GetEntry() == NPC_PARACHUTE)
        {
            Position const path[] =
            {
                me->GetPosition(), { -667.0f, -1510.0f, 135.0f },
                { -664.0f, -1518.0f, 119.0f }, { -631.5f, -1556.5f, 77.0f },
                { -581.2f, -1577.0f, 38.0f }, { -567.4f, -1593.0f, 14.5f }
            };
            me->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path), false, true);
        }
        else
        {
            Position const exits[] =
            {
                { 3133.95f, -749.47f, 229.6f }, { 3156.28f, -742.87f, 228.0f }, { 3168.55f, -738.02f, 230.5f }
            };
            Position const& exit = exits[me->GetPositionX() < 3145.0f ? 0 : me->GetPositionX() < 3160.0f ? 1 : 2];
            float x = exit.GetPositionX(), y = exit.GetPositionY();
            Position const path[] =
            {
                me->GetPosition(), { x, y, me->GetPositionZ() + 0.8f }, { x, y, 295.0f },
                { x, y, 278.0f }, { x, y, 253.0f }, exit
            };
            me->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path), false, true);
        }
    }

    void MovementInform(uint32 /*type*/, uint32 id) override
    {
        if (id != 1)
            return;

        if (Player* player = Rider(me))
        {
            bool parachute = me->GetEntry() == NPC_PARACHUTE;
            if (Needs(player, parachute ? QUEST_ALLIANCE_LANDING : QUEST_HORDE_LANDING))
                player->KilledMonsterCredit(parachute ? CREDIT_PARACHUTE : CREDIT_RAPPEL);

            player->ExitVehicle();
        }
        me->DespawnOrUnsummon(500);
    }

private:
    uint32 _start = 0;
};

class player_jade_air_battle : public PlayerScript
{
public:
    player_jade_air_battle() : PlayerScript("player_jade_air_battle") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (player->GetMapId() != 870 || player->GetVehicle())
            return;

        if (Needs(player, QUEST_ALLIANCE_LANDING))
        {
            player->RemoveAurasDueToSpell(SPELL_PARACHUTE_PACK);
            player->RemoveAurasDueToSpell(SPELL_PARACHUTE);
        }
        else if (Needs(player, QUEST_HORDE_LANDING))
            player->RemoveAurasDueToSpell(SPELL_ROPE);
    }

    void OnQuestStatusChange(Player* player, uint32 quest) override
    {
        if (!player->IsInWorld() || player->GetMapId() != 870 || !Needs(player, quest))
            return;

        if (quest == QUEST_UNLEASH_HELL)
            Line(player, player->FindNearestCreature(NPC_NODD, 40.0f), 68502, 500);
        else if (quest == QUEST_ALLIANCE_LANDING)
        {
            Creature* admiral = player->FindNearestCreature(NPC_ROGERS, 30.0f);
            Line(player, admiral, 68303, 500);
            Line(player, admiral, 68304, 3800);
            Line(player, admiral, 68306, 10200);
            Line(player, admiral, 68307, 17500);
        }
    }
};

void AddSC_jade_forest_air_battle()
{
    // The 7.3.5 extractor can omit the Stygian Scar from the gameobject
    // index even though the same WMO is present in the terrain vmaps.
    if (GameObjectDisplayInfoEntry const* display = sGameObjectDisplayInfoStore.LookupEntry(9563))
        if (display->FileDataID == 314827)
            RegisterGameObjectWmoFallback(sWorld->GetDataPath(), display->ID, "Orc_Ship_01.wmo",
                { display->GeoBoxMin.X, display->GeoBoxMin.Y, display->GeoBoxMin.Z },
                { display->GeoBoxMax.X, display->GeoBoxMax.Y, display->GeoBoxMax.Z });

    new player_jade_air_battle();
    RegisterCreatureAI(npc_jade_board_gun);
    RegisterCreatureAI(npc_jade_gunner);
    RegisterAuraScript(spell_jade_full_autofire);
    RegisterSpellScript(spell_jade_bombardment);
    new go_jade_disembark();
    RegisterCreatureAI(npc_jade_descent);
}
