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
#include "GameObject.h"
#include "Containers.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptSystem.h"
#include "SpellHistory.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <array>
#include <map>
#include <vector>

namespace LightOfDawn
{
enum Encounter : uint32
{
    QUEST_LIGHT_OF_DAWN      = 12801,
    MENU_DARION              = 9795,
    TEXT_DARION              = 13482,
    ACTION_READY             = GOSSIP_ACTION_INFO_DEF + 1,
    POINT_CHAPEL             = 1,
    GO_LIGHT_OF_DAWN         = 191330,
    ITEM_ASHBRINGER          = 13262,
    FORCES_LIGHT             = 300,
    FORCES_SCOURGE           = 10000,
    COUNTDOWN                = 5 * MINUTE * IN_MILLISECONDS,
    BATTLE_LIMIT             = 5 * MINUTE * IN_MILLISECONDS,
    TURN_IN_TIME             = 3 * MINUTE * IN_MILLISECONDS,

    WORLD_STATE_LIGHT        = 3590,
    WORLD_STATE_SCOURGE      = 3591,
    WORLD_STATE_REMAINS      = 3592,
    WORLD_STATE_COUNTDOWN    = 3603,
    WORLD_STATE_MINUTES      = 3604,
    WORLD_STATE_EVENT_BEGIN  = 3605
};

enum Actors : uint32
{
    DARION          = 29173,
    DEFENDER        = 29174,
    TIRION          = 29175,
    KORFAX          = 29176,
    ELIGOR          = 29177,
    MAXWELL         = 29178,
    RAYNE           = 29181,
    RIMBLAT         = 29182,
    LICH_KING       = 29183,
    ABOMINATION     = 29186,
    BEHEMOTH        = 29190,
    KOLTIRA         = 29199,
    THASSARIAN      = 29200,
    ORBAZ           = 29204,
    WARRIOR         = 29206,
    GHOUL           = 29219,
    ALEXANDROS      = 29227,
    YOUNG_DARION    = 29228
};

enum Spells : uint32
{
    SPELL_ANTI_MAGIC_ZONE          = 52893,
    SPELL_DEATH_STRIKE             = 53639,
    SPELL_DEATH_EMBRACE            = 53635,
    SPELL_ICY_TOUCH                = 49723,
    SPELL_UNHOLY_BLIGHT            = 53640,
    SPELL_MIGHT_OF_MOGRAINE        = 53642,
    SPELL_LIGHT_OF_DAWN            = 53658,
    SPELL_ALEXANDROS_APPEARS       = 53667,
    SPELL_SOUL_FEAST_ALEXANDROS    = 53677,
    SPELL_MOGRAINE_CHARGE          = 53679,
    SPELL_SOUL_FEAST_TIRION        = 53685,
    SPELL_ASHBRINGER               = 53701,
    SPELL_REBIRTH_OF_ASHBRINGER    = 53702,
    SPELL_LIGHT_BURST              = 41542,
    SPELL_TIRION_CHARGE            = 53705,
    SPELL_TELEPORT_VISUAL          = 52233,
    SPELL_CREDIT                   = 53606
};

enum class Stage
{
    Idle, Countdown, Muster, March, Battle, Scene, TurnIn
};

// Positions of the other actors. Darion's own marks are in script_waypoint.
Position const Chapel       = { 2281.335f, -5300.409f, 85.170f, 1.528f };
Position const Altar        = { 2283.896f, -5287.914f, 83.066f, 1.55f };
Position const Father       = { 2281.198f, -5257.397f, 80.224f, 4.66f };
Position const Son          = { 2281.294f, -5281.895f, 82.445f, 1.35f };
Position const Arrival      = { 2281.313f, -5250.282f, 79.322f, 4.69f };
Position const Confrontation = { 2281.523f, -5261.058f, 80.877f, 4.69f };

struct Formation
{
    uint32 Entry;
    Position Stand;
    Position Fall;
};

Formation const Champions[] =
{
    { KORFAX,  { 2274.739f, -5287.926f, 82.684f, 0 }, { 2253.673f, -5318.004f, 81.724f, 0 } },
    { MAXWELL, { 2286.978f, -5308.025f, 86.830f, 0 }, { 2248.877f, -5307.586f, 82.166f, 0 } },
    { ELIGOR,  { 2278.535f, -5315.479f, 88.080f, 0 }, { 2259.416f, -5304.505f, 82.149f, 0 } }
};

uint32 const Troops[] = { GHOUL, GHOUL, ABOMINATION, GHOUL, WARRIOR, GHOUL, BEHEMOTH, GHOUL, ABOMINATION };

// One encounter per Browman Mill spawn. A shared event must survive the
// initiating knight disconnecting, and allow others to join at the chapel.
struct DarionAI : public ScriptedAI
{
    explicit DarionAI(Creature* creature) : ScriptedAI(creature), _troops(me) { }

