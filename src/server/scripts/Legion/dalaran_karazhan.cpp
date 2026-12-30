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
#include "Creature.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "SceneMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "TemporarySummon.h"

using namespace LegionIntro;

namespace
{
    enum Dalaran : uint32
    {
        ZONE_DEADWIND_PASS         = 41,
        GO_DALARAN                 = 246854,
        PHASE_SIEGE                = 7714,
        NPC_EMISSARY_AULDBRIDGE    = 111109,
        ITEM_DALARAN_HEARTHSTONE   = 140192,

        SPELL_PORTAL_TO_DEADWIND   = 228327,
        SPELL_PORTAL_TO_ISLES      = 225203,
        SPELL_TELEPORT_DALARAN     = 225925,
        SPELL_TELEPORT_VIEWED      = 227857,
        SCENE_TELEPORT_DALARAN     = 1728,

        MENU_KHADGAR               = 20457,
        TEXT_BEGIN_TELEPORT        = 30756,
        TEXT_PREPARATIONS          = 30619,
        CONVERSATION_AULDBRIDGE    = 3784,
        SAY_GOOD_LUCK              = 123009
    };

    Position const CityCenter = { -11088.335f, -1993.403f, 741.034f, 5.602507f };

    bool IsMovingDalaran(Player const* player)
    {
        return player->GetQuestStatus(QUEST_IN_THE_BLINK_OF_AN_EYE) == QUEST_STATUS_INCOMPLETE ||
            player->GetQuestStatus(QUEST_BLINK_PRE_LAUNCH) == QUEST_STATUS_INCOMPLETE;
    }

    bool CanMoveDalaran(Player* player)
    {
        return player->GetMapId() == 0 && IsMovingDalaran(player) && player->IsAlive() &&
            !player->IsInCombat() && !player->IsBeingTeleported() &&
            !player->GetSceneMgr().GetActiveSceneCount(SCENE_TELEPORT_DALARAN);
    }

    void LoadCity(Map* map)
    {
        // Krasus' Landing and the origin of the WMO occupy different grids.
        map->LoadGrid(CityCenter.GetPositionX(), CityCenter.GetPositionY());
    }

    void RestoreSiege(Player* player)
    {
        // Effect 5 of the scene spell refreshes phases on cast only.
        // Restore the Council and the siege sky after an interrupted scene.
        if (player->GetMapId() == 0 && player->GetZoneId() == ZONE_DEADWIND_PASS)
        {
            PhasingHandler::OnConditionChange(player);
            player->UpdateAreaDependentAuras(player->GetAreaId());
        }
    }

    bool VisitingDeadwind(Player const* player)
    {
        return IsMovingDalaran(player) || (player->GetQuestStatus(QUEST_CALLING_OF_THE_COUNCIL) != QUEST_STATUS_NONE &&
            !player->GetQuestRewardStatus(QUEST_BLINK_PRE_LAUNCH) &&
            player->GetQuestStatus(QUEST_BLINK_PRE_LAUNCH) != QUEST_STATUS_COMPLETE);
    }

    Position const WayToCitadel[] =
    {
        { -834.046f, 4400.120f, 737.498f },
        { -818.933f, 4416.000f, 737.992f },
        { -817.600f, 4418.667f, 738.167f },
        { -815.200f, 4430.133f, 738.618f },
        { -815.467f, 4442.133f, 737.323f },
        { -832.000f, 4456.553f, 735.554f },
        { -858.885f, 4480.000f, 735.674f },
        { -873.867f, 4493.066f, 733.223f },
        { -873.600f, 4501.333f, 732.070f },
        { -868.258f, 4532.726f, 729.162f },
        { -862.710f, 4565.333f, 727.871f },
        { -857.674f, 4594.934f, 748.869f },
        { -855.200f, 4612.000f, 749.943f },
        { -864.100f, 4624.170f, 749.641f }
    };
}

