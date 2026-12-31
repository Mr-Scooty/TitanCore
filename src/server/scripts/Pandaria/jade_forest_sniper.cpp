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
#include "jade_forest_reports.h"
#include "GameObject.h"
#include "Map.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"

using namespace JadeForest;
using namespace JadeReports;

namespace
{
    enum SniperActors
    {
        NPC_AMBER       = 55405,
        NPC_LU          = 55406,
        NPC_RELL        = 55407,
        NPC_SULLY       = 55408,
        NPC_EXPLOSIVES  = 55410,
        NPC_WHOMPER     = 55411,
        NPC_CHARGER     = 55473,
        NPC_ROAMER      = 55484,
        NPC_PATROL      = 55485,
        NPC_VANGUARD    = 55498,
        NPC_REINFORCEMENT = 55505,

        NPC_KIRYN       = 55667,
        NPC_SHOKIA      = 55702,
        NPC_RIKO        = 55704,
        NPC_POOLWATCHER = 55709,
        NPC_WATCH_PATROL = 55710,
        NPC_WATCH_ROAMER = 55711,
        NPC_SOLDIER     = 55781,
        NPC_POISON      = 55784,
        NPC_PURSUER     = 55791,
        NPC_JINYU       = 55793
    };

    struct Screen
    {
        Position View;
        Position Destination;
    };

    // The first view and Sully's starting point are the destinations of
    // 103620 and 103623. The subsequent views follow the road into Grookin Hill.
    Screen const Grookin[] =
    {
        { { 1296.96f, -430.16f, 344.72f, 1.57f }, { 1297.0f,  -415.0f,  342.0f, 4.7f } },
        { { 1300.0f,  -416.0f,  351.0f,  4.75f }, { 1301.0f,  -441.0f,  346.5f,  4.7f } },
        { { 1301.0f,  -463.0f,  365.0f,  5.8f  }, { 1326.0f,  -476.0f,  355.4f,  5.7f } },
        { { 1332.44f, -513.58f, 366.0f,  1.04f }, { 1346.0f,  -490.0f,  352.9f,  0.0f } },
        { { 1355.83f, -512.86f, 368.0f,  1.32f }, { 1365.0f,  -477.0f,  354.8f,  0.0f } },
        { { 1367.36f, -498.9f,  364.0f,  0.79f }, { 1390.0f,  -476.0f,  350.2f,  0.0f } }
    };

    Screen const Pearlfin[] =
    {
        { { -250.0f, -2730.0f, 7.0f, 1.34f }, { -244.0f, -2705.0f, 0.2f, 1.3f } },
        { { -254.0f, -2696.0f, 7.5f, 0.93f }, { -237.0f, -2673.0f, 1.0f, 1.4f } },
        { { -240.0f, -2674.0f, 7.0f, 1.06f }, { -226.0f, -2649.0f, 0.1f, 1.0f } },
        { { -225.0f, -2643.0f, 7.0f, 0.67f }, { -201.0f, -2624.0f, 0.1f, 1.0f } },
        { { -241.0f, -2615.0f, 7.0f, 0.70f }, { -222.0f, -2599.0f, 0.1f, 5.5f } },
        { { -188.0f, -2621.0f, 7.0f, 3.04f }, { -203.0f, -2620.0f, 0.1f, 1.0f } }
    };
}

struct npc_jade_sniper_report : ReportAI
{
    npc_jade_sniper_report(Creature* creature) :
        ReportAI(creature, creature->GetEntry() == NPC_AMBER ? TAKE_NO_PRISONERS : LIKE_JINYU_IN_A_BARREL),
        _alliance(creature->GetEntry() == NPC_AMBER), _escort(_alliance ? NPC_SULLY : NPC_KIRYN) { }

