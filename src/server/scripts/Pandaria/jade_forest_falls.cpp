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

#include "ScriptMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "SpellScript.h"

namespace
{
    enum SerenityFalls
    {
        QUEST_MISSED_ME         = 29821,
        QUEST_THORNY            = 31112,
        NPC_SHORE               = 62870,
        NPC_ISLAND              = 62891,
        SPELL_JUMP_TO_ISLAND    = 122846,
        SPELL_JUMP_TO_SHORE     = 122836,
        SPELL_BLASTERBOOT_TRAIL = 122848
    };
}

// Rivett's Rocket Jumpers. The same item is supplied on both legs. The
// nearby focus and its bunny determine the direction, even on a return trip.
class spell_jade_rocket_jumpers : public SpellScript
{
    PrepareSpellScript(spell_jade_rocket_jumpers);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({ SPELL_JUMP_TO_ISLAND, SPELL_JUMP_TO_SHORE, SPELL_BLASTERBOOT_TRAIL });
    }

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || (!player->IsActiveQuest(QUEST_MISSED_ME) && !player->IsActiveQuest(QUEST_THORNY)))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;

        if (player->GetVehicle() || player->IsInFlight() || player->IsFlying())
            return SPELL_FAILED_NOT_ON_TAXI;

        return SPELL_CAST_OK;
    }

    void Launch(SpellEffIndex /*effIndex*/)
    {
        Unit* end = GetHitUnit();
        if (!end || (end->GetEntry() != NPC_SHORE && end->GetEntry() != NPC_ISLAND))
            return;

        Unit* player = GetCaster();
        player->CastSpell(player, SPELL_BLASTERBOOT_TRAIL, true);
        player->CastSpell(player, end->GetEntry() == NPC_SHORE ? SPELL_JUMP_TO_ISLAND : SPELL_JUMP_TO_SHORE, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_rocket_jumpers::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_jade_rocket_jumpers::Launch, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

void AddSC_jade_forest_falls()
{
    RegisterSpellScript(spell_jade_rocket_jumpers);
}
