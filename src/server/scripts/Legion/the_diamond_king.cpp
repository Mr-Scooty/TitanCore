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
#include "ChatTextBuilder.h"
#include "Creature.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "TemporarySummon.h"

using namespace LegionIntro;

namespace
{
    enum Expedition : uint32
    {
        NPC_BRANN_ARRIVES        = 113847,
        NPC_BRANN                = 113655,
        NPC_KHADGAR              = 113637,
        NPC_MODERA               = 101452,
        NPC_VARGOTH              = 101453,
        CREDIT_TOLD_BRANN        = 113677,
        SPELL_SUMMON_BRANN       = 226782,
        SPELL_SPOKE_TO_BRANN     = 226254,
        SPELL_TELEPORT_VISUAL    = 226678,
        SPELL_ULDUAR             = 210240,
        SPELL_KARAZHAN           = 223838,
        MENU_BRANN               = 20420,
        TEXT_BRANN               = 30537,

        SAY_MAGNI_IS_BACK        = 122858,
        SAY_UNEXPECTED           = 123014,
        SAY_THE_WORD             = 122654,
        SAY_MIMIRON              = 122575,
        SAY_SECRETS              = 122660,
        SAY_LOOK_FORWARD         = 122574,
        SAY_GOOD_LUCK            = 122659,
        SAY_HEAD_INSIDE          = 122691
    };

    Position const BrannEntrance[] =
    {
        { -11118.20f, -1886.00f, 760.357f },
        { -11118.00f, -1885.00f, 760.636f },
        { -11117.75f, -1883.00f, 761.213f },
        { -11117.30f, -1880.00f, 761.701f },
        { -11117.10f, -1878.00f, 761.750f },
        { -11117.00f, -1876.00f, 761.338f },
        { -11116.50f, -1874.00f, 761.212f },
        { -11116.00f, -1872.00f, 761.036f },
        { -11116.00f, -1868.00f, 760.946f }
    };

    bool ReadyToGo(Player const* player)
    {
        return player->GetQuestStatus(QUEST_THE_DIAMOND_KING) == QUEST_STATUS_INCOMPLETE &&
            !player->GetReqKillOrCastCurrentCount(QUEST_THE_DIAMOND_KING, CREDIT_TOLD_BRANN);
    }

    // These lines also involve the public Council. Address the traveller
    // without starting the conversation for everyone else in the Citadel.
    void SpeakTo(Player* player, Creature* actor, uint32 text)
    {
        if (!actor || !player->IsWithinDistInMap(actor, 65.0f))
            return;

        Trinity::BroadcastTextBuilder builder(actor, CHAT_MSG_MONSTER_SAY, text, actor->getGender(), player);
        Trinity::LocalizedPacketDo<Trinity::BroadcastTextBuilder> send(builder);
        send(player);
    }
}

struct npc_brann_at_the_citadel : public ScriptedAI
{
    explicit npc_brann_at_the_citadel(Creature* creature) : ScriptedAI(creature) { }

