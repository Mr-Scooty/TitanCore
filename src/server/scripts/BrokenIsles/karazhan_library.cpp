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
#include "ScriptedCreature.h"
#include "TemporarySummon.h"

using namespace LegionIntro;

namespace
{
    enum LibraryCriteria : uint32
    {
        CRITERIA_TOME_DESTROYED    = 54690,
        CRITERIA_GUARDIAN_SUBDUED  = 54691,
        CRITERIA_GUARDIAN_ENABLED  = 48313,
        CRITERIA_TOME_RECOVERED    = 53990,
        CRITERIA_INSTRUCTIONS      = 48316
    };

    enum LibraryActors : uint32
    {
        NPC_AGITATED_TOME        = 101633,
        NPC_ANCIENT_CURATOR      = 101363,
        NPC_SECOND_CURATOR       = 101792,
        NPC_ARCANE_KEEPER        = 101432,
        NPC_ARCANE_DOOR          = 101413,
        NPC_MYSTERIOUS_BOOK      = 101474,
        ITEM_NOTABLE_ANTIQUITIES = 140635,
        GO_PORTAL_TO_DALARAN     = 254004,
        GO_ARCANE_FIELD          = 231090
    };

    enum LibrarySpells : uint32
    {
        SPELL_PORTAL           = 200886,
        SPELL_TELEPORT_VISUAL  = 199584,
        SPELL_ENLIGHTEN        = 182756,
        SPELL_ARCANE_INFUSION  = 182754,
        SPELL_CHANNEL          = 200698,
        SPELL_DEACTIVATION     = 200763,
        SPELL_ACTIVATION       = 200790,
        SPELL_REACTIVATION     = 201976,
        SPELL_ARCANE_BARRIER   = 189597,
        SPELL_ARCANE_IMPACT    = 224254,
        SPELL_CAMERA_SHAKE     = 220434,
        SPELL_SCRYING_ORB      = 199797,
        SPELL_ARCANE_BEAM      = 200635,
        SPELL_MYSTERIOUS_BOOK  = 200109,
        SPELL_TO_DALARAN       = 224317
    };

    enum LibraryDialogue : uint32
    {
        SAY_OUR_SIDE         = 103782,
        SAY_CALIBRATION      = 103775,
        SAY_REACTIVATE       = 103983,
        SAY_THREAT_DETECTED  = 104113,
        SAY_PROTECTION_MODE  = 104114,
        SAY_ACQUIRING        = 104115,
        CONVERSATION_TOWER   = 3498,
        CONVERSATION_PILLARS = 3499,
        CONVERSATION_SEARCH  = 3500,
        CONVERSATION_TOME    = 3502,
        CONVERSATION_THARZUL = 3479,
        CONVERSATION_MODERA  = 3501
    };

    enum LibraryEvents : uint32
    {
        EVENT_CHECK_TOMES = 1,
        EVENT_KHADGAR,
        EVENT_CLOSE_PORTAL,
        EVENT_CALIBRATION,
        EVENT_AWAKEN,
        EVENT_CHECK_GUARDS,
        EVENT_ADJUST,
        EVENT_REACTIVATE,
        EVENT_REINFORCE,
        EVENT_TOWER,
        EVENT_PILLARS,
        EVENT_SEARCH,
        EVENT_HIGHLIGHT,
        EVENT_TAKE_BOOK,
        EVENT_INSTRUCTIONS,
        EVENT_PORTAL,
        EVENT_FINISH
    };

    Position const TomePositions[] =
    {
        { 1616.12f, 2360.60f, 233.60f, 0.50f },
        { 1620.20f, 2347.94f, 233.40f, 1.00f },
        { 1631.33f, 2339.92f, 233.70f, 1.65f },
        { 1647.11f, 2345.51f, 233.20f, 2.50f },
        { 1652.33f, 2359.83f, 233.50f, 2.90f },
        { 1642.04f, 2371.55f, 233.00f, 3.80f }
    };

    struct LibraryGuardian
    {
        uint32 Entry;
        Position Spawn;
        uint32 Line;
    };

    LibraryGuardian const Guardians[] =
    {
        { NPC_ANCIENT_CURATOR, { 1622.0f, 2344.0f, 232.01f, 0.68f }, SAY_THREAT_DETECTED },
        { NPC_SECOND_CURATOR,  { 1647.0f, 2360.0f, 232.01f, 3.46f }, SAY_PROTECTION_MODE },
        { NPC_ARCANE_KEEPER,   { 1641.8f, 2339.0f, 232.01f, 1.92f }, SAY_ACQUIRING }
    };

