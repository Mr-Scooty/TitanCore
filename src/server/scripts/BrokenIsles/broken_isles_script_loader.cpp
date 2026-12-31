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
    void RegisterLegionModel(uint32 displayId, int32 fileDataId, char const* name)
    {
        GameObjectDisplayInfoEntry const* display = sGameObjectDisplayInfoStore.LookupEntry(displayId);
        if (display && display->FileDataID == fileDataId)
            RegisterGameObjectWmoFallback(sWorld->GetDataPath(), displayId, name,
                { display->GeoBoxMin.X, display->GeoBoxMin.Y, display->GeoBoxMin.Z },
                { display->GeoBoxMax.X, display->GeoBoxMax.Y, display->GeoBoxMax.Z });
    }
}

void AddSC_stormwind_harbor();
void AddSC_recruiter_lee();
void AddSC_broken_shore();
void AddSC_broken_shore_combat();
void AddSC_broken_shore_city();
void AddSC_broken_shore_krosus();
void AddSC_broken_shore_finale();
void AddSC_instance_broken_shore();
void AddSC_the_fallen_lion();
void AddSC_demons_among_us();
void AddSC_dalaran_karazhan();
void AddSC_author_author();
void AddSC_dalaran_siege();
void AddSC_archivist_elysiana();
void AddSC_calling_of_the_council();
void AddSC_the_diamond_king();
void AddSC_instance_secrets_of_ulduar();
void AddSC_instance_quest_for_the_pillars();
void AddSC_karazhan_library();

void AddBrokenIslesScripts()
{
    RegisterLegionModel(12843, 652526, "Transport_Alliance_Battleship.wmo");
    RegisterLegionModel(18022, 774028, "Transport_Alliance_Battleship_Sunken.wmo");
    RegisterLegionModel(28177, 1139872, "7An_Alliancegunship.wmo");
    // The returning gunship uses the Icecrown display. Older map sets
    // omit the separate Icecrown copy but have the same hull in Legion.
    RegisterLegionModel(9150, 354939, "File00056A7B.xxx");
    RegisterLegionModel(9150, 354939, "Nd_Alliancegunship_Icecrown.wmo");
    RegisterLegionModel(9150, 354939, "7An_Alliancegunship.wmo");
    RegisterLegionModel(30511, 1268731, "7Lg_Legion_Gatewaysmall01_Noblending.wmo");
    RegisterLegionModel(35175, 1120838, "Dalaran2.wmo");
    RegisterLegionModel(36419, 1444291, "File001609C3.xxx");

    AddSC_stormwind_harbor();
    AddSC_recruiter_lee();
    AddSC_broken_shore();
    AddSC_broken_shore_combat();
    AddSC_broken_shore_city();
    AddSC_broken_shore_krosus();
    AddSC_broken_shore_finale();
    AddSC_instance_broken_shore();
    AddSC_the_fallen_lion();
    AddSC_demons_among_us();
    AddSC_dalaran_karazhan();
    AddSC_author_author();
    AddSC_dalaran_siege();
    AddSC_archivist_elysiana();
    AddSC_calling_of_the_council();
    AddSC_the_diamond_king();
    AddSC_instance_secrets_of_ulduar();
    AddSC_instance_quest_for_the_pillars();
    AddSC_karazhan_library();
}
