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


#include "DB2Stores.h"
#include "GameObjectModel.h"
#include "World.h"

namespace
{
    void RegisterShipModel(uint32 displayId, int32 fileDataId, char const* name)
    {
        GameObjectDisplayInfoEntry const* display = sGameObjectDisplayInfoStore.LookupEntry(displayId);
        if (display && display->FileDataID == fileDataId)
            RegisterGameObjectWmoFallback(sWorld->GetDataPath(), displayId, name,
                { display->GeoBoxMin.X, display->GeoBoxMin.Y, display->GeoBoxMin.Z },
                { display->GeoBoxMax.X, display->GeoBoxMax.Y, display->GeoBoxMax.Z });
    }
}

void AddSC_stormwind_harbor();
void AddSC_broken_shore();
void AddSC_broken_shore_combat();
void AddSC_broken_shore_city();
void AddSC_instance_broken_shore();

void AddLegionScripts()
{
    RegisterShipModel(12843, 652526, "Transport_Alliance_Battleship.wmo");
    RegisterShipModel(18022, 774028, "Transport_Alliance_Battleship_Sunken.wmo");
    RegisterShipModel(28177, 1139872, "7An_Alliancegunship.wmo");

    AddSC_stormwind_harbor();
    AddSC_broken_shore();
    AddSC_broken_shore_combat();
    AddSC_broken_shore_city();
    AddSC_instance_broken_shore();
}
