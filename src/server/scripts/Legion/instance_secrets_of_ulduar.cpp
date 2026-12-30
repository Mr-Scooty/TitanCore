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
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Creature.h"
#include "GameObject.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "TemporarySummon.h"

using namespace LegionIntro;

namespace
{
    enum ExpeditionSteps : uint32
    {
        STEP_FOLLOW_THE_CARETAKER = 2554,
        STEP_REMOVE_INFESTATION   = 2559,
        STEP_LOCATE_MAGNI         = 2667,
        STEP_BRING_DOWN_BARRIER   = 2918,
        STEP_DEFEAT_DEMONS        = 2676,
        STEP_ESCORT_MAGNI         = 2677,
        STEP_ENTER_PLANETARIUM    = 2919,
        STEP_DIAMOND_KING         = 2678
    };

    enum ExpeditionCriteria : uint32
    {
        CRITERIA_CARETAKER_FOLLOWED = 51542,
        CRITERIA_INVADERS_DEFEATED  = 51551,
        CRITERIA_MAGNI_LOCATED      = 52746,
        CRITERIA_BARRIER_REMOVED    = 54611,
        CRITERIA_MAGNI_RESCUED      = 52541,
        CRITERIA_AT_THE_DOOR        = 54631,
        CRITERIA_DOOR_OPENED        = 52789,
        CRITERIA_MESSAGE_HEARD      = 52542
    };

    enum ExpeditionActors : uint32
    {
        NPC_BRANN            = 106691,
        NPC_KHADGAR          = 101427,
        NPC_CARETAKER        = 106685,
        NPC_UNKNOWN_VOICE    = 108135,
        NPC_SARONITE_VAPORS  = 109450,
        NPC_FACELESS_ECHO    = 109462,
        NPC_MAGNI            = 106697,
        NPC_HAZADUUM         = 109499,
        NPC_FELGUARD         = 109527,
        NPC_ECHO_OF_ALGALON  = 109529,
        NPC_BEAMING_EYE      = 106053,
        GO_FEL_BARRIER       = 251599
    };

    enum ExpeditionSpells : uint32
    {
        SPELL_GLUTTONOUS_SHADOWS = 206922,
        SPELL_SHOOT              = 184640,
        SPELL_ARCANE_BLAST       = 183077,
        SPELL_CHANNEL            = 189654,
        SPELL_SHADOW_TORTURE     = 204125,
        SPELL_SHADOW_BOLT        = 183345,
        SPELL_FEL_CLEAVE         = 215925,
        SPELL_BEAMING_EYE        = 210157,
        SPELL_BEAMING_GAZE       = 210161,
        SPELL_GAZE_HIT           = 210160
    };

    enum ExpeditionDialogue : uint32
    {
        CONVERSATION_WELCOME      = 2782,
        CONVERSATION_DEFENSES     = 2786,
        CONVERSATION_PRISONER     = 2835,
        CONVERSATION_BARRIER      = 2836,
        CONVERSATION_KILL_MAGE    = 2838,
        CONVERSATION_THE_SPEAKER  = 2839,
        CONVERSATION_THE_PILLARS  = 2840,
        WHISPER_UNSEEN_FORCES     = 30489,
        SAY_INCIDENT_REPORT       = 115430,
        SAY_MUCH_BETTER           = 117062,
        SAY_THE_LEGION            = 115541,
        MENU_DISPEL               = 20460,
        TEXT_DISPEL               = 30620
    };

    enum ExpeditionEvents : uint32
    {
        EVENT_FOLLOW = 1,
        EVENT_WHISPER,
        EVENT_AMBUSH,
        EVENT_RESTORE_INVADERS,
        EVENT_ESCAPE,
        EVENT_DEFENSES,
        EVENT_HURRY,
        EVENT_PRISONER,
        EVENT_BARRIER,
        EVENT_GUIDE_LEAVES,
        EVENT_DISPEL,
        EVENT_RESCUE
    };

    enum ExpeditionActions : uint32
    {
        DATA_DISPEL = 10
    };

