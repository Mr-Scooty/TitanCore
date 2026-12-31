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

    // Vehicle seats 10252 and 10323 use fixed CameraModes 494 and 495.
    // Center the scope on the action and place the attackers across the
    // camera's line of sight. Turning the vehicle does not turn the camera.
    Position const Grookin[] =
    {
        { 1296.0f, -426.0f, 343.09f, 0.57f },
        { 1295.0f, -456.0f, 344.16f, 0.20f },
        { 1302.0f, -477.0f, 344.68f, 6.19f },
        { 1305.0f, -497.0f, 346.76f, 5.95f },
        { 1311.0f, -525.0f, 344.34f, 6.02f },
        { 1342.0f, -522.0f, 346.54f, 5.87f }
    };

    Position const Pearlfin[] =
    {
        { -247.0f, -2705.0f, 0.17f, 2.36f },
        { -256.0f, -2673.0f, 0.12f, 2.22f },
        { -281.0f, -2661.0f, 0.78f, 2.30f },
        { -279.0f, -2647.0f, 0.12f, 2.23f },
        { -295.0f, -2686.0f, 0.54f, 2.51f },
        { -292.0f, -2655.0f, 0.36f, 2.33f }
    };

    // Offsets relative to the direction from the rifle to the escort.
    Position const HillApproaches[] =
    {
        { 6.0f, -12.0f }, { 10.0f, 7.0f }, { 6.0f, 12.0f },
        { 10.0f, -6.0f }, { -3.0f, 11.0f }, { -3.0f, -11.0f }
    };

    // Keep the other waves clear of the willow branches and the huts.
    Position const Approaches[] =
    {
        { 2.0f, -7.0f }, { 6.0f, 4.0f }, { 1.0f, 8.0f },
        { 5.0f, -4.0f }, { -4.0f, 5.0f }, { -5.0f, -6.0f }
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
            if (Creature* prisoner = Spawn(player, NPC_SOLDIER, { -161.4f, -2929.2f, 104.26f, 5.6f }))
            {
                // The captive's faction is normally hostile to Shokia.
                prisoner->setFaction(35);
                prisoner->CombatStop(true);
                prisoner->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED);
            }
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

    Position const& Current() const
    {
        return (_alliance ? Grookin : Pearlfin)[_stage];
    }

    Position Ground(float forward, float side) const
    {
        Position position = Current();
        position.RelocateOffset({ forward, side, 0.0f, 0.0f });
        float z = me->GetMap()->GetWaterOrGroundLevel(me->GetPhaseShift(), position.GetPositionX(),
            position.GetPositionY(), position.GetPositionZ() + 3.0f);
        if (z > INVALID_HEIGHT && fabs(z - position.GetPositionZ()) < 9.0f)
            position.m_positionZ = z + 0.1f;
        return position;
    }

    void Approach(Creature* enemy)
    {
        // Leave room to click individual attackers once they reach the escort.
        float angle = Current().GetRelativeAngle(enemy);
        enemy->GetMotionMaster()->MovePoint(2, Ground(3.8f * std::cos(angle), 3.8f * std::sin(angle)), false);
    }

    void Target(Player* player, uint32 entry, Position const& position)
    {
        if (Creature* target = Spawn(player, entry, position))
        {
            target->setRegeneratingHealth(false);
            if ((!_alliance && _stage >= 2) || _stage == 5)
                target->SetObjectScale(1.2f);
            target->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            target->SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_ALLOW_ENEMY_INTERACT);
            // In the rifle seat the passenger sits 30 yards below the camera
            // focus. The client checks reach before sending CMSG_SPELL_CLICK.
            // Only the shooter's private, non-combat targets get this reach.
            target->SetFloatValue(UNIT_FIELD_COMBATREACH, 40.0f);
            target->SetFacingToObject(me);
            _targets.emplace(target->GetGUID(), entry == NPC_VANGUARD ? urand(3, 4) : 1);
            if (entry == NPC_PATROL || entry == NPC_WATCH_PATROL)
                target->GetMotionMaster()->MovePoint(1, _alliance && _stage == 1 ? Ground(-5.0f, -1.0f) : Ground(-3.0f, -4.0f), false);
            else if (entry == NPC_ROAMER || entry == NPC_WATCH_ROAMER)
            {
                Position const path[] = { position, Ground(7.0f, -3.0f), Ground(5.0f, 3.0f) };
                target->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path), true);
            }
            else if (entry == NPC_CHARGER || entry == NPC_REINFORCEMENT || entry == NPC_PURSUER || entry == NPC_JINYU)
            {
                target->CastSpell(target, 104766, true);
                Approach(target);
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
        if (shot == _targets.end() || _failed || _reload || !me->IsInMap(target) || me->GetExactDist(target) > 20.0f ||
            !Needs(player, _alliance ? TAKE_NO_PRISONERS : LIKE_JINYU_IN_A_BARREL))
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
                if (ally->GetExactDist(target) <= 6.0f)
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

    static void ShowHealth(Player* player, Creature* ally)
    {
        // The area aura displays its caster in the owner's unit frame.
        ally->SetOwnerGUID(player->GetGUID());
        ally->CastSpell(ally, 103843, true); // Sully's Unit Frame
    }

    void EnterScreen(Player* player)
    {
        Position const& screen = Current();
        // 103620 and 103623 supply the first view and Sully's spawn.
        Position view = !_stage && _alliance ? Position(1296.96f, -430.16f, 344.72f, 1.57f) : screen;
        me->GetMap()->LoadGrid(view.GetPositionX(), view.GetPositionY());
        me->NearTeleportTo(view);
        _elapsed = 0;
        // The opening dialogue bubbles cover the rifle sights for several
        // seconds. Let players see the guards before they close in.
        _nextAttack = _stage ? 10000 : 15000;
        _nextCharge = 0;
        _waveDuration = 0;

        if (!_stage)
        {
            Position start = _alliance ? Position(1299.44f, -402.29f, 340.62f, 4.7f) : screen;
            if (Creature* escort = Spawn(player, _escort, start))
            {
                escort->setRegeneratingHealth(false);
                if (_alliance)
                {
                    Position const path[] = { start, { 1300.0f, -411.0f, 342.56f }, screen };
                    escort->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path));
                }
                ShowHealth(player, escort);
            }
            Narrate(player, _alliance ? 54136 : 54473);
            Speak(player, me->GetEntry(), _alliance ? 54137 : 54474, 3200);
            Speak(player, _escort, _alliance ? 54138 : 54475, 6100);
            _delay = 6500;
            return;
        }

        _delay = 4900;
        if (_stage == 4 && !_alliance)
        {
            if (Creature* kiryn = Get(NPC_KIRYN))
            {
                kiryn->RemoveAurasDueToSpell(103843);
                kiryn->CastSpell(kiryn, 104716, true);
            }
            Narrate(player, 54482);
            Speak(player, NPC_SHOKIA, 54483, 2900);
            if (Creature* riko = Spawn(player, NPC_RIKO, screen))
            {
                riko->setRegeneratingHealth(false);
                ShowHealth(player, riko);
            }
            Speak(player, NPC_RIKO, 54484, 5500);
            _delay = 6000;
            return;
        }

        if (Creature* ally = Get(_escort))
        {
            if (_alliance && _stage >= 3)
            {
                Position const turns[] =
                {
                    { 1303.7f, -489.0f, 346.7f }, { 1308.0f, -512.0f, 344.8f }, { 1335.0f, -531.0f, 345.07f }
                };
                Position const path[] = { ally->GetPosition(), turns[_stage - 3], screen };
                ally->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path));
            }
            else if (_stage != 5)
                ally->GetMotionMaster()->MovePoint(1, screen, false);
        }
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
            _delay = 5500;
        }
        else if (Creature* riko = Get(NPC_RIKO))
        {
            riko->RemoveAurasDueToSpell(103843);
            if (Creature* kiryn = Get(NPC_KIRYN))
                ShowHealth(player, kiryn);
            Speak(player, NPC_RIKO, 54485);
            riko->GetMotionMaster()->MovePoint(1, Ground(0.0f, -2.5f), false);
            _delay = 5700;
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

        if (_stage < 2 || (_stage == 3 && _alliance))
        {
            Target(player, _alliance ? NPC_WHOMPER : NPC_POOLWATCHER, _alliance && _stage == 1 ? Ground(6.0f, -2.0f) : Ground(2.0f, -7.0f));
            Target(player, _alliance ? NPC_PATROL : NPC_WATCH_PATROL, Ground(3.0f, 7.0f));
            Target(player, _alliance ? NPC_ROAMER : NPC_WATCH_ROAMER, Ground(6.0f, 0.0f));
            if (_stage)
                Target(player, _alliance ? NPC_WHOMPER : NPC_POOLWATCHER, Ground(-3.0f, 5.0f));
            return;
        }

        if (_stage == 5 && _alliance)
        {
            Target(player, NPC_VANGUARD, Ground(9.0f, -5.0f));
            Target(player, NPC_VANGUARD, Ground(17.0f, 0.0f));
            Target(player, NPC_VANGUARD, Ground(9.0f, 5.0f));
        }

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
                auto const& approaches = guard == NPC_CHARGER ? HillApproaches : Approaches;
                Position const& lane = approaches[_lane++ % std::size(approaches)];
                Target(player, guard, Ground(lane.GetPositionX(), lane.GetPositionY()));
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
                    // The vanguard holds the road while the hozen rush Sully.
                    if (_waveDuration && enemy->GetEntry() == NPC_VANGUARD)
                        continue;

                    if (enemy->GetExactDist(ally) > 5.0f)
                        Approach(enemy);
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
        {
            Narrate(player, 54481);
            ally->GetMotionMaster()->MovePoint(3, Pearlfin[5], false);
            _wait = 2800;
        }

        if (++_stage == 6)
        {
            _wait = 6200;
            if (_alliance)
            {
                _wait = 8800;
                Speak(player, NPC_SULLY, 54146);
                Position const path[] =
                {
                    ally->GetPosition(), { 1339.0f, -534.0f, 344.74f }, { 1340.0f, -547.0f, 344.98f }, { 1340.0f, -554.0f, 344.73f },
                    { 1335.0f, -559.0f, 344.83f }, { 1314.0f, -576.0f, 345.0f }
                };
                ally->GetMotionMaster()->MoveSmoothPath(4, path, std::size(path));
            }
            else
            {
                Speak(player, NPC_RIKO, 54487);
                ally->RemoveAurasDueToSpell(104716);
                Position const path[] = { ally->GetPosition(), { -308.0f, -2640.0f, 0.12f }, { -315.0f, -2622.0f, 0.12f } };
                ally->GetMotionMaster()->MoveSmoothPath(4, path, std::size(path));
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
    uint8 _lane = 0;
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
