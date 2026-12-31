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
#include "Conversation.h"
#include "ConversationDataStore.h"
#include "Creature.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

using namespace LegionIntro;

namespace
{
    enum Council : uint32
    {
        NPC_KHADGAR_OUTSIDE          = 101425,
        NPC_KHADGAR_INSIDE           = 101426,
        NPC_LADY_JAINA               = 101449,
        CREDIT_MET_KHADGAR           = 113584,
        CREDIT_COUNCIL_VOTE          = 113586,

        SPELL_WALK_WITH_KHADGAR      = 199896,
        SPELL_SPOKE_TO_KHADGAR       = 225957,
        SPELL_CALLING_OF_THE_COUNCIL = 227740,
        SPELL_JAINA_LEAVES           = 226363,
        SPELL_TELEPORT_VISUAL        = 226678,

        MENU_OUTSIDE                 = 19165,
        TEXT_OUTSIDE                 = 28083,
        MENU_INSIDE                  = 19170,
        TEXT_INSIDE                  = 28098,
        CONVERSATION_STAIRS          = 1006,
        CONVERSATION_VOTE            = 1011,

        EVENT_WALK                   = 1,
        EVENT_ARRIVAL                = 2
    };

    // The Citadel is part of gameobject 246854 and has no navmesh. Follow
    // the terrace around the tower to the doorway between the two banners.
    Position const WalkToCouncil[] =
    {
        { -11087.0f, -1872.0f, 760.357f },
        { -11088.8f, -1877.2f, 760.357f },
        { -11092.8f, -1882.6f, 760.357f },
        { -11098.4f, -1886.8f, 760.357f },
        { -11104.0f, -1889.0f, 760.357f },
        { -11110.0f, -1889.8f, 760.357f },
        { -11114.7f, -1889.5f, 760.357f },
        { -11117.4f, -1888.4f, 760.357f },
        { -11118.2f, -1886.0f, 760.357f },
        { -11117.8f, -1883.0f, 761.213f },
        { -11117.3f, -1880.0f, 761.701f },
        { -11117.1f, -1878.0f, 761.750f },
        { -11116.6f, -1875.0f, 761.212f },
        { -11116.0f, -1872.0f, 761.036f },
        { -11116.0f, -1866.0f, 760.947f }
    };

    Position const Jaina = { -11115.0f, -1860.0f, 760.947f, 4.546f };

    bool CanTalk(Player const* player, uint32 entry)
    {
        if (player->GetQuestStatus(QUEST_CALLING_OF_THE_COUNCIL) != QUEST_STATUS_INCOMPLETE ||
            player->HasAura(SPELL_WALK_WITH_KHADGAR) || player->HasAura(SPELL_CALLING_OF_THE_COUNCIL))
            return false;

        bool met = player->GetReqKillOrCastCurrentCount(QUEST_CALLING_OF_THE_COUNCIL, CREDIT_MET_KHADGAR) != 0;
        return entry == (met ? NPC_KHADGAR_INSIDE : NPC_KHADGAR_OUTSIDE);
    }
}

class conversation_khadgar_stairs : public ConversationScript
{
public:
    conversation_khadgar_stairs() : ConversationScript("conversation_khadgar_stairs") { }

    void OnConversationCreate(Conversation* conversation, Unit* creator) override
    {
        // The 26972 chain links both readings of the two middle lines.
        // Keep the lead-in and closing line for either faction.
        Player* player = creator->ToPlayer();
        if (!player)
            return;

        bool alliance = player->GetTeam() == ALLIANCE;
        ConversationTemplate const* walk = sConversationDataStore->GetConversationTemplate(CONVERSATION_STAIRS);
        conversation->ClearDynamicValue(CONVERSATION_DYNAMIC_FIELD_LINES);
        for (ConversationLineTemplate const* line : walk->Lines)
        {
            if (alliance ? (line->Id == 2457 || line->Id == 8172) : (line->Id == 2456 || line->Id == 8171))
                continue;

            conversation->AddDynamicStructuredValue(CONVERSATION_DYNAMIC_FIELD_LINES, line);
        }
    }
};

class npc_council_khadgar : public CreatureScript
{
public:
    npc_council_khadgar() : CreatureScript("npc_council_khadgar") { }

    struct npc_council_khadgarAI : public ScriptedAI
    {
        explicit npc_council_khadgarAI(Creature* creature) : ScriptedAI(creature) { }

        void IsSummonedBy(Unit* summoner) override
        {
            Player* player = summoner->ToPlayer();
            if (!player)
                return;

            me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            me->SetReactState(REACT_PASSIVE);
            me->SetFacingToObject(player);
            if (Conversation* walk = Conversation::CreateConversation(CONVERSATION_STAIRS, player, me->GetPosition(), { player->GetGUID() }))
            {
                walk->AddActor(me->GetGUID(), 0);
                _walk = walk->GetGUID();
            }

            _events.ScheduleEvent(EVENT_WALK, 1400);
            _events.ScheduleEvent(EVENT_ARRIVAL, 25050);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!me->IsSummon())
                return;

            Player* player = ObjectAccessor::GetPlayer(*me, me->ToTempSummon()->GetSummonerGUID());
            if (!player || !player->HasAura(SPELL_WALK_WITH_KHADGAR) ||
                player->GetQuestStatus(QUEST_CALLING_OF_THE_COUNCIL) != QUEST_STATUS_INCOMPLETE)
            {
                if (Conversation* walk = ObjectAccessor::GetConversation(*me, _walk))
                    walk->Remove();
                me->DespawnOrUnsummon();
                return;
            }

