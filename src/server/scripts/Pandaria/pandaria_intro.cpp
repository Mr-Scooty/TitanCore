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
#include "ConditionMgr.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "GossipDef.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "SceneMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"
#include "WorldSession.h"

namespace
{
    enum Quests
    {
        QUEST_ASSIGNMENTS_ALLIANCE  = 49864,
        QUEST_CATACLYSM_ALLIANCE    = 49865,
        QUEST_ASSIGNMENTS_HORDE     = 49846,
        QUEST_CATACLYSM_HORDE       = 49851,
        QUEST_KINGS_COMMAND         = 29547,
        QUEST_HEROS_CALL_JADE       = 49556,
        QUEST_TO_PANDARIA_ALLIANCE  = 49866,
        QUEST_THE_MISSION           = 29548,
        QUEST_ALLIANCE_LANDING      = 31733,
        QUEST_ART_OF_WAR            = 29611,
        QUEST_ART_OF_WAR_CITY       = 29612,
        QUEST_WARCHIEFS_COMMAND     = 49538,
        QUEST_TO_PANDARIA_HORDE     = 49852,
        QUEST_INTO_THE_MISTS        = 29690,
        QUEST_HORDE_LANDING         = 31766
    };

    enum Intro
    {
        MAP_PANDARIA                = 870,
        JOURNAL_PANDARIA_HORDE      = 100,
        JOURNAL_PANDARIA_ALLIANCE   = 224,
        CONDITION_JOURNAL_HORDE     = 33727,
        CONDITION_JOURNAL_ALLIANCE  = 34411,
        CHOICE_ASSIGNMENTS_HORDE    = 354,
        CHOICE_ASSIGNMENTS_ALLIANCE = 356,
        SPELL_WARS_ON_TWO_FRONTS    = 259081,
        CREDIT_SELECT_ASSIGNMENT    = 131032,
        ZONE_STORMWIND              = 1519,
        ZONE_ORGRIMMAR              = 1637,
        NPC_ROGERS                  = 66292,
        NPC_NAZGRIM                 = 55054,
        CREDIT_DISCOVER_PANDARIA    = 67040,
        SPELL_STORMWIND_COUNCIL     = 130805,
        SPELL_GROMMASH_COUNCIL      = 130409,
        SCENE_SKYFIRE               = 94,
        PACKAGE_SKYFIRE             = 248,
        SCENE_HELLSCREAMS_FIST      = 87,
        PACKAGE_HELLSCREAMS_FIST    = 228
    };

    bool HasAssignment(Player const* player)
    {
        uint32 id = player->GetTeam() == ALLIANCE ? QUEST_ASSIGNMENTS_ALLIANCE : QUEST_ASSIGNMENTS_HORDE;
        QuestStatus status = player->GetQuestStatus(id);
        return status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE;
    }

    void OfferSummons(Player* player, uint32 zone)
    {
        if (player->getLevel() < 80 || player->getLevel() >= 90 || HasAssignment(player))
            return;

        // Respect the player's other destination while reporting to the Earthen Ring.
        QuestStatus status = player->GetQuestStatus(player->GetTeam() == ALLIANCE ? QUEST_CATACLYSM_ALLIANCE : QUEST_CATACLYSM_HORDE);
        if (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE)
            return;

        uint32 questId;
        if (zone == ZONE_STORMWIND && player->GetTeam() == ALLIANCE)
            questId = QUEST_KINGS_COMMAND;
        else if (zone == ZONE_ORGRIMMAR && player->GetTeam() == HORDE)
            questId = QUEST_ART_OF_WAR_CITY;
        else
            return;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (quest && player->CanTakeQuest(quest, false) && player->CanAddQuest(quest, false))
        {
            player->AddQuestAndCheckCompletion(quest, nullptr);
            player->PlayerTalkClass->SendQuestGiverQuestDetails(quest, player->GetGUID(), true, true);
        }
    }

