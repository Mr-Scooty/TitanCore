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
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GossipDef.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "Player.h"
#include "QueryCallback.h"
#include "QueryCallbackProcessor.h"
#include "QuestDef.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "WorldSession.h"

using namespace LegionIntro;

namespace
{
    enum SkipIntroduction : uint32
    {
        MENU_RECRUITER_LEE        = 20486,
        TEXT_RECRUITER_LEE        = 30648,
        OPTION_SKIP_INTRODUCTION  = 123132,
        CONFIRM_SKIP_INTRODUCTION = 123133,
        SPELL_SKIP_INTRODUCTION   = 227951,
        SPELL_ARRIVE_IN_DALARAN   = 227952
    };

    bool AtRecruiter(Player const* player)
    {
        return player->GetTeam() == ALLIANCE && player->getLevel() >= 98 && player->getClass() != CLASS_DEMON_HUNTER &&
            (player->GetQuestStatus(QUEST_THE_LEGION_RETURNS) == QUEST_STATUS_COMPLETE ||
             player->GetQuestRewardStatus(QUEST_THE_LEGION_RETURNS)) &&
            player->GetQuestStatus(QUEST_TO_BE_PREPARED) == QUEST_STATUS_NONE &&
            player->GetQuestStatus(QUEST_THE_BATTLE_FOR_BROKEN_SHORE) == QUEST_STATUS_NONE &&
            player->GetQuestStatus(QUEST_BROKEN_SHORE_BOOST) == QUEST_STATUS_NONE &&
            player->GetQuestStatus(QUEST_BLINK_PRE_LAUNCH) == QUEST_STATUS_NONE &&
            player->GetQuestStatus(QUEST_IN_THE_BLINK_OF_AN_EYE) == QUEST_STATUS_NONE &&
            !player->GetQuestRewardStatus(QUEST_SKIPPED_INTRODUCTION);
    }
}

class npc_legion_recruiter_lee : public CreatureScript
{
public:
    npc_legion_recruiter_lee() : CreatureScript("npc_legion_recruiter_lee") { }

    struct RecruiterAI : public PassiveAI
    {
        explicit RecruiterAI(Creature* creature) : PassiveAI(creature) { }

        void OpenMenu(Player* player)
        {
            if (!AtRecruiter(player))
            {
                ShowMenu(player, false);
                return;
            }

            ObjectGuid guid = player->GetGUID();
            if (!_pending.insert(guid).second)
                return;

            // Check the four possible Illidari hand-ins on *other*
            // characters. Don't block a map update on the character DB.
            player->PlayerTalkClass->ClearMenus();
            player->PlayerTalkClass->GetInteractionData().Reset();
            player->PlayerTalkClass->GetInteractionData().SourceGuid = me->GetGUID();
            PreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_ACCOUNT_LEGION_INTRO);
            stmt->setUInt32(0, player->GetSession()->GetAccountId());
            stmt->setUInt64(1, guid.GetCounter());
            _queries.AddQuery(CharacterDatabase.AsyncQuery(stmt).WithPreparedCallback([this, guid](PreparedQueryResult result)
            {
                _pending.erase(guid);
                if (Player* visitor = ObjectAccessor::GetPlayer(*me, guid))
                    if (visitor->PlayerTalkClass->GetInteractionData().SourceGuid == me->GetGUID() &&
                        visitor->GetNPCIfCanInteractWith(me->GetGUID(), UNIT_NPC_FLAG_GOSSIP))
                        ShowMenu(visitor, result && AtRecruiter(visitor));
            }));
        }