    ObjectData const Actors[] =
    {
        { NPC_BRANN, NPC_BRANN },
        { NPC_KHADGAR, NPC_KHADGAR },
        { NPC_CARETAKER, NPC_CARETAKER },
        { NPC_MAGNI, NPC_MAGNI },
        { NPC_HAZADUUM, NPC_HAZADUUM },
        { NPC_ECHO_OF_ALGALON, NPC_ECHO_OF_ALGALON },
        { 0, 0 }
    };

    ObjectData const Objects[] =
    {
        { GO_FEL_BARRIER, GO_FEL_BARRIER },
        { 0, 0 }
    };

    Position const Antechamber[] =
    {
        { 1511.0f, -24.4f, 421.00f },
        { 1557.8f, -24.4f, 421.00f },
        { 1563.7f, -24.4f, 421.50f },
        { 1575.4f, -24.4f, 421.50f },
        { 1584.1f, -24.4f, 419.90f },
        { 1596.0f, -24.4f, 419.90f }
    };

    Position const Stairs[] =
    {
        { 1605.3f, -24.4f, 420.10f },
        { 1610.7f, -24.4f, 421.40f },
        { 1618.7f, -24.4f, 426.20f },
        { 1621.3f, -24.4f, 427.40f },
        { 1625.0f, -24.4f, 427.35f }
    };

    Position const OuterWalkway[] =
    {
        { 1625.0f, -24.4f, 427.35f },
        { 1638.4f, -33.6f, 427.30f },
        { 1660.0f, -56.0f, 427.30f },
        { 1701.0f, -79.0f, 427.30f },
        { 1701.0f, -107.0f, 427.30f }
    };

    struct Invader
    {
        uint32 Entry;
        Position Spawn;
        ObjectGuid Guid;
    };

    Invader const Echoes[] =
    {
        { NPC_FACELESS_ECHO, { 1599.2f, -30.5f, 419.95f, 2.1f }, {} },
        { NPC_FACELESS_ECHO, { 1599.2f, -18.3f, 419.95f, 4.2f }, {} }
    };

    Invader const Captors[] =
    {
        { NPC_HAZADUUM, { 1700.5f, -130.5f, 427.35f, 4.2f }, {} },
        { NPC_FELGUARD, { 1696.5f, -122.0f, 427.35f, 1.3f }, {} },
        { NPC_FELGUARD, { 1704.5f, -122.5f, 427.35f, 1.9f }, {} }
    };

    bool IsExplorer(Player const* player)
    {
        return player && player->IsAlive() && player->GetQuestStatus(QUEST_THE_DIAMOND_KING) == QUEST_STATUS_INCOMPLETE;
    }
}

class instance_secrets_of_ulduar : public InstanceMapScript
{
public:
    instance_secrets_of_ulduar() : InstanceMapScript("instance_secrets_of_ulduar", MAP_ULDUAR) { }

    struct instance_secrets_of_ulduar_InstanceMapScript : public StoryScenario
    {
        explicit instance_secrets_of_ulduar_InstanceMapScript(InstanceMap* map) : StoryScenario(map)
        {
            LoadObjectData(Actors, Objects);
        }

        void OnPlayerEnter(Player* player) override
        {
            if (player->GetQuestStatus(QUEST_THE_DIAMOND_KING) == QUEST_STATUS_INCOMPLETE)
                if (InstanceScenario* scenario = instance->GetInstanceScenario())
                    scenario->SetCheckpoint(5481);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            StoryScenario::OnCreatureCreate(creature);
            switch (creature->GetEntry())
            {
                case NPC_CARETAKER:
                case NPC_BRANN:
                case NPC_KHADGAR:
                case NPC_MAGNI:
                    creature->setActive(true);
                    creature->SetReactState(REACT_PASSIVE);
                    if (creature->GetEntry() == NPC_MAGNI)
                        creature->SetStandState(UNIT_STAND_STATE_KNEEL);
                    break;
                default:
                    break;
            }
        }

