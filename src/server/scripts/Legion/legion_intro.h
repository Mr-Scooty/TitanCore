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

#ifndef LEGION_INTRO_H
#define LEGION_INTRO_H

#include "Define.h"
#include "Position.h"

namespace LegionIntro
{
    inline WorldLocation const UlduarPad(0, -11116.0f, -1867.0f, 760.947f, 1.57f);
    constexpr uint32 SPELL_TO_KARAZHAN = 226766;
    constexpr uint32 CREDIT_MAGNIS_MESSAGE = 109962;

    enum Factions : uint32
    {
        FACTION_LEGION_INVADERS = 2780,
        FACTION_ALLIED_FORCES   = 2879
    };

    enum Quests : uint32
    {
        QUEST_THE_LEGION_RETURNS        = 40519,
        QUEST_TO_BE_PREPARED            = 42782,
        QUEST_THE_BATTLE_FOR_BROKEN_SHORE = 42740,
        QUEST_BROKEN_SHORE_BOOST        = 43806,
        QUEST_SKIPPED_INTRODUCTION      = 44659,
        QUEST_THE_FALLEN_LION           = 40517,
        QUEST_DEMONS_AMONG_US           = 40593,
        QUEST_ILLIDARI_ALLIES           = 44120,
        QUEST_A_WEAPON_OF_THE_ALLIANCE  = 44473,
        QUEST_CALLING_OF_THE_COUNCIL    = 40717,
        QUEST_THE_DIAMOND_KING          = 42970,
        QUEST_HIDING_IN_THE_STACKS      = 40755,
        QUEST_CITY_UNDER_SIEGE          = 44182,
        QUEST_ANOMALOUS_ANOMALIES       = 44421,
        QUEST_AUTHOR_AUTHOR             = 44500,
        QUEST_BLINK_PRE_LAUNCH          = 44184,
        QUEST_IN_THE_BLINK_OF_AN_EYE    = 44663
    };

    enum Maps : uint32
    {
        MAP_BROKEN_SHORE    = 1460,
        MAP_ULDUAR          = 1579,
        MAP_KARAZHAN        = 1529,
        MAP_BROKEN_ISLES    = 1220
    };
}

#endif
