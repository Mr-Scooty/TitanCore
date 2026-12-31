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
#include "jade_forest.h"
#include "GameObject.h"
#include "Map.h"
#include "MotionMaster.h"
#include "SpellScript.h"

using namespace JadeForest;

namespace
{
    enum BoomBait
    {
        QUEST_BOOM_BAIT     = 29939,
        NPC_RIVETT          = 56406,
        NPC_DYNAMITE_TARGET = 56421,
        GO_SLICKY           = 209877,
        SPELL_SUMMON_FISH   = 106057
    };

    struct Diner
    {
        uint32 Entry;
        Position Start;
        Position Seat;
    };

    Diner const Whompers[] =
    {
        { 56296, { 1276.0f, -462.0f, 345.1f }, { 1281.0f, -453.0f, 344.3f, 6.17f } },
        { 56588, { 1294.0f, -462.0f, 344.1f }, { 1285.0f, -456.0f, 344.4f, 1.95f } },
        { 56590, { 1279.0f, -457.0f, 344.5f }, { 1282.0f, -455.5f, 344.4f, 0.88f } }
    };
}

// Throw Goblin Fisher requires the Hozu Wharf spell focus. Its missile
// triggers Cosmetic - Splash when it reaches the fishing target.
class spell_jade_boom_bait : public SpellScript
{
    PrepareSpellScript(spell_jade_boom_bait);

    void Splash(SpellEffIndex)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* target = GetHitCreature();
        if (!Needs(player, QUEST_BOOM_BAIT) || !target || target->GetEntry() != NPC_DYNAMITE_TARGET)
            return;

        Perform(player, target, 1800, [](Player* owner, Creature* marker)
        {
            if (!Needs(owner, QUEST_BOOM_BAIT) || !marker->IsWithinDistInMap(owner, 35.0f))
                return;

            // Repeated throws replenish the school without covering the
            // river in objects while the first catch is still floating.
            std::list<GameObject*> fish;
            marker->GetGameObjectListWithEntryInGrid(fish, GO_SLICKY, 12.0f);
            fish.remove_if([](GameObject* go) { return !go->isSpawned() || go->getLootState() != GO_READY; });
            for (std::size_t count = fish.size(); count < 6; ++count)
                owner->CastSpell(owner, SPELL_SUMMON_FISH, true);
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_boom_bait::Splash, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_jade_summon_slicky : public SpellScript
{
    PrepareSpellScript(spell_jade_summon_slicky);

    void Float(SpellDestination& destination)
    {
        Unit* caster = GetCaster();
        Position pos = destination._position;
        float surface = caster->GetMap()->GetWaterOrGroundLevel(caster->GetPhaseShift(), pos.GetPositionX(),
            pos.GetPositionY(), caster->GetPositionZ() + 2.0f);
        if (surface > INVALID_HEIGHT)
        {
            pos.m_positionZ = surface;
            destination.Relocate(pos);
        }
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_jade_summon_slicky::Float, EFFECT_0, TARGET_DEST_DEST_RANDOM);
    }
};

// Fish Event is Rivett's quest reward spell. The cook and his grill stay
// in camp, while the diners are personal to the player who supplied them.
class spell_jade_fish_event : public SpellScript
{
    PrepareSpellScript(spell_jade_fish_event);

    void Serve(SpellEffIndex)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* rivett = GetHitCreature();
        if (!player || !rivett || rivett->GetEntry() != NPC_RIVETT)
            return;

        rivett->AI()->Talk(0, player);
        for (Diner const& diner : Whompers)
            if (TempSummon* guest = Actor(player, diner.Entry, diner.Start, 26500))
            {
                guest->SetWalk(false);
                guest->GetMotionMaster()->MovePoint(1, diner.Seat, false);
                Perform(player, guest, 3200, [angle = diner.Seat.GetOrientation()](Player*, Creature* hozen)
                {
                    hozen->SetFacingTo(angle);
                    hozen->SetStandState(UNIT_STAND_STATE_SIT);
                    hozen->HandleEmoteCommand(EMOTE_ONESHOT_EAT);
                });
            }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_fish_event::Serve, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

void AddSC_jade_forest_murky_bank()
{
    RegisterSpellScript(spell_jade_boom_bait);
    RegisterSpellScript(spell_jade_summon_slicky);
    RegisterSpellScript(spell_jade_fish_event);
}