    bool Ready() const { return _stage == Stage::Idle; }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetStandState(UNIT_STAND_STATE_STAND);
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
        _stage = Stage::Idle;
        _light = FORCES_LIGHT;
        _scourge = FORCES_SCOURGE;
        _timer = 0;
        _step = 0;
        _refresh = 0;
        _events.Reset();
    }

    void Begin()
    {
        if (!Ready())
            return;

        ScriptPointVector const* points = sScriptSystemMgr->GetPointMoveList(DARION);
        if (!points || points->size() != _path.size())
            return;

        for (ScriptPointMove const& point : *points)
        {
            if (point.uiPointId >= _path.size())
                return;
            _path[point.uiPointId].Relocate(point.fX, point.fY, point.fZ);
        }

        me->setActive(true);
        _stage = Stage::Countdown;
        _timer = COUNTDOWN;
        Talk(0);
        UpdateStates();
    }

    Creature* Actor(uint32 entry) const
    {
        if (entry == DARION)
            return me;

        auto itr = _actors.find(entry);
        return itr != _actors.end() ? ObjectAccessor::GetCreature(*me, itr->second) : nullptr;
    }

    Creature* SummonActor(uint32 entry, Position const& pos)
    {
        Creature* actor = me->SummonCreature(entry, pos, TEMPSUMMON_MANUAL_DESPAWN);
        if (actor)
            _actors[entry] = actor->GetGUID();
        return actor;
    }

    void Say(uint32 entry, uint8 group)
    {
        if (Creature* actor = Actor(entry))
            actor->AI()->Talk(group);
    }

    static void Move(Creature* actor, Position const& destination, bool walk = false)
    {
        if (!actor || actor->GetExactDist(&destination) < 0.1f)
            return;

        actor->SetWalk(walk);
        actor->GetMotionMaster()->MovePoint(0, destination);
    }

    void UpdateStates()
    {
        bool countdown = _stage == Stage::Countdown;
        bool marching = _stage == Stage::Muster || _stage == Stage::March;
        bool battle = _stage == Stage::Battle;
        uint32 minutes = countdown ? (_timer + 59999) / 60000 : 0;
        GuidSet viewers;
        for (auto const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            bool show = (countdown || marching || battle) && me->IsInPhase(player) &&
                player->GetQuestStatus(QUEST_LIGHT_OF_DAWN) == QUEST_STATUS_INCOMPLETE;
            if (show)
                viewers.insert(player->GetGUID());
            else if (!_viewers.count(player->GetGUID()))
                continue;

            bool joined = !_viewers.count(player->GetGUID());
            if (joined || !show || _stage != _lastStage)
            {
                player->SendUpdateWorldState(WORLD_STATE_COUNTDOWN, show && countdown);
                player->SendUpdateWorldState(WORLD_STATE_EVENT_BEGIN, show && marching);
                player->SendUpdateWorldState(WORLD_STATE_REMAINS, show && battle);
            }

            if (show && countdown && (joined || minutes != _minutes))
                player->SendUpdateWorldState(WORLD_STATE_MINUTES, minutes);
            if (show && battle)
            {
                if (joined || _light != _lastLight || _lastStage != _stage)
                    player->SendUpdateWorldState(WORLD_STATE_LIGHT, _light);
                if (joined || _scourge != _lastScourge || _lastStage != _stage)
                    player->SendUpdateWorldState(WORLD_STATE_SCOURGE, _scourge);
            }
        }

        _minutes = minutes;
        _lastStage = _stage;
        _lastLight = _light;
        _lastScourge = _scourge;
        _viewers.swap(viewers);
    }

    Creature* Soldier(uint32 entry, Position const& pos)
    {
        Creature* soldier = me->SummonCreature(entry, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 2000);
        if (soldier)
        {
            _troops.Summon(soldier);
            soldier->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            soldier->SetWalk(false);
        }
        return soldier;
    }

    void Muster()
    {
        if (!_step)
        {
            me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
            for (uint32 entry : { KOLTIRA, ORBAZ, THASSARIAN })
                if (Creature* knight = me->FindNearestCreature(entry, 50.0f))
                    _actors[entry] = knight->GetGUID();

            Talk(3);
            _timer = 10000;
        }
        else if (_step == 1)
        {
            Talk(4);
            Talk(68);
            _timer = 3000;
        }
        else if (_step < 2 + std::size(Troops))
        {
            Soldier(Troops[_step - 2], me->GetRandomPoint(*me, 18.0f));
            _timer = 500;
        }
        else if (_step == 2 + std::size(Troops))
        {
            Talk(5);
            _timer = 5000;
        }
        else
        {
            Talk(69);
            _stage = Stage::March;
            _timer = 45000;
            me->SetWalk(false);
            me->GetMotionMaster()->MovePoint(POINT_CHAPEL, _path[1]);
            for (ObjectGuid const& guid : _troops)
                Move(ObjectAccessor::GetCreature(*me, guid), me->GetRandomPoint(_path[1], 10.0f));
            for (uint32 entry : { KOLTIRA, ORBAZ, THASSARIAN })
                Move(Actor(entry), me->GetRandomPoint(_path[1], 6.0f));
            UpdateStates();
        }

        ++_step;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (_stage == Stage::March && type == POINT_MOTION_TYPE && id == POINT_CHAPEL)
            _timer = 1;
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _troops.Despawn(summon);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (_stage != Stage::Battle)
            return;

        switch (summon->GetEntry())
        {
            case DEFENDER:
                if (_light)
                    --_light;
                break;
            case GHOUL:
            case BEHEMOTH:
            case WARRIOR:
            case ABOMINATION:
                if (_scourge)
                    --_scourge;
                break;
            default:
                break;
        }
    }

