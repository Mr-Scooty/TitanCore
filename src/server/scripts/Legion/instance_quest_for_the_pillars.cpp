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

#include "legion_scenario.h"
#include "Creature.h"
#include "GameObject.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"

using namespace LegionIntro;

namespace
{
    enum KarazhanSteps : uint32
    {
        STEP_THE_ARCHMAGE       = 2043,
        STEP_VISIONS            = 2053,
        STEP_MEDIVHS_DEFENSES   = 2812,
        STEP_NOT_ALONE          = 2056,
        STEP_BREAKING_IN        = 2054,
        STEP_WISPED_AWAY        = 2082,
        STEP_BOOKKEEPING        = 2083,
        STEP_SUBDUE_GUARDIANS   = 2065,
        STEP_DEFEND_KARAZHAN    = 2081,
        STEP_KNOWLEDGE_IS_KEY   = 2824,
        STEP_WORDS_OF_THE_WISE  = 2087
    };

    enum KarazhanCriteria : uint32
    {
        CRITERIA_MEET_KHADGAR       = 48024,
        CRITERIA_HEAR_STORY         = 48236,
        CRITERIA_DISABLE_PROTECTOR  = 53924
    };

    enum KarazhanActors : uint32
    {
        NPC_KHADGAR             = 101159,
        NPC_VISION_MOROES       = 101276,
        NPC_VISION_KHADGAR      = 101281,
        NPC_VISION_MEDIVH       = 101285,
        NPC_ECHO_OF_MEDIVH      = 102257,
        NPC_ARCANE_PROTECTOR    = 112535,
        GO_ARCANE_BARRIER       = 249386
    };

    enum KarazhanSpells : uint32
    {
        SPELL_TELEPORT_VISUAL   = 199584,
        SPELL_GHOSTLY_VISIONS   = 199612,
        SPELL_ARCANE_CHANNELING = 224243,
        SPELL_GOLEM_ACTIVATION  = 224256,
        SPELL_FIST_OF_STONE     = 29840
    };

    enum KarazhanDialogue : uint32
    {
        CONVERSATION_ARCHMAGE   = 936,
        CONVERSATION_ARRIVAL    = 939,
        CONVERSATION_STUDENTS   = 941,
        CONVERSATION_TRUST      = 948,
        CONVERSATION_SENTRIES   = 3487,
        CONVERSATION_LOOK_OUT   = 1010,
        MENU_LET_US_BEGIN       = 19155,
        TEXT_LET_US_BEGIN       = 28058,
        SAY_YOUNG_SPY           = 103639,
        SAY_SAFEGUARDS          = 103696,
        SAY_DEFENSE_MODE        = 13449
    };

    enum KarazhanEvents : uint32
    {
        EVENT_WALK_TO_STAIRS = 1,
        EVENT_WAIT_AT_STAIRS,
        EVENT_VISIONS,
        EVENT_CLIMB,
        EVENT_FADE_MOROES,
        EVENT_BALCONY,
        EVENT_LEAVE_BALCONY,
        EVENT_SAFEGUARDS,
        EVENT_ECHO,
        EVENT_ATTACK,
        EVENT_CHECK_PROTECTOR
    };

    constexpr uint32 DATA_BEGIN = 10;

    ObjectData const Actors[] =
    {
        { NPC_KHADGAR, NPC_KHADGAR },
        { NPC_VISION_MOROES, NPC_VISION_MOROES },
        { NPC_VISION_KHADGAR, NPC_VISION_KHADGAR },
        { NPC_VISION_MEDIVH, NPC_VISION_MEDIVH },
        { NPC_ECHO_OF_MEDIVH, NPC_ECHO_OF_MEDIVH },
        { NPC_ARCANE_PROTECTOR, NPC_ARCANE_PROTECTOR },
        { 0, 0 }
    };

    ObjectData const Objects[] =
    {
        { GO_ARCANE_BARRIER, GO_ARCANE_BARRIER },
        { 0, 0 }
    };