    void Begin(Player* player) override
    {
        if (_alliance)
        {
            Spawn(player, NPC_RELL, { 1138.69f, -600.94f, 397.08f, 2.5f });
            Spawn(player, NPC_LU, { 1137.1f, -600.0f, 397.2f, 5.7f });
            if (Creature* rell = Get(NPC_RELL))
                rell->SetStandState(UNIT_STAND_STATE_DEAD);
            Narrate(player, 54132);
            Speak(player, NPC_RELL, 54134, 3000);
            Speak(player, NPC_AMBER, 54135, 5900);
        }
        else
        {
            Spawn(player, NPC_SOLDIER, { -161.4f, -2929.2f, 103.55f, 5.6f });
            Narrate(player, 54469);
            Speak(player, NPC_SHOKIA, 54470, 3100);
            Speak(player, NPC_SOLDIER, 54471, 5900);
            Perform(player, Get(NPC_SOLDIER), 6500, [](Player*, Creature* prisoner)
            {
                if (Player* listener = Listener(prisoner, LIKE_JINYU_IN_A_BARREL))
                {
                    listener->GetVehicleBase()->SendPlaySpellVisual(prisoner->GetGUID(), 21907, 0, 0, 0.0f);
                    prisoner->SetStandState(UNIT_STAND_STATE_DEAD);
                }
            });
        }
        Speak(player, me->GetEntry(), _alliance ? 54133 : 54472, 7900);
    }

    void PassengerBoarded(Unit* who, int8 seat, bool apply) override
    {
        // ChangeSeat removes the passenger from the walking seat before
        // attaching them to the rifle camera. Only an actual exit ends the report.
        if (_scoped && ((seat == 0 && !apply) || (seat == 1 && apply)))
            return;
        ReportAI::PassengerBoarded(who, seat, apply);
    }

    void DoAction(int32 /*action*/) override
    {
        Vehicle* vehicle = me->GetVehicleKit();
        if (_scoped || !vehicle)
            return;

        if (Unit* shooter = vehicle->GetPassenger(0))
        {
            _scoped = true;
            shooter->ChangeSeat(1);
            me->SetControlled(true, UNIT_STATE_ROOT);
            me->SetDisableGravity(true);
            me->SetDisplayId(11686);
            ClearActors();
            _wait = 1000;
        }
    }

    Screen const& Current() const
    {
        return (_alliance ? Grookin : Pearlfin)[_stage];
    }

    Position Ground(float forward, float side) const
    {
        Position position = Current().Destination;
        position.SetOrientation(Current().View.GetOrientation());
        position.RelocateOffset({ forward, side, 0.0f, 0.0f });
        float z = me->GetMap()->GetWaterOrGroundLevel(me->GetPhaseShift(), position.GetPositionX(),
            position.GetPositionY(), position.GetPositionZ() + 3.0f);
        if (z > INVALID_HEIGHT && fabs(z - position.GetPositionZ()) < 9.0f)
            position.m_positionZ = z + 0.1f;
        return position;
    }

    void Target(Player* player, uint32 entry, Position const& position)
    {
        if (Creature* target = Spawn(player, entry, position))
        {
            target->setRegeneratingHealth(false);
            target->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            target->SetFacingToObject(me);
            _targets.emplace(target->GetGUID(), entry == NPC_VANGUARD ? urand(3, 4) : 1);
            if (entry == NPC_PATROL || entry == NPC_WATCH_PATROL)
                target->GetMotionMaster()->MovePoint(1, Ground(_stage ? 4.0f : -2.0f, -4.0f), false);
            else if (entry == NPC_ROAMER || entry == NPC_WATCH_ROAMER)
                target->GetMotionMaster()->MoveRandom(3.5f);
            else if (entry == NPC_CHARGER || entry == NPC_REINFORCEMENT || entry == NPC_PURSUER || entry == NPC_JINYU)
            {
                target->CastSpell(target, 104766, true);
                target->GetMotionMaster()->MovePoint(1, Current().Destination, false);
            }
        }
    }

    void Hurt(Creature* ally, uint32 percent)
    {
        if (ally->GetHealthPct() <= percent)
        {
            ally->SetStandState(UNIT_STAND_STATE_DEAD);
            _failed = true;
        }
        else
            ally->ModifyHealth(-int64(ally->CountPctFromMaxHealth(percent)));
    }