    void Reinforce()
    {
        // Keep a small front line in the grid. Both counters represent actual
        // casualties, including kills by players who join after the march.
        std::map<uint32, uint32> missing;
        missing[DEFENDER] = 10;
        for (uint32 entry : Troops)
            ++missing[entry];

        for (ObjectGuid const& guid : _troops)
            if (Creature* soldier = ObjectAccessor::GetCreature(*me, guid))
                if (soldier->IsAlive() && missing[soldier->GetEntry()])
                    --missing[soldier->GetEntry()];

        for (auto const& pair : missing)
            for (uint32 i = 0; i < pair.second; ++i)
                Soldier(pair.first, me->GetRandomPoint(pair.first == DEFENDER ? Altar : _path[1], 13.0f));

        std::vector<Creature*> scourge = { me };
        for (uint32 entry : { KOLTIRA, ORBAZ, THASSARIAN })
            if (Creature* knight = Actor(entry))
                if (knight->IsAlive() && !knight->IsInEvadeMode())
                    scourge.push_back(knight);

        // Engage the champions with the Scourge commanders. Without an
        // opponent all five would attack the first player to reach the line.
        std::size_t opponent = 0;
        for (uint32 entry : { RIMBLAT, RAYNE, KORFAX, MAXWELL, ELIGOR })
        {
            Creature* champion = Actor(entry);
            if (!champion || !champion->IsAlive())
            {
                if (champion)
                    champion->DespawnOrUnsummon();
                champion = SummonActor(entry, me->GetRandomPoint(Altar, 9.0f));
            }

            if (champion && !champion->GetVictim() && !champion->IsInEvadeMode())
                champion->AI()->AttackStart(scourge[opponent % scourge.size()]);
            ++opponent;
        }

        // Pair the lines on arrival. Sending every defender at Darion
        // concentrates all of the frontal Holy Strikes in the same place.
        std::vector<Creature*> dawn;
        for (ObjectGuid const& guid : _troops)
            if (Creature* soldier = ObjectAccessor::GetCreature(*me, guid))
                if (soldier->IsAlive() && !soldier->IsInEvadeMode())
                    (soldier->GetEntry() == DEFENDER ? dawn : scourge).push_back(soldier);

        if (dawn.empty())
            return;

        for (std::size_t i = 0; i < scourge.size(); ++i)
            if (!scourge[i]->GetVictim())
                scourge[i]->AI()->AttackStart(dawn[i % dawn.size()]);
        for (std::size_t i = 0; i < dawn.size(); ++i)
            if (!dawn[i]->GetVictim())
                dawn[i]->AI()->AttackStart(scourge[i % scourge.size()]);
    }

    static Position SpawnPosition(Creature* actor)
    {
        float x, y, z, orientation;
        actor->GetRespawnPosition(x, y, z, &orientation);
        return Position(x, y, z, orientation);
    }