        template <size_t N>
        void Travel(uint32 entry, Position const (&route)[N], float dx, float dy, bool walk = false)
        {
            if (Creature* unit = GetCreature(entry))
            {
                std::array<Position, N + 1> path;
                path[0] = unit->GetPosition();
                for (size_t i = 0; i < N; ++i)
                    path[i + 1].Relocate(route[i].GetPositionX() + dx, route[i].GetPositionY() + dy, route[i].GetPositionZ());

                // Avoid a duplicate first node for actors already at the junction.
                size_t skip = path[0].GetExactDist(&path[1]) < 0.5f ? 1 : 0;
                unit->GetMotionMaster()->MoveSmoothPath(1, path.data() + skip, path.size() - skip, walk);
            }
        }

        void Engage(Creature* enemy, Player* player)
        {
            enemy->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            enemy->SetReactState(REACT_AGGRESSIVE);
            if (player->IsWithinDistInMap(enemy, 35.0f))
                enemy->AI()->AttackStart(player);
        }

        // Only deaths remove a slot. A living summon lost to a despawn or
        // a grid unload must neither complete nor strand the encounter.
        void RestoreInvaders(Player* player)
        {
            for (Invader& slot : _invaders)
                if (!instance->GetCreature(slot.Guid))
                    if (TempSummon* invader = instance->SummonCreature(slot.Entry, slot.Spawn, nullptr, 5000))
                    {
                        invader->SetTempSummonType(TEMPSUMMON_CORPSE_TIMED_DESPAWN);
                        slot.Guid = invader->GetGUID();
                        if (Step() == STEP_BRING_DOWN_BARRIER)
                        {
                            invader->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                            invader->SetReactState(REACT_PASSIVE);
                            if (slot.Entry == NPC_HAZADUUM)
                                if (Creature* magni = GetCreature(NPC_MAGNI))
                                    invader->AddAura(SPELL_SHADOW_TORTURE, magni);
                        }
                        else
                            Engage(invader, player);
                    }

            if (!_invaders.empty())
                _events.ScheduleEvent(EVENT_RESTORE_INVADERS, 1500);
        }

        void Ambush(Player* player)
        {
            Credit(CRITERIA_CARETAKER_FOLLOWED, player);
            for (uint32 i = 0; i < 8; ++i)
            {
                float angle = float(M_PI) * i / 4.0f;
                Position pos(1595.0f + 9.0f * std::cos(angle), -24.4f + 9.0f * std::sin(angle), 420.0f, angle);
                if (TempSummon* vapor = instance->SummonCreature(NPC_SARONITE_VAPORS, pos, nullptr, 5500))
                    vapor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
            }

            _invaders.assign(std::begin(Echoes), std::end(Echoes));
            RestoreInvaders(player);

            if (Creature* guide = GetCreature(NPC_CARETAKER))
                guide->Say(SAY_INCIDENT_REPORT, player);
            _events.ScheduleEvent(EVENT_ESCAPE, 1000);
        }

        void InquisitorDialogue(Player* player, uint32 conversationId)
        {
            if (Conversation* conversation = Conversation::CreateConversation(conversationId, player, player->GetPosition(), { player->GetGUID() }))
                if (Creature* inquisitor = GetCreature(NPC_HAZADUUM))
                    conversation->AddActor(inquisitor->GetGUID(), 0);
        }

        void SetGuidData(uint32 type, ObjectGuid guid) override
        {
            Player* player = ObjectAccessor::GetPlayer(instance, guid);
            if (!IsExplorer(player) || player->IsInCombat())
                return;

            if (type == DATA_DISPEL && Step() == STEP_BRING_DOWN_BARRIER)
                if (Creature* khadgar = GetCreature(NPC_KHADGAR))
                    if (khadgar->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP) && player->IsWithinDistInMap(khadgar, INTERACTION_DISTANCE))
                    {
                        khadgar->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                        khadgar->SetFacingTo(4.71f);
                        khadgar->CastSpell(khadgar, SPELL_CHANNEL, true);
                        _events.ScheduleEvent(EVENT_DISPEL, 3200);
                    }
        }

