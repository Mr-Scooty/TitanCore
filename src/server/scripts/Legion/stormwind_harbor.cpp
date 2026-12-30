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
#include "GossipDef.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"

using namespace LegionIntro;

namespace
{
    enum HarborCreatures : uint32
    {
        NPC_GUSSOF_FORGEFIRE           = 108481,
        NPC_VORAATIOS                  = 108583,
        NPC_LEN_SHU                    = 108586,
        NPC_ALASDAIR_WHITEPEAK         = 108051,
        NPC_RECRUITER_BURNS            = 36799,
        NPC_COMMANDER_SHARP            = 108896,
        NPC_KNIGHT_DAMERON             = 108916,
        NPC_KIRUUD                     = 108767,
        NPC_SEONA                      = 108765,
        CREDIT_WARMED_UP               = 108722
    };

    bool NeedsDuel(Player const* player)
    {
        if (player->GetQuestStatus(QUEST_TO_BE_PREPARED) != QUEST_STATUS_INCOMPLETE)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(QUEST_TO_BE_PREPARED);
        return quest && !player->GetQuestObjectiveData(quest, 3);
    }

    void OfferCallToArms(Player* player)
    {
        if (player->getLevel() < 98 || player->GetTeam() != ALLIANCE || player->getClass() == CLASS_DEMON_HUNTER ||
            player->GetQuestStatus(QUEST_THE_LEGION_RETURNS) != QUEST_STATUS_NONE ||
            player->GetQuestStatus(QUEST_BROKEN_SHORE_BOOST) != QUEST_STATUS_NONE ||
            player->GetQuestStatus(QUEST_IN_THE_BLINK_OF_AN_EYE) != QUEST_STATUS_NONE ||
            player->GetQuestStatus(QUEST_BLINK_PRE_LAUNCH) != QUEST_STATUS_NONE ||
            player->GetQuestRewardStatus(QUEST_SKIPPED_INTRODUCTION))
            return;

        Quest const* quest = sObjectMgr->GetQuestTemplate(QUEST_THE_LEGION_RETURNS);
        if (quest && player->CanTakeQuest(quest, false) && player->CanAddQuest(quest, false))
        {
            player->AddQuestAndCheckCompletion(quest, nullptr);
            player->PlayerTalkClass->SendQuestGiverQuestDetails(quest, player->GetGUID(), true, true);
        }
    }
}

// The quest is also available at the Hero's Call board if the log was full.
class player_legion_call_to_arms : public PlayerScript
{
public:
    player_legion_call_to_arms() : PlayerScript("player_legion_call_to_arms") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        OfferCallToArms(player);
    }

    void OnLevelChanged(Player* player, uint8 oldLevel) override
    {
        if (oldLevel < 98 && player->IsInWorld())
            OfferCallToArms(player);
    }
};

struct npc_legion_harbor_recruit : public ScriptedAI
{
    explicit npc_legion_harbor_recruit(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!player || _cooldown || !me->IsWithinDistInMap(player, 12.0f) ||
            player->GetQuestStatus(QUEST_TO_BE_PREPARED) == QUEST_STATUS_NONE ||
            player->GetQuestRewardStatus(QUEST_TO_BE_PREPARED))
            return;

        uint32 textId;
        switch (me->GetEntry())
        {
            case NPC_GUSSOF_FORGEFIRE:   textId = 114060; break;
            case NPC_VORAATIOS:          textId = 114258; break;
            case NPC_LEN_SHU:            textId = 114259; break;
            case NPC_ALASDAIR_WHITEPEAK: textId = 113320; break;
            case NPC_RECRUITER_BURNS:     textId = 114077; break;
            case NPC_COMMANDER_SHARP:     textId = 114471; break;
            case NPC_KNIGHT_DAMERON:      textId = 114472; break;
            default: return;
        }
        me->Say(textId, player);
        _cooldown = 60 * IN_MILLISECONDS;
    }

    void UpdateAI(uint32 diff) override
    {
        _cooldown = diff < _cooldown ? _cooldown - diff : 0;
    }

private:
    uint32 _cooldown = 0;
};

// Kiruud and Seona spar in the centre. The other twenty followers can be
// challenged individually. A bystander or another player's pet can't win it.
class npc_legion_harbor_duelist : public CreatureScript
{
public:
    npc_legion_harbor_duelist() : CreatureScript("npc_legion_harbor_duelist") { }

    struct npc_legion_harbor_duelistAI : public ScriptedAI
    {
        explicit npc_legion_harbor_duelistAI(Creature* creature) : ScriptedAI(creature)
        {
            me->SetReactState(REACT_PASSIVE);
        }

        void Begin(Player* player)
        {
            if (!_challenger.IsEmpty() || !me->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP))
                return;

            _challenger = player->GetGUID();
            _timeout = 60 * IN_MILLISECONDS;
            me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            me->SetFacingToObject(player);
            me->setFaction(14);
            AttackStart(player);
        }

        void End()
        {
            _challenger.Clear();
            me->RestoreFaction();
            me->CombatStop(true);
            me->DeleteThreatList();
            me->RemoveAllAuras();
            me->SetFullHealth();
            me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            me->GetMotionMaster()->MoveTargetedHome();
        }

        void DamageTaken(Unit* attacker, uint32& damage) override
        {
            Player* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            if (!player || player->GetGUID() != _challenger)
            {
                damage = 0;
                return;
            }

            if (me->HealthBelowPctDamaged(10, damage))
            {
                damage = 0;
                End();
                if (NeedsDuel(player))
                {
                    static constexpr uint32 responses[] = { 114450, 114451, 114452, 114453, 114455, 114456, 114457, 114458 };
                    me->Say(responses[urand(0, 7)], player);
                    player->KilledMonsterCredit(CREDIT_WARMED_UP);
                }
            }
        }

        void DamageDealt(Unit* victim, uint32& damage, DamageEffectType /*type*/) override
        {
            if (victim->GetGUID() == _challenger && victim->HealthBelowPctDamaged(10, damage))
            {
                damage = 0;
                End();
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (_challenger.IsEmpty())
            {
                if (me->GetEntry() == NPC_KIRUUD || me->GetEntry() == NPC_SEONA)
                {
                    if (_timeout <= diff)
                    {
                        me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);
                        _timeout = urand(1700, 2700);
                    }
                    else
                        _timeout -= diff;
                }
                return;
            }

            Player* player = ObjectAccessor::GetPlayer(*me, _challenger);
            if (_timeout <= diff || !player || !player->IsAlive() || !player->IsInPhase(me) ||
                !NeedsDuel(player) || me->GetHomePosition().GetExactDist(player) > 30.0f)
            {
                End();
                return;
            }

            _timeout -= diff;
            if (!me->GetVictim())
                AttackStart(player);

            DoMeleeAttackIfReady();
        }

    private:
        ObjectGuid _challenger;
        uint32 _timeout = 0;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_legion_harbor_duelistAI(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (NeedsDuel(player) && !player->IsInCombat())
            AddGossipItemFor(player, 19861, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);

        SendGossipMenuFor(player, 29496, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && NeedsDuel(player) && !player->IsInCombat())
            if (auto* ai = CAST_AI(npc_legion_harbor_duelistAI, creature->AI()))
                ai->Begin(player);

        return true;
    }
};

void AddSC_stormwind_harbor()
{
    new player_legion_call_to_arms();
    RegisterCreatureAI(npc_legion_harbor_recruit);
    new npc_legion_harbor_duelist();
}