    void BeginBattle()
    {
        if (me->GetExactDist(&_path[1]) > 20.0f)
            me->NearTeleportTo(_path[1]);

        _stage = Stage::Battle;
        _timer = BATTLE_LIMIT;
        // The mill lies beyond the normal combat leash of these four
        // permanent spawns. Restore their home positions when we reset.
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
        me->SetReactState(REACT_DEFENSIVE);
        // Repeated uppercuts can drive the source of Might of Mograine
        // out of range of the chapel during the battle.
        me->ApplySpellImmune(SPELL_MIGHT_OF_MOGRAINE, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
        for (uint32 entry : { DARION, KOLTIRA, ORBAZ, THASSARIAN })
            if (Creature* knight = Actor(entry))
            {
                knight->SetHomePosition(_path[1]);
                knight->Dismount();
            }

        me->CastSpell(me, SPELL_MIGHT_OF_MOGRAINE, true);
        Reinforce();
        Say(KORFAX, 6);
        Say(MAXWELL, 7);
        UpdateStates();

        _events.ScheduleEvent(SPELL_ANTI_MAGIC_ZONE, urand(1000, 6000));
        for (uint32 spell : { SPELL_DEATH_STRIKE, SPELL_DEATH_EMBRACE, SPELL_ICY_TOUCH, SPELL_UNHOLY_BLIGHT })
            _events.ScheduleEvent(spell, urand(5000, 10000));

        _events.ScheduleEvent(EVENT_BATTLE_CRY, 15000);
    }

    void Fight(uint32 diff)
    {
        _events.Update(diff);
        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (uint32 event = _events.ExecuteEvent())
        {
            switch (event)
            {
                case EVENT_BATTLE_CRY:
                    Talk(8);
                    _events.ScheduleEvent(event, urand(15000, 20000));
                    break;
                case SPELL_ANTI_MAGIC_ZONE:
                    DoCast(me, event);
                    _events.ScheduleEvent(event, urand(25000, 30000));
                    break;
                default:
                    DoCastVictim(event);
                    _events.ScheduleEvent(event, urand(5000, 10000));
                    break;
            }
        }

        DoMeleeAttackIfReady();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        // A momentary gap between waves must not send Darion back to the mill.
        if (Ready())
            ScriptedAI::EnterEvadeMode(why);
        else
        {
            me->DeleteThreatList();
            me->CombatStop(true);
        }
    }

    static void StopCombat(Creature* actor)
    {
        actor->SetReactState(REACT_PASSIVE);
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        actor->InterruptNonMeleeSpells(false);
        actor->DeleteThreatList();
        actor->CombatStop(true);
        actor->GetMotionMaster()->Clear();
        actor->GetMotionMaster()->MoveIdle();
        // The scene replaces any unfinished trip home. HomeMovementGenerator
        // normally clears this flag on arrival. Leaving it set makes the
        // permanent knights untargetable in every later battle.
        actor->ClearUnitState(UNIT_STATE_EVADE);
    }

    void FinishBattle()
    {
        _stage = Stage::Scene;
        _step = 0;
        _timer = 5000;
        UpdateStates();
        _events.Reset();
        _troops.DespawnAll();
        StopCombat(me);
        me->ApplySpellImmune(SPELL_MIGHT_OF_MOGRAINE, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, false);
        me->RemoveAurasDueToSpell(SPELL_MIGHT_OF_MOGRAINE);
        me->RemoveAurasDueToSpell(SPELL_UNHOLY_BLIGHT);
        me->CastSpell(me, SPELL_LIGHT_OF_DAWN, true);
        Move(me, _path[3]);

        for (Formation const& member : Champions)
        {
            Creature* actor = Actor(member.Entry);
            if (!actor || !actor->IsAlive())
                actor = SummonActor(member.Entry, member.Stand);
            if (actor)
            {
                StopCombat(actor);
                actor->setFaction(me->getFaction());
                Move(actor, member.Stand);
            }
        }

        for (uint32 entry : { RAYNE, RIMBLAT })
            if (Creature* actor = Actor(entry))
                actor->DespawnOrUnsummon();

        for (uint32 entry : { KOLTIRA, THASSARIAN })
            if (Creature* knight = Actor(entry))
            {
                StopCombat(knight);
                knight->CastSpell(knight, SPELL_LIGHT_OF_DAWN, true);
                Move(knight, entry == KOLTIRA ? Position(2289.02f, -5281.985f, 82.207f) : Position(2273.332f, -5275.544f, 81.849f));
            }

        if (Creature* orbaz = Actor(ORBAZ))
        {
            StopCombat(orbaz);
            orbaz->AI()->Talk(71);
            Move(orbaz, SpawnPosition(orbaz));
        }

        Talk(70);
        if (Creature* tirion = SummonActor(TIRION, Chapel))
        {
            tirion->Dismount();
            tirion->SetVirtualItem(0, 0);
            tirion->AI()->Talk(24);
        }
    }

    void DefendersCharge()
    {
        for (Formation const& member : Champions)
            if (Creature* defender = Actor(member.Entry))
            {
                defender->SetSpeedRate(MOVE_RUN, 2.0f);
                defender->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_READY2H);
                Move(defender, Confrontation);
            }

        for (uint8 i = 0; i < 4; ++i)
            if (Creature* defender = Soldier(DEFENDER, me->GetRandomPoint(Chapel, 6.0f)))
            {
                StopCombat(defender);
                defender->setFaction(me->getFaction());
                defender->SetSpeedRate(MOVE_RUN, 2.0f);
                Move(defender, me->GetRandomPoint(Confrontation, 5.0f));
            }
    }

    void Apocalypse()
    {
        for (Formation const& member : Champions)
            if (Creature* defender = Actor(member.Entry))
            {
                defender->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_ONESHOT_NONE);
                defender->SetStandState(UNIT_STAND_STATE_DEAD);
                defender->GetMotionMaster()->MoveJump(member.Fall, 34.0f, 10.0f);
            }

