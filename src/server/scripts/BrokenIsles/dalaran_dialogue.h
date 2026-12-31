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

#ifndef DALARAN_DIALOGUE_H
#define DALARAN_DIALOGUE_H

#include "ChatTextBuilder.h"
#include "Creature.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Player.h"

namespace LegionIntro
{
    uint32 constexpr SPELL_ALODI_RITUAL = 227871;

    CreatureAI* CreateKhadgarRitualAI(Creature* creature);
    void StartAlodiRitual(Player* player, Creature* khadgar);

    // The Council also serves other chapters. Address just the player
    // whose quest triggered the line, in the player's own locale.
    inline void SpeakTo(Player* player, Creature* actor, uint32 text)
    {
        if (!actor || !player->IsWithinDistInMap(actor, 65.0f))
            return;

        Trinity::BroadcastTextBuilder builder(actor, CHAT_MSG_MONSTER_SAY, text, actor->getGender(), player);
        Trinity::LocalizedPacketDo<Trinity::BroadcastTextBuilder> send(builder);
        send(player);
    }
}

#endif
