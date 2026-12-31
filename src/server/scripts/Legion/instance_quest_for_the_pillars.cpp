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

#include "karazhan_library.h"
#include "Creature.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"
#include <optional>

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
        STEP_WISPED_AWAY        = 2082
    };

    enum KarazhanCriteria : uint32
    {
        CRITERIA_MEET_KHADGAR       = 48024,
        CRITERIA_HEAR_STORY         = 48236,
        CRITERIA_DISABLE_PROTECTOR  = 53924,
        CRITERIA_STAY_WITH_KHADGAR  = 48256,
        CRITERIA_PROTECTIVE_RUNE    = 48114,
        CRITERIA_ESCAPE             = 48257
    };

    enum KarazhanActors : uint32
    {
        NPC_KHADGAR             = 101159,
        NPC_VISION_MOROES       = 101276,
        NPC_VISION_KHADGAR      = 101281,
        NPC_VISION_MEDIVH       = 101285,
        NPC_ECHO_OF_MEDIVH      = 102257,
        NPC_ARCANE_PROTECTOR    = 112525,
        NPC_THARZUL             = 102258,
        NPC_FELBLADE_SENTRY     = 103892,
        NPC_RAGING_BERSERKER    = 103905,
        NPC_MARK_KIRIN_TOR      = 101407,
        NPC_ARCANE_DOOR         = 101413,
        NPC_BALCONY_PROTECTOR   = 101328,
        GO_ARCANE_BARRIER       = 249386,
        GO_GUARDIANS_ARCANUM    = 246020
    };

    enum KarazhanSpells : uint32
    {
        SPELL_TELEPORT_VISUAL   = 199584,
        SPELL_GHOSTLY_VISIONS   = 199612,
        SPELL_ARCANE_CHANNELING = 224243,
        SPELL_GOLEM_ACTIVATION  = 224256,
        SPELL_FIST_OF_STONE     = 29840,
        SPELL_CAMERA_SHAKE      = 220434,
        SPELL_FEL_FIRE          = 200090,
        SPELL_ARCANE_BARRIER    = 189597,
        SPELL_ARCANE_RUNE       = 199792,
        SPELL_ARCANE_BEAM       = 199802,
        SPELL_DEACTIVATE_RUNE   = 199838,
        SPELL_ACTIVATION_RUNE   = 199840,
        SPELL_TRAP_SENTRY       = 194124,
        SPELL_PORTAL            = 200886,
        SPELL_PORTAL_TELEPORT   = 224316,
        SPELL_ENTER_LIBRARY     = 202029,
        SPELL_RETURN_TO_ARCHIVE = 215606,
        SPELL_TO_MODERA         = 224317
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
        SAY_DEFENSE_MODE        = 13449,
        CONVERSATION_COMPROMISED = 1242,
        CONVERSATION_WAY_CLEAR  = 3489,
        SAY_HOLD_THEM           = 104827,
        SAY_SARGERAS            = 104008,
        SAY_THESE_RUNES         = 121289,
        YELL_WARDS              = 103683,
        YELL_THE_BOOK           = 103783,
        YELL_INTRUDER           = 103673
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
        EVENT_CHECK_PROTECTOR,
        EVENT_COMPROMISED,
        EVENT_TREMOR,
        EVENT_FIRE,
        EVENT_DEMONS,
        EVENT_SHIELD,
        EVENT_STAY_WITH_KHADGAR,
        EVENT_RETURN_TO_DOOR,
        EVENT_RUNES,
        EVENT_HELP,
        EVENT_UPSTAIRS,
        EVENT_WARDS,
        EVENT_PREPARE_BOOK,
        EVENT_READ_BOOK,
        EVENT_SENTRY,
        EVENT_TRAP_SENTRY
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
        { NPC_THARZUL, NPC_THARZUL },
        { NPC_BALCONY_PROTECTOR, NPC_BALCONY_PROTECTOR },
        { NPC_LIBRARY_KHADGAR, NPC_LIBRARY_KHADGAR },
        { 0, 0 }
    };

    ObjectData const Objects[] =
    {
        { GO_ARCANE_BARRIER, GO_ARCANE_BARRIER },
        { GO_GUARDIANS_ARCANUM, GO_GUARDIANS_ARCANUM },
        { GO_NOTABLE_ANTIQUITIES, GO_NOTABLE_ANTIQUITIES },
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
    Position const RuneDoor = { 1855.6f, 2249.9f, 79.97f, 6.04f };
    Position const StairBarrier = { 1808.8f, 2291.7f, 79.98f, 3.04f };

    Position const ToBalcony[] =
    {
        { 1850.0f, 2254.6f, 79.98f },
        { 1852.4f, 2249.6f, 79.98f },
        { 1855.3f, 2248.6f, 79.98f },
        { 1862.4f, 2248.2f, 79.98f },
        { 1865.8f, 2246.9f, 79.98f },
        { 1864.9f, 2241.7f, 79.98f },
        { 1865.8f, 2240.0f, 81.50f },
        { 1869.9f, 2232.3f, 85.80f },
        { 1871.2f, 2232.8f, 87.90f },
        { 1872.3f, 2242.7f, 93.90f },
        { 1874.5f, 2261.3f, 93.90f },
        { 1874.8f, 2264.1f, 92.60f }
    };

    Position const OperaPortal = { 1888.09f, 2450.82f, 114.56f, 5.52f };
    Position const Library = { 1619.32f, 2374.25f, 232.01f, 5.38f };

    void ChannelBeam(Creature* khadgar, Creature* target)
    {
        // Arcane Beam has a chain effect but no casting animation. Casting
        // Arcane Channeling here would interrupt the beam.
        khadgar->SetFacingToObject(target);
        khadgar->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_SPELL_CHANNEL_DIRECTED);
        khadgar->CastSpell(target, SPELL_ARCANE_BEAM, true);
    }

    bool HasMission(Player const* player)
    {
        return player && player->IsAlive() && player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) == QUEST_STATUS_INCOMPLETE;
    }
}