        for (ObjectGuid const& guid : _troops)
            if (Creature* defender = ObjectAccessor::GetCreature(*me, guid))
            {
                defender->SetStandState(UNIT_STAND_STATE_DEAD);
                defender->GetMotionMaster()->MoveJump(me->GetRandomPoint(Chapel, 8.0f), 34.0f, 10.0f);
                defender->DespawnOrUnsummon(4000);
            }
    }

    void Credit()
    {
        _stage = Stage::TurnIn;
        _timer = TURN_IN_TIME;
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);

        for (auto const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (player->GetQuestStatus(QUEST_LIGHT_OF_DAWN) == QUEST_STATUS_INCOMPLETE &&
                player->IsAlive() && me->IsWithinDistInMap(player, 50.0f))
                player->CastSpell(player, SPELL_CREDIT, true);
        }
    }

    // The charge and knockback spells install their own movement generators.
    // Sequence the dialogue independently from movement so an interrupted
    // path cannot swallow the next cue or strand the entire phase.
    uint32 Dialogue(uint32 actor, uint8 group, uint32 delay)
    {
        Say(actor, group);
        return delay;
    }

    uint32 PlayScene()
    {
        Creature* tirion = Actor(TIRION);
        Creature* king = Actor(LICH_KING);
        Creature* father = Actor(ALEXANDROS);
        switch (_step++)
        {
            case 0:
                Move(tirion, Altar);
                Move(me, _path[4], true);
                return Dialogue(TIRION, 25, 6000);
            case 1:
                for (uint32 entry : { DARION, KOLTIRA, THASSARIAN })
                    if (Creature* knight = Actor(entry))
                    {
                        knight->RemoveAurasDueToSpell(SPELL_LIGHT_OF_DAWN);
                        if (tirion)
                            knight->SetFacingToObject(tirion);
                        knight->SetStandState(UNIT_STAND_STATE_KNEEL);
                    }
                Talk(72);
                return Dialogue(DARION, 26, 10000);
            case 2: return Dialogue(TIRION, 27, 21000);
            case 3: return Dialogue(TIRION, 28, 13000);
            case 4: return Dialogue(TIRION, 29, 13000);
            case 5:
                me->SetStandState(UNIT_STAND_STATE_STAND);
                return Dialogue(DARION, 30, 7000);

            // Darion remembers his father.
            case 6:
                if (Creature* alexandros = SummonActor(ALEXANDROS, Father))
                    alexandros->CastSpell(alexandros, SPELL_ALEXANDROS_APPEARS, true);
                return Dialogue(ALEXANDROS, 73, 4000);
            case 7:
                Move(father, { 2281.156f, -5259.934f, 80.647f, 4.66f }, true);
                Move(me, _path[5], true);
                if (father)
                    me->SetFacingToObject(father);
                return Dialogue(ALEXANDROS, 31, 3000);
            case 8: return Dialogue(DARION, 32, 2000);
            case 9:
                me->SetStandState(UNIT_STAND_STATE_KNEEL);
                return Dialogue(DARION, 33, 5000);
            case 10:
                SummonActor(YOUNG_DARION, Son);
                return Dialogue(YOUNG_DARION, 34, 4000);
            case 11:
                Move(Actor(YOUNG_DARION), { 2281.093f, -5263.013f, 81.125f, 1.35f });
                return Dialogue(YOUNG_DARION, 74, 4000);
            case 12: return Dialogue(YOUNG_DARION, 35, 4000);
            case 13: return Dialogue(YOUNG_DARION, 75, 4000);
            case 14: return Dialogue(ALEXANDROS, 36, 8000);
            case 15: return Dialogue(YOUNG_DARION, 37, 8000);
            case 16: return Dialogue(ALEXANDROS, 38, 15000);
            case 17: return Dialogue(YOUNG_DARION, 39, 11000);
            case 18: return Dialogue(ALEXANDROS, 40, 5000);
            case 19:
                if (Creature* child = Actor(YOUNG_DARION))
                    child->DespawnOrUnsummon();
                return 24000;
            case 20: return Dialogue(ALEXANDROS, 41, 6000);

            // Arthas takes Alexandros and turns on his own champions.
            case 21:
                if (Creature* lichKing = SummonActor(LICH_KING, Arrival))
                    if (father)
                        lichKing->CastSpell(father, SPELL_SOUL_FEAST_ALEXANDROS, true);
                return Dialogue(LICH_KING, 42, 2000);
            case 22:
                if (father)
                {
                    father->AI()->Talk(76);
                    father->DespawnOrUnsummon(500);
                }
                return Dialogue(LICH_KING, 44, 3000);
            case 23:
                me->SetStandState(UNIT_STAND_STATE_STAND);
                Talk(77);
                return Dialogue(DARION, 43, 3000);
            case 24:
                Move(king, Confrontation, true);
                return 6000;
            case 25:
                if (king)
                    me->CastSpell(king, SPELL_MOGRAINE_CHARGE, true);
                return 1500;
            case 26:
                if (king)
                    king->HandleEmoteCommand(EMOTE_ONESHOT_KICK);
                me->HandleEmoteCommand(EMOTE_ONESHOT_SPECIALATTACK1H);
                me->GetMotionMaster()->MoveJump(_path[7], 30.0f, 10.0f);
                return Dialogue(LICH_KING, 45, 2000);
            case 27:
                me->SetStandState(UNIT_STAND_STATE_KNEEL);
                if (king)
                    me->SetFacingToObject(king);
                return 3000;
            case 28: return Dialogue(TIRION, 46, 8000);
            case 29: return Dialogue(LICH_KING, 47, 15000);
            case 30: return Dialogue(LICH_KING, 48, 17000);
            case 31:
                Say(LICH_KING, 78);
                if (king && tirion)
                {
                    king->CastSpell(tirion, SPELL_SOUL_FEAST_TIRION, true);
                    tirion->SetStandState(UNIT_STAND_STATE_KNEEL);
                    tirion->AI()->Talk(79);
                }
                return 2000;
            case 32:
                DefendersCharge();
                return Dialogue(MAXWELL, 49, 4500);
            case 33:
                Say(LICH_KING, 50);
                Apocalypse();
                return Dialogue(LICH_KING, 80, 3000);
            case 34:
                for (Formation const& member : Champions)
                    if (Creature* champion = Actor(member.Entry))
                        champion->SetStandState(UNIT_STAND_STATE_STAND);
                return Dialogue(DARION, 51, 5000);

            // The Ashbringer is restored and the Lich King retreats.
            case 35:
                me->SetStandState(UNIT_STAND_STATE_STAND);
                Move(me, _path[8], true);
                return Dialogue(DARION, 52, 2000);
            case 36:
                me->SetVirtualItem(0, 0);
                if (tirion)
                    me->CastSpell(tirion, SPELL_ASHBRINGER, true);
                return Dialogue(DARION, 81, 5000);
            case 37:
                me->SetStandState(UNIT_STAND_STATE_KNEEL);
                if (tirion)
                {
                    tirion->RemoveAurasDueToSpell(SPELL_SOUL_FEAST_TIRION);
                    tirion->SetStandState(UNIT_STAND_STATE_STAND);
                    tirion->SetVirtualItem(0, ITEM_ASHBRINGER);
                    tirion->CastSpell(tirion, SPELL_REBIRTH_OF_ASHBRINGER, true);
                }
                return Dialogue(DARION, 82, 1000);
            case 38:
                me->SummonGameObject(GO_LIGHT_OF_DAWN, Altar, QuaternionData(), 30);
                if (tirion)
                {
                    tirion->RemoveAurasDueToSpell(SPELL_REBIRTH_OF_ASHBRINGER);
                    tirion->CastSpell(tirion, SPELL_LIGHT_BURST, true);
                    tirion->HandleEmoteCommand(EMOTE_ONESHOT_ROAR);
                }
                return 2500;
            case 39: return Dialogue(TIRION, 53, 4000);
            case 40: return Dialogue(LICH_KING, 54, 5000);
            case 41: return Dialogue(TIRION, 55, 1000);
            case 42:
                if (tirion && king)
                    tirion->CastSpell(king, SPELL_TIRION_CHARGE, true);
                return Dialogue(TIRION, 83, 1500);
            case 43: return Dialogue(LICH_KING, 56, 1000);
            case 44:
                Move(king, { 2273.972f, -5257.676f, 78.862f, 0 });
                return 4000;
            case 45:
                if (king)
                    king->SetStandState(UNIT_STAND_STATE_KNEEL);
                return 2000;
            case 46:
                if (king)
                    king->SetStandState(UNIT_STAND_STATE_STAND);
                return 1500;
            case 47: return Dialogue(LICH_KING, 57, 10000);
            case 48: return Dialogue(LICH_KING, 58, 10000);
            case 49:
                if (king)
                    king->CastSpell(king, SPELL_TELEPORT_VISUAL, true);
                Move(tirion, { 2262.277f, -5293.477f, 82.167f, 0 });
                return 2500;
            case 50:
                if (king)
                {
                    king->AI()->Talk(84);
                    king->DespawnOrUnsummon(500);
                }
                return 10000;

            // Founding the Argent Crusade and the Knights of the Ebon Blade.
            case 51:
                if (tirion)
                    tirion->SetFacingToObject(me);
                return Dialogue(TIRION, 59, 3000);
            case 52:
                Move(tirion, { 2270.286f, -5287.73f, 82.262f, 0 }, true);
                return 5500;
            case 53: return Dialogue(TIRION, 60, 15000);
            case 54: return Dialogue(TIRION, 61, 7000);
            case 55: return Dialogue(TIRION, 62, 10000);
            case 56: return Dialogue(TIRION, 63, 11000);
            case 57: return Dialogue(TIRION, 64, 10000);
            case 58: return Dialogue(TIRION, 65, 8000);
            case 59: return Dialogue(TIRION, 66, 10000);
            case 60:
                me->SetStandState(UNIT_STAND_STATE_STAND);
                Move(me, _path[9], true);
                return Dialogue(DARION, 67, 10000);
            default:
                Credit();
                return TURN_IN_TIME;
        }
    }

    void Cleanup()
    {
        _troops.DespawnAll();
        for (auto const& pair : _actors)
            if (Creature* actor = ObjectAccessor::GetCreature(*me, pair.second))
            {
                if (actor->IsSummon())
                    actor->DespawnOrUnsummon();
                else
                {
                    actor->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                    actor->SetStandState(UNIT_STAND_STATE_STAND);
                    actor->SetReactState(REACT_AGGRESSIVE);
                    actor->SetHomePosition(SpawnPosition(actor));
                    actor->NearTeleportTo(actor->GetHomePosition());
                    actor->LoadCreaturesAddon();
                    actor->AI()->JustReachedHome();
                    actor->SetSpawnHealth();
                }
            }

        _actors.clear();
        me->SetHomePosition(SpawnPosition(me));
        me->NearTeleportTo(me->GetHomePosition());
        me->LoadCreaturesAddon();
        me->LoadEquipment(me->GetOriginalEquipmentId(), true);
        me->setActive(false);
        Reset();
    }

    void UpdateAI(uint32 diff) override
    {
        if (Ready())
            return;

        if (_stage != Stage::Scene && _stage != Stage::TurnIn)
        {
            if (_refresh <= diff)
            {
                if (_stage == Stage::Battle)
                    Reinforce();
                UpdateStates();
                _refresh = IN_MILLISECONDS;
            }
            else
                _refresh -= diff;
        }

        if (_stage == Stage::Battle)
        {
            Fight(diff);
            if (_light <= FORCES_LIGHT - 100)
                _timer = 0;
        }

        if (_timer > diff)
        {
            _timer -= diff;
            if (_stage == Stage::Countdown)
            {
                if (!_step && _timer <= 3 * MINUTE * IN_MILLISECONDS)
                {
                    Talk(1);
                    ++_step;
                }
                else if (_step == 1 && _timer <= MINUTE * IN_MILLISECONDS)
                {
                    Talk(2);
                    ++_step;
                }
            }
            return;
        }

        switch (_stage)
        {
            case Stage::Countdown:
                _stage = Stage::Muster;
                _step = 0;
                UpdateStates();
                Muster();
                break;
            case Stage::Muster:
                Muster();
                break;
            case Stage::March:
                BeginBattle();
                break;
            case Stage::Battle:
                FinishBattle();
                break;
            case Stage::Scene:
                _timer = PlayScene();
                break;
            case Stage::TurnIn:
                Cleanup();
                break;
            default:
                break;
        }
    }

