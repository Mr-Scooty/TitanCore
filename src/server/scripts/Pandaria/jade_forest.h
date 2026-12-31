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


#ifndef JADE_FOREST_H
#define JADE_FOREST_H

#include "ChatTextBuilder.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "TemporarySummon.h"
#include <functional>
#include "QuestDef.h"

namespace JadeForest
{
    inline bool Needs(Player const* player, uint32 quest)
    {
        return player && player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE;
    }

    inline TempSummon* FindCompanion(Player* player, uint32 entry)
    {
        std::list<Creature*> actors;
        player->GetCreatureListWithEntryInGrid(actors, entry, 120.0f);
        for (Creature* actor : actors)
            if (TempSummon* summon = actor->ToTempSummon())
                if (summon->GetSummonerGUID() == player->GetGUID() && actor->IsAlive())
                    return summon;

        return nullptr;
    }

    // Give a follower time to round the bend before moving it past a
    // blocked path. A long separation can leave it on an unloaded grid.
    inline bool IsStranded(Creature const* follower, Unit const* owner, uint32 diff, uint32& behind)
    {
        float distance = follower->GetExactDist(owner);
        if (distance <= 12.0f || owner->IsFalling() || owner->IsFlying() || owner->IsInFlight() ||
            (distance <= 40.0f && follower->IsInCombat()))
        {
            behind = 0;
            return false;
        }

        behind += diff;
        if (distance <= 40.0f && behind < 4500)
            return false;

        behind = 0;
        return true;
    }

    // Personal actors have a finite lifetime even if the owner teleports
    // out in the middle of the scene.
    inline TempSummon* Actor(Player* player, uint32 entry, Position const& position, uint32 lifetime, uint32 vehicle = 0)
    {
        TempSummon* actor = player->SummonCreature(entry, position, TEMPSUMMON_TIMED_DESPAWN, lifetime, vehicle, true);
        if (actor)
        {
            actor->SetReactState(REACT_PASSIVE);
            actor->SetUInt32Value(UNIT_NPC_FLAGS, 0);
            actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        }
        return actor;
    }

    // The player's own event queue is cleared on logout. Resolve actors by
    // GUID when the event runs, as quest rewards can change their phase.
    class StoryEvent : public BasicEvent
    {
    public:
        StoryEvent(Player* player, std::function<void(Player*)> action)
            : _player(player), _action(std::move(action)) { }

        bool Execute(uint64 /*time*/, uint32 /*diff*/) override
        {
            if (_player->IsInWorld() && _player->GetMapId() == 870 && !_player->IsBeingTeleported())
                _action(_player);
            return true;
        }

    private:
        Player* _player;
        std::function<void(Player*)> _action;
    };

    inline void After(Player* player, uint32 delay, std::function<void(Player*)> action)
    {
        player->m_Events.AddEvent(new StoryEvent(player, std::move(action)), player->m_Events.CalculateTime(delay));
    }

    inline void Perform(Player* player, Creature* actor, uint32 delay, std::function<void(Player*, Creature*)> action)
    {
        if (actor)
            After(player, delay, [guid = actor->GetGUID(), action = std::move(action)](Player* owner)
            {
                if (Creature* speaker = ObjectAccessor::GetCreature(*owner, guid))
                    action(owner, speaker);
            });
    }

    // Keep story dialogue and its voice-over local to the participant.
    inline void Talk(Player* player, Creature* speaker, uint32 textId, ChatMsg type = CHAT_MSG_MONSTER_SAY)
    {
        // Environmental warnings have no speaker.
        if (!player || (!speaker && type != CHAT_MSG_RAID_BOSS_EMOTE))
            return;

        if (BroadcastTextEntry const* text = sBroadcastTextStore.LookupEntry(textId))
        {
            uint8 gender = speaker ? speaker->getGender() : uint8(GENDER_MALE);
            Trinity::BroadcastTextBuilder builder(speaker, type, textId, gender, player);
            Trinity::LocalizedPacketDo<Trinity::BroadcastTextBuilder> send(builder);
            send(player);

            uint32 sound = text->SoundEntriesID[gender == GENDER_FEMALE ? 1 : 0];
            if (sound)
            {
                Unit* source = speaker ? static_cast<Unit*>(speaker) : player;
                source->PlayDirectSound(sound, player);
            }
        }
    }

    inline void Line(Player* player, Creature* speaker, uint32 text, uint32 delay = 0)
    {
        if (speaker)
            After(player, delay, [guid = speaker->GetGUID(), text](Player* listener)
            {
                if (Creature* actor = ObjectAccessor::GetCreature(*listener, guid))
                    if (actor->IsWithinDistInMap(listener, 85.0f))
                        Talk(listener, actor, text);
            });
    }
}

#endif
