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
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "Vehicle.h"

using namespace JadeForest;

namespace
{
    enum GrookinDefense
    {
        QUEST_DOONAMITE     = 29967,
        NPC_RIVETT          = 56406,
        NPC_OUTHOUSE        = 56521,
        NPC_DOOKER          = 56530,
        NPC_VEHICLE         = 56570,
        NPC_LOADER          = 56594,
        NPC_TACTICIAN       = 56603,
        NPC_SHOKIA          = 56638,
        SPELL_THROW         = 106306,
        SPELL_STATION       = 106321,
        SPELL_LOADER        = 106411,
        SPELL_READY         = 106424,
        SPELL_PASS_BOMB     = 106426,
        SPELL_ATTACKER      = 106478,
        SPELL_KNOCKOUT      = 106481,
        SPELL_CREDIT        = 106482,
        SPELL_SHOT          = 106483,
        SPELL_SHOKIA        = 106520,
        SPELL_EXTRA_TARGET  = 106529,
        SPELL_LEFT          = 106541,
        SPELL_MIDDLE        = 106542,
        SPELL_RIGHT         = 106543
    };

    Position const LinePositions[] =
    {
        { 1369.4f, -567.5f, 339.1f, 0.0f },
        { 1368.0f, -566.5f, 339.9f, 5.8f },
        { 1366.3f, -562.0f, 341.6f, 5.0f },
        { 1366.0f, -558.5f, 343.6f, 4.7f },
        { 1366.0f, -554.3f, 346.3f, 4.7f },
        { 1366.94f, -550.18f, 345.7f, 4.43f }
    };

    enum Events
    {
        EVENT_LOAD = 1,
        EVENT_READY,
        EVENT_ATTACKERS,
        EVENT_FLANK,
        EVENT_SHOOT,
        EVENT_EXIT
    };

    enum Actions
    {
        ACTION_THROW = 1,
        ACTION_BOMB_HIT,
        ACTION_SHOKIA_HIT,
        ACTION_STEAL_KILL,
        ACTION_OVERRUN
    };

    Player* Gunner(Creature* unit)
    {
        if (TempSummon* summon = unit->ToTempSummon())
            if (Player* player = ObjectAccessor::GetPlayer(*unit, summon->GetSummonerGUID()))
                if (player->GetVehicleBase() && player->GetVehicleBase()->GetEntry() == NPC_VEHICLE &&
                    player->HasAura(SPELL_STATION) && Needs(player, QUEST_DOONAMITE))
                    return player;

        return nullptr;
    }

    void Dismount(Player* player)
    {
        if (Unit* station = player->GetVehicleBase())
            if (station->GetEntry() == NPC_VEHICLE)
                player->ExitVehicle();

        player->RemoveAurasDueToSpell(SPELL_READY);
        player->RemoveAurasDueToSpell(SPELL_STATION);
        PhasingHandler::OnConditionChange(player);
    }
}

class quest_jade_doonamite : public QuestScript
{
public:
    quest_jade_doonamite() : QuestScript("quest_jade_doonamite") { }

    void OnQuestStatusChange(Player* player, Quest const*, QuestStatus oldStatus, QuestStatus status) override
    {
        if (oldStatus == QUEST_STATUS_NONE && status == QUEST_STATUS_INCOMPLETE)
            Line(player, player->FindNearestCreature(NPC_RIVETT, 30.0f), 55204, 400);
        else if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_REWARDED)
            Dismount(player);
    }
};

class player_jade_doonamite : public PlayerScript
{
public:
    player_jade_doonamite() : PlayerScript("player_jade_doonamite") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        // A restored station phase would hide Rivett after the vehicle is gone.
        if (!player->GetVehicle() && (player->HasAura(SPELL_STATION) || player->HasAura(SPELL_READY)))
            Dismount(player);
    }
};

class npc_jade_rivett_defense : public CreatureScript
{
public:
    npc_jade_rivett_defense() : CreatureScript("npc_jade_rivett_defense") { }