    enum Events
    {
        EVENT_NEWS = 1,
        EVENT_REPLY,
        EVENT_OFFER,
        EVENT_PAD,
        EVENT_SECRETS,
        EVENT_STEP_ON,
        EVENT_DEPART,
        EVENT_KHADGAR,
        EVENT_FAREWELL,
        EVENT_FOLLOW
    };

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player)
            return;

        me->SetUInt32Value(UNIT_NPC_FLAGS, 0);
        me->SetReactState(REACT_PASSIVE);
        if (me->GetEntry() == NPC_BRANN_ARRIVES)
        {
            me->GetMotionMaster()->MoveSmoothPath(1, BrannEntrance, std::size(BrannEntrance));
            _events.ScheduleEvent(EVENT_NEWS, 900);
            _events.ScheduleEvent(EVENT_REPLY, 6900);
            _events.ScheduleEvent(EVENT_OFFER, 10000);
        }
        else
        {
            _events.ScheduleEvent(EVENT_PAD, 400);
            _events.ScheduleEvent(EVENT_SECRETS, 4800);
            _events.ScheduleEvent(EVENT_STEP_ON, 6700);
            _events.ScheduleEvent(EVENT_DEPART, 8200);
            _events.ScheduleEvent(EVENT_KHADGAR, 10100);
            _events.ScheduleEvent(EVENT_FAREWELL, 13900);
            _events.ScheduleEvent(EVENT_FOLLOW, 14900);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsSummon())
            return;

        Player* player = ObjectAccessor::GetPlayer(*me, me->ToTempSummon()->GetSummonerGUID());
        bool arrival = me->GetEntry() == NPC_BRANN_ARRIVES;
        if (!player || (arrival && !player->HasAura(SPELL_SUMMON_BRANN)) ||
            (!arrival && player->GetQuestStatus(QUEST_THE_DIAMOND_KING) != QUEST_STATUS_INCOMPLETE))
        {
            if (Creature* mage = ObjectAccessor::GetCreature(*me, _khadgar))
                mage->DespawnOrUnsummon();
            me->DespawnOrUnsummon();
            return;
        }

        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case EVENT_NEWS:
                PhasingHandler::OnConditionChange(player);
                SpeakTo(player, me, SAY_MAGNI_IS_BACK);
                break;
            case EVENT_REPLY:
                SpeakTo(player, player->FindNearestCreature(NPC_KHADGAR, 50.0f), SAY_UNEXPECTED);
                break;
            case EVENT_OFFER:
                player->RemoveAurasDueToSpell(SPELL_SUMMON_BRANN);
                PhasingHandler::OnConditionChange(player);
                me->DespawnOrUnsummon();
                break;
            case EVENT_PAD:
                if (Creature* mage = player->SummonCreature(NPC_KHADGAR, -11115.0f, -1860.0f, 760.947f, 4.546f,
                    TEMPSUMMON_TIMED_DESPAWN, 16300, true))
                {
                    mage->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
                    _khadgar = mage->GetGUID();
                }
                SpeakTo(player, me, SAY_MIMIRON);
                break;
            case EVENT_SECRETS:
                SpeakTo(player, player->FindNearestCreature(NPC_VARGOTH, 50.0f), SAY_SECRETS);
                break;
            case EVENT_STEP_ON:
                me->GetMotionMaster()->MovePoint(1, -11116.0f, -1865.0f, 760.947f, false);
                break;
            case EVENT_DEPART:
                DoCastSelf(SPELL_TELEPORT_VISUAL);
                break;
            case EVENT_KHADGAR:
                me->SetVisible(false);
                if (Creature* mage = ObjectAccessor::GetCreature(*me, _khadgar))
                {
                    mage->SetWalk(true);
                    mage->GetMotionMaster()->MovePoint(1, -11116.0f, -1865.0f, 760.947f, false);
                    SpeakTo(player, mage, SAY_LOOK_FORWARD);
                }
                break;
            case EVENT_FAREWELL:
                SpeakTo(player, player->FindNearestCreature(NPC_MODERA, 50.0f), SAY_GOOD_LUCK);
                break;
            case EVENT_FOLLOW:
                if (Creature* mage = ObjectAccessor::GetCreature(*me, _khadgar))
                    mage->CastSpell(mage, SPELL_TELEPORT_VISUAL, false);
                break;
        }
    }

private:
    EventMap _events;
    ObjectGuid _khadgar;
};

class npc_diamond_king_brann : public CreatureScript
{
public:
    npc_diamond_king_brann() : CreatureScript("npc_diamond_king_brann") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_brann_at_the_citadel(creature);
    }

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_THE_DIAMOND_KING)
            SpeakTo(player, creature, SAY_THE_WORD);
        return false;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        player->PrepareQuestMenu(creature->GetGUID());
        if (ReadyToGo(player))
            AddGossipItemFor(player, MENU_BRANN, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, TEXT_BRANN, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action != GOSSIP_ACTION_INFO_DEF || !ReadyToGo(player) || player->IsInCombat())
            return true;

        player->CastSpell(player, SPELL_SPOKE_TO_BRANN, true);
        player->KilledMonsterCredit(CREDIT_TOLD_BRANN);
        PhasingHandler::OnConditionChange(player);
        player->SummonCreature(NPC_BRANN, creature->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 17500, 0, true);
        return true;
    }
};

struct go_ulduar_teleportation_pad : public GameObjectAI
{
    explicit go_ulduar_teleportation_pad(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool isUse) override
    {
        if (isUse && player->GetQuestStatus(QUEST_THE_DIAMOND_KING) == QUEST_STATUS_INCOMPLETE &&
            player->GetReqKillOrCastCurrentCount(QUEST_THE_DIAMOND_KING, CREDIT_TOLD_BRANN) &&
            !player->IsInCombat() && !player->IsBeingTeleported() && !player->IsInFlight())
            player->CastSpell(player, SPELL_ULDUAR, true);
        return true;
    }
};

class npc_khadgar_at_karazhan : public CreatureScript
{
public:
    npc_khadgar_at_karazhan() : CreatureScript("npc_khadgar_at_karazhan") { }

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_HIDING_IN_THE_STACKS)
            SpeakTo(player, creature, SAY_HEAD_INSIDE);
        return false;
    }
};

// The original raid and the pre-launch scenario share the front door.
// Retain the normal raid destination, including corpse runs, outside the quest.
class at_karazhan_hiding_in_the_stacks : public AreaTriggerScript
{
public:
    at_karazhan_hiding_in_the_stacks() : AreaTriggerScript("at_karazhan_hiding_in_the_stacks") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*trigger*/, bool entered) override
    {
        if (!player->IsAlive() || player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) != QUEST_STATUS_INCOMPLETE)
            return false;

        if (entered && !player->IsBeingTeleported() && !player->IsInCombat())
            player->CastSpell(player, SPELL_KARAZHAN, true);
        return true;
    }
};

void AddSC_the_diamond_king()
{
    new npc_diamond_king_brann();
    RegisterGameObjectAI(go_ulduar_teleportation_pad);
    new npc_khadgar_at_karazhan();
    new at_karazhan_hiding_in_the_stacks();
}