class instance_quest_for_the_pillars : public InstanceMapScript
{
public:
    instance_quest_for_the_pillars() : InstanceMapScript("instance_quest_for_the_pillars", MAP_KARAZHAN) { }

    bool GetScenarioExit(Player const* player, WorldLocation& location) const override
    {
        QuestStatus status = player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS);
        if (status == QUEST_STATUS_COMPLETE)
            return ExitAtSpellTarget(location, SPELL_TO_MODERA);
        if (status == QUEST_STATUS_INCOMPLETE)
            return ExitAtSpellTarget(location, SPELL_TO_KARAZHAN, EFFECT_2);
        return false;
    }

    struct instance_quest_for_the_pillars_InstanceMapScript : public StoryScenario
    {
        explicit instance_quest_for_the_pillars_InstanceMapScript(InstanceMap* map) : StoryScenario(map)
        {
            LoadObjectData(Actors, Objects);
        }

        void OnPlayerEnter(Player* player) override
        {
            if (HasMission(player) || player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) == QUEST_STATUS_COMPLETE)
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
                case NPC_THARZUL:
                case NPC_LIBRARY_KHADGAR:
                    creature->setActive(true);
                    creature->SetReactState(REACT_PASSIVE);
                    creature->SetVisible(false);
                    break;
                case NPC_MARK_KIRIN_TOR:
                    (creature->GetPositionY() > 2250.0f ? _leftMark : _rightMark) = creature->GetGUID();
                    creature->SetVisible(false);
                    break;
                case NPC_BALCONY_PROTECTOR:
                    creature->SetReactState(REACT_PASSIVE);
                    creature->SetStandState(UNIT_STAND_STATE_KNEEL);
                    break;
                default:
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* object) override
        {
            StoryScenario::OnGameObjectCreate(object);
            if (object->GetEntry() == GO_GUARDIANS_ARCANUM)
                object->ApplyModFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE, !_bookReady);
            else if (object->GetEntry() == GO_ARCANE_BARRIER && _open)
                object->SetGoState(GO_STATE_ACTIVE);
            else if (object->GetEntry() == GO_NOTABLE_ANTIQUITIES)
                object->ApplyModFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE, !_library || !_library->FoundTome());
        }

        void SetGuidData(uint32 type, ObjectGuid guid) override
        {
            if (_library)
            {
                _library->SetGuidData(type, guid);
                return;
            }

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
            if (_library)
                _library->OnDeath(unit);
            else if (Step() == STEP_MEDIVHS_DEFENSES && unit->GetGUID() == GetGuidData(NPC_ARCANE_PROTECTOR))
            {
                _events.CancelEvent(EVENT_CHECK_PROTECTOR);
                Credit(CRITERIA_DISABLE_PROTECTOR);
                _events.ScheduleEvent(EVENT_COMPROMISED, 1100);
            }
        }

        void ProcessEvent(WorldObject* object, uint32 eventId) override
        {
            Player* player = Participant();
            if (!HasMission(player))
                return;

            if (eventId == CRITERIA_PROTECTIVE_RUNE && Step() == STEP_BREAKING_IN)
            {
                // The channel has one periodic tick at eight seconds. Stopping
                // the spell before that tick must leave both runes intact.
                Creature* mark = instance->GetCreature(_rightMark);
                if (!mark || !mark->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) ||
                    !player->IsWithinDistInMap(mark, INTERACTION_DISTANCE) || !player->HasAura(SPELL_DEACTIVATE_RUNE))
                    return;

                mark->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                if (Creature* khadgar = GetCreature(NPC_KHADGAR))
                {
                    khadgar->InterruptNonMeleeSpells(false, SPELL_ARCANE_BEAM);
                    khadgar->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_ONESHOT_NONE);
                }
                mark->SetVisible(false);
                if (Creature* left = instance->GetCreature(_leftMark))
                    left->SetVisible(false);
                if (GameObject* door = GetGameObject(GO_ARCANE_BARRIER))
                    door->SetGoState(GO_STATE_ACTIVE);
                if (GameObject* field = instance->GetGameObject(_ward))
                    field->Delete();

                _open = true;
                Credit(eventId, player);
                _events.ScheduleEvent(EVENT_UPSTAIRS, 600);
            }
            else if (eventId == CRITERIA_ESCAPE && Step() == STEP_WISPED_AWAY && object == player &&
                player->IsWithinDist3d(&Library, 12.0f))
            {
                Credit(eventId, player);
                if (Step() != STEP_BOOKKEEPING)
                    return;

                _checkpoint = 5667;
                instance->GetInstanceScenario()->SetCheckpoint(_checkpoint);
                _library.emplace(*this).Enter();
            }
        }

        void CheckFlight(Player* player)
        {
            if (!_bookReady || player->IsBeingTeleported() || player->IsInFlight())
                return;

            // Flight 5913 ends in midair above the Opera Hall. The taxi node
            // itself points at the far side of the portal (also used by
            // instant taxis), in the Guardian's Library.
            if (player->IsWithinDist3d(&OperaPortal, 15.0f))
            {
                player->CleanupAfterTaxiFlight();
                player->CastSpell(player, SPELL_PORTAL_TELEPORT, true);
                player->NearTeleportTo(Library);
            }
            else if (player->IsWithinDist3d(&Library, 12.0f))
                player->CastSpell(player, SPELL_ENTER_LIBRARY, true);
        }

        void Update(uint32 diff) override
        {
            Player* player = Participant();
            if (!player || player->IsBeingTeleported())
                return;

            // A player who abandons in the tower cannot use the raid exit.
            // Finish an active flight before returning them to the archive.
            if (player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) == QUEST_STATUS_NONE)
            {
                if (!player->IsInFlight() && player->IsAlive())
                    player->CastSpell(player, SPELL_RETURN_TO_ARCHIVE, true);
                return;
            }

            // On a fresh instance after logout the final portal is gone, but
            // the tome in the player's bag still belongs to Modera.
            if (!_library && player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) == QUEST_STATUS_COMPLETE)
            {
                player->CastSpell(player, SPELL_TO_MODERA, true);
                return;
            }

            if (_library)
            {
                _library->Update(diff, player);
                return;
            }

            if (!HasMission(player))
                return;

            if (Step() == STEP_WISPED_AWAY)
                CheckFlight(player);

            Creature* khadgar = GetCreature(NPC_KHADGAR);
            if (!khadgar)
                return;

            if (!_started && player->GetPositionX() > 1710.0f)
            {
                _started = true;
                Appear(NPC_KHADGAR);
                if (GameObject* field = SummonArcaneBarrier(khadgar, RuneDoor, 0.19f))
                    _ward = field->GetGUID();
                khadgar->SetFacingToObject(player);
                Dialogue(CONVERSATION_ARCHMAGE);
                _events.ScheduleEvent(EVENT_WALK_TO_STAIRS, 2750);
            }

            _events.Update(diff);
            while (uint32 eventId = _events.ExecuteEvent())
                if (eventId >= EVENT_COMPROMISED)
                    HandleInvasion(eventId, player, khadgar);
                else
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

        void Visual(Position const& position, uint32 spell, uint32 duration = 0)
        {
            if (TempSummon* focus = instance->SummonCreature(NPC_ARCANE_DOOR, position, nullptr, duration))
            {
                focus->SetTempSummonType(duration ? TEMPSUMMON_TIMED_DESPAWN : TEMPSUMMON_MANUAL_DESPAWN);
                focus->SetDisplayId(11686);
                focus->SetDisableGravity(true);
                focus->CastSpell(focus, spell, true);
            }
        }

        void StormTheStairs()
        {
            if (Creature* demon = GetCreature(NPC_THARZUL))
                demon->SetVisible(true);
            Dialogue(CONVERSATION_WAY_CLEAR);

            // Keep the files between the pillars on the first landing,
            // then fan out below Khadgar's shield.
            for (uint32 row = 0; row < 5; ++row)
                for (uint32 column = 0; column < 4; ++column)
                {
                    float file = float(column) - 1.5f;
                    Position start(1788.7f - 1.8f * row, 2293.8f + 0.18f * row + 0.75f * file, 66.8f, 6.18f);
                    uint32 entry = (row + column) % 2 ? NPC_FELBLADE_SENTRY : NPC_RAGING_BERSERKER;
                    if (TempSummon* demon = instance->SummonCreature(entry, start, nullptr))
                    {
                        demon->SetReactState(REACT_PASSIVE);
                        Position const rush[] =
                        {
                            start,
                            { 1789.6f, 2293.8f + 0.75f * file, 66.8f },
                            { 1806.0f - row * 1.8f, 2292.0f + 2.6f * file + row * 0.18f, 78.0f - row * 1.2f }
                        };
                        demon->GetMotionMaster()->MoveSmoothPath(1, rush, std::size(rush), false);
                        demon->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_READY2H);
                    }
                }
        }

        void HandleInvasion(uint32 eventId, Player* player, Creature* khadgar)
        {
            switch (eventId)
            {
                case EVENT_COMPROMISED:
                    Dialogue(CONVERSATION_COMPROMISED);
                    _events.ScheduleEvent(EVENT_TREMOR, 9700);
                    break;
                case EVENT_TREMOR:
                    player->CastSpell(player, SPELL_CAMERA_SHAKE, true);
                    khadgar->SetWalk(false);
                    khadgar->GetMotionMaster()->MovePoint(3, 1825.6f, 2284.0f, 79.98f, false);
                    _events.ScheduleEvent(EVENT_FIRE, 5050);
                    break;
                case EVENT_FIRE:
                    if (!player->IsWithinDist3d(1814.0f, 2291.0f, 80.0f, 28.0f))
                    {
                        _events.ScheduleEvent(EVENT_FIRE, 500);
                        break;
                    }
                    player->CastSpell(player, SPELL_CAMERA_SHAKE, true);
                    for (int i = -2; i <= 2; ++i)
                        Visual({ 1808.0f, 2291.7f + i * 2.2f, 79.30f }, SPELL_FEL_FIRE, 6000);
                    _events.ScheduleEvent(EVENT_DEMONS, 1600);
                    break;
                case EVENT_DEMONS:
                    StormTheStairs();
                    khadgar->GetMotionMaster()->MovePoint(4, 1814.0f, 2291.1f, 79.98f, false);
                    _events.ScheduleEvent(EVENT_SHIELD, 2200);
                    break;
                case EVENT_SHIELD:
                    khadgar->CastSpell(khadgar, SPELL_ARCANE_CHANNELING, true);
                    SummonArcaneBarrier(khadgar, StairBarrier, 0.18f);
                    Visual(StairBarrier, SPELL_ARCANE_BARRIER);
                    _events.ScheduleEvent(EVENT_STAY_WITH_KHADGAR, 4500);
                    break;
                case EVENT_STAY_WITH_KHADGAR:
                    if (!player->IsWithinDistInMap(khadgar, 18.0f))
                    {
                        _events.ScheduleEvent(EVENT_STAY_WITH_KHADGAR, 500);
                        break;
                    }
                    khadgar->RemoveAurasDueToSpell(SPELL_ARCANE_CHANNELING);
                    khadgar->Say(SAY_HOLD_THEM, player);
                    Credit(CRITERIA_STAY_WITH_KHADGAR, player);
                    _events.ScheduleEvent(EVENT_RETURN_TO_DOOR, 1500);
                    break;
                case EVENT_RETURN_TO_DOOR:
                    khadgar->GetMotionMaster()->MovePoint(5, 1850.0f, 2254.6f, 79.98f, false);
                    _events.ScheduleEvent(EVENT_RUNES, 7700);
                    break;
                case EVENT_RUNES:
                    for (ObjectGuid guid : { _leftMark, _rightMark })
                        if (Creature* mark = instance->GetCreature(guid))
                        {
                            mark->SetVisible(true);
                            mark->CastSpell(mark, SPELL_ARCANE_RUNE, true);
                        }
                    khadgar->Say(SAY_SARGERAS, player);
                    _events.ScheduleEvent(EVENT_HELP, 7100);
                    break;
                case EVENT_HELP:
                    khadgar->Say(SAY_THESE_RUNES, player);
                    if (Creature* left = instance->GetCreature(_leftMark))
                        ChannelBeam(khadgar, left);
                    if (Creature* right = instance->GetCreature(_rightMark))
                    {
                        right->CastSpell(right, SPELL_ACTIVATION_RUNE, true);
                        right->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                    }
                    break;
                case EVENT_UPSTAIRS:
                    khadgar->GetMotionMaster()->MoveSmoothPath(6, ToBalcony, std::size(ToBalcony), false);
                    _events.ScheduleEvent(EVENT_WARDS, 9400);
                    break;
                case EVENT_WARDS:
                    if (!player->IsWithinDistInMap(khadgar, 24.0f) || player->GetPositionZ() < 90.0f)
                    {
                        _events.ScheduleEvent(EVENT_WARDS, 500);
                        break;
                    }
                    khadgar->Yell(YELL_WARDS, player);
                    khadgar->GetMotionMaster()->MovePoint(7, 1871.7f, 2267.4f, 92.18f, false);
                    _events.ScheduleEvent(EVENT_PREPARE_BOOK, 2700);
                    break;
                case EVENT_PREPARE_BOOK:
                    if (GameObject* book = GetGameObject(GO_GUARDIANS_ARCANUM))
                        khadgar->SetFacingToObject(book);
                    khadgar->CastSpell(khadgar, SPELL_ARCANE_CHANNELING, true);
                    _events.ScheduleEvent(EVENT_READ_BOOK, 4500);
                    break;
                case EVENT_READ_BOOK:
                    khadgar->Yell(YELL_THE_BOOK, player);
                    khadgar->RemoveAurasDueToSpell(SPELL_ARCANE_CHANNELING);
                    if (GameObject* book = GetGameObject(GO_GUARDIANS_ARCANUM))
                    {
                        book->RemoveFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
                        Visual(book->GetPosition(), SPELL_ACTIVATION_RUNE);
                    }
                    Visual(OperaPortal, SPELL_PORTAL);
                    _bookReady = true;
                    _events.ScheduleEvent(EVENT_SENTRY, 1900);
                    break;
                case EVENT_SENTRY:
                    if (Creature* guard = GetCreature(NPC_BALCONY_PROTECTOR))
                    {
                        guard->SetStandState(UNIT_STAND_STATE_STAND);
                        guard->CastSpell(guard, SPELL_GOLEM_ACTIVATION, true);
                        guard->Yell(YELL_INTRUDER, player);
                        guard->GetMotionMaster()->MovePoint(1, 1875.2f, 2272.4f, 92.18f, false);
                    }
                    _events.ScheduleEvent(EVENT_TRAP_SENTRY, 2000);
                    break;
                case EVENT_TRAP_SENTRY:
                    if (Creature* guard = GetCreature(NPC_BALCONY_PROTECTOR))
                    {
                        ChannelBeam(khadgar, guard);
                        guard->CastSpell(guard, SPELL_TRAP_SENTRY, true);
                    }
                    break;
                default:
                    break;
            }
        }

    private:
        std::optional<KarazhanLibrary> _library;
        EventMap _events;
        ObjectGuid _leftMark;
        ObjectGuid _rightMark;
        ObjectGuid _ward;
        uint32 _checkpoint = 5280;
        bool _started = false;
        bool _open = false;
        bool _bookReady = false;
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