    bool OnGossipHello(Player* player, Creature* rivett) override
    {
        if (!Needs(player, QUEST_DOONAMITE))
            return false;

        AddGossipItemFor(player, 53028, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, 870069, rivett);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature*, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && Needs(player, QUEST_DOONAMITE) && !player->HasAura(SPELL_STATION) &&
            !player->GetVehicle() && player->IsAlive() && !player->IsInCombat())
        {
            player->RemoveAurasByType(SPELL_AURA_MOUNTED);
            player->CastSpell(player, SPELL_STATION, true);
        }
        return true;
    }
};

class spell_jade_skat_shooting : public AuraScript
{
    PrepareAuraScript(spell_jade_skat_shooting);

    void Begin(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            After(player, 2500, [](Player* gunner)
            {
                if (gunner->HasAura(SPELL_STATION) && (!gunner->GetVehicleBase() || gunner->GetVehicleBase()->GetEntry() != NPC_VEHICLE))
                    Dismount(gunner);
            });
        }
    }

    void End(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
            if (Vehicle* vehicle = player->GetVehicle())
                if (vehicle->GetBase()->GetEntry() == NPC_VEHICLE && vehicle->GetPassenger(0) == player)
                    player->ExitVehicle();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_jade_skat_shooting::Begin, EFFECT_1, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_skat_shooting::End, EFFECT_1, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
    }
};

// The queue belongs to the player at the throwing station. The outhouse
// has a single non-controlling seat. One hozen leaves with each delivery.
struct npc_jade_outhouse : public PassiveAI
{
    explicit npc_jade_outhouse(Creature* creature) : PassiveAI(creature), _dookers(me) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || !me->GetVehicleKit())
            return;

        for (uint32 i = 0; i < std::size(LinePositions); ++i)
            Enqueue(player, i);
        Board();
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = Gunner(me);
        if (!player)
        {
            _dookers.DespawnAll();
            me->DespawnOrUnsummon();
            return;
        }

        if (_next > diff)
        {
            _next -= diff;
            return;
        }

        if (_boarding)
        {
            Board();
            _next = 2800;
        }
        else
        {
            if (Creature* dooker = ObjectAccessor::GetCreature(*me, _line[0]))
            {
                dooker->ExitVehicle();
                dooker->GetMotionMaster()->MoveJump(1370.75f, -570.15f, 339.07f, 6.0f, 5.0f);
                Perform(player, dooker, 750, [](Player*, Creature* worker)
                {
                    worker->SetFacingTo(4.57f);
                    worker->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_THROWN);
                    worker->CastSpell(worker, SPELL_THROW, true);
                });
                Perform(player, dooker, 1600, [](Player*, Creature* worker)
                {
                    worker->GetMotionMaster()->MovePoint(1, 1357.0f, -567.0f, 339.51f);
                    worker->DespawnOrUnsummon(2200);
                });
            }

            for (uint32 i = 1; i < std::size(LinePositions); ++i)
            {
                _line[i - 1] = _line[i];
                if (Creature* next = ObjectAccessor::GetCreature(*me, _line[i]))
                    next->GetMotionMaster()->MovePoint(1, LinePositions[i - 1]);
            }
            _dookers.RemoveNotExisting();
            Enqueue(player, std::size(LinePositions) - 1);
            _next = 1300;
        }
        _boarding = !_boarding;
    }

private:
    void Enqueue(Player* player, uint32 slot)
    {
        if (Creature* hozen = Actor(player, NPC_DOOKER, LinePositions[slot], 40000))
        {
            _line[slot] = hozen->GetGUID();
            _dookers.Summon(hozen);
        }
    }

    void Board()
    {
        if (Creature* hozen = ObjectAccessor::GetCreature(*me, _line[0]))
            hozen->EnterVehicle(me, 0);
    }

    ObjectGuid _line[std::size(LinePositions)];
    SummonList _dookers;
    uint32 _next = 1700;
    bool _boarding = false;
};

