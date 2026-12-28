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

#include "ScriptMgr.h"
#include "CombatAI.h"
#include "Containers.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
enum Decontamination
{
    QUEST_DECONTAMINATION   = 27635,
    NPC_SAFE_TECHNICIAN     = 46230,
    NPC_CLEAN_CANNON        = 46208,
    SPELL_IRRADIATED        = 80653,
    SPELL_STAGE_ONE         = 86075,
    SPELL_CLEAN_BURST       = 86080,
    SPELL_STAGE_TWO         = 86084,
    SPELL_STAGE_THREE       = 86086,
    SPELL_EXPLOSION         = 76841,

    SAY_COMMENCING          = 0,
    SAY_COMPLETE            = 1,
    SAY_OVERLOAD            = 2,

    POINT_FIRST             = 1,
    POINT_SECOND,
    POINT_THIRD,
    POINT_DELIVERY,
    EVENT_EJECT,
    EVENT_TIMEOUT
};

// Each Sanitron stays in its own lane through the three wash stations.
struct npc_sanitron_500 : VehicleAI
{
    explicit npc_sanitron_500(Creature* creature) : VehicleAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!passenger->IsPlayer())
            return;

        if (apply)
        {
            _rider = passenger->GetGUID();
            me->SetDisableGravity(true);
            Talk(SAY_COMMENCING);
            _events.ScheduleEvent(POINT_FIRST, Seconds(1));
            _events.ScheduleEvent(EVENT_TIMEOUT, Seconds(35));
        }
        else
        {
            _rider.Clear();
            me->SetDisableGravity(false);
            _events.Reset();
            me->RemoveFlag64(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            me->DespawnOrUnsummon(Seconds(1), Seconds(5));
        }
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type != POINT_MOTION_TYPE || _rider.IsEmpty())
            return;

        switch (point)
        {
            case POINT_FIRST:
                me->CastSpell(me, SPELL_STAGE_ONE, true);
                _events.ScheduleEvent(POINT_SECOND, Seconds(4));
                break;
            case POINT_SECOND:
            {
                std::list<Creature*> cannons;
                me->GetCreatureListWithEntryInGrid(cannons, NPC_CLEAN_CANNON, 20.0f);
                for (Creature* cannon : cannons)
                    cannon->CastSpell(cannon, SPELL_CLEAN_BURST, true);

                me->CastSpell(me, SPELL_STAGE_TWO, true);
                _events.ScheduleEvent(POINT_THIRD, Seconds(4));
                break;
            }
            case POINT_THIRD:
                Talk(SAY_COMPLETE);
                if (Creature* technician = me->FindNearestCreature(NPC_SAFE_TECHNICIAN, 18.0f))
                    technician->AI()->SetData(1, 1);
                _events.ScheduleEvent(POINT_DELIVERY, Seconds(2));
                break;
            case POINT_DELIVERY:
                Talk(SAY_OVERLOAD);
                _events.ScheduleEvent(EVENT_EJECT, Seconds(2));
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_rider.IsEmpty())
            return;

        _events.Update(diff);
        if (uint32 eventId = _events.ExecuteEvent())
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _rider);
            if (!player || !player->IsAlive() || player->GetVehicleBase() != me || player->GetQuestStatus(QUEST_DECONTAMINATION) != QUEST_STATUS_INCOMPLETE || eventId == EVENT_TIMEOUT)
            {
                me->GetVehicleKit()->RemoveAllPassengers();
                return;
            }

            if (eventId == EVENT_EJECT)
            {
                player->RemoveAurasDueToSpell(SPELL_IRRADIATED);
                player->TalkedToCreature(me->GetEntry(), me->GetGUID());
                me->CastSpell(player, SPELL_STAGE_THREE, true);
                player->ExitVehicle();
                me->CastSpell(me, SPELL_EXPLOSION, true);

                // The mechanic on the west side has a path to the wreck.
                std::list<Creature*> technicians;
                me->GetCreatureListWithEntryInGrid(technicians, NPC_SAFE_TECHNICIAN, 21.0f);
                for (Creature* technician : technicians)
                    if (technician->GetHomePosition().GetExactDist2d(-5184.88f, 699.39f) < 1.0f)
                        technician->AI()->SetData(1, 2);
                return;
            }

            static float const StationY[] = { 725.0f, 716.0f, 706.0f, 696.0f };
            Position const& start = me->GetHomePosition();
            float height = eventId == POINT_DELIVERY ? start.GetPositionZ() : 293.4f;
            me->GetMotionMaster()->MovePoint(eventId, start.GetPositionX(), StationY[eventId - POINT_FIRST], height, false);
        }
    }