struct go_dalaran_above_karazhan : public GameObjectAI
{
    explicit go_dalaran_above_karazhan(GameObject* object) : GameObjectAI(object)
    {
        // The streets extend well beyond the normal visibility radius.
        go->setActive(true);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        // The spawn's DB phase is installed after InitializeAI. The guards
        // and demons have their own phase but need the same floor.
        if (!go->GetPhaseShift().HasPhase(PHASE_SIEGE))
            PhasingHandler::AddPhase(go, PHASE_SIEGE, false);
    }
};

struct go_stormwind_portal_to_dalaran : public GameObjectAI
{
    explicit go_stormwind_portal_to_dalaran(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool isUse) override
    {
        if (!isUse || player->IsBeingTeleported() || player->IsInCombat())
            return true;

        // Spell 228330 contains both branches. Only the Deadwind Pass
        // branch grants the optional quest objective.
        if (VisitingDeadwind(player))
        {
            LoadCity(go->GetMap());
            player->CastSpell(player, SPELL_PORTAL_TO_DEADWIND, true);
        }
        else if (player->GetQuestStatus(QUEST_IN_THE_BLINK_OF_AN_EYE) == QUEST_STATUS_COMPLETE ||
            player->GetQuestRewardStatus(QUEST_IN_THE_BLINK_OF_AN_EYE) ||
            player->GetQuestRewardStatus(QUEST_BLINK_PRE_LAUNCH))
            player->CastSpell(player, SPELL_PORTAL_TO_ISLES, true);
        return true;
    }
};

class npc_dalaran_khadgar : public CreatureScript
{
public:
    npc_dalaran_khadgar() : CreatureScript("npc_dalaran_khadgar") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        player->PrepareQuestMenu(creature->GetGUID());
        if (CanMoveDalaran(player))
            AddGossipItemFor(player, MENU_KHADGAR, 1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, IsMovingDalaran(player) ? TEXT_BEGIN_TELEPORT : TEXT_PREPARATIONS, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && CanMoveDalaran(player))
        {
            player->Dismount();
            player->CastSpell(player, SPELL_TELEPORT_DALARAN, true);
        }
        return true;
    }
};

class scene_dalaran_teleport : public SceneScript
{
public:
    scene_dalaran_teleport() : SceneScript("scene_dalaran_teleport") { }

    void OnSceneTriggerEvent(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/, std::string const& trigger) override
    {
        if (trigger != "invisibledalaran" || !IsMovingDalaran(player) || player->GetMapId() != 0)
            return;

        // The scene replaces the city with its own actor as it blinks
        // away. Keep the server-side floor and everyone else's city.
        if (GameObject* city = player->FindNearestGameObject(GO_DALARAN, 100.0f))
            city->DestroyForPlayer(player);
    }

    void OnSceneComplete(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/) override
    {
        Arrive(player);
    }

    void OnSceneCancel(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/) override
    {
        Arrive(player);
    }

private:
    static void Arrive(Player* player)
    {
        if (IsMovingDalaran(player) && player->IsAlive() && !player->IsBeingTeleported() &&
            player->GetMapId() == 0 && player->IsWithinDist3d(-11112.04f, -2024.969f, 747.54f, 40.0f))
            player->CastSpell(player, SPELL_TELEPORT_VIEWED, true);
        else
            RestoreSiege(player);
    }
};

class npc_dalaran_auldbridge : public CreatureScript
{
public:
    npc_dalaran_auldbridge() : CreatureScript("npc_dalaran_auldbridge") { }

    struct npc_dalaran_auldbridgeAI : public ScriptedAI
    {
        explicit npc_dalaran_auldbridgeAI(Creature* creature) : ScriptedAI(creature) { }

        void IsSummonedBy(Unit* summoner) override
        {
            me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
            me->SetReactState(REACT_PASSIVE);
            me->SetFacingToObject(summoner);
            Conversation::CreateConversation(CONVERSATION_AULDBRIDGE, summoner, me->GetPosition(), { summoner->GetGUID() });
            _farewell = 18300;
        }