    bool Shoot(Player* player, Creature* target)
    {
        auto shot = _targets.find(target->GetGUID());
        if (shot == _targets.end() || _failed || _reload || !me->IsWithinDistInMap(target, 70.0f))
            return false;

        _reload = 375;
        me->SendPlaySpellVisual(target->GetGUID(), 21741, 0, 0, 135.0f);
        if (--shot->second && !roll_chance_i(15))
        {
            target->SetHealth(target->GetMaxHealth() * shot->second / (shot->second + 1));
            return true;
        }

        _targets.erase(shot);
        target->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        if (_stage == 2)
        {
            // Play only the visual. The unrestricted area spell would also
            // damage unrelated players' reports at the same coordinates.
            target->SendPlaySpellVisual(target->GetGUID(), _alliance ? 21790 : 24471, 0, 0, 0.0f);
            if (Creature* ally = Get(_escort))
                if (ally->IsWithinDistInMap(target, 6.0f))
                {
                    Speak(player, _escort, _alliance ? 54147 : 54488);
                    Hurt(ally, 20);
                }
        }
        else
        {
            target->StopMoving();
            target->SetStandState(UNIT_STAND_STATE_DEAD);
        }
        target->DespawnOrUnsummon(900);
        return true;
    }

    void EnterScreen(Player* player)
    {
        Screen const& screen = Current();
        me->GetMap()->LoadGrid(screen.View.GetPositionX(), screen.View.GetPositionY());
        me->NearTeleportTo(screen.View);
        _elapsed = 0;
        _nextAttack = 10000;
        _nextCharge = 0;
        _waveDuration = 0;

        if (!_stage)
        {
            Position start = _alliance ? Position(1299.44f, -402.29f, 340.62f, 4.7f) : screen.Destination;
            if (Creature* escort = Spawn(player, _escort, start))
            {
                escort->setRegeneratingHealth(false);
                if (_alliance)
                    escort->GetMotionMaster()->MovePoint(1, screen.Destination);
            }
            Narrate(player, _alliance ? 54136 : 54473);
            Speak(player, me->GetEntry(), _alliance ? 54137 : 54474, 3200);
            Speak(player, _escort, _alliance ? 54138 : 54475, 6100);
            _delay = 6500;
            return;
        }

        _delay = 4200;
        if (_stage == 4 && !_alliance)
        {
            if (Creature* kiryn = Get(NPC_KIRYN))
                kiryn->CastSpell(kiryn, 104716, true);
            Narrate(player, 54482);
            Speak(player, NPC_SHOKIA, 54483, 2900);
            if (Creature* riko = Spawn(player, NPC_RIKO, screen.Destination))
                riko->setRegeneratingHealth(false);
            Speak(player, NPC_RIKO, 54484, 5500);
            _delay = 6000;
            return;
        }

        if (Creature* ally = Get(_escort))
            ally->GetMotionMaster()->MovePoint(1, screen.Destination);
        if (_stage == 1)
            Speak(player, _escort, _alliance ? 54139 : 54476, 900);
        else if (_stage == 2)
        {
            Speak(player, _escort, _alliance ? 54141 : 54477, 1200);
            Speak(player, me->GetEntry(), _alliance ? 54140 : 54478, 5200);
        }
        else if (_stage == 3)
        {
            Speak(player, _escort, _alliance ? 54142 : 54479);
            if (!_alliance)
                Speak(player, NPC_KIRYN, 54480, 3900);
        }
        else if (_stage == 4)
            Speak(player, NPC_SULLY, 54143);
        else if (_alliance)
        {
            Narrate(player, 54144);
            Speak(player, NPC_AMBER, 54145, 4400);
        }
        else if (Creature* riko = Get(NPC_RIKO))
        {
            Speak(player, NPC_RIKO, 54485);
            riko->GetMotionMaster()->MovePoint(1, screen.Destination, false);
            Speak(player, NPC_KIRYN, 54486, 4000);
        }
    }