    void VisitCouncil(Player* player)
    {
        if (!player->IsAlive() || player->IsInCombat() || player->IsBeingTeleported())
            return;

        if (player->GetZoneId() == ZONE_STORMWIND)
        {
            for (uint32 quest : { QUEST_KINGS_COMMAND, QUEST_HEROS_CALL_JADE, QUEST_TO_PANDARIA_ALLIANCE })
                if (player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
                {
                    player->CastSpell(player, SPELL_STORMWIND_COUNCIL, true);
                    break;
                }
        }
        else if (player->GetZoneId() == ZONE_ORGRIMMAR)
            for (uint32 quest : { QUEST_ART_OF_WAR, QUEST_ART_OF_WAR_CITY, QUEST_WARCHIEFS_COMMAND, QUEST_TO_PANDARIA_HORDE })
                if (player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
                {
                    player->CastSpell(player, SPELL_GROMMASH_COUNCIL, true);
                    break;
                }
    }

    // Both scene packages use absolute positions on map 870. Start after the worldport acknowledgement.
    void PlayArrival(Player* player)
    {
        if (player->GetMapId() != MAP_PANDARIA || !player->IsAlive())
            return;

        if (player->GetQuestStatus(QUEST_THE_MISSION) == QUEST_STATUS_INCOMPLETE &&
            player->IsWithinDist3d(-667.89f, -1482.25f, 130.25f, 35.0f) &&
            !player->GetSceneMgr().GetActiveSceneCount(PACKAGE_SKYFIRE))
            player->GetSceneMgr().PlayScene(SCENE_SKYFIRE);
        else if (player->GetQuestStatus(QUEST_INTO_THE_MISTS) == QUEST_STATUS_INCOMPLETE &&
            player->IsWithinDist3d(3176.0f, -696.0f, 321.1f, 35.0f) &&
            !player->GetSceneMgr().GetActiveSceneCount(PACKAGE_HELLSCREAMS_FIST))
            player->GetSceneMgr().PlayScene(SCENE_HELLSCREAMS_FIST);
    }
}

class player_pandaria_intro : public PlayerScript
{
public:
    player_pandaria_intro() : PlayerScript("player_pandaria_intro") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        OfferSummons(player, player->GetZoneId());
        PlayArrival(player);
    }

    void OnUpdateZone(Player* player, uint32 newZone, uint32 /*newArea*/) override
    {
        if (player->IsInWorld())
            OfferSummons(player, newZone);
    }

    void OnLevelChanged(Player* player, uint8 oldLevel) override
    {
        if (oldLevel >= 80 || !player->IsInWorld())
            return;

        if (player->getLevel() == 80)
            player->CastSpell(player, SPELL_WARS_ON_TWO_FRONTS, true);
        else
            OfferSummons(player, player->GetZoneId());
    }

    void OnAdventureJournalOpenQuest(Player* player, uint32 journalId) override
    {
        // These are the Pandaria entries and player conditions in build 26972.
        bool alliance = player->GetTeam() == ALLIANCE;
        if (journalId != (alliance ? JOURNAL_PANDARIA_ALLIANCE : JOURNAL_PANDARIA_HORDE) || HasAssignment(player))
            return;

        PlayerConditionEntry const* condition = sPlayerConditionStore.LookupEntry(alliance ? CONDITION_JOURNAL_ALLIANCE : CONDITION_JOURNAL_HORDE);
        if (!condition || !ConditionMgr::IsPlayerMeetingCondition(player, condition))
            return;

        if (Quest const* quest = sObjectMgr->GetQuestTemplate(alliance ? QUEST_KINGS_COMMAND : QUEST_ART_OF_WAR))
            if (player->CanTakeQuest(quest, true) && player->CanAddQuest(quest, true))
                player->GetSession()->SendSelfQuestOffer(quest);
    }

    void OnPlayerChoiceResponse(Player* player, uint32 choiceId, uint32 responseId) override
    {
        bool alliance = player->GetTeam() == ALLIANCE;
        if (choiceId != (alliance ? CHOICE_ASSIGNMENTS_ALLIANCE : CHOICE_ASSIGNMENTS_HORDE))
            return;

        if (responseId != (alliance ? QUEST_TO_PANDARIA_ALLIANCE : QUEST_TO_PANDARIA_HORDE) &&
            responseId != (alliance ? QUEST_CATACLYSM_ALLIANCE : QUEST_CATACLYSM_HORDE))
            return;

        Quest const* quest = sObjectMgr->GetQuestTemplate(alliance ? QUEST_ASSIGNMENTS_ALLIANCE : QUEST_ASSIGNMENTS_HORDE);
        Quest const* next = sObjectMgr->GetQuestTemplate(responseId);
        if (!quest || !next || !HasAssignment(player) || !player->HasItemCount(quest->GetSrcItemId(), 1) || !player->CanTakeQuest(next, true))
            return;

        if (player->GetQuestStatus(quest->GetQuestId()) == QUEST_STATUS_INCOMPLETE)
            player->KilledMonsterCredit(CREDIT_SELECT_ASSIGNMENT);

        if (player->CanRewardQuest(quest, 0, true))
            player->RewardQuest(quest, 0, player, false);
    }

    void OnMapChanged(Player* player) override
    {
        PlayArrival(player);
    }
};

// Each Special Duty Assignment reward has two quest-start effects. The
// response IDs in playerchoice_response are the selected destination quests.
class spell_pandaria_assignment : public SpellScript
{
    PrepareSpellScript(spell_pandaria_assignment);