        void UpdateAI(uint32 diff) override
        {
            if (!_farewell)
                return;

            if (_farewell > diff)
            {
                _farewell -= diff;
                return;
            }

            _farewell = 0;
            if (Unit* owner = me->ToTempSummon()->GetSummoner())
                me->Say(SAY_GOOD_LUCK, owner);
            me->GetMotionMaster()->MoveSmoothPath(1, WayToCitadel, std::size(WayToCitadel), true);
        }

    private:
        uint32 _farewell = 0;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_dalaran_auldbridgeAI(creature);
    }

    bool OnQuestReward(Player* player, Creature* creature, Quest const* quest, uint32 /*opt*/) override
    {
        if (quest->GetQuestId() != QUEST_IN_THE_BLINK_OF_AN_EYE && quest->GetQuestId() != QUEST_BLINK_PRE_LAUNCH)
            return false;

        // Do not require a returning visitor to destroy their unique
        // hearthstone in order to hand in the archived version.
        if (quest->GetQuestId() == QUEST_BLINK_PRE_LAUNCH && !player->HasItemCount(ITEM_DALARAN_HEARTHSTONE, 1, true))
            if (!player->AddItem(ITEM_DALARAN_HEARTHSTONE, 1))
                player->SendItemRetrievalMail(ITEM_DALARAN_HEARTHSTONE, 1);

        player->SummonCreature(NPC_EMISSARY_AULDBRIDGE, creature->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 128000, 0, true);
        return false;
    }
};

class player_dalaran_karazhan : public PlayerScript
{
public:
    player_dalaran_karazhan() : PlayerScript("player_dalaran_karazhan") { }

    void OnUpdateZone(Player* player, uint32 newZone, uint32 /*newArea*/) override
    {
        if (newZone == ZONE_DEADWIND_PASS && player->GetMapId() == 0 && player->getLevel() >= 98)
            LoadCity(player->GetMap());
    }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (player->HasAura(SPELL_TELEPORT_DALARAN))
        {
            player->RemoveAurasDueToSpell(SPELL_TELEPORT_DALARAN);
            RestoreSiege(player);
        }
        if (player->GetQuestRewardStatus(QUEST_ILLIDARI_ALLIES) &&
            player->GetQuestStatus(QUEST_IN_THE_BLINK_OF_AN_EYE) == QUEST_STATUS_NONE &&
            player->GetQuestStatus(QUEST_BLINK_PRE_LAUNCH) == QUEST_STATUS_NONE)
        {
            // Recover an auto-accepted quest after abandonment or a full log.
            Quest const* quest = sObjectMgr->GetQuestTemplate(QUEST_IN_THE_BLINK_OF_AN_EYE);
            if (quest && player->CanTakeQuest(quest, false) && player->CanAddQuest(quest, false))
            {
                player->AddQuestAndCheckCompletion(quest, nullptr);
                player->PlayerTalkClass->SendQuestGiverQuestDetails(quest, player->GetGUID(), true, true);
            }
        }
    }

    void OnQuestStatusChange(Player* player, uint32 id) override
    {
        if ((id == QUEST_IN_THE_BLINK_OF_AN_EYE || id == QUEST_BLINK_PRE_LAUNCH) &&
            player->GetQuestStatus(id) == QUEST_STATUS_NONE)
            player->RemoveAurasDueToSpell(SPELL_TELEPORT_DALARAN);
    }
};

void AddSC_dalaran_karazhan()
{
    RegisterGameObjectAI(go_dalaran_above_karazhan);
    RegisterGameObjectAI(go_stormwind_portal_to_dalaran);
    new npc_dalaran_khadgar();
    new scene_dalaran_teleport();
    new npc_dalaran_auldbridge();
    new player_dalaran_karazhan();
}
