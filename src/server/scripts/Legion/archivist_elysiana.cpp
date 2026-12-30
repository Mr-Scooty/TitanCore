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

#include "legion_intro.h"
#include "Creature.h"
#include "Player.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "SpellInfo.h"
#include "SpellScript.h"

using namespace LegionIntro;

namespace
{
    enum Archive : uint32
    {
        MENU_ARCHIVIST_ELYSIANA     = 20489,
        TEXT_ARCHIVIST_ELYSIANA     = 30675,
        SPELL_WEEK_TWO             = 180599,
        SPELL_WEEK_THREE           = 180679
    };

    uint32 NextChapterQuest(Player const* player, uint32 spell)
    {
        if (player->GetTeam() != ALLIANCE || player->getLevel() < 98 ||
            (!player->GetQuestRewardStatus(QUEST_IN_THE_BLINK_OF_AN_EYE) &&
             !player->GetQuestRewardStatus(QUEST_BLINK_PRE_LAUNCH)))
            return 0;

        // The archive is a one-time catch-up. A player who abandons a
        // chapter halfway through can ask for the missing quest again.
        if (spell == SPELL_WEEK_TWO)
        {
            for (uint32 id : { QUEST_CALLING_OF_THE_COUNCIL, QUEST_THE_DIAMOND_KING, QUEST_HIDING_IN_THE_STACKS })
                if (!player->GetQuestRewardStatus(id))
                    return player->GetQuestStatus(id) == QUEST_STATUS_NONE ? id : 0;
        }
        else if (spell == SPELL_WEEK_THREE && player->GetQuestRewardStatus(QUEST_HIDING_IN_THE_STACKS))
        {
            for (uint32 id : { QUEST_CITY_UNDER_SIEGE, QUEST_ANOMALOUS_ANOMALIES, QUEST_AUTHOR_AUTHOR })
                if (!player->GetQuestRewardStatus(id))
                    return player->GetQuestStatus(id) == QUEST_STATUS_NONE ? id : 0;
        }
        return 0;
    }
}

class npc_archivist_elysiana : public CreatureScript
{
public:
    npc_archivist_elysiana() : CreatureScript("npc_archivist_elysiana") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (NextChapterQuest(player, SPELL_WEEK_TWO))
            AddGossipItemFor(player, MENU_ARCHIVIST_ELYSIANA, 1, GOSSIP_SENDER_MAIN, SPELL_WEEK_TWO);
        if (NextChapterQuest(player, SPELL_WEEK_THREE))
            AddGossipItemFor(player, MENU_ARCHIVIST_ELYSIANA, 2, GOSSIP_SENDER_MAIN, SPELL_WEEK_THREE);
        SendGossipMenuFor(player, TEXT_ARCHIVIST_ELYSIANA, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (NextChapterQuest(player, action))
            player->CastSpell(player, action, true);
        return true;
    }
};

// Each spell contains the entire week, including the opposite faction's
// introduction. Offer only the first unfinished quest of that chapter.
class spell_elysiana_revisit_chapter : public SpellScript
{
    PrepareSpellScript(spell_elysiana_revisit_chapter);

    void SelectQuest(SpellEffIndex effect)
    {
        Player* player = GetHitPlayer();
        if (!player || uint32(GetEffectInfo()->MiscValue) != NextChapterQuest(player, GetSpellInfo()->Id))
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_elysiana_revisit_chapter::SelectQuest, EFFECT_ALL, SPELL_EFFECT_QUEST_START);
    }
};

void AddSC_archivist_elysiana()
{
    new npc_archivist_elysiana();
    RegisterSpellScript(spell_elysiana_revisit_chapter);
}
