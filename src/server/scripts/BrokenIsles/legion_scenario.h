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

#ifndef LEGION_SCENARIO_H
#define LEGION_SCENARIO_H

#include "legion_intro.h"
#include "Conversation.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "InstanceScenario.h"
#include "InstanceScript.h"
#include "Map.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellMgr.h"

namespace LegionIntro
{
    // Use the destination of the usual exit spell without casting it on a
    // player whose map and auras have not yet been loaded.
    inline bool ExitAtSpellTarget(WorldLocation& location, uint32 spellId, SpellEffIndex effect = EFFECT_0)
    {
        SpellTargetPosition const* target = sSpellMgr->GetSpellTargetPosition(spellId, effect);
        if (!target)
            return false;

        location.WorldRelocate(target->target_mapId, target->target_X, target->target_Y, target->target_Z, target->target_Orientation);
        return true;
    }

    enum StoryData : uint32
    {
        DATA_STORY_STEP = 1,
        DATA_STORY_DIALOGUE
    };

    // The scenario owns the criteria. A single kill or interaction must only
    // advance the shared tree once, irrespective of the number of witnesses.
    class StoryScenario : public InstanceScript
    {
    public:
        explicit StoryScenario(InstanceMap* map) : InstanceScript(map) { }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            // Both faction templates carry the PvP flag. Keep their faction
            // reactions, but allow unflagged players to fight and heal here.
            if ((creature->getFaction() == FACTION_LEGION_INVADERS || creature->getFaction() == FACTION_ALLIED_FORCES) &&
                !creature->IsControlledByPlayer())
                creature->SetPvP(false);
        }

        uint32 Step() const
        {
            InstanceScenario const* scenario = instance->GetInstanceScenario();
            return scenario && scenario->GetStep() ? scenario->GetStep()->ID : 0;
        }

        uint32 GetData(uint32 type) const override
        {
            return type == DATA_STORY_STEP ? Step() : 0;
        }

        void SetData(uint32 type, uint32 value) override
        {
            if (type == DATA_STORY_DIALOGUE)
                Dialogue(value);
        }

        void Credit(uint32 eventId, Player* player = nullptr)
        {
            if (!player)
                player = Participant();

            if (player && player->GetMap() == instance)
                if (InstanceScenario* scenario = instance->GetInstanceScenario())
                    scenario->UpdateCriteria(CRITERIA_TYPE_SEND_EVENT_SCENARIO, eventId, 0, 0, nullptr, player);
        }

        Player* Participant() const
        {
            for (auto const& ref : instance->GetPlayers())
                if (Player* player = ref.GetSource())
                    if (player->IsInWorld() && !player->IsGameMaster())
                        return player;

            return nullptr;
        }

        template<class Action>
        void ForParticipants(Action action) const
        {
            for (auto const& ref : instance->GetPlayers())
                if (Player* player = ref.GetSource())
                    if (player->IsInWorld() && !player->IsGameMaster())
                        action(player);
        }

        void Dialogue(uint32 conversationId) const
        {
            ForParticipants([conversationId](Player* player)
            {
                Conversation::CreateConversation(conversationId, player, player->GetPosition(), { player->GetGUID() });
            });
        }
    };
}

#endif