        void ShowMenu(Player* player, bool allowSkip)
        {
            player->PlayerTalkClass->ClearMenus();
            player->PrepareQuestMenu(me->GetGUID());
            if (allowSkip)
            {
                BroadcastTextEntry const* option = sBroadcastTextStore.LookupEntry(OPTION_SKIP_INTRODUCTION);
                BroadcastTextEntry const* confirmation = sBroadcastTextStore.LookupEntry(CONFIRM_SKIP_INTRODUCTION);
                if (option && confirmation)
                {
                    LocaleConstant locale = player->GetSession()->GetSessionDbcLocale();
                    player->PlayerTalkClass->GetGossipMenu().SetMenuId(MENU_RECRUITER_LEE);
                    AddGossipItemFor(player, GOSSIP_ICON_CHAT, DB2Manager::GetBroadcastTextValue(option, locale),
                        GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF, DB2Manager::GetBroadcastTextValue(confirmation, locale), 0, false);
                }
            }

            if (player->PlayerTalkClass->GetGossipMenu().GetMenuItemCount() || player->PlayerTalkClass->GetQuestMenu().Empty())
                SendGossipMenuFor(player, TEXT_RECRUITER_LEE, me);
            else
                player->SendPreparedQuest(me);
        }

        void UpdateAI(uint32 /*diff*/) override { _queries.ProcessReadyQueries(); }

    private:
        QueryCallbackProcessor _queries;
        GuidUnorderedSet _pending;
    };

    CreatureAI* GetAI(Creature* creature) const override { return new RecruiterAI(creature); }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (RecruiterAI* recruiter = dynamic_cast<RecruiterAI*>(creature->AI()))
            recruiter->OpenMenu(player);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action != GOSSIP_ACTION_INFO_DEF || !AtRecruiter(player) || !player->IsAlive() ||
            player->IsInCombat() || player->IsBeingTeleported())
            return true;

        Quest const* arrival = sObjectMgr->GetQuestTemplate(QUEST_BLINK_PRE_LAUNCH);
        if (!arrival)
            return true;

        // The letter need not have been handed in. Release its slot so
        // the landing quest can be offered even with a full quest log.
        uint16 slot = player->FindQuestSlot(QUEST_THE_LEGION_RETURNS);
        if (slot < MAX_QUEST_LOG_SIZE)
        {
            if (!player->TakeQuestSourceItem(QUEST_THE_LEGION_RETURNS, true))
                return true;
            player->SetQuestSlot(slot, 0);
            player->RemoveActiveQuest(QUEST_THE_LEGION_RETURNS);
        }
        else if (!player->CanAddQuest(arrival, true))
            return true;

        player->Dismount();
        player->CastSpell(player, SPELL_SKIP_INTRODUCTION, true);
        return true;
    }
};

// 227952 launches the task before its second effect awards the arrival
// credit. Other uses of SPELL_EFFECT_LAUNCH_QUEST_TASK remain unchanged.
class spell_legion_skip_introduction : public SpellScript
{
    PrepareSpellScript(spell_legion_skip_introduction);

    void StartArrival(SpellEffIndex effect)
    {
        PreventHitDefaultEffect(effect);
        Player* player = GetHitPlayer();
        if (!player || !player->GetQuestRewardStatus(QUEST_SKIPPED_INTRODUCTION))
            return;

        if (Quest const* quest = sObjectMgr->GetQuestTemplate(QUEST_BLINK_PRE_LAUNCH))
            if (player->CanTakeQuest(quest, false) && player->CanAddQuest(quest, true))
            {
                player->AddQuestAndCheckCompletion(quest, nullptr);
                player->PlayerTalkClass->SendQuestGiverQuestDetails(quest, player->GetGUID(), true, true);
            }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_legion_skip_introduction::StartArrival, EFFECT_0, SPELL_EFFECT_LAUNCH_QUEST_TASK);
    }
};

class player_legion_skip_introduction : public PlayerScript
{
public:
    player_legion_skip_introduction() : PlayerScript("player_legion_skip_introduction") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        // A disconnect during the map transfer can interrupt the
        // periodic trigger before the client ever sees the quest.
        if (player->GetQuestRewardStatus(QUEST_SKIPPED_INTRODUCTION) &&
            !player->GetQuestRewardStatus(QUEST_BLINK_PRE_LAUNCH) &&
            player->GetQuestStatus(QUEST_IN_THE_BLINK_OF_AN_EYE) == QUEST_STATUS_NONE)
            player->CastSpell(player, SPELL_ARRIVE_IN_DALARAN, true);
    }
};

void AddSC_recruiter_lee()
{
    new npc_legion_recruiter_lee();
    RegisterSpellScript(spell_legion_skip_introduction);
    new player_legion_skip_introduction();
}