private:
    static constexpr uint32 EVENT_BATTLE_CRY = 1;
    Stage _stage = Stage::Idle;
    uint32 _timer = 0;
    uint32 _refresh = 0;
    uint32 _step = 0;
    uint32 _light = FORCES_LIGHT;
    uint32 _scourge = FORCES_SCOURGE;
    EventMap _events;
    std::array<Position, 10> _path;
    std::map<uint32, ObjectGuid> _actors;
    SummonList _troops;

    GuidSet _viewers;
    Stage _lastStage = Stage::Idle;
    uint32 _minutes = 0;
    uint32 _lastLight = 0;
    uint32 _lastScourge = 0;
};

class npc_highlord_darion_mograine : public CreatureScript
{
public:
    npc_highlord_darion_mograine() : CreatureScript("npc_highlord_darion_mograine") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new DarionAI(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (creature->IsQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        if (player->GetQuestStatus(QUEST_LIGHT_OF_DAWN) == QUEST_STATUS_INCOMPLETE && ENSURE_AI(DarionAI, creature->AI())->Ready())
            AddGossipItemFor(player, MENU_DARION, 0, GOSSIP_SENDER_MAIN, ACTION_READY);

        SendGossipMenuFor(player, TEXT_DARION, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        ClearGossipMenuFor(player);
        CloseGossipMenuFor(player);
        if (sender == GOSSIP_SENDER_MAIN && action == ACTION_READY && player->GetQuestStatus(QUEST_LIGHT_OF_DAWN) == QUEST_STATUS_INCOMPLETE)
            ENSURE_AI(DarionAI, creature->AI())->Begin();

        return true;
    }
};

struct npc_the_lich_king_tirion_dawn : public ScriptedAI
{
    explicit npc_the_lich_king_tirion_dawn(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void AttackStart(Unit* /*who*/) override { }
    void UpdateAI(uint32 /*diff*/) override { }
};
}

// The Battle For The Ebon Hold. The four knights guard the upper
// teleporter. They help a knight who brings the Scourge back to them.
struct npc_acherus_defender : public ScriptedAI
{
    explicit npc_acherus_defender(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_DEFENSIVE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->HasFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH))
            return;

        if (UpdateVictim())
        {
            DoMeleeAttackIfReady();
            return;
        }

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = IN_MILLISECONDS;
        // Patchwerk, abominations, necromancers and val'kyr, in that order.
        for (uint32 entry : { 31099, 31098, 31096, 31095 })
        {
            Creature* enemy = me->FindNearestCreature(entry, 20.0f);
            if (!enemy || !enemy->GetVictim() || !me->IsValidAttackTarget(enemy) || !me->IsWithinLOSInMap(enemy))
                continue;

            Player* player = enemy->GetVictim()->GetCharmerOrOwnerPlayerOrPlayerItself();
            if (player && player->GetQuestStatus(13166) == QUEST_STATUS_INCOMPLETE)
            {
                AttackStart(enemy);
                return;
            }
        }
    }

private:
    uint32 _timer = 0;
};

