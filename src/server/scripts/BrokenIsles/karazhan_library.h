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

#ifndef KARAZHAN_LIBRARY_H
#define KARAZHAN_LIBRARY_H

#include "legion_scenario.h"
#include "EventMap.h"

namespace LegionIntro
{
    enum LibrarySteps : uint32
    {
        STEP_BOOKKEEPING        = 2083,
        STEP_SUBDUE_GUARDIANS   = 2065,
        STEP_DEFEND_KARAZHAN    = 2081,
        STEP_KNOWLEDGE_IS_KEY   = 2824,
        STEP_WORDS_OF_THE_WISE  = 2087
    };

    enum LibraryData : uint32
    {
        DATA_SUBDUE_GUARDIAN       = 20,
        DATA_REACTIVATE_GUARDIAN   = 21,
        NPC_LIBRARY_KHADGAR        = 101628,
        GO_NOTABLE_ANTIQUITIES     = 253980
    };

    GameObject* SummonArcaneBarrier(Creature* caster, Position const& position, float scale);

    class KarazhanLibrary
    {
    public:
        explicit KarazhanLibrary(StoryScenario& story) : _story(story) { }

        void Enter();
        void OnDeath(Unit* unit);
        bool FoundTome() const { return _found; }
        void SetGuidData(uint32 type, ObjectGuid guid);
        void Update(uint32 diff, Player* player);

    private:
        void RestoreTomes();
        void RestoreGuardians();
        void ApproachEntrance(Creature* creature);
        void PrepareGuardian(Creature* creature);
        void HandleEvent(uint32 eventId, Player* player, Creature* khadgar);
        void SearchShelves(Creature* khadgar);
        void RevealTome();
        void OpenPortal(Creature* khadgar);

        StoryScenario& _story;
        EventMap _events;
        ObjectGuid _entrance;
        ObjectGuid _orb;
        ObjectGuid _portal;
        std::array<ObjectGuid, 6> _tomes;
        std::array<bool, 6> _destroyed = { };
        std::array<ObjectGuid, 3> _guardians;
        uint8 _awakened = 0;
        uint8 _subdued = 0;
        bool _calibrated = false;
        std::array<bool, 3> _reactivated = { };
        bool _found = false;
    };
}

#endif