        void OnUnitDeath(Unit* unit) override
        {
            auto itr = std::find_if(_invaders.begin(), _invaders.end(), [unit](Invader const& slot) { return slot.Guid == unit->GetGUID(); });
            if (itr == _invaders.end())
                return;

            _invaders.erase(itr);
            if (!_invaders.empty())
                return;

            _events.CancelEvent(EVENT_RESTORE_INVADERS);
            if (Step() == STEP_REMOVE_INFESTATION)
            {
                Credit(CRITERIA_INVADERS_DEFEATED);
                _events.ScheduleEvent(EVENT_DEFENSES, 1800);
            }
            else if (Step() == STEP_DEFEAT_DEMONS)
            {
                Credit(CRITERIA_MAGNI_RESCUED);
                if (Creature* magni = GetCreature(NPC_MAGNI))
                {
                    magni->RemoveAurasDueToSpell(SPELL_SHADOW_TORTURE);
                    magni->SetStandState(UNIT_STAND_STATE_STAND);
                    magni->Say(SAY_MUCH_BETTER);
                }
                _events.ScheduleEvent(EVENT_RESCUE, 2200);
            }
        }

        void Update(uint32 diff) override
        {
            Player* player = Participant();
            if (!IsExplorer(player))
                return;

            _events.Update(diff);
            while (uint32 eventId = _events.ExecuteEvent())
                switch (eventId)
                {
                    case EVENT_FOLLOW:
                        Travel(NPC_CARETAKER, Antechamber, 2.0f, 0.0f, true);
                        Travel(NPC_BRANN, Antechamber, -2.0f, -1.8f, true);
                        Travel(NPC_KHADGAR, Antechamber, -2.0f, 1.8f, true);
                        _welcomed = true;
                        break;
                    case EVENT_WHISPER:
                        if (TempSummon* voice = instance->SummonCreature(NPC_UNKNOWN_VOICE, Antechamber[5], nullptr, 4500))
                        {
                            voice->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
                            voice->Whisper(WHISPER_UNSEEN_FORCES, player);
                        }
                        _events.ScheduleEvent(EVENT_AMBUSH, 2100);
                        break;
                    case EVENT_AMBUSH:
                        Ambush(player);
                        break;
                    case EVENT_RESTORE_INVADERS:
                        RestoreInvaders(player);
                        break;
                    case EVENT_ESCAPE:
                        Travel(NPC_CARETAKER, Stairs, 0.0f, 0.0f);
                        break;
                    case EVENT_DEFENSES:
                        Dialogue(CONVERSATION_DEFENSES);
                        Travel(NPC_BRANN, Stairs, -2.0f, -1.8f);
                        Travel(NPC_KHADGAR, Stairs, -2.0f, 1.8f);
                        _events.ScheduleEvent(EVENT_HURRY, 13000);
                        break;
                    case EVENT_HURRY:
                        Travel(NPC_CARETAKER, OuterWalkway, 0.0f, 0.0f);
                        Travel(NPC_BRANN, OuterWalkway, -2.0f, 1.8f);
                        Travel(NPC_KHADGAR, OuterWalkway, 2.0f, 1.8f);
                        _events.ScheduleEvent(EVENT_PRISONER, 15000);
                        break;
                    case EVENT_PRISONER:
                        _searching = true;
                        break;
                    case EVENT_BARRIER:
                        Dialogue(CONVERSATION_BARRIER);
                        _events.ScheduleEvent(EVENT_GUIDE_LEAVES, 10100);
                        break;
                    case EVENT_GUIDE_LEAVES:
                        if (Creature* guide = GetCreature(NPC_CARETAKER))
                        {
                            guide->GetMotionMaster()->MovePoint(1, 1700.0f, -78.0f, 427.35f, false);
                            guide->DespawnOrUnsummon(4100, Seconds(86400));
                        }
                        if (Creature* khadgar = GetCreature(NPC_KHADGAR))
                            khadgar->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                        break;
                    case EVENT_DISPEL:
                        if (Creature* khadgar = GetCreature(NPC_KHADGAR))
                            khadgar->RemoveAurasDueToSpell(SPELL_CHANNEL);
                        if (GameObject* barrier = GetGameObject(GO_FEL_BARRIER))
                            barrier->SetGoState(GO_STATE_ACTIVE);
                        Credit(CRITERIA_BARRIER_REMOVED, player);
                        InquisitorDialogue(player, CONVERSATION_KILL_MAGE);
                        for (Invader const& enemy : _invaders)
                            if (Creature* captor = instance->GetCreature(enemy.Guid))
                                Engage(captor, player);
                        break;
                    case EVENT_RESCUE:
                        if (Creature* khadgar = GetCreature(NPC_KHADGAR))
                            khadgar->Say(SAY_THE_LEGION);
                        break;
                    default:
                        break;
                }

            if (Step() == STEP_FOLLOW_THE_CARETAKER)
            {
                if (!_greeted && player->IsWithinDist3d(1513.0f, -24.4f, 421.0f, 8.0f))
                {
                    _greeted = true;
                    Dialogue(CONVERSATION_WELCOME);
                    _events.ScheduleEvent(EVENT_FOLLOW, 3800);
                }
                if (_welcomed && player->IsWithinDist3d(1595.0f, -24.4f, 419.9f, 15.0f))
                    if (Creature* guide = GetCreature(NPC_CARETAKER))
                        if (guide->IsWithinDist3d(1598.0f, -24.4f, 419.9f, 1.0f))
                        {
                            _welcomed = false;
                            _events.ScheduleEvent(EVENT_WHISPER, 750);
                        }
            }
            else if (Step() == STEP_LOCATE_MAGNI && _searching && player->IsWithinDist3d(1701.0f, -107.0f, 427.3f, 19.0f))
            {
                _searching = false;
                Credit(CRITERIA_MAGNI_LOCATED, player);
                _invaders.assign(std::begin(Captors), std::end(Captors));
                RestoreInvaders(player);
                InquisitorDialogue(player, CONVERSATION_PRISONER);
                _events.ScheduleEvent(EVENT_BARRIER, 7700);
            }
        }

