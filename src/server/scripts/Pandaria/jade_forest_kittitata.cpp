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
#include "MotionMaster.h"
#include "Spell.h"
#include "SpellScript.h"
#include "ScriptedCreature.h"

using namespace JadeForest;

namespace
{
    enum LakeKittitata
    {
        QUEST_SWALLOWED_WHOLE = 29879,
        NPC_EXPELLED_HOZEN    = 56186,
        SPELL_GORGE           = 115054,
        SPELL_CROCOLISK_PUKE  = 105414,
        ITEM_SPECKLED_TROUT   = 75202
    };
}

// Collect Trout targets the clicker. Keep the original target so a failed
// cast (including its three-second cooldown) never consumes another fish.
class spell_jade_collect_trout : public SpellScript
{
    PrepareSpellScript(spell_jade_collect_trout);

    SpellCastResult Check()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!Needs(player, QUEST_SWALLOWED_WHOLE))
            return SPELL_FAILED_DONT_REPORT;

        Creature* fish = ObjectAccessor::GetCreature(*player, GetSpell()->m_targets.GetOrigUnitTargetGUID());
        if (!fish || fish->GetEntry() != 56180 || !fish->IsAlive() || !fish->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) ||
            !player->IsWithinDistInMap(fish, 6.0f))
            return SPELL_FAILED_BAD_TARGETS;

        _caught = player->GetItemCount(ITEM_SPECKLED_TROUT);
        return _caught < 5 ? SPELL_CAST_OK : SPELL_FAILED_DONT_REPORT;
    }

    void Collect()
    {
        Player* player = GetHitPlayer();
        if (player && player->GetItemCount(ITEM_SPECKLED_TROUT) > _caught)
            if (Creature* fish = ObjectAccessor::GetCreature(*player, GetSpell()->m_targets.GetOrigUnitTargetGUID()))
            {
                fish->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                fish->DespawnOrUnsummon(100);
            }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_collect_trout::Check);
        AfterHit += SpellHitFn(spell_jade_collect_trout::Collect);
    }

    uint32 _caught = 0;
};

struct npc_jade_engorged_crocolisk : public ScriptedAI
{
    npc_jade_engorged_crocolisk(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override { _gorge = urand(2000, 5000); }

    void JustDied(Unit* killer) override
    {
        Player* player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        // Kill credit runs before JustDied, including on the fifth rescue.
        if (!Needs(player, QUEST_SWALLOWED_WHOLE) && (!player || player->GetQuestStatus(QUEST_SWALLOWED_WHOLE) != QUEST_STATUS_COMPLETE))
            return;

        // The normal creature kill accounts for the rescue. The survivor
        // is visual only and must not grant a second objective.
        if (TempSummon* hozen = me->SummonCreature(NPC_EXPELLED_HOZEN, *me, TEMPSUMMON_TIMED_DESPAWN, 12000))
        {
            hozen->SetReactState(REACT_PASSIVE);
            hozen->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            hozen->CastSpell(hozen, SPELL_CROCOLISK_PUKE, true);
            hozen->SetFacingToObject(player);
            hozen->AI()->Talk(0, player);
            hozen->GetMotionMaster()->MovePoint(1, 1914.52f, -383.62f, 394.35f);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;
        if (_gorge <= diff)
        {
            DoCastVictim(SPELL_GORGE);
            _gorge = urand(12000, 20000);
        }
        else
            _gorge -= diff;
        DoMeleeAttackIfReady();
    }

private:
    uint32 _gorge = 0;
};

void AddSC_jade_forest_kittitata()
{
    RegisterSpellScript(spell_jade_collect_trout);
    RegisterCreatureAI(npc_jade_engorged_crocolisk);
}