    void Deploy(Player* player)
    {
        if (_stage == 2)
        {
            // The escort has to reach and plant each barrel, then get clear.
            if (Creature* ally = Get(_escort))
            {
                if (_barrels)
                {
                    Target(player, _alliance ? NPC_EXPLOSIVES : NPC_POISON, ally->GetPosition());
                    ally->HandleEmoteCommand(EMOTE_ONESHOT_LOOT);
                    if (_alliance)
                        Speak(player, NPC_SULLY, 54147 + _barrels);
                }

                if (_barrels < 3)
                {
                    ally->GetMotionMaster()->MovePoint(2, Ground(2.0f, 8.0f * (_barrels - 1)), false);
                    ++_barrels;
                    _delay = 3300;
                }
                else
                    ally->GetMotionMaster()->MovePoint(3, Ground(-7.0f, 0.0f), false);
            }
            return;
        }

        if (!_stage && _alliance)
        {
            Target(player, NPC_WHOMPER, { 1301.0f, -412.0f, 344.5f, 0.0f });
            Target(player, NPC_PATROL, { 1290.0f, -410.0f, 337.6f, 0.0f });
            Target(player, NPC_ROAMER, { 1296.0f, -418.0f, 341.9f, 0.0f });
            return;
        }

        if (_stage < 2 || (_stage == 3 && _alliance))
        {
            Target(player, _alliance ? NPC_WHOMPER : NPC_POOLWATCHER, Ground(3.0f, -7.0f));
            Target(player, _alliance ? NPC_PATROL : NPC_WATCH_PATROL, Ground(3.0f, 7.0f));
            Target(player, _alliance ? NPC_ROAMER : NPC_WATCH_ROAMER, Ground(6.0f, 0.0f));
            if (_stage)
                Target(player, _alliance ? NPC_WHOMPER : NPC_POOLWATCHER, Ground(-2.0f, 4.0f));
            return;
        }

        if (_stage == 5 && _alliance)
            for (float side : { -8.0f, 0.0f, 8.0f })
                Target(player, NPC_VANGUARD, Ground(7.0f, side));

        // The two hozen rushes have 30 and 35 second timer summons
        // (103849 and 103871). A gap between attackers isn't a clear screen.
        _waveDuration = _alliance ? (_stage == 4 ? 30000 : 35000) : 18000;
        _nextCharge = _elapsed;
    }

    void Progress(Player* player, uint32 diff) override
    {
        if (!_scoped)
            return;

        if (_failed)
        {
            Return(player);
            return;
        }

        if (_wait)
        {
            if (diff < _wait)
            {
                _wait -= diff;
                return;
            }
            _wait = 0;
            if (_stage == 6)
            {
                player->KilledMonsterCredit(_escort);
                Return(player);
                return;
            }
            EnterScreen(player);
        }

        Creature* ally = Get(_stage == 4 && !_alliance ? NPC_RIKO : _escort);
        if (!ally || !Get(_escort))
        {
            Return(player);
            return;
        }

        _reload -= std::min(diff, _reload);
        _elapsed += diff;
        if (_delay)
        {
            _delay -= std::min(_delay, diff);
            if (!_delay)
                Deploy(player);
            return;
        }

        if (_waveDuration)
        {
            if (_elapsed >= _nextCharge)
            {
                uint32 guard = _alliance ? (_stage == 4 ? NPC_CHARGER : NPC_REINFORCEMENT) :
                    (_stage == 3 ? NPC_PURSUER : NPC_JINYU);
                Target(player, guard, Ground(11.0f, frand(-12.0f, 12.0f)));
                _nextCharge = _elapsed + 3000;
            }
            _waveDuration -= std::min(diff, _waveDuration);
        }

        if (_stage != 2 && _elapsed >= _nextAttack)
        {
            _nextAttack = _elapsed + 2000;
            for (auto const& target : _targets)
                if (Creature* enemy = ObjectAccessor::GetCreature(*me, target.first))
                {
                    if (!enemy->IsWithinDistInMap(ally, 3.0f))
                        enemy->GetMotionMaster()->MovePoint(2, ally->GetPosition(), false);
                    else
                    {
                        enemy->SetFacingToObject(ally);
                        enemy->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);
                        Hurt(ally, 4);
                    }
                }
        }

        if (!_targets.empty() || _waveDuration)
            return;

        _wait = 2100;
        if (_stage == 2 && _alliance)
            ally->HandleEmoteCommand(EMOTE_ONESHOT_DANCE);
        if (_stage == 3 && !_alliance)
            Narrate(player, 54481);