    Position const Lobby[] =
    {
        { 1717.5f, 2280.7f, 49.9f },
        { 1724.9f, 2283.5f, 49.9f },
        { 1733.0f, 2287.1f, 52.3f },
        { 1734.9f, 2288.0f, 53.7f },
        { 1736.4f, 2289.6f, 53.1f },
        { 1742.2f, 2295.7f, 53.0f },
        { 1745.3f, 2298.4f, 53.7f },
        { 1755.3f, 2297.4f, 53.7f }
    };

    Position const GrandStaircase[] =
    {
        { 1755.3f, 2297.4f, 53.7f },
        { 1759.7f, 2296.9f, 53.7f },
        { 1780.0f, 2294.7f, 66.8f },
        { 1789.3f, 2293.8f, 66.8f },
        { 1808.9f, 2291.7f, 80.0f },
        { 1814.0f, 2291.1f, 80.0f },
        { 1833.4f, 2275.0f, 80.0f }
    };

    Position const ProtectorSpawn = { 1842.14f, 2246.86f, 79.98f, 1.95f };

    bool HasMission(Player const* player)
    {
        return player && player->IsAlive() && player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) == QUEST_STATUS_INCOMPLETE;
    }
}

class instance_quest_for_the_pillars : public InstanceMapScript
{
public:
    instance_quest_for_the_pillars() : InstanceMapScript("instance_quest_for_the_pillars", MAP_KARAZHAN) { }

    struct instance_quest_for_the_pillars_InstanceMapScript : public StoryScenario
    {
        explicit instance_quest_for_the_pillars_InstanceMapScript(InstanceMap* map) : StoryScenario(map)
        {
            LoadObjectData(Actors, Objects);
        }

        void OnPlayerEnter(Player* player) override
        {
            if (HasMission(player))
                if (InstanceScenario* scenario = instance->GetInstanceScenario())
                    scenario->SetCheckpoint(_checkpoint);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            StoryScenario::OnCreatureCreate(creature);
            switch (creature->GetEntry())
            {
                case NPC_KHADGAR:
                case NPC_VISION_MOROES:
                case NPC_VISION_KHADGAR:
                case NPC_VISION_MEDIVH:
                case NPC_ECHO_OF_MEDIVH:
                    creature->setActive(true);
                    creature->SetReactState(REACT_PASSIVE);
                    creature->SetVisible(false);
                    break;
                default:
                    break;
            }
        }

        void SetGuidData(uint32 type, ObjectGuid guid) override
        {
            Player* player = ObjectAccessor::GetPlayer(instance, guid);
            if (!HasMission(player))
                return;

            if (type == DATA_BEGIN && Step() == STEP_THE_ARCHMAGE)
                if (Creature* khadgar = GetCreature(NPC_KHADGAR))
                    if (khadgar->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP) && player->IsWithinDistInMap(khadgar, INTERACTION_DISTANCE))
                    {
                        khadgar->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                        Credit(CRITERIA_MEET_KHADGAR, player);
                        Dialogue(CONVERSATION_ARRIVAL);
                        _events.ScheduleEvent(EVENT_VISIONS, 18100);
                    }
        }

        void Appear(uint32 entry)
        {
            if (Creature* actor = GetCreature(entry))
            {
                actor->SetVisible(true);
                if (entry != NPC_KHADGAR)
                    actor->CastSpell(actor, SPELL_GHOSTLY_VISIONS, true);

                actor->CastSpell(actor, SPELL_TELEPORT_VISUAL, true);
            }
        }

        void Ascend(uint32 entry, float offset, bool stopAtLanding)
        {
            if (Creature* actor = GetCreature(entry))
            {
                std::array<Position, std::size(GrandStaircase)> path;
                for (size_t i = 0; i < path.size(); ++i)
                    path[i].Relocate(GrandStaircase[i].GetPositionX(), GrandStaircase[i].GetPositionY() + offset, GrandStaircase[i].GetPositionZ());

                actor->GetMotionMaster()->MoveSmoothPath(1, path.data(), path.size() - (stopAtLanding ? 1 : 0), true);
            }
        }

        void OnUnitDeath(Unit* unit) override
        {
            if (Step() == STEP_MEDIVHS_DEFENSES && unit->GetGUID() == GetGuidData(NPC_ARCANE_PROTECTOR))
            {
                _events.CancelEvent(EVENT_CHECK_PROTECTOR);
                Credit(CRITERIA_DISABLE_PROTECTOR);
            }
        }

