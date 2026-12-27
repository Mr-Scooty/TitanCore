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

#ifndef TRINITY_SPELL_TELEPORT_STORAGE_H
#define TRINITY_SPELL_TELEPORT_STORAGE_H

#include "MapManager.h"
#include "SpellAuraEffects.h"
#include "Unit.h"
#include <cmath>

// Zen Pilgrimage and Death Gate share a persistent client storage aura.
// The three current amounts store coordinates in hundredths of a yard.
// The first two base amounts retain the map and facing across logout.
namespace SpellTeleportStorage
{
    constexpr uint32 StorageAura = 126893;

    inline void Save(Unit* caster)
    {
        caster->RemoveAurasDueToSpell(StorageAura);
        int32 map = caster->GetMapId();
        int32 facing = int32(std::round(caster->GetOrientation() * 1000));
        caster->CastCustomSpell(caster, StorageAura, &map, &facing, nullptr, true);
        if (Aura* storage = caster->GetAura(StorageAura))
        {
            storage->GetEffect(EFFECT_0)->SetAmount(int32(std::round(caster->GetPositionX() * 100)));
            storage->GetEffect(EFFECT_1)->SetAmount(int32(std::round(caster->GetPositionY() * 100)));
            storage->GetEffect(EFFECT_2)->SetAmount(int32(std::round(caster->GetPositionZ() * 100)));
        }
    }

    inline bool Load(Unit* caster, WorldLocation& origin)
    {
        Aura const* storage = caster->GetAura(StorageAura, caster->GetGUID());
        if (!storage || !storage->HasEffect(EFFECT_0) || !storage->HasEffect(EFFECT_1) || !storage->HasEffect(EFFECT_2))
            return false;

        origin = WorldLocation(storage->GetEffect(EFFECT_0)->GetBaseAmount(),
            storage->GetEffect(EFFECT_0)->GetAmount() / 100.0f, storage->GetEffect(EFFECT_1)->GetAmount() / 100.0f,
            storage->GetEffect(EFFECT_2)->GetAmount() / 100.0f, storage->GetEffect(EFFECT_1)->GetBaseAmount() / 1000.0f);
        return MapManager::IsValidMapCoord(origin);
    }
}

#endif