    Position const Entrance = { 1618.12f, 2375.98f, 232.01f, 5.38f };
    Position const Center = { 1635.38f, 2355.60f, 232.01f, 2.28f };
    Position const ExitPortal = { 1644.89f, 2350.27f, 232.01f, 2.56f };

    Position const ScryingPath[] =
    {
        { 1635.38f, 2355.60f, 234.01f },
        { 1643.13f, 2369.72f, 234.83f },
        { 1631.19f, 2373.48f, 234.00f },
        { 1616.12f, 2360.60f, 235.30f },
        { 1620.20f, 2347.94f, 234.15f },
        { 1631.33f, 2339.92f, 235.10f },
        { 1640.51f, 2338.45f, 234.78f }
    };

    bool HasTome(Player* player)
    {
        return player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) == QUEST_STATUS_COMPLETE &&
            player->HasItemCount(ITEM_NOTABLE_ANTIQUITIES);
    }
}

GameObject* LegionIntro::SummonArcaneBarrier(Creature* caster, Position const& position, float scale)
{
    // The arcane field is visual only. The rune door has its own invisible
    // collision model, and the reactivated sentries must reach the exit.
    GameObject* field = caster->SummonGameObject(GO_ARCANE_FIELD, position,
        QuaternionData::fromEulerAnglesZYX(position.GetOrientation(), 0.0f, 0.0f), DAY);
    if (field)
    {
        field->SetObjectScale(scale);
        field->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
        field->EnableCollision(false);
    }
    return field;
}

void KarazhanLibrary::Enter()
{
    if (TempSummon* portal = _story.instance->SummonCreature(NPC_ARCANE_DOOR, Entrance))
    {
        _entrance = portal->GetGUID();
        portal->SetDisplayId(11686);
        portal->CastSpell(portal, SPELL_PORTAL, true);
    }

    RestoreTomes();
}

void KarazhanLibrary::RestoreTomes()
{
    static_assert(std::size(TomePositions) == std::tuple_size_v<decltype(_tomes)>);

    // A living book that vanishes is still part of the objective.
    for (size_t i = 0; i < _tomes.size(); ++i)
        if (!_destroyed[i] && !_story.instance->GetCreature(_tomes[i]))
            if (TempSummon* tome = _story.instance->SummonCreature(NPC_AGITATED_TOME, TomePositions[i], nullptr, 3500))
            {
                _tomes[i] = tome->GetGUID();
                tome->SetTempSummonType(TEMPSUMMON_CORPSE_TIMED_DESPAWN);
                tome->SetCanFly(true);
                tome->SetDisableGravity(true);
                tome->GetMotionMaster()->MoveRandom(3.0f);
            }

    _events.ScheduleEvent(EVENT_CHECK_TOMES, 2000);
}

void KarazhanLibrary::OnDeath(Unit* unit)
{
    if (_story.Step() != STEP_BOOKKEEPING || unit->GetEntry() != NPC_AGITATED_TOME)
        return;

    for (size_t i = 0; i < _tomes.size(); ++i)
        if (_tomes[i] == unit->GetGUID() && !_destroyed[i])
        {
            _destroyed[i] = true;
            _story.Credit(CRITERIA_TOME_DESTROYED);
            if (_story.Step() == STEP_SUBDUE_GUARDIANS)
            {
                _events.CancelEvent(EVENT_CHECK_TOMES);
                _events.ScheduleEvent(EVENT_KHADGAR, 1200);
            }
            break;
        }
}

void KarazhanLibrary::PrepareGuardian(Creature* creature)
{
    creature->SetReactState(REACT_PASSIVE);
    creature->CombatStop(true);
    creature->DeleteThreatList();
    creature->RemoveAllAuras();
    creature->SetFullHealth();
    creature->setFaction(35);
    creature->GetMotionMaster()->MoveIdle();
    creature->SetStandState(UNIT_STAND_STATE_KNEEL);
    creature->CastSpell(creature, SPELL_DEACTIVATION, true);
    if (_calibrated)
        creature->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
}