    private:
        EventMap _events;
        std::vector<Invader> _invaders;
        bool _greeted = false;
        bool _welcomed = false;
        bool _searching = false;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_secrets_of_ulduar_InstanceMapScript(map);
    }
};

// Brann and Khadgar fire from the formation. Chasing a fleeing target
// here would strand the guide on the wrong side of the stairwell.
struct npc_ulduar_companion_ai : public ScriptedAI
{
    explicit npc_ulduar_companion_ai(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
        _shot = 1000;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_shot > diff)
        {
            _shot -= diff;
            return;
        }

        _shot = 750;
        InstanceScript* story = me->GetInstanceScript();
        if (!story)
            return;

        uint32 step = story->GetData(DATA_STORY_STEP);
        if (step != STEP_REMOVE_INFESTATION && step != STEP_DEFEAT_DEMONS)
        {
            if (me->IsInCombat())
                me->CombatStop();
            return;
        }

        Player* player = me->SelectNearestPlayer(45.0f);
        if (!IsExplorer(player) || !player->IsInCombat())
        {
            if (me->IsInCombat())
                me->CombatStop(true);
            return;
        }

        Creature* target = me->FindNearestCreature(step == STEP_REMOVE_INFESTATION ? NPC_FACELESS_ECHO : NPC_FELGUARD, 32.0f);
        if (!target && step == STEP_DEFEAT_DEMONS)
            target = me->FindNearestCreature(NPC_HAZADUUM, 32.0f);
        if (target && target->IsInCombat() && !me->HasUnitState(UNIT_STATE_CASTING))
        {
            me->SetFacingToObject(target);
            DoCast(target, me->GetEntry() == NPC_BRANN ? SPELL_SHOOT : SPELL_ARCANE_BLAST);
            _shot = 3200;
        }
    }