struct npc_mark_of_the_kirin_tor : public PassiveAI
{
    explicit npc_mark_of_the_kirin_tor(Creature* creature) : PassiveAI(creature) { }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        if (!HasMission(player) || player->IsInCombat() || !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) ||
            !me->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) || player->HasAura(SPELL_DEACTIVATE_RUNE))
            return;

        if (InstanceScript* story = me->GetInstanceScript())
            if (story->GetData(DATA_STORY_STEP) == STEP_BREAKING_IN)
            {
                player->CastSpell(player, SPELL_DEACTIVATE_RUNE, false);
                result = true;
            }
    }
};

struct go_guardians_arcanum : public GameObjectAI
{
    explicit go_guardians_arcanum(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool /*isUse*/) override
    {
        InstanceScript* story = go->GetInstanceScript();
        return !story || story->GetData(DATA_STORY_STEP) != STEP_WISPED_AWAY || !HasMission(player) ||
            player->IsInCombat() || player->IsInFlight() || go->HasFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE) ||
            !player->IsWithinDistInMap(go, INTERACTION_DISTANCE);
    }
};

void AddSC_instance_quest_for_the_pillars()
{
    new instance_quest_for_the_pillars();
    new npc_karazhan_scenario_khadgar();
    RegisterCreatureAI(npc_karazhan_scenario_protector);
    RegisterCreatureAI(npc_mark_of_the_kirin_tor);
    RegisterGameObjectAI(go_guardians_arcanum);
}