private:
    EventMap _events;
    ObjectGuid _rider;
};

enum MultiBot
{
    QUEST_JOB_FOR_THE_MULTI_BOT = 26205,
    NPC_TOXIC_POOL              = 42563,
    SPELL_CLEAN_UP_TOXIC_POOL   = 79424,
    SAY_CLEANUP                 = 0
};

struct npc_gs_9x_multi_bot : ScriptedAI
{
    explicit npc_gs_9x_multi_bot(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        me->SetReactState(REACT_PASSIVE);
        _owner = summoner->GetGUID();
        me->GetMotionMaster()->MoveFollow(summoner, PET_FOLLOW_DIST, PET_FOLLOW_ANGLE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 500;
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || player->GetQuestStatus(QUEST_JOB_FOR_THE_MULTI_BOT) != QUEST_STATUS_INCOMPLETE)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (!_pool.IsEmpty())
        {
            Creature* pool = ObjectAccessor::GetCreature(*me, _pool);
            _pool.Clear();
            if (pool && pool->IsAlive() && player->IsAlive() && player->IsWithinDistInMap(pool, 12.0f) && me->IsWithinDistInMap(pool, 8.0f))
            {
                player->KilledMonsterCredit(NPC_TOXIC_POOL, pool->GetGUID());
                // A temporary despawn leaves the creature in the map until respawn.
                pool->RemoveAllGameObjects();
                pool->DespawnOrUnsummon(0, Seconds(20));
            }
            return;
        }

        if (!player->IsAlive() || !me->IsWithinDistInMap(player, 8.0f))
            return;

        if (Creature* pool = me->FindNearestCreature(NPC_TOXIC_POOL, 6.0f))
        {
            _pool = pool->GetGUID();
            Talk(SAY_CLEANUP);
            me->CastSpell(pool, SPELL_CLEAN_UP_TOXIC_POOL, true);
            _timer = 2500;
        }
    }

private:
    uint32 _timer = 500;
    ObjectGuid _owner;
    ObjectGuid _pool;
};

enum Crushcog
{
    QUEST_DOWN_WITH_CRUSHCOG   = 26364,
    GOSSIP_MENU_ASSAULT        = 11662,
    NPC_MEKKATORQUE            = 42849,
    NPC_STONEGRIND             = 42852,
    NPC_RAZLO_CRUSHCOG         = 42839,
    NPC_CRUSHCOG_TECHNICIAN    = 43230,
    NPC_CRUSHCOGS_GUARDIAN     = 42294,
    NPC_ORBITAL_TARGET         = 42929,

    FACTION_CRUSHCOG_GUARDIAN  = 2245,
    SPELL_FREEZE_ANIM          = 16245,
    SPELL_TECHNICIAN_STATE     = 78858,
    SPELL_MACHINE_GUN          = 64776,
    SPELL_ORBITAL_TARGET       = 80101,
    SPELL_TARGET_VISUAL        = 80147,
    SPELL_MEKKATORQUE_CANNON   = 80098,
    SPELL_MEKKATORQUE_RAY      = 80148,
    SPELL_MEKKATORQUE_MISSILES = 80110,
    SPELL_MEKKATORQUE_DAMAGE   = 80220,
    SPELL_DEFEAT_CRUSHCOG      = 79931,

    SAY_INTRO                  = 0,
    SAY_INTRO_PLAYER           = 1,
    SAY_CHARGE                 = 2,
    SAY_VICTORY                = 3,
    SAY_VICTORY_END            = 4,
    SAY_CANNON                 = 5,
    SAY_RAY                    = 6,
    SAY_MISSILES               = 7,
    SAY_STONEGRIND_CHARGE      = 0,
    SAY_STONEGRIND_VICTORY     = 1,
    SAY_DETECTION              = 0,
    SAY_TO_ARMS                = 1,
    SAY_DEFEAT                 = 2,

    DATA_CRUSHCOG_DEFEATED     = 1,
    DATA_ORBITAL_TARGET,