        void Update(uint32 diff) override
        {
            Player* player = Participant();
            if (!HasMission(player))
                return;

            Creature* khadgar = GetCreature(NPC_KHADGAR);
            if (!khadgar)
                return;

            if (!_started && player->GetPositionX() > 1710.0f)
            {
                _started = true;
                Appear(NPC_KHADGAR);
                khadgar->SetFacingToObject(player);
                Dialogue(CONVERSATION_ARCHMAGE);
                _events.ScheduleEvent(EVENT_WALK_TO_STAIRS, 2750);
            }

            _events.Update(diff);
            while (uint32 eventId = _events.ExecuteEvent())
                HandleEvent(eventId, player, khadgar);
        }

        void HandleEvent(uint32 eventId, Player* player, Creature* khadgar)
        {
            switch (eventId)
            {
                case EVENT_WALK_TO_STAIRS:
                    khadgar->GetMotionMaster()->MoveSmoothPath(1, Lobby, std::size(Lobby), true);
                    _events.ScheduleEvent(EVENT_WAIT_AT_STAIRS, 17500);
                    break;
                case EVENT_WAIT_AT_STAIRS:
                    if (khadgar->isMoving())
                    {
                        _events.ScheduleEvent(EVENT_WAIT_AT_STAIRS, 250);
                        break;
                    }
                    khadgar->SetFacingToObject(player);
                    khadgar->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                    break;
                case EVENT_VISIONS:
                    Appear(NPC_VISION_MOROES);
                    Appear(NPC_VISION_KHADGAR);
                    Dialogue(CONVERSATION_STUDENTS);
                    Ascend(NPC_VISION_MOROES, -1.2f, true);
                    Ascend(NPC_VISION_KHADGAR, 1.2f, false);
                    _events.ScheduleEvent(EVENT_CLIMB, 2300);
                    _events.ScheduleEvent(EVENT_FADE_MOROES, 24000);
                    _events.ScheduleEvent(EVENT_BALCONY, 35500);
                    break;
                case EVENT_CLIMB:
                    Ascend(NPC_KHADGAR, -1.0f, false);
                    break;
                case EVENT_FADE_MOROES:
                    if (Creature* moroes = GetCreature(NPC_VISION_MOROES))
                        moroes->DespawnOrUnsummon(0, Seconds(86400));
                    break;
                case EVENT_BALCONY:
                    if (!player->IsWithinDistInMap(khadgar, 35.0f) || player->GetPositionZ() < 77.0f)
                    {
                        _events.ScheduleEvent(EVENT_BALCONY, 500);
                        break;
                    }
                    _checkpoint = 5668;
                    instance->GetInstanceScenario()->SetCheckpoint(_checkpoint);
                    Appear(NPC_VISION_MEDIVH);
                    if (Creature* medivh = GetCreature(NPC_VISION_MEDIVH))
                    {
                        medivh->Say(SAY_YOUNG_SPY, player);
                        khadgar->SetFacingToObject(medivh);
                        if (Creature* student = GetCreature(NPC_VISION_KHADGAR))
                            student->SetFacingToObject(medivh);
                    }
                    _events.ScheduleEvent(EVENT_LEAVE_BALCONY, 4500);
                    break;
                case EVENT_LEAVE_BALCONY:
                    if (Creature* medivh = GetCreature(NPC_VISION_MEDIVH))
                    {
                        medivh->SetWalk(true);
                        medivh->GetMotionMaster()->MovePoint(2, 1864.0f, 2286.0f, 93.8f, false);
                        medivh->DespawnOrUnsummon(3500, Seconds(86400));
                    }
                    if (Creature* student = GetCreature(NPC_VISION_KHADGAR))
                    {
                        student->SetWalk(true);
                        student->GetMotionMaster()->MovePoint(2, 1853.4f, 2250.8f, 79.98f, false);
                        student->DespawnOrUnsummon(11800, Seconds(86400));
                    }
                    khadgar->SetWalk(true);
                    khadgar->GetMotionMaster()->MovePoint(2, 1849.6f, 2252.1f, 79.98f, false);
                    Dialogue(CONVERSATION_TRUST);
                    _events.ScheduleEvent(EVENT_SAFEGUARDS, 28950);
                    break;
                case EVENT_SAFEGUARDS:
                    khadgar->Say(SAY_SAFEGUARDS, player);
                    khadgar->CastSpell(khadgar, SPELL_ARCANE_CHANNELING, true);
                    _events.ScheduleEvent(EVENT_ECHO, 6350);
                    break;
                case EVENT_ECHO:
                    Appear(NPC_ECHO_OF_MEDIVH);
                    Dialogue(CONVERSATION_SENTRIES);
                    _events.ScheduleEvent(EVENT_ATTACK, 7300);
                    break;
                case EVENT_ATTACK:
                    if (!player->IsWithinDistInMap(khadgar, 35.0f))
                    {
                        _events.ScheduleEvent(EVENT_ATTACK, 500);
                        break;
                    }
                    if (Creature* echo = GetCreature(NPC_ECHO_OF_MEDIVH))
                        echo->DespawnOrUnsummon(0, Seconds(86400));
                    khadgar->RemoveAurasDueToSpell(SPELL_ARCANE_CHANNELING);
                    Credit(CRITERIA_HEAR_STORY, player);
                    Dialogue(CONVERSATION_LOOK_OUT);
                    _events.ScheduleEvent(EVENT_CHECK_PROTECTOR, 500);
                    break;
                case EVENT_CHECK_PROTECTOR:
                    // A missing sentry must be replaced. Only its death disables it.
                    if (Step() == STEP_MEDIVHS_DEFENSES)
                    {
                        if (!GetCreature(NPC_ARCANE_PROTECTOR))
                            if (TempSummon* sentry = instance->SummonCreature(NPC_ARCANE_PROTECTOR, ProtectorSpawn, nullptr, 6000))
                            {
                                sentry->SetTempSummonType(TEMPSUMMON_CORPSE_TIMED_DESPAWN);
                                sentry->CastSpell(sentry, SPELL_GOLEM_ACTIVATION, true);
                                if (player->IsWithinDistInMap(sentry, 35.0f))
                                    sentry->AI()->AttackStart(player);
                            }
                        _events.ScheduleEvent(EVENT_CHECK_PROTECTOR, 1500);
                    }
                    break;
                default:
                    break;
            }
        }