void KarazhanLibrary::RestoreGuardians()
{
    static_assert(std::size(Guardians) == std::tuple_size_v<decltype(_guardians)>);

    // Recreate each guardian in its last state. Defenders already sent
    // against the Legion should never reappear in the library.
    for (uint8 i = 0; i < _awakened; ++i)
    {
        if (_reactivated[i])
            continue;

        Creature* guardian = _story.instance->GetCreature(_guardians[i]);
        if (guardian && guardian->IsAlive())
            continue;

        if (TempSummon* guard = _story.instance->SummonCreature(Guardians[i].Entry, Guardians[i].Spawn))
        {
            _guardians[i] = guard->GetGUID();
            if (i < _subdued)
                PrepareGuardian(guard);
            else
            {
                guard->CastSpell(guard, SPELL_ARCANE_INFUSION, true);
                if (Player* player = _story.Participant())
                    guard->AI()->AttackStart(player);
            }
        }
    }
}

void KarazhanLibrary::ApproachEntrance(Creature* creature)
{
    creature->SetWalk(false);
    creature->GetMotionMaster()->MovePoint(1, Entrance);
}

void KarazhanLibrary::SetGuidData(uint32 type, ObjectGuid guid)
{
    Creature* guard = _story.instance->GetCreature(guid);
    if (!guard || !guard->IsAlive())
        return;

    if (type == DATA_SUBDUE_GUARDIAN && _story.Step() == STEP_SUBDUE_GUARDIANS &&
        _subdued < _awakened && _guardians[_subdued] == guid)
    {
        ++_subdued;
        PrepareGuardian(guard);
        _story.Credit(CRITERIA_GUARDIAN_SUBDUED);
        if (_subdued < _guardians.size())
            _events.ScheduleEvent(EVENT_AWAKEN, 2800);
        else
            _events.ScheduleEvent(EVENT_ADJUST, 1000);
    }
    else if (type == DATA_REACTIVATE_GUARDIAN && _calibrated && _story.Step() == STEP_DEFEND_KARAZHAN)
    {
        for (size_t i = 0; i < _guardians.size(); ++i)
            if (_guardians[i] == guid && !_reactivated[i])
            {
                _reactivated[i] = true;
                guard->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                guard->RemoveAurasDueToSpell(SPELL_DEACTIVATION);
                guard->SetStandState(UNIT_STAND_STATE_STAND);
                guard->CastSpell(guard, SPELL_ACTIVATION, true);
                guard->Say(Guardians[i].Line);
                ApproachEntrance(guard);
                _story.Credit(CRITERIA_GUARDIAN_ENABLED);
                if (_story.Step() == STEP_KNOWLEDGE_IS_KEY)
                {
                    _events.CancelEvent(EVENT_CHECK_GUARDS);
                    _events.ScheduleEvent(EVENT_TOWER, 5300);
                }
                break;
            }
    }
}

void KarazhanLibrary::Update(uint32 diff, Player* player)
{
    if (!player || !player->IsAlive())
        return;

    QuestStatus status = player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS);
    if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
        return;

    // The chest fires event 53990 when opened, before a player with full
    // bags can take its contents. Wait for the actual quest item.
    if (_found && _story.Step() == STEP_KNOWLEDGE_IS_KEY && HasTome(player))
    {
        _story.Credit(CRITERIA_TOME_RECOVERED, player);
        _story.Dialogue(CONVERSATION_THARZUL);
        _events.ScheduleEvent(EVENT_INSTRUCTIONS, 6300);
    }

    if (Creature* khadgar = _story.GetCreature(NPC_LIBRARY_KHADGAR))
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
            HandleEvent(eventId, player, khadgar);
    }
}

void KarazhanLibrary::SearchShelves(Creature* khadgar)
{
    _story.Dialogue(CONVERSATION_SEARCH);
    khadgar->CastSpell(khadgar, SPELL_CHANNEL, true);
    if (TempSummon* orb = _story.instance->SummonCreature(NPC_MYSTERIOUS_BOOK, ScryingPath[0]))
    {
        _orb = orb->GetGUID();
        orb->SetDisplayId(11686);
        orb->SetCanFly(true);
        orb->SetDisableGravity(true);
        orb->CastSpell(orb, SPELL_SCRYING_ORB, true);
        orb->SetSpeed(MOVE_FLIGHT, 6.0f);
        orb->GetMotionMaster()->MoveSmoothPath(1, ScryingPath, std::size(ScryingPath), false, true);
    }
    _events.ScheduleEvent(EVENT_HIGHLIGHT, 14700);
}