    EVENT_CHECK_PLAYERS,
    EVENT_INTRO_PLAYER,
    EVENT_CHARGE,
    EVENT_ADVANCE,
    EVENT_DETECTION,
    EVENT_TO_ARMS,
    EVENT_ACTIVATE,
    EVENT_ATTACK,
    EVENT_MACHINE_GUN,
    EVENT_MEKKATORQUE_DAMAGE,
    EVENT_VICTORY,
    EVENT_VICTORY_END,
    EVENT_RESET
};

struct npc_razlo_crushcog : ScriptedAI
{
    explicit npc_razlo_crushcog(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->setFaction(me->GetCreatureTemplate()->faction);
        me->SetReactState(REACT_PASSIVE);
    }

    void JustRespawned() override { Reset(); }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (me->GetVictim() && !me->HasUnitState(UNIT_STATE_CASTING))
            DoMeleeAttackIfReady();
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_DEFEAT);
        if (Creature* tinker = me->FindNearestCreature(NPC_MEKKATORQUE, 80.0f))
            tinker->AI()->SetGUID(me->GetGUID(), DATA_CRUSHCOG_DEFEATED);
    }
};

// The targeting device summons a ten-second marker at the selected destination.
struct npc_crushcog_orbital_target : ScriptedAI
{
    explicit npc_crushcog_orbital_target(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        me->SetReactState(REACT_PASSIVE);
        if (summoner->IsPlayer() && summoner->ToPlayer()->GetQuestStatus(QUEST_DOWN_WITH_CRUSHCOG) == QUEST_STATUS_INCOMPLETE)
        {
            DoCastSelf(SPELL_TARGET_VISUAL, true);
            _timer = 2500;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_timer)
            return;

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 0;
        if (Creature* tinker = me->FindNearestCreature(NPC_MEKKATORQUE, 60.0f))
            tinker->AI()->SetGUID(me->GetGUID(), DATA_ORBITAL_TARGET);
    }

private:
    uint32 _timer = 0;
};

struct npc_mekkatorque_iceflow_lake : ScriptedAI
{
    explicit npc_mekkatorque_iceflow_lake(Creature* creature) : ScriptedAI(creature) { }

    void JustDied(Unit* /*killer*/) override
    {
        if (_phase != IDLE)
            ResetBattle();
    }

    void sGossipSelect(Player* player, uint32 menuId, uint32 option) override
    {
        if (menuId != GOSSIP_MENU_ASSAULT || option != 0 || player->GetQuestStatus(QUEST_DOWN_WITH_CRUSHCOG) != QUEST_STATUS_INCOMPLETE)
            return;

        CloseGossipMenuFor(player);
        if (_phase == IDLE)
        {
            Creature* boss = me->FindNearestCreature(NPC_RAZLO_CRUSHCOG, 90.0f);
            Creature* dwarf = me->FindNearestCreature(NPC_STONEGRIND, 15.0f);
            if (!boss || !dwarf)
                return;

            _boss = boss->GetGUID();
            _dwarf = dwarf->GetGUID();
            _leader = player->GetGUID();
            _phase = INTRO;
            me->setActive(true);
            _events.ScheduleEvent(EVENT_CHECK_PLAYERS, Seconds(5));
            Talk(SAY_INTRO, player);
            _events.ScheduleEvent(EVENT_INTRO_PLAYER, Seconds(7));
            _events.ScheduleEvent(EVENT_RESET, Minutes(4));
        }

        if (_phase != VICTORY)
            player->TalkedToCreature(me->GetEntry(), me->GetGUID());
    }