// Where Kings Walk and Saurfang's Blessing. One proclamation suffices
// when several knights deliver their letters together.
struct npc_ebon_blade_reception : public ScriptedAI
{
    explicit npc_ebon_blade_reception(Creature* creature) : ScriptedAI(creature)
    {
        // Return to Orgrimmar forces an unfriendly reaction with faction 76.
        // Saurfang has to accept the letter before that aura can be removed.
        if (me->GetEntry() == 14720 && me->GetMapId() == 1 && me->GetPhaseShift().HasPhase(177))
            me->setFaction(35);
    }

    void sQuestReward(Player* player, Quest const* quest, uint32 /*option*/) override
    {
        switch (quest->GetQuestId())
        {
            case 13188:
                if (!_nextLine)
                {
                    me->Yell(31675);
                    _nextLine = 31676;
                    _timer = 4000;
                }
                break;
            case 13189:
                // Rewarding the quest suppresses the phase_area rule.
                // Keep Saurfang in view for his speech. Leaving the room
                // rebuilds the player's phases from the new area.
                if (player->GetAreaId() == 5356 && !player->GetPhaseShift().HasPhase(177))
                    PhasingHandler::AddPhase(player, 177, true);
                if (!_nextLine)
                {
                    // 31687 is the old Warchief's introduction.
                    me->Yell(31688);
                    _nextLine = 31689;
                    _timer = 8000;
                }
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_nextLine)
            return;

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        me->Yell(_nextLine);
        if (_nextLine == 31678 || _nextLine == 31690)
            _nextLine = 0;
        else
        {
            ++_nextLine;
            _timer = 8000;
        }
    }

private:
    uint32 _nextLine = 0;
    uint32 _timer = 0;
};