void KarazhanLibrary::RevealTome()
{
    if (GameObject* book = _story.GetGameObject(GO_NOTABLE_ANTIQUITIES))
    {
        _found = true;
        book->RemoveFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
        if (TempSummon* focus = _story.instance->SummonCreature(NPC_MYSTERIOUS_BOOK, book->GetPosition(), nullptr, 30000))
        {
            focus->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
            focus->SetDisplayId(11686);
            focus->CastSpell(focus, SPELL_MYSTERIOUS_BOOK, true);
            if (Creature* orb = _story.instance->GetCreature(_orb))
            {
                orb->CastSpell(focus, SPELL_ARCANE_BEAM, true);
                orb->DespawnOrUnsummon(10000);
            }
        }
        _events.ScheduleEvent(EVENT_TAKE_BOOK, 4000);
    }
    else
        _events.ScheduleEvent(EVENT_HIGHLIGHT, 1000);
}

void KarazhanLibrary::OpenPortal(Creature* khadgar)
{
    if (GameObject* portal = khadgar->SummonGameObject(GO_PORTAL_TO_DALARAN, ExitPortal,
        QuaternionData::fromEulerAnglesZYX(ExitPortal.GetOrientation(), 0.0f, 0.0f), DAY))
    {
        _portal = portal->GetGUID();
        portal->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
    }
}

void KarazhanLibrary::HandleEvent(uint32 eventId, Player* player, Creature* khadgar)
{
    switch (eventId)
    {
        case EVENT_CHECK_TOMES:
            RestoreTomes();
            break;
        case EVENT_KHADGAR:
            khadgar->SetVisible(true);
            khadgar->CastSpell(khadgar, SPELL_TELEPORT_VISUAL, true);
            khadgar->GetMotionMaster()->MovePoint(2, Center);
            khadgar->Say(SAY_OUR_SIDE, player);
            _events.ScheduleEvent(EVENT_CLOSE_PORTAL, 3500);
            break;
        case EVENT_CLOSE_PORTAL:
            if (Creature* portal = _story.instance->GetCreature(_entrance))
            {
                khadgar->SetFacingToObject(portal);
                portal->CastSpell(portal, SPELL_ARCANE_IMPACT, true);
                portal->RemoveAurasDueToSpell(SPELL_PORTAL);
            }
            _events.ScheduleEvent(EVENT_CALIBRATION, 3100);
            break;
        case EVENT_CALIBRATION:
            khadgar->Say(SAY_CALIBRATION, player);
            _events.ScheduleEvent(EVENT_AWAKEN, 5800);
            break;
        case EVENT_AWAKEN:
            if (_awakened >= _guardians.size())
                break;
            if (!_awakened)
                _events.ScheduleEvent(EVENT_CHECK_GUARDS, 2000);
            ++_awakened;
            RestoreGuardians();
            break;
        case EVENT_CHECK_GUARDS:
            RestoreGuardians();
            _events.ScheduleEvent(EVENT_CHECK_GUARDS, 2000);
            break;
        case EVENT_ADJUST:
            khadgar->Say(SAY_REACTIVATE, player);
            khadgar->CastSpell(khadgar, SPELL_CHANNEL, true);
            _events.ScheduleEvent(EVENT_REACTIVATE, 4300);
            break;
        case EVENT_REACTIVATE:
            _calibrated = true;
            khadgar->RemoveAurasDueToSpell(SPELL_CHANNEL);
            for (ObjectGuid guid : _guardians)
                if (Creature* guard = _story.instance->GetCreature(guid))
                {
                    guard->CastSpell(guard, SPELL_ARCANE_IMPACT, true);
                    guard->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                }
            khadgar->SetWalk(true);
            khadgar->GetMotionMaster()->MovePoint(3, 1623.72f, 2369.13f, 232.01f);
            _events.ScheduleEvent(EVENT_REINFORCE, 7700);
            break;
        case EVENT_REINFORCE:
            khadgar->CastSpell(khadgar, SPELL_CHANNEL, true);
            SummonArcaneBarrier(khadgar, Entrance, 0.16f);
            if (Creature* door = _story.instance->GetCreature(_entrance))
                door->CastSpell(door, SPELL_ARCANE_BARRIER, true);
            break;
        case EVENT_TOWER:
            player->CastSpell(player, SPELL_CAMERA_SHAKE, true);
            _story.Dialogue(CONVERSATION_TOWER);
            _events.ScheduleEvent(EVENT_PILLARS, 7250);
            break;
        case EVENT_PILLARS:
            khadgar->RemoveAurasDueToSpell(SPELL_CHANNEL);
            khadgar->SetWalk(false);
            khadgar->GetMotionMaster()->MovePoint(4, Center);
            _story.Dialogue(CONVERSATION_PILLARS);
            _events.ScheduleEvent(EVENT_SEARCH, 12400);
            break;
        case EVENT_SEARCH:
            SearchShelves(khadgar);
            break;
        case EVENT_HIGHLIGHT:
            khadgar->RemoveAurasDueToSpell(SPELL_CHANNEL);
            RevealTome();
            break;
        case EVENT_TAKE_BOOK:
            if (_story.Step() == STEP_KNOWLEDGE_IS_KEY)
                _story.Dialogue(CONVERSATION_TOME);
            break;
        case EVENT_INSTRUCTIONS:
            khadgar->SetFacingToObject(player);
            _story.Dialogue(CONVERSATION_MODERA);
            _events.ScheduleEvent(EVENT_PORTAL, 14300);
            _events.ScheduleEvent(EVENT_FINISH, 22300);
            break;
        case EVENT_PORTAL:
            OpenPortal(khadgar);
            break;
        case EVENT_FINISH:
            if (!_story.instance->GetGameObject(_portal))
                OpenPortal(khadgar);
            if (GameObject* portal = _story.instance->GetGameObject(_portal))
            {
                _story.Credit(CRITERIA_INSTRUCTIONS, player);
                portal->RemoveFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
            }
            else
                _events.ScheduleEvent(EVENT_FINISH, 1000);
            break;
        default:
            break;
    }
}