    void SetGUID(ObjectGuid guid, int32 type) override
    {
        if (_phase != BATTLE)
            return;

        if (type == DATA_CRUSHCOG_DEFEATED && guid == _boss)
        {
            _phase = VICTORY;
            _events.Reset();
            DoCastSelf(SPELL_DEFEAT_CRUSHCOG, true);
            Talk(SAY_VICTORY);
            _events.ScheduleEvent(EVENT_VICTORY, Seconds(3));
            _events.ScheduleEvent(EVENT_VICTORY_END, Seconds(7));
            _events.ScheduleEvent(EVENT_RESET, Seconds(15));
        }
        else if (type == DATA_ORBITAL_TARGET)
        {
            Creature* target = ObjectAccessor::GetCreature(*me, guid);
            if (!target || target->GetEntry() != NPC_ORBITAL_TARGET || !target->IsSummon())
                return;

            Player* player = ObjectAccessor::GetPlayer(*me, target->ToTempSummon()->GetSummonerGUID());
            if (!player || !player->IsAlive() || player->GetQuestStatus(QUEST_DOWN_WITH_CRUSHCOG) != QUEST_STATUS_INCOMPLETE || !player->HasAura(SPELL_ORBITAL_TARGET))
                return;

            // These spells take a unit as their destination. Passing coordinates
            // would let the core fall back to the current melee victim on a miss.
            static std::array<std::pair<uint8, uint32>, 3> const Weapons =
            {{
                { SAY_CANNON, SPELL_MEKKATORQUE_CANNON },
                { SAY_RAY, SPELL_MEKKATORQUE_RAY },
                { SAY_MISSILES, SPELL_MEKKATORQUE_MISSILES }
            }};
            auto const& weapon = Trinity::Containers::SelectRandomContainerElement(Weapons);
            Talk(weapon.first);
            me->CastSpell(target, weapon.second, true);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_phase == IDLE)
            return;

        _events.Update(diff);
        if (uint32 eventId = _events.ExecuteEvent())
        {
            Creature* boss = ObjectAccessor::GetCreature(*me, _boss);
            Creature* dwarf = ObjectAccessor::GetCreature(*me, _dwarf);
            if (eventId == EVENT_RESET || !dwarf || !dwarf->IsAlive() || (_phase != VICTORY && (!boss || !boss->IsAlive())))
            {
                ResetBattle();
                return;
            }

            switch (eventId)
            {
                case EVENT_CHECK_PLAYERS:
                {
                    std::list<Player*> players;
                    me->GetPlayerListInGrid(players, 100.0f);
                    if (std::none_of(players.begin(), players.end(), [](Player* player)
                    {
                        return player->GetQuestStatus(QUEST_DOWN_WITH_CRUSHCOG) == QUEST_STATUS_INCOMPLETE;
                    }))
                    {
                        ResetBattle();
                        return;
                    }
                    _events.ScheduleEvent(EVENT_CHECK_PLAYERS, Seconds(5));
                    break;
                }
                case EVENT_INTRO_PLAYER:
                    Talk(SAY_INTRO_PLAYER, ObjectAccessor::GetPlayer(*me, _leader));
                    _events.ScheduleEvent(EVENT_CHARGE, Seconds(5));
                    break;
                case EVENT_CHARGE:
                    Talk(SAY_CHARGE);
                    _events.ScheduleEvent(EVENT_ADVANCE, Seconds(3));
                    break;
                case EVENT_ADVANCE:
                    dwarf->AI()->Talk(SAY_STONEGRIND_CHARGE);
                    me->GetMotionMaster()->MovePoint(0, -5266.0f, 125.0f, 392.0f);
                    dwarf->GetMotionMaster()->MovePoint(0, -5264.0f, 120.0f, 392.0f);
                    _events.ScheduleEvent(EVENT_DETECTION, Seconds(9));
                    break;
                case EVENT_DETECTION:
                    boss->SetFacingToObject(me);
                    boss->AI()->Talk(SAY_DETECTION);
                    _events.ScheduleEvent(EVENT_TO_ARMS, Seconds(4));
                    break;
                case EVENT_TO_ARMS:
                    boss->AI()->Talk(SAY_TO_ARMS);
                    BoardGuardians(boss);
                    _events.ScheduleEvent(EVENT_ACTIVATE, Seconds(2));
                    break;
                case EVENT_ACTIVATE:
                    _phase = BATTLE;
                    // The idle faction only spars with the two Alliance leaders.
                    boss->setFaction(FACTION_CRUSHCOG_GUARDIAN);
                    boss->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                    boss->Attack(me, true);
                    for (ObjectGuid guid : _technicians)
                        if (Creature* technician = ObjectAccessor::GetCreature(*me, guid))
                            technician->SetVisible(false);
                    for (ObjectGuid guid : _guardians)
                        if (Creature* guardian = ObjectAccessor::GetCreature(*me, guid))
                        {
                            guardian->RemoveAurasDueToSpell(SPELL_FREEZE_ANIM);
                            guardian->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NOT_SELECTABLE);
                            guardian->AI()->AttackStart(dwarf);
                        }
                    _events.ScheduleEvent(EVENT_ATTACK, Milliseconds(100));
                    _events.ScheduleEvent(EVENT_MACHINE_GUN, Seconds(5));
                    _events.ScheduleEvent(EVENT_MEKKATORQUE_DAMAGE, Seconds(7));
                    break;
                case EVENT_ATTACK:
                {
                    Creature* enemy = me->FindNearestCreature(NPC_CRUSHCOGS_GUARDIAN, 40.0f);
                    if (!enemy)
                        enemy = boss;

                    if (me->GetVictim() != enemy)
                        AttackStart(enemy);
                    if (dwarf->GetVictim() != enemy)
                        dwarf->AI()->AttackStart(enemy);

                    _events.ScheduleEvent(EVENT_ATTACK, Seconds(1));
                    break;
                }
                case EVENT_MEKKATORQUE_DAMAGE:
                    me->CastSpell(boss, SPELL_MEKKATORQUE_DAMAGE, true);
                    _events.ScheduleEvent(EVENT_MEKKATORQUE_DAMAGE, Seconds(5));
                    break;
                case EVENT_MACHINE_GUN:
                    boss->CastSpell(me, SPELL_MACHINE_GUN, false);
                    _events.ScheduleEvent(EVENT_MACHINE_GUN, Seconds(12));
                    break;
                case EVENT_VICTORY:
                    dwarf->AI()->Talk(SAY_STONEGRIND_VICTORY);
                    break;
                case EVENT_VICTORY_END:
                    Talk(SAY_VICTORY_END);
                    break;
            }
        }