        if (++_stage == 6)
        {
            _wait = 6200;
            if (_alliance)
            {
                Speak(player, NPC_SULLY, 54146);
                ally->GetMotionMaster()->MovePoint(4, 1434.0f, -491.0f, 354.8f);
            }
            else
            {
                Speak(player, NPC_RIKO, 54487);
                ally->RemoveAurasDueToSpell(104716);
                ally->GetMotionMaster()->MovePoint(4, -172.0f, -2598.0f, 0.1f, false);
                if (Creature* riko = Get(NPC_RIKO))
                    riko->GetMotionMaster()->MoveFollow(ally, 2.0f, 2.6f);
            }
        }
    }

private:
    bool const _alliance;
    uint32 const _escort;
    bool _scoped = false;
    bool _failed = false;
    uint8 _stage = 0;
    int32 _barrels = 0;
    uint32 _wait = 0;
    uint32 _delay = 0;
    uint32 _elapsed = 0;
    uint32 _reload = 0;
    uint32 _nextAttack = 0;
    uint32 _nextCharge = 0;
    uint32 _waveDuration = 0;
    std::map<ObjectGuid, uint32> _targets;
};

struct npc_jade_sniper_target : public PassiveAI
{
    npc_jade_sniper_target(Creature* creature) : PassiveAI(creature) { }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        if (!player || !me->IsSummon() || me->ToTempSummon()->GetSummonerGUID() != player->GetGUID())
            return;

        if (Unit* scope = player->GetVehicleBase())
            if (scope->GetEntry() == NPC_AMBER || scope->GetEntry() == NPC_SHOKIA)
                if (npc_jade_sniper_report* report = CAST_AI(npc_jade_sniper_report, scope->GetAI()))
                    result = report->Shoot(player, me);
    }
};

class go_jade_sniper_rifle : public GameObjectScript
{
public:
    go_jade_sniper_rifle() : GameObjectScript("go_jade_sniper_rifle") { }

    bool OnGossipHello(Player* player, GameObject* rifle) override
    {
        uint32 quest = rifle->GetEntry() == 209621 ? TAKE_NO_PRISONERS : LIKE_JINYU_IN_A_BARREL;
        if (Needs(player, quest) && player->GetVehicleBase() && player->GetVehicleBase()->GetEntry() == Lookup(quest)->Entry)
            player->GetVehicleBase()->GetAI()->DoAction(1);
        return true;
    }
};

// Shokia's quest reward summons a personal Nazgrim (106409). Keep his
// usual quest-giver out of sight for the duration of the interrogation.
struct npc_jade_nazgrim_anduin : public PassiveAI
{
    explicit npc_jade_nazgrim_anduin(Creature* creature) : PassiveAI(creature) { }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* listener = summoner->ToPlayer();
        if (!listener)
            return;

        me->DespawnOrUnsummon(22500);
        Perform(listener, me, 200, [](Player* player, Creature* nazgrim)
        {
            Creature* anduin = player->FindNearestCreature(56562, 30.0f);
            Creature* general = player->FindNearestCreature(56339, 30.0f);
            if (!anduin || !general)
            {
                nazgrim->DespawnOrUnsummon();
                return;
            }

            Position post = general->GetPosition();
            PhasingHandler::RemovePhase(player, 948, true);
            After(player, 22400, [](Player* owner) { PhasingHandler::OnAreaChange(owner); });
            nazgrim->NearTeleportTo(post);
            nazgrim->SetWalk(true);
            nazgrim->GetMotionMaster()->MovePoint(1, 1443.8f, -548.8f, 353.12f);
            Line(player, nazgrim, 55377, 500);
            Line(player, nazgrim, 55363, 3600);
            Line(player, anduin, 55366, 7900);
            Line(player, nazgrim, 55365, 11300);
            Line(player, nazgrim, 55384, 16200);
            Perform(player, nazgrim, 20200, [post](Player*, Creature* actor)
            {
                actor->GetMotionMaster()->MovePoint(2, post);
            });
        });
    }
};

void AddSC_jade_forest_sniper()
{
    RegisterCreatureAI(npc_jade_nazgrim_anduin);
    RegisterCreatureAI(npc_jade_sniper_report);
    RegisterCreatureAI(npc_jade_sniper_target);
    new go_jade_sniper_rifle();
}