struct npc_karazhan_agitated_tome : public ScriptedAI
{
    explicit npc_karazhan_agitated_tome(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _enlighten = urand(2500, 5000);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_enlighten <= diff)
        {
            DoCastVictim(SPELL_ENLIGHTEN);
            _enlighten = urand(8000, 11000);
        }
        else
            _enlighten -= diff;

        DoMeleeAttackIfReady();
    }

private:
    uint32 _enlighten = 0;
};

struct npc_karazhan_library_guardian : public ScriptedAI
{
    explicit npc_karazhan_library_guardian(Creature* creature) : ScriptedAI(creature) { }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (me->GetReactState() == REACT_PASSIVE)
        {
            damage = 0;
            return;
        }

        if (!me->HealthBelowPctDamaged(10, damage))
            return;

        damage = 0;
        if (attacker && attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
            if (InstanceScript* story = me->GetInstanceScript())
                story->SetGuidData(DATA_SUBDUE_GUARDIAN, me->GetGUID());
    }

    bool CanActivate(Player* player) const
    {
        return player && player->IsAlive() && player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) == QUEST_STATUS_INCOMPLETE &&
            player->IsWithinDistInMap(me, INTERACTION_DISTANCE) && me->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        if (CanActivate(clicker->ToPlayer()))
        {
            clicker->CastSpell(me, SPELL_REACTIVATION, false);
            result = true;
        }
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_REACTIVATION && CanActivate(caster->ToPlayer()))
            if (InstanceScript* story = me->GetInstanceScript())
                story->SetGuidData(DATA_REACTIVATE_GUARDIAN, me->GetGUID());
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == POINT_MOTION_TYPE && point == 1)
        {
            me->CastSpell(me, SPELL_TELEPORT_VISUAL, true);
            me->DespawnOrUnsummon(450);
        }
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (me->GetReactState() != REACT_PASSIVE && UpdateVictim())
            DoMeleeAttackIfReady();
    }
};

struct go_notable_antiquities : public GameObjectAI
{
    explicit go_notable_antiquities(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool /*isUse*/) override
    {
        InstanceScript* story = go->GetInstanceScript();
        return !story || story->GetData(DATA_STORY_STEP) != STEP_KNOWLEDGE_IS_KEY ||
            go->HasFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE) || !player->IsWithinDistInMap(go, INTERACTION_DISTANCE) ||
            player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) != QUEST_STATUS_INCOMPLETE;
    }
};

struct go_library_dalaran_portal : public GameObjectAI
{
    explicit go_library_dalaran_portal(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool isUse) override
    {
        if (isUse && !go->HasFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE) && player->IsAlive() &&
            !player->IsBeingTeleported() && !player->IsInCombat() && HasTome(player) &&
            player->IsWithinDistInMap(go, INTERACTION_DISTANCE))
            player->CastSpell(player, SPELL_TO_DALARAN, true);
        return true;
    }
};

void AddSC_karazhan_library()
{
    RegisterCreatureAI(npc_karazhan_agitated_tome);
    RegisterCreatureAI(npc_karazhan_library_guardian);
    RegisterGameObjectAI(go_notable_antiquities);
    RegisterGameObjectAI(go_library_dalaran_portal);
}