struct npc_jade_skat_shooting : public PassiveAI
{
    explicit npc_jade_skat_shooting(Creature* creature) : PassiveAI(creature), _targets(me) { }

    void OnCharmed(bool /*apply*/) override { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* owner = summoner->ToPlayer();
        if (!owner || !me->GetVehicleKit())
        {
            me->DespawnOrUnsummon(100);
            return;
        }

        _owner = owner->GetGUID();
        me->ToTempSummon()->SetVisibleBySummonerOnly(true);
        Perform(owner, me, 300, [](Player* gunner, Creature* station)
        {
            if (gunner->HasAura(SPELL_STATION) && Needs(gunner, QUEST_DOONAMITE) && !gunner->GetVehicle())
            {
                // 106321 summons the station before moving the player to phase 555.
                PhasingHandler::InheritPhaseShift(station, gunner);
                station->UpdateObjectVisibility();
                gunner->EnterVehicle(station, 0);
            }
        });
        me->SetControlled(true, UNIT_STATE_ROOT);
        me->SetFacingTo(4.54f);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage) override { damage = 0; }

    void PassengerBoarded(Unit* who, int8 /*seat*/, bool apply) override
    {
        Player* player = who->ToPlayer();
        if (!player || who->GetGUID() != _owner)
            return;

        if (!apply)
        {
            _targets.DespawnAll();
            for (uint32 entry : { NPC_LOADER, NPC_SHOKIA })
                if (TempSummon* helper = FindCompanion(player, entry))
                    helper->UnSummon();
            player->RemoveAurasDueToSpell(SPELL_READY);
            player->RemoveAurasDueToSpell(SPELL_STATION);
            PhasingHandler::OnConditionChange(player);
            me->DespawnOrUnsummon(100);
            return;
        }

        PhasingHandler::OnConditionChange(player);
        Actor(player, NPC_OUTHOUSE, { 1371.48f, -567.52f, 339.04f, 3.77f }, 900000);
        player->CastSpell(player, SPELL_LOADER, true);
        player->CastSpell(player, SPELL_SHOKIA, true);
        Line(player, FindCompanion(player, NPC_LOADER), 55364, 900);
        if (Creature* shokia = FindCompanion(player, NPC_SHOKIA))
        {
            // From the station the rock on the right blocks her line of fire.
            Position const flank[] =
            {
                shokia->GetPosition(),
                { 1366.0f, -562.0f, 341.61f },
                { 1365.0f, -568.0f, 340.2f },
                { 1359.0f, -578.0f, 339.68f }
            };
            shokia->GetMotionMaster()->MoveSmoothPath(1, flank, std::size(flank));
            Line(player, shokia, 55519, 4100);
        }

        _events.ScheduleEvent(EVENT_LOAD, 2700);
        _events.ScheduleEvent(EVENT_ATTACKERS, 4200);
        _events.ScheduleEvent(EVENT_SHOOT, 7900);
    }

    void JustSummoned(Creature* attacker) override
    {
        _targets.RemoveNotExisting();
        _targets.Summon(attacker);
    }

    void DoAction(int32 action) override
    {
        if (_finished)
            return;

        if (Player* player = ObjectAccessor::GetPlayer(*me, _owner))
        {
            switch (action)
            {
                case ACTION_THROW:
                    me->RemoveAurasDueToSpell(SPELL_READY);
                    player->RemoveAurasDueToSpell(SPELL_READY);
                    _events.ScheduleEvent(EVENT_LOAD, 3600);
                    break;
                case ACTION_STEAL_KILL:
                    Line(player, FindCompanion(player, NPC_SHOKIA), RAND(55524, 55525, 55526, 55527), 400);
                    break;
                case ACTION_OVERRUN:
                    if (Needs(player, QUEST_DOONAMITE))
                    {
                        _finished = true;
                        me->CastSpell(me, SPELL_KNOCKOUT, true);
                        _targets.DespawnAll();
                        _events.Reset();
                        _events.ScheduleEvent(EVENT_EXIT, 900);
                    }
                    break;
            }
        }
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || player->GetVehicleBase() != me)
        {
            if ((_wait += diff) >= 4000)
            {
                _targets.DespawnAll();
                me->DespawnOrUnsummon();
            }
            return;
        }