    void Choose(SpellEffIndex effect)
    {
        Player* player = GetHitPlayer();
        if (!player || player->PlayerTalkClass->GetInteractionData().PlayerChoiceResponseId != uint32(GetEffectInfo()->MiscValue))
            PreventHitDefaultEffect(effect);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_pandaria_assignment::Choose, EFFECT_ALL, SPELL_EFFECT_QUEST_START);
    }
};

class at_pandaria_war_council : public AreaTriggerScript
{
public:
    at_pandaria_war_council() : AreaTriggerScript("at_pandaria_war_council") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*trigger*/, bool entered) override
    {
        if (entered)
            VisitCouncil(player);
        return false;
    }
};

// Flying directly to the quest ender can bypass the doorway trigger.
struct npc_pandaria_war_council : public ScriptedAI
{
    explicit npc_pandaria_war_council(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        if (Player* player = who->ToPlayer())
            if (me->IsWithinDistInMap(player, 12.0f))
                VisitCouncil(player);
    }
};

class npc_pandaria_departure : public CreatureScript
{
public:
    npc_pandaria_departure() : CreatureScript("npc_pandaria_departure") { }

    static bool CanDepart(Player* player, Creature* creature)
    {
        if (!player->IsAlive() || player->IsInCombat() || player->IsBeingTeleported())
            return false;

        // Allow a return journey if the player used a hearthstone before disembarking.
        if (creature->GetEntry() == NPC_ROGERS && creature->GetMapId() == 0)
            return player->GetQuestStatus(QUEST_THE_MISSION) != QUEST_STATUS_NONE && !player->GetQuestRewardStatus(QUEST_ALLIANCE_LANDING);
        if (creature->GetEntry() == NPC_NAZGRIM && creature->GetMapId() == 1)
            return player->GetQuestStatus(QUEST_INTO_THE_MISTS) != QUEST_STATUS_NONE && !player->GetQuestRewardStatus(QUEST_HORDE_LANDING);
        return false;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!CanDepart(player, creature))
            return false;

        if (creature->GetEntry() == NPC_ROGERS)
        {
            AddGossipItemFor(player, 14971, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
            AddGossipItemFor(player, 14971, 1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
            SendGossipMenuFor(player, 21166, creature);
        }
        else
        {
            AddGossipItemFor(player, 14988, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
            SendGossipMenuFor(player, 21186, creature);
        }
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        if (!CanDepart(player, creature))
            return false;

        if (action == GOSSIP_ACTION_INFO_DEF + 1 && creature->GetEntry() == NPC_ROGERS)
        {
            ClearGossipMenuFor(player);
            AddGossipItemFor(player, 15111, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
            SendGossipMenuFor(player, 21620, creature);
            return true;
        }

        if (action != GOSSIP_ACTION_INFO_DEF)
            return false;

        CloseGossipMenuFor(player);
        player->Dismount();
        player->RemoveAurasByType(SPELL_AURA_MOUNTED);
        if (creature->GetEntry() == NPC_ROGERS)
            player->TeleportTo(MAP_PANDARIA, -667.89f, -1482.25f, 130.25f, 5.99f);
        else
            player->TeleportTo(MAP_PANDARIA, 3176.0f, -696.0f, 321.1f, 5.99f);
        return true;
    }
};

class scene_pandaria_arrival : public SceneScript
{
public:
    scene_pandaria_arrival() : SceneScript("scene_pandaria_arrival") { }

    void OnSceneComplete(Player* player, uint32 /*instanceId*/, SceneTemplate const* scene) override
    {
        if (player->GetMapId() != MAP_PANDARIA)
            return;

        if (scene->ScenePackageId == PACKAGE_SKYFIRE && player->GetQuestStatus(QUEST_THE_MISSION) == QUEST_STATUS_INCOMPLETE)
            player->KilledMonsterCredit(NPC_ROGERS);
        else if (scene->ScenePackageId == PACKAGE_HELLSCREAMS_FIST && player->GetQuestStatus(QUEST_INTO_THE_MISTS) == QUEST_STATUS_INCOMPLETE)
            player->KilledMonsterCredit(CREDIT_DISCOVER_PANDARIA);
    }

    void OnSceneCancel(Player* player, uint32 instanceId, SceneTemplate const* scene) override
    {
        OnSceneComplete(player, instanceId, scene);
    }
};

void AddSC_pandaria_intro()
{
    new player_pandaria_intro();
    RegisterSpellScript(spell_pandaria_assignment);
    new at_pandaria_war_council();
    RegisterCreatureAI(npc_pandaria_war_council);
    new npc_pandaria_departure();
    new scene_pandaria_arrival();
}
