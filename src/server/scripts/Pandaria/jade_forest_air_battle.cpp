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
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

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
        SPELL_EXPLOSION          = 130423,
        SPELL_SHIP_EXPLOSION     = 130502,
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
        { -612.0f, -1544.0f, 90.0f }, { -536.0f, -1631.0f, 77.0f },
        { -581.0f, -1751.0f, 68.0f }, { -720.0f, -1769.0f, 78.0f },
        { -830.0f, -1711.0f, 79.0f }, { -797.0f, -1582.0f, 71.0f },
        { -690.0f, -1550.0f, 81.0f }
    };

    Position const SkyfireDeck = { -654.2f, -1482.0f, 130.25f, 4.6f };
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
        position = me->GetEntry() == NPC_GUNSHIP_TURRET ? HellscreamsFistDeck : SkyfireDeck;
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
            if (Unit* aircraft = me->GetVehicleBase())
            {
                if (player->IsAlive() && player->IsInWorld() && !player->IsBeingTeleported() && player->GetMapId() == 870)
                    After(player, 100, [](Player* pilot)
                    {
                        if (pilot->IsAlive() && !pilot->GetVehicle())
                            pilot->NearTeleportTo(SkyfireDeck);
                    });
                aircraft->ToCreature()->DespawnOrUnsummon(500);
            }
            me->DespawnOrUnsummon(100);
            return;
        }

        if (me->GetEntry() == NPC_GUNSHIP_TURRET)
        {
            Speak(player, NPC_NAZGRIM, 68804);
            SpawnField(player, ThunderHold, NPC_CANNON);
            SpawnField(player, ThunderHoldReinforcements, NPC_SOLDIER);
        }
        else
        {
            Speak(player, NPC_SULLY, 68005);
            QueueLine(3, NPC_RELL, 68006);
            QueueLine(7, NPC_ROGERS, 68007);
            QueueLine(10, NPC_RELL, 68008);
            // The aircraft and its gun board on separate vehicle events.
            _scheduler.Schedule(Milliseconds(500), [this](TaskContext)
            {
                if (Player* pilot = Rider(me))
                    EnterRun(pilot, NextRun(pilot));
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
                float distance = i % 2 ? 6.0f : 4.0f;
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

    void EnterRun(Player* player, Run run)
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
                AddTarget(player, NPC_REAPER_EXPLOSIVES, { -976.0f, -1599.0f, 10.8f });
                AddTarget(player, NPC_REAPER_EXPLOSIVES, { -967.0f, -1645.0f, 17.9f });
                aircraft->GetMotionMaster()->MovePoint(2, -894.0f, -1628.0f, 72.0f, false);
                break;
            case Run::Scar:
                Speak(player, NPC_RELL, 68011);
                QueueLine(2, NPC_ROGERS, 68019);
                AddTarget(player, NPC_SCAR_EXPLOSIVES, { -979.0f, -1492.0f, 8.0f });
                AddTarget(player, NPC_SCAR_EXPLOSIVES, { -979.0f, -1450.0f, 8.0f });
                aircraft->GetMotionMaster()->MovePoint(3, -897.0f, -1464.0f, 76.0f, false);
                break;
            case Run::Return:
            {
                Speak(player, NPC_ROGERS, 68013);
                QueueLine(2, NPC_ROGERS, 68014);
                QueueLine(5, NPC_RELL, 68015);
                QueueLine(9, NPC_ROGERS, 68020);
                Position const path[] = { { -817.0f, -1430.0f, 127.0f }, { -708.0f, -1441.0f, 148.0f }, SkyfireDeck };
                aircraft->GetMotionMaster()->MoveSmoothPath(4, path, std::size(path), false, true);
                break;
            }
        }
    }

    void Strike(Player* player, WorldLocation const& impact)
    {
        bool horde = me->GetEntry() == NPC_GUNSHIP_TURRET;
        if (Rider(me) != player || !Needs(player, horde ? QUEST_PAINT_IT_RED : QUEST_UNLEASH_HELL) ||
            me->GetExactDist(&impact) > 210.0f)
            return;

        float radius = horde ? 15.0f : 10.0f;
        for (auto itr = _targets.begin(); itr != _targets.end();)
        {
            Creature* target = ObjectAccessor::GetCreature(*me, *itr);
            if (!target || target->GetExactDist(&impact) > radius)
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
                    target->CastSpell(target, SPELL_SHIP_EXPLOSION, true);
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
                aircraft->GetMotionMaster()->MoveSmoothPath(1, Patrol, std::size(Patrol), false, true);
            else if (_run == Run::Return)
                player->ExitVehicle();
        }
    }

private:
    std::vector<ObjectGuid> _targets;
    TaskScheduler _scheduler;
    Run _run = Run::Base;
    uint32 _check = 1500;
};

class spell_jade_bombardment : public SpellScript
{
    PrepareSpellScript(spell_jade_bombardment);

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
        OnEffectHit += SpellEffectFn(spell_jade_bombardment::HandleMissile, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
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
            Position const path[] = { { exit.GetPositionX(), exit.GetPositionY(), 295.0f }, exit };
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
    new player_jade_air_battle();
    RegisterCreatureAI(npc_jade_board_gun);
    RegisterCreatureAI(npc_jade_gunner);
    RegisterSpellScript(spell_jade_bombardment);
    new go_jade_disembark();
    RegisterCreatureAI(npc_jade_descent);
}
