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

#include "broken_shore.h"
#include "legion_scenario.h"
#include "Creature.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"

using namespace BrokenShore;
using namespace LegionIntro;

namespace
{
    enum Finale : uint32
    {
        SPELL_DEMON_PORTAL = 200312,
        MOVIE_VARIAN       = 487,
        SPELL_GENN_GREETING = 197872,

        EVENT_CHALLENGE = 1,
        EVENT_ANSWER,
        EVENT_ATTACK,
        EVENT_COUNTERATTACK,
        EVENT_ENTOURAGE,
        EVENT_BRUTALLUS,
        EVENT_TICHONDRIUS,
        EVENT_WE_RETURN,
        EVENT_CONQUER,
        EVENT_BURN,
        EVENT_SEALED,
        EVENT_FALL,
        EVENT_EXTRACT
    };
}

struct npc_broken_shore_guldan : public ScriptedAI
{
    explicit npc_broken_shore_guldan(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_CONFRONT_GULDAN || _started)
            return;

        _started = true;
        me->SetFacingTo(2.33f);
        _events.ScheduleEvent(EVENT_CHALLENGE, 6000);
        _events.ScheduleEvent(EVENT_ANSWER, 12000);
        _events.ScheduleEvent(EVENT_ATTACK, 24000);
    }

    void SetGUID(ObjectGuid guid, int32 type) override
    {
        // Count deaths of actual members of the active wave. A despawn or
        // the death of an unrelated demon does not clear the encounter.
        if (type != DATA_DEMON_SLAIN || !_attackers.erase(guid) || !_attackers.empty())
            return;

        if (_wave == 1)
        {
            me->GetInstanceScript()->SetData(DATA_STORY_DIALOGUE, CONVERSATION_COMBINED_ARMIES);
            _events.ScheduleEvent(EVENT_COUNTERATTACK, 1);
        }
        else if (_wave == 2)
            _events.ScheduleEvent(EVENT_ENTOURAGE, 3000);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            InstanceScript* script = me->GetInstanceScript();
            Creature* varian = script->GetCreature(NPC_VARIAN);
            switch (eventId)
            {
                case EVENT_CHALLENGE:
                    if (varian)
                        varian->Yell(99283);
                    break;
                case EVENT_ANSWER:
                    me->Yell(99284);
                    break;
                case EVENT_ATTACK:
                    if (varian)
                        varian->Yell(99285);
                    SummonWave(1);
                    break;
                case EVENT_COUNTERATTACK:
                    SummonWave(2);
                    break;
                case EVENT_ENTOURAGE:
                    if (varian)
                        varian->Yell(99300);
                    SummonWave(3);
                    SummonWave(4);
                    SummonWave(5);
                    _events.ScheduleEvent(EVENT_BRUTALLUS, 3000);
                    _events.ScheduleEvent(EVENT_TICHONDRIUS, 6000);
                    _events.ScheduleEvent(EVENT_WE_RETURN, 8000);
                    _events.ScheduleEvent(EVENT_CONQUER, 14000);
                    _events.ScheduleEvent(EVENT_BURN, 20000);
                    _events.ScheduleEvent(EVENT_SEALED, 24000);
                    _events.ScheduleEvent(EVENT_FALL, 30000);
                    _events.ScheduleEvent(EVENT_EXTRACT, 33500);
                    break;
                case EVENT_BRUTALLUS:
                    SummonWave(6);
                    break;
                case EVENT_TICHONDRIUS:
                    SummonWave(7);
                    break;
                case EVENT_WE_RETURN:
                    if (Creature* jaraxxus = script->GetCreature(NPC_LORD_JARAXXUS))
                        jaraxxus->Yell(99303);
                    break;
                case EVENT_CONQUER:
                    if (Creature* brutallus = script->GetCreature(NPC_BRUTALLUS))
                        brutallus->Yell(99304);
                    break;
                case EVENT_BURN:
                    if (Creature* tichondrius = script->GetCreature(NPC_TICHONDRIUS))
                        tichondrius->Yell(99305);
                    break;
                case EVENT_SEALED:
                    me->Yell(121809);
                    break;
                case EVENT_FALL:
                    me->Yell(99301);
                    break;
                case EVENT_EXTRACT:
                    script->SetData(DATA_EXTRACT_SURVIVORS, 1);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void SummonWave(uint8 group)
    {
        std::list<TempSummon*> demons;
        me->GetMap()->SummonCreatureGroup(group, &demons);
        _wave = group;
        for (TempSummon* demon : demons)
        {
            demon->CastSpell(demon, SPELL_DEMON_PORTAL, true);
            if (group <= 2)
            {
                _attackers.insert(demon->GetGUID());
                if (Creature* varian = me->GetInstanceScript()->GetCreature(NPC_VARIAN))
                    demon->AI()->AttackStart(varian);
            }
            else
            {
                // These are the Legion's returning champions. Players are
                // meant to witness their arrival, not defeat them here.
                demon->SetReactState(REACT_PASSIVE);
                demon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NON_ATTACKABLE);
            }
        }
    }

    GuidUnorderedSet _attackers;
    EventMap _events;
    bool _started = false;
    uint8 _wave = 0;
};

class player_broken_shore_extraction : public PlayerScript
{
public:
    player_broken_shore_extraction() : PlayerScript("player_broken_shore_extraction") { }

    void OnMovieComplete(Player* player, uint32 movieId) override
    {
        if (movieId == MOVIE_VARIAN)
            Extract(player);
    }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        // The other participants may have finished while this character
        // was offline. An incomplete assault still needs a new boarding.
        if (player->GetMapId() == MAP_BROKEN_SHORE && OnMission(player))
            if (InstanceScenario* scenario = player->GetMap()->ToInstanceMap()->GetInstanceScenario())
                if (scenario->IsComplete())
                {
                    player->TeleportTo(0, -8336.25f, 1376.66f, 9.12f, 3.14f);
                    return;
                }

        // A disconnect during the movie loses the client completion packet.
        Extract(player);
    }

    void OnMapChanged(Player* player) override
    {
        if (player->GetMapId() == 0 && AssaultComplete(player) && player->IsWithinDist3d(-8400.18f, 1383.11f, 135.12f, 10.0f))
            player->CastSpell(player, SPELL_GENN_GREETING, true);
    }

    void OnQuestStatusChange(Player* player, uint32 questId) override
    {
        if ((questId == QUEST_THE_BATTLE_FOR_BROKEN_SHORE || questId == QUEST_BROKEN_SHORE_BOOST) &&
            player->IsInWorld() && player->GetMapId() == MAP_BROKEN_SHORE &&
            player->GetTeam() == ALLIANCE && player->GetQuestStatus(questId) == QUEST_STATUS_NONE &&
            !OnMission(player) && !AssaultComplete(player))
            player->TeleportTo(0, -8336.25f, 1376.66f, 9.12f, 3.14f);
    }

private:
    static void Extract(Player* player)
    {
        if (player->GetMapId() != MAP_BROKEN_SHORE || player->IsBeingTeleported() || !AssaultComplete(player))
            return;

        player->RemoveAurasDueToSpell(SPELL_BROKEN_SHORE_END);
        player->CastSpell(player, SPELL_RETURN_TO_SKYFIRE, true);
    }
};

void AddSC_broken_shore_finale()
{
    RegisterCreatureAI(npc_broken_shore_guldan);
    new player_broken_shore_extraction();
}