        if (_phase == BATTLE && me->GetVictim())
            DoMeleeAttackIfReady();
    }

private:
    void BoardGuardians(Creature* boss)
    {
        std::list<Creature*> technicians, guardians;
        boss->GetCreatureListWithEntryInGrid(technicians, NPC_CRUSHCOG_TECHNICIAN, 10.0f);
        boss->GetCreatureListWithEntryInGrid(guardians, NPC_CRUSHCOGS_GUARDIAN, 20.0f);
        for (Creature* technician : technicians)
        {
            if (guardians.empty())
                break;

            auto itr = std::min_element(guardians.begin(), guardians.end(), [technician](Creature* a, Creature* b)
            {
                return technician->GetDistance(a) < technician->GetDistance(b);
            });
            Creature* guardian = *itr;
            guardians.erase(itr);
            _guardians.push_back(guardian->GetGUID());
            _technicians.push_back(technician->GetGUID());
            technician->RemoveAurasDueToSpell(SPELL_TECHNICIAN_STATE);
            technician->GetMotionMaster()->MoveJump(guardian->GetPosition(), 12.0f, 7.0f);
        }
    }

    void ResetBattle()
    {
        _phase = IDLE;
        me->setActive(false);
        _events.Reset();
        for (ObjectGuid guid : _technicians)
            if (Creature* technician = ObjectAccessor::GetCreature(*me, guid))
            {
                technician->SetVisible(true);
                technician->DespawnOrUnsummon(0, Seconds(5));
            }

        for (ObjectGuid guid : _guardians)
            if (Creature* guardian = ObjectAccessor::GetCreature(*me, guid))
                guardian->DespawnOrUnsummon(0, Seconds(5));

        _technicians.clear();
        _guardians.clear();
        for (ObjectGuid guid : { _dwarf, _boss })
            if (Creature* actor = ObjectAccessor::GetCreature(*me, guid))
                actor->DespawnOrUnsummon(0, Seconds(5));

        me->DespawnOrUnsummon(0, Seconds(5));
    }

    enum Phase { IDLE, INTRO, BATTLE, VICTORY };
    Phase _phase = IDLE;
    EventMap _events;
    ObjectGuid _boss;
    ObjectGuid _dwarf;
    ObjectGuid _leader;
    std::vector<ObjectGuid> _technicians;
    std::vector<ObjectGuid> _guardians;
};
}

void AddSC_dun_morogh_area_new_tinkertown()
{
    RegisterCreatureAI(npc_sanitron_500);
    RegisterCreatureAI(npc_gs_9x_multi_bot);
    RegisterCreatureAI(npc_razlo_crushcog);
    RegisterCreatureAI(npc_mekkatorque_iceflow_lake);
    RegisterCreatureAI(npc_crushcog_orbital_target);
}