    private:
        EventMap _events;
        uint32 _checkpoint = 5280;
        bool _started = false;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_quest_for_the_pillars_InstanceMapScript(map);
    }
};

class npc_karazhan_scenario_khadgar : public CreatureScript
{
public:
    npc_karazhan_scenario_khadgar() : CreatureScript("npc_karazhan_scenario_khadgar") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (HasMission(player))
            if (InstanceScript* story = creature->GetInstanceScript())
                if (story->GetData(DATA_STORY_STEP) == STEP_THE_ARCHMAGE)
                {
                    AddGossipItemFor(player, MENU_LET_US_BEGIN, 0, GOSSIP_SENDER_MAIN, DATA_BEGIN);
                    SendGossipMenuFor(player, TEXT_LET_US_BEGIN, creature);
                    return true;
                }

        return false;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == DATA_BEGIN)
            if (InstanceScript* story = creature->GetInstanceScript())
                story->SetGuidData(DATA_BEGIN, player->GetGUID());
        return true;
    }
};

struct npc_karazhan_scenario_protector : public ScriptedAI
{
    explicit npc_karazhan_scenario_protector(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _fistTimer = 5500;
    }

    void JustReachedHome() override
    {
        me->Say(SAY_DEFENSE_MODE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_fistTimer <= diff)
        {
            DoCast(me, SPELL_FIST_OF_STONE);
            _fistTimer = 21000;
        }
        else
            _fistTimer -= diff;

        DoMeleeAttackIfReady();
    }

private:
    uint32 _fistTimer = 0;
};

void AddSC_instance_quest_for_the_pillars()
{
    new instance_quest_for_the_pillars();
    new npc_karazhan_scenario_khadgar();
    RegisterCreatureAI(npc_karazhan_scenario_protector);
}