// The two Return to <capital> auras pulse every four seconds. Guards
// already have their own SmartAI on approach. Let one nearby citizen
// react, and give that speaker a break if the knight stands still.
class spell_dk_capital_reaction : public SpellScript
{
    PrepareSpellScript(spell_dk_capital_reaction);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ 58509, 58513, 58520, 58530, 58551 });
    }

    void ChooseCitizen(std::list<WorldObject*>& targets)
    {
        Player* player = GetCaster()->ToPlayer();
        bool alliance = GetSpellInfo()->Id == 58533;
        if (!player || player->GetZoneId() != (alliance ? 1519 : 1637) ||
            !player->HasAura(alliance ? 58530 : 58551) ||
            player->GetQuestStatus(alliance ? 13188 : 13189) != QUEST_STATUS_COMPLETE)
        {
            targets.clear();
            return;
        }

        targets.remove_if([this, player, alliance](WorldObject* object)
        {
            Creature* npc = object->ToCreature();
            if (!npc || npc->IsSummon() || !npc->IsAlive() || npc->IsInCombat() ||
                npc->GetCreatureType() != CREATURE_TYPE_HUMANOID || npc->GetEntry() == 68 || npc->GetEntry() == 3296)
                return true;

            FactionTemplateEntry const* faction = npc->GetFactionTemplateEntry();
            return !faction || faction->Faction != (alliance ? 72 : 76) ||
                npc->GetSpellHistory()->HasCooldown(GetSpellInfo()->Id) ||
                !player->CanSeeOrDetect(npc) || !npc->IsWithinLOSInMap(player);
        });
        Trinity::Containers::RandomResize(targets, 1);
    }

    void React(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        Creature* npc = GetHitCreature();
        if (!npc)
            return;

        npc->GetSpellHistory()->AddCooldown(GetSpellInfo()->Id, 0, std::chrono::seconds(30));
        Unit* player = GetCaster();
        switch (urand(0, 5))
        {
            case 0:
                npc->TextEmote(31670, player);
                break;
            case 1:
                npc->CastSpell(player, 58509, true);
                npc->TextEmote(31671, player);
                break;
            case 2:
                npc->CastSpell(player, 58513, true);
                npc->TextEmote(31672, player);
                break;
            case 3:
                npc->CastSpell(player, 58520, true);
                npc->TextEmote(31673, player);
                break;
            default:
                npc->Say(GetSpellInfo()->Id == 58533 ? urand(31662, 31669) : urand(31679, 31686), player);
                break;
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_capital_reaction::ChooseCitizen, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_dk_capital_reaction::React, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

void AddSC_the_scarlet_enclave_c5()
{
    using namespace LightOfDawn;
    new npc_highlord_darion_mograine();
    RegisterCreatureAI(npc_the_lich_king_tirion_dawn);
    RegisterCreatureAI(npc_acherus_defender);
    RegisterCreatureAI(npc_ebon_blade_reception);
    RegisterSpellScript(spell_dk_capital_reaction);
}