        if (!_finished && !Needs(player, QUEST_DOONAMITE))
        {
            _finished = true;
            _events.Reset();
            if (player->GetQuestStatus(QUEST_DOONAMITE) == QUEST_STATUS_COMPLETE)
            {
                Line(player, FindCompanion(player, NPC_SHOKIA), 55540);
                Line(player, FindCompanion(player, NPC_LOADER), 55539, 1600);
            }
            _events.ScheduleEvent(EVENT_EXIT, 3800);
        }

        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case EVENT_LOAD:
                if (Creature* loader = FindCompanion(player, NPC_LOADER))
                {
                    loader->SetFacingToObject(me);
                    loader->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_THROWN);
                    loader->CastSpell(loader, SPELL_PASS_BOMB, true);
                    if (roll_chance_i(50))
                        Line(player, loader, RAND(55417, 55418, 55419, 55420, 55421, 55451));
                }
                _events.ScheduleEvent(EVENT_READY, 500);
                break;
            case EVENT_READY:
                player->CastSpell(player, SPELL_READY, true);
                break;
            case EVENT_ATTACKERS:
                if (!_started)
                {
                    _started = true;
                    player->CastSpell(player, SPELL_LEFT, true);
                    player->CastSpell(player, SPELL_MIDDLE, true);
                    player->CastSpell(player, SPELL_RIGHT, true);
                    _events.ScheduleEvent(EVENT_FLANK, 8400);
                }
                else
                    player->CastSpell(player, SPELL_ATTACKER, true);
                _events.ScheduleEvent(EVENT_ATTACKERS, 4000);
                break;
            case EVENT_FLANK:
                player->CastSpell(player, SPELL_EXTRA_TARGET, true);
                _events.ScheduleEvent(EVENT_FLANK, 6000);
                break;
            case EVENT_SHOOT:
                Cover(player);
                _events.ScheduleEvent(EVENT_SHOOT, 3700);
                break;
            case EVENT_EXIT:
                Dismount(player);
                break;
        }
    }

private:
    void Cover(Player* player)
    {
        Creature* shokia = FindCompanion(player, NPC_SHOKIA);
        if (!shokia)
            return;

        for (ObjectGuid guid : _targets)
            if (guid.GetEntry() != NPC_TACTICIAN)
                if (Creature* target = ObjectAccessor::GetCreature(*me, guid))
                    if (target->IsAlive() && target->IsStandState() && shokia->IsWithinLOSInMap(target))
                    {
                        shokia->SetFacingToObject(target);
                        shokia->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_RIFLE);
                        target->AI()->DoAction(ACTION_SHOKIA_HIT);
                        return;
                    }
    }

    SummonList _targets;
    ObjectGuid _owner;
    EventMap _events;
    uint32 _wait = 0;
    bool _started = false;
    bool _finished = false;
};