            _events.Update(diff);
            switch (_events.ExecuteEvent())
            {
                case EVENT_WALK:
                    // Cover the 62 yards before the conversation ends.
                    me->SetWalk(true);
                    me->SetSpeedRate(MOVE_WALK, 1.1f);
                    me->GetMotionMaster()->MoveSmoothPath(EVENT_WALK, WalkToCouncil, std::size(WalkToCouncil), true);
                    break;
                case EVENT_ARRIVAL:
                    player->RemoveAurasDueToSpell(SPELL_WALK_WITH_KHADGAR);
                    PhasingHandler::OnConditionChange(player);
                    me->DespawnOrUnsummon();
                    break;
            }
        }

    private:
        ObjectGuid _walk;
        EventMap _events;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_council_khadgarAI(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        bool inside = creature->GetEntry() == NPC_KHADGAR_INSIDE;
        if (CanTalk(player, creature->GetEntry()))
            AddGossipItemFor(player, inside ? MENU_INSIDE : MENU_OUTSIDE, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, inside ? TEXT_INSIDE : TEXT_OUTSIDE, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action != GOSSIP_ACTION_INFO_DEF || !CanTalk(player, creature->GetEntry()) || player->IsInCombat())
            return true;

        if (creature->GetEntry() == NPC_KHADGAR_OUTSIDE)
        {
            player->CastSpell(player, SPELL_WALK_WITH_KHADGAR, true);
            player->CastSpell(player, SPELL_SPOKE_TO_KHADGAR, true);
            player->KilledMonsterCredit(CREDIT_MET_KHADGAR);
            PhasingHandler::OnConditionChange(player);
        }
        else
            player->CastSpell(player, SPELL_CALLING_OF_THE_COUNCIL, true);
        return true;
    }
};

// Only the participant sees this Jaina depart. Other visitors can be
// listening to a different part of the vote in the same chamber.
struct npc_council_jaina : public ScriptedAI
{
    explicit npc_council_jaina(Creature* creature) : ScriptedAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (!_leaving && me->IsSummon() && me->ToTempSummon()->GetTimer() <= 1850)
        {
            _leaving = true;
            DoCastSelf(SPELL_TELEPORT_VISUAL);
        }
    }

private:
    bool _leaving = false;
};

class spell_calling_of_the_council : public AuraScript
{
    PrepareAuraScript(spell_calling_of_the_council);

    void OnApply(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player || !player->IsInWorld())
            return;

        Conversation* vote = Conversation::CreateConversation(CONVERSATION_VOTE, player, Jaina, { player->GetGUID() });
        if (!vote)
        {
            Remove();
            return;
        }

        _vote = vote->GetGUID();
        SetMaxDuration(vote->GetDuration());
        SetDuration(vote->GetDuration());
        // Line 2492 is Khadgar's closing remark after Jaina teleports.
        ConversationTemplate const* council = sConversationDataStore->GetConversationTemplate(CONVERSATION_VOTE);
        for (ConversationLineTemplate const* line : council->Lines)
            if (line->Id == 2492)
            {
                if (TempSummon* jaina = player->SummonCreature(NPC_LADY_JAINA, Jaina, TEMPSUMMON_TIMED_DESPAWN, line->StartTime, 0, true))
                {
                    _jaina = jaina->GetGUID();
                    vote->AddActor(_jaina, 1);
                    PhasingHandler::OnConditionChange(player);
                }
                break;
            }
    }

    void OnRemove(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player || !player->IsInWorld())
            return;

        if (Creature* jaina = ObjectAccessor::GetCreature(*player, _jaina))
            jaina->DespawnOrUnsummon();

        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE && player->IsAlive() &&
            player->GetMapId() == 0 && player->IsWithinDist3d(&Jaina, 35.0f) &&
            player->GetQuestStatus(QUEST_CALLING_OF_THE_COUNCIL) == QUEST_STATUS_INCOMPLETE &&
            player->GetReqKillOrCastCurrentCount(QUEST_CALLING_OF_THE_COUNCIL, CREDIT_MET_KHADGAR))
        {
            player->CastSpell(player, SPELL_JAINA_LEAVES, true);
            player->KilledMonsterCredit(CREDIT_COUNCIL_VOTE);
        }
        else if (Conversation* vote = ObjectAccessor::GetConversation(*player, _vote))
            vote->Remove();

        PhasingHandler::OnConditionChange(player);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_calling_of_the_council::OnApply, EFFECT_0, SPELL_AURA_PLAY_SCENE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_calling_of_the_council::OnRemove, EFFECT_0, SPELL_AURA_PLAY_SCENE, AURA_EFFECT_HANDLE_REAL);
    }

    ObjectGuid _vote;
    ObjectGuid _jaina;
};

class player_calling_of_the_council : public PlayerScript
{
public:
    player_calling_of_the_council() : PlayerScript("player_calling_of_the_council") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        ResetCouncil(player);
    }

    void OnQuestStatusChange(Player* player, uint32 id) override
    {
        if (id == QUEST_CALLING_OF_THE_COUNCIL && player->GetQuestStatus(id) == QUEST_STATUS_NONE)
            ResetCouncil(player);
    }

private:
    static void ResetCouncil(Player* player)
    {
        if (player->HasAura(SPELL_WALK_WITH_KHADGAR) || player->HasAura(SPELL_CALLING_OF_THE_COUNCIL))
        {
            player->RemoveAurasDueToSpell(SPELL_WALK_WITH_KHADGAR);
            player->RemoveAurasDueToSpell(SPELL_CALLING_OF_THE_COUNCIL);
            PhasingHandler::OnConditionChange(player);
        }
    }
};

void AddSC_calling_of_the_council()
{
    new conversation_khadgar_stairs();
    new npc_council_khadgar();
    RegisterCreatureAI(npc_council_jaina);
    RegisterAuraScript(spell_calling_of_the_council);
    new player_calling_of_the_council();
}
