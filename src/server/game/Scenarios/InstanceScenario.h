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

#ifndef InstanceScenario_h__
#define InstanceScenario_h__

#include "Scenario.h"

class Map;
struct WorldSafeLocsEntry;

class TC_GAME_API InstanceScenario : public Scenario
{
    public:
        InstanceScenario(Map const* map, ScenarioData const* scenarioData);

        void SaveToDB();
        void LoadInstanceData(uint32 instanceId);

        // The opening scene can admit more parties. Closing that window
        // must not invalidate the parties already inside.
        void OpenMatchmaking(Player const* firstPlayer, uint32 capacity, uint32 duration);
        bool CanJoin(Player const* player) const;
        uint32 GetSharedCapacity() const { return _sharedCapacity; }
        void Update(uint32 diff) override;

        // Scenarios with a moving front line can opt into a stage-specific
        // WorldSafeLocs entry on release. Other maps keep normal graveyards.
        void SetCheckpoint(uint32 safeLocId) { _checkpoint = safeLocId; }
        WorldSafeLocsEntry const* GetCheckpoint() const;

    protected:
        std::string GetOwnerInfo() const override;
        void SendPacket(WorldPacket const* data) const override;

        Map const* _map;

    private:
        uint32 _sharedCapacity = 0;
        uint32 _team = 0;
        uint32 _joinTimer = 0;
        uint32 _checkpoint = 0;
};

#endif // InstanceScenario_h__