struct npc_jade_jinyu_tactician : public PassiveAI
{
    explicit npc_jade_jinyu_tactician(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* owner) override
    {
        Player* gunner = owner->ToPlayer();
        if (!gunner || !gunner->GetVehicleBase() || gunner->GetVehicleBase()->GetEntry() != NPC_VEHICLE)
        {
            me->DespawnOrUnsummon(100);
            return;
        }

        Creature* station = gunner->GetVehicleBase()->ToCreature();
        station->AI()->JustSummoned(me);
        float x = me->GetPositionX();
        bool left = x < 1365.0f;
        bool right = x > 1380.0f;
        // Climb the bank, then keep the three lanes on either side of the
        // obstacle in front of the station until they reach the ammunition.
        Position const path[] =
        {
            me->GetPosition(),
            { x, -629.0f, left ? 337.6f : right ? 336.7f : 338.4f },
            { x, -623.0f, right ? 337.55f : 338.55f },
            { x, -612.0f, right ? 337.6f : 338.7f },
            { 1370.0f + (x - 1370.0f) * 0.6f, -599.0f, 339.1f },
            { left ? 1366.0f : right ? 1376.0f : 1369.0f, -590.0f, right ? 339.3f : 339.05f },
            { 1370.0f, -577.0f, 339.05f }
        };
        me->SetSpeed(MOVE_RUN, 3.7f);
        me->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path));
        me->DespawnOrUnsummon(34000);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage) override { damage = 0; }

    void DoAction(int32 action) override
    {
        if (_hit)
            return;

        if (Player* gunner = Gunner(me))
        {
            _hit = true;
            me->StopMoving();
            me->SetStandState(UNIT_STAND_STATE_DEAD);
            if (action == ACTION_BOMB_HIT)
            {
                if (me->GetEntry() != NPC_TACTICIAN)
                    gunner->GetVehicleBase()->GetAI()->DoAction(ACTION_STEAL_KILL);
                me->CastSpell(me, SPELL_CREDIT, true);
            }
            else
                me->CastSpell(me, SPELL_SHOT, true);
            me->DespawnOrUnsummon(900);
        }
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (_hit)
            return;
        Player* gunner = Gunner(me);
        if (!gunner)
            me->DespawnOrUnsummon();
        else if (me->IsWithinDistInMap(gunner->GetVehicleBase(), 6.0f))
        {
            _hit = true;
            me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_THROWN);
            gunner->GetVehicleBase()->GetAI()->DoAction(ACTION_OVERRUN);
        }
    }

private:
    bool _hit = false;
};

class spell_jade_throw_methane : public SpellScript
{
    PrepareSpellScript(spell_jade_throw_methane);

    SpellCastResult Check()
    {
        // Throw Methane Bomb is cast by the player controlling the station.
        Player* player = GetCaster()->ToPlayer();
        if (player && player->GetVehicleBase() && player->GetVehicleBase()->GetEntry() == NPC_VEHICLE)
            if (Creature* station = player->GetVehicleBase()->ToCreature())
                if (Gunner(station) == player && station->HasAura(SPELL_READY))
                    return SPELL_CAST_OK;
        return SPELL_FAILED_NOT_READY;
    }

    void Reload()
    {
        if (Unit* station = GetCaster()->GetVehicleBase())
            station->GetAI()->DoAction(ACTION_THROW);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_throw_methane::Check);
        AfterCast += SpellCastFn(spell_jade_throw_methane::Reload);
    }
};

// The missile creates a persistent area aura. Use its real radius and
// lifetime, including enemies that enter the cloud after the explosion.
class spell_jade_methane_cloud : public AuraScript
{
    PrepareAuraScript(spell_jade_methane_cloud);

    bool IsAttacker(Unit* target)
    {
        if (Creature* attacker = target->ToCreature())
            if (Player* player = Gunner(attacker))
                if (player == GetCaster())
                    return attacker->GetAI() && CAST_AI(npc_jade_jinyu_tactician, attacker->AI());
        return false;
    }

    void Hit(AuraEffect const*)
    {
        if (IsAttacker(GetTarget()))
            GetTarget()->GetAI()->DoAction(ACTION_BOMB_HIT);
    }

    void Register() override
    {
        DoCheckAreaTarget += AuraCheckAreaTargetFn(spell_jade_methane_cloud::IsAttacker);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_jade_methane_cloud::Hit, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

void AddSC_jade_forest_doonamite()
{
    new quest_jade_doonamite();
    new player_jade_doonamite();
    new npc_jade_rivett_defense();
    RegisterAuraScript(spell_jade_skat_shooting);
    RegisterCreatureAI(npc_jade_outhouse);
    RegisterCreatureAI(npc_jade_skat_shooting);
    RegisterCreatureAI(npc_jade_jinyu_tactician);
    RegisterSpellScript(spell_jade_throw_methane);
    RegisterAuraScript(spell_jade_methane_cloud);
}