private:
    uint32 _shot = 1000;
};

class npc_ulduar_companion : public CreatureScript
{
public:
    npc_ulduar_companion() : CreatureScript("npc_ulduar_companion") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_ulduar_companion_ai(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (creature->GetEntry() != NPC_KHADGAR || !IsExplorer(player))
            return false;

        if (InstanceScript* story = creature->GetInstanceScript())
            if (story->GetData(DATA_STORY_STEP) == STEP_BRING_DOWN_BARRIER)
            {
                AddGossipItemFor(player, MENU_DISPEL, 0, GOSSIP_SENDER_MAIN, DATA_DISPEL);
                SendGossipMenuFor(player, TEXT_DISPEL, creature);
                return true;
            }
        return false;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (creature->GetEntry() == NPC_KHADGAR && action == DATA_DISPEL)
            if (InstanceScript* story = creature->GetInstanceScript())
                story->SetGuidData(action, player->GetGUID());
        return true;
    }
};

struct npc_ulduar_invader : public ScriptedAI
{
    explicit npc_ulduar_invader(Creature* creature) : ScriptedAI(creature), _eyes(creature) { }

    void Reset() override
    {
        _cast = urand(3200, 5800);
        _gaze = 2000;
        _eyes.DespawnAll();
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_BEAMING_EYE)
            _eyes.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _eyes.Despawn(summon);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _eyes.DespawnAll();
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (attacker && !attacker->GetCharmerOrOwnerPlayerOrPlayerItself() && me->HealthBelowPctDamaged(10, damage))
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (!IsExplorer(me->SelectNearestPlayer(55.0f)))
        {
            EnterEvadeMode(EVADE_REASON_NO_HOSTILES);
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (me->GetEntry() == NPC_HAZADUUM)
        {
            if (_gaze <= diff)
            {
                if (Player* target = me->SelectNearestPlayer(40.0f))
                    me->CastSpell(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), SPELL_BEAMING_EYE, true);
                _gaze = 11500;
            }
            else
                _gaze -= diff;
        }

        if (_cast <= diff)
        {
            switch (me->GetEntry())
            {
                case NPC_FACELESS_ECHO:
                    DoCastAOE(SPELL_GLUTTONOUS_SHADOWS);
                    _cast = urand(10500, 13700);
                    break;
                case NPC_FELGUARD:
                    DoCastAOE(SPELL_FEL_CLEAVE);
                    _cast = urand(9500, 12300);
                    break;
                case NPC_HAZADUUM:
                    DoCastVictim(SPELL_SHADOW_BOLT);
                    _cast = 3600;
                    break;
                default:
                    break;
            }
        }
        else
            _cast -= diff;

        DoMeleeAttackIfReady();
    }

private:
    SummonList _eyes;
    uint32 _cast = 0;
    uint32 _gaze = 0;
};

struct npc_ulduar_beaming_eye : public NullCreatureAI
{
    explicit npc_ulduar_beaming_eye(Creature* creature) : NullCreatureAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        me->CastSpell(me, SPELL_BEAMING_GAZE, true);
        me->GetMotionMaster()->MoveRotate(10000, ROTATE_DIRECTION_LEFT);
    }
};

struct at_ulduar_beaming_gaze : public AreaTriggerAI
{
    explicit at_ulduar_beaming_gaze(AreaTrigger* trigger) : AreaTriggerAI(trigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (IsExplorer(unit->ToPlayer()))
            if (Unit* caster = at->GetCaster())
                caster->CastSpell(unit, SPELL_GAZE_HIT, true);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_GAZE_HIT, at->GetCasterGuid());
    }
};

void AddSC_instance_secrets_of_ulduar()
{
    new instance_secrets_of_ulduar();
    new npc_ulduar_companion();
    RegisterCreatureAI(npc_ulduar_invader);
    RegisterCreatureAI(npc_ulduar_beaming_eye);
    RegisterAreaTriggerAI(at_ulduar_beaming_gaze);
}
