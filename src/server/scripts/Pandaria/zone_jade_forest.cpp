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

#include "ChatTextBuilder.h"
#include "ConditionMgr.h"
#include "Containers.h"
#include "Creature.h"
#include "CreatureAIImpl.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GameObjectModel.h"
#include "GossipDef.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "ReputationMgr.h"
#include "SceneMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <functional>

namespace JadeForest
{
    enum SharedQuests
    {
        QUEST_ALLIANCE_LANDING = 31733,
        QUEST_HORDE_LANDING    = 31766,
        QUEST_ENVOY            = 31736,
        QUEST_SWALLOWED_WHOLE  = 29879
    };

    enum SharedCreatures
    {
        NPC_SKYFIRE_ROGERS = 66292,
        NPC_SKYFIRE_RELL   = 54617,
        NPC_NODD           = 54615,
        NPC_GROOKIN_RIVETT = 56406,
        NPC_LUSSHAN        = 54960,
        NPC_BOMBER         = 54863,
        NPC_TIGER          = 55550,
        NPC_SOCKS          = 55611
    };

    constexpr uint32 SPELL_EXPLOSION = 130423;
    constexpr uint32 SPELL_PARACHUTE_PACK = 131129;
    constexpr uint32 SPELL_GUNSHIP_PARACHUTE = 131372;
    constexpr uint32 SPELL_REJECTION = 130925;
    constexpr uint32 SPELL_CLONE = 45204;

    constexpr uint32 MOUNT_DRAGON_TURTLE = 42250;

    bool Needs(Player const* player, uint32 quest)
    {
        return player && player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE;
    }

    TempSummon* FindCompanion(Player* player, uint32 entry)
    {
        std::list<Creature*> actors;
        player->GetCreatureListWithEntryInGrid(actors, entry, 120.0f);
        for (Creature* actor : actors)
            if (TempSummon* summon = actor->ToTempSummon())
                if (summon->GetSummonerGUID() == player->GetGUID() && actor->IsAlive())
                    return summon;

        return nullptr;
    }

    // Give a follower time to round the bend before moving it past a
    // blocked path. A long separation can leave it on an unloaded grid.
    bool IsStranded(Creature const* follower, Unit const* owner, uint32 diff, uint32& behind)
    {
        float distance = follower->GetExactDist(owner);
        if (distance <= 12.0f || owner->IsFalling() || owner->IsFlying() || owner->IsInFlight() ||
            (distance <= 40.0f && follower->IsInCombat()))
        {
            behind = 0;
            return false;
        }

        behind += diff;
        if (distance <= 40.0f && behind < 4500)
            return false;

        behind = 0;
        return true;
    }

    // Personal actors have a finite lifetime even if the owner teleports
    // out in the middle of the scene.
    TempSummon* Actor(Player* player, uint32 entry, Position const& position, uint32 lifetime, uint32 vehicle = 0)
    {
        TempSummon* actor = player->SummonCreature(entry, position, TEMPSUMMON_TIMED_DESPAWN, lifetime, vehicle, true);
        if (actor)
        {
            actor->SetReactState(REACT_PASSIVE);
            actor->SetUInt32Value(UNIT_NPC_FLAGS, 0);
            actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        }
        return actor;
    }

    // The player's own event queue is cleared on logout. Resolve actors by
    // GUID when the event runs, as quest rewards can change their phase.
    class StoryEvent : public BasicEvent
    {
    public:
        StoryEvent(Player* player, std::function<void(Player*)> action)
            : _player(player), _action(std::move(action)) { }

        bool Execute(uint64 /*time*/, uint32 /*diff*/) override
        {
            if (_player->IsInWorld() && _player->GetMapId() == 870 && !_player->IsBeingTeleported())
                _action(_player);
            return true;
        }

    private:
        Player* _player;
        std::function<void(Player*)> _action;
    };

    void After(Player* player, uint32 delay, std::function<void(Player*)> action)
    {
        player->m_Events.AddEvent(new StoryEvent(player, std::move(action)), player->m_Events.CalculateTime(delay));
    }

    void Perform(Player* player, Creature* actor, uint32 delay, std::function<void(Player*, Creature*)> action)
    {
        if (actor)
            After(player, delay, [guid = actor->GetGUID(), action = std::move(action)](Player* owner)
            {
                if (Creature* speaker = ObjectAccessor::GetCreature(*owner, guid))
                    action(owner, speaker);
            });
    }

    // Keep story dialogue and its voice-over local to the participant.
    void Talk(Player* player, Creature* speaker, uint32 textId, ChatMsg type = CHAT_MSG_MONSTER_SAY)
    {
        // Environmental warnings have no speaker.
        if (!player || (!speaker && type != CHAT_MSG_RAID_BOSS_EMOTE))
            return;

        if (BroadcastTextEntry const* text = sBroadcastTextStore.LookupEntry(textId))
        {
            uint8 gender = speaker ? speaker->getGender() : uint8(GENDER_MALE);
            Trinity::BroadcastTextBuilder builder(speaker, type, textId, gender, player);
            Trinity::LocalizedPacketDo<Trinity::BroadcastTextBuilder> send(builder);
            send(player);

            uint32 sound = text->SoundEntriesID[gender == GENDER_FEMALE ? 1 : 0];
            if (sound)
            {
                Unit* source = speaker ? static_cast<Unit*>(speaker) : player;
                source->PlayDirectSound(sound, player);
            }
        }
    }

    void Line(Player* player, Creature* speaker, uint32 text, uint32 delay = 0)
    {
        if (speaker)
            After(player, delay, [guid = speaker->GetGUID(), text](Player* listener)
            {
                if (Creature* actor = ObjectAccessor::GetCreature(*listener, guid))
                    if (actor->IsWithinDistInMap(listener, 85.0f))
                        Talk(listener, actor, text);
            });
    }
}

using namespace JadeForest;

// Stormwind and Orgrimmar - The King's Command and The Art of War

namespace
{
    enum PandariaIntroQuests
    {
        QUEST_ASSIGNMENTS_ALLIANCE = 49864,
        QUEST_CATACLYSM_ALLIANCE   = 49865,
        QUEST_ASSIGNMENTS_HORDE    = 49846,
        QUEST_CATACLYSM_HORDE      = 49851,
        QUEST_KINGS_COMMAND        = 29547,
        QUEST_HEROS_CALL_JADE      = 49556,
        QUEST_TO_PANDARIA_ALLIANCE = 49866,
        QUEST_THE_MISSION          = 29548,
        QUEST_ART_OF_WAR           = 29611,
        QUEST_ART_OF_WAR_CITY      = 29612,
        QUEST_WARCHIEFS_COMMAND    = 49538,
        QUEST_TO_PANDARIA_HORDE    = 49852,
        QUEST_INTO_THE_MISTS       = 29690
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
        NPC_ORGRIMMAR_NAZGRIM       = 55054,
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
        if (creature->GetEntry() == NPC_SKYFIRE_ROGERS && creature->GetMapId() == 0)
            return player->GetQuestStatus(QUEST_THE_MISSION) != QUEST_STATUS_NONE && !player->GetQuestRewardStatus(QUEST_ALLIANCE_LANDING);
        if (creature->GetEntry() == NPC_ORGRIMMAR_NAZGRIM && creature->GetMapId() == 1)
            return player->GetQuestStatus(QUEST_INTO_THE_MISTS) != QUEST_STATUS_NONE && !player->GetQuestRewardStatus(QUEST_HORDE_LANDING);
        return false;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!CanDepart(player, creature))
            return false;

        if (creature->GetEntry() == NPC_SKYFIRE_ROGERS)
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

        if (action == GOSSIP_ACTION_INFO_DEF + 1 && creature->GetEntry() == NPC_SKYFIRE_ROGERS)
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
        if (creature->GetEntry() == NPC_SKYFIRE_ROGERS)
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
            player->KilledMonsterCredit(NPC_SKYFIRE_ROGERS);
        else if (scene->ScenePackageId == PACKAGE_HELLSCREAMS_FIST && player->GetQuestStatus(QUEST_INTO_THE_MISTS) == QUEST_STATUS_INCOMPLETE)
            player->KilledMonsterCredit(CREDIT_DISCOVER_PANDARIA);
    }

    void OnSceneCancel(Player* player, uint32 instanceId, SceneTemplate const* scene) override
    {
        OnSceneComplete(player, instanceId, scene);
    }
};

// The Skyfire and Hellscream's Fist - Unleash Hell and Paint it Red!

namespace
{
    enum AirBattleQuests
    {
        QUEST_UNLEASH_HELL = 31732,
        QUEST_PAINT_IT_RED = 31765
    };

    // Only the three idle, clickable gun emplacements use this phase.
    constexpr uint32 PHASE_GUNSHIP_EMPLACEMENTS = 817;

    enum AirBattleCreatures
    {
        NPC_SKYFIRE_GYROCOPTER = 66297,
        NPC_FLYING_GYROCOPTER  = 66295,
        NPC_GYROCOPTER_TURRET  = 66299,
        NPC_GUNSHIP_TURRET     = 66183,
        NPC_GRUNT              = 66398,
        NPC_SHREDDER           = 66397,
        NPC_REAPER_EXPLOSIVES  = 66530,
        NPC_SCAR_EXPLOSIVES    = 66559,
        NPC_GUNSHIP_SOLDIER    = 66200,
        NPC_LABORER            = 66202,
        NPC_CANNON             = 66203,
        NPC_PARACHUTE          = 66578,
        NPC_RAPPELLING_ROPE    = 66640,
        NPC_ROPE_ANCHOR        = 40789,
        NPC_GUNSHIP_SULLY      = 66510,
        NPC_GUNSHIP_NAZGRIM    = 55135,
        CREDIT_REAPER          = 66400,
        CREDIT_SCAR            = 66401,
        CREDIT_PARACHUTE       = 67061,
        CREDIT_RAPPEL          = 66646
    };

    enum AirBattleSpells
    {
        SPELL_SHREDDER_ROUND   = 130162,
        SPELL_SHIP_EXPLOSION   = 130502,
        SPELL_SHIP_EXPLOSION_2 = 130532,
        SPELL_SHIP_EXPLOSION_3 = 130533,
        SPELL_SHIP_EXPLOSION_4 = 131189,
        SPELL_GUNSHIP_ROPE     = 130970
    };

    enum class Run
    {
        Base,
        Reaper,
        Scar,
        Return
    };

    // Positions on the two battlefields. Each group advances with the player,
    // so a second gunner can start a fresh run without resetting the first.
    Position const GarrosharPoint[] =
    {
        { -618.0f, -1698.0f, 13.2f }, { -615.0f, -1593.0f, 13.1f },
        { -596.0f, -1729.0f,  8.4f }, { -573.0f, -1579.0f, 13.7f },
        { -564.0f, -1722.0f,  8.7f }, { -548.0f, -1646.0f, 12.3f },
        { -743.0f, -1676.0f, 17.3f }, { -776.0f, -1766.0f, 10.9f },
        { -837.0f, -1752.0f,  9.1f }, { -764.0f, -1631.0f, 10.8f },
        { -681.0f, -1646.0f, 18.6f }, { -657.0f, -1580.0f, 11.2f }
    };

    Position const ThunderHold[] =
    {
        { 3109.1f, -883.0f, 268.3f }, { 3111.2f, -859.8f, 268.3f }, { 3111.2f, -874.0f, 268.3f },
        { 3121.8f, -849.0f, 268.3f }, { 3134.0f, -850.1f, 268.3f }, { 3143.0f, -842.2f, 268.3f },
        { 3151.0f, -834.8f, 268.3f }, { 3169.2f, -837.8f, 268.3f }, { 3177.0f, -845.4f, 268.3f },
        { 3196.1f, -850.0f, 268.3f }, { 3205.0f, -868.2f, 268.3f }, { 3207.0f, -884.9f, 268.3f },
        { 3218.0f, -894.1f, 268.3f }
    };

    Position const ThunderHoldReinforcements[] =
    {
        { 3132.0f, -868.0f, 268.3f }, { 3152.0f, -860.0f, 268.3f }, { 3169.0f, -865.0f, 268.3f },
        { 3189.0f, -872.0f, 268.3f }, { 3144.0f, -875.0f, 268.3f }, { 3122.0f, -890.0f, 270.8f },
        { 3065.0f, -820.0f, 228.7f }, { 3256.0f, -845.0f, 223.9f }, { 3087.0f, -838.0f, 221.0f }
    };

    Position const Patrol[] =
    {
        // The first two points are only needed for takeoff. Subsequent laps
        // start over the water, where the spline replaces the initial vertex.
        { -653.6f, -1482.5f, 130.5f }, { -649.0f, -1519.0f, 145.0f },
        { -612.0f, -1544.0f, 90.0f }, { -536.0f, -1631.0f, 77.0f },
        { -581.0f, -1751.0f, 68.0f }, { -720.0f, -1769.0f, 78.0f },
        { -830.0f, -1711.0f, 79.0f }, { -797.0f, -1582.0f, 71.0f },
        { -690.0f, -1550.0f, 81.0f }
    };

    Position const ReaperPowder[] =
    {
        { -976.0f, -1599.0f, 10.6f }, { -974.0f, -1599.0f, 10.6f }, { -976.0f, -1601.0f, 10.4f },
        { -964.0f, -1652.0f, 20.8f }, { -962.0f, -1652.0f, 20.3f }, { -964.0f, -1650.0f, 20.8f }
    };

    Position const ScarPowder[] =
    {
        { -976.0f, -1500.0f, 9.4f }, { -976.0f, -1502.0f, 9.7f }, { -978.0f, -1500.0f, 9.4f },
        { -974.0f, -1439.0f, 18.9f }, { -974.0f, -1437.0f, 18.7f }, { -976.0f, -1437.0f, 18.3f }
    };

    Position const SkyfireDeck = { -656.8f, -1482.4f, 130.25f, 0.0f };
    Position const SkyfireParachutes = { -666.8f, -1499.9f, 131.39f, 4.6f };
    Position const HellscreamsFistDeck = { 3153.4f, -742.7f, 301.0f, 4.6f };

    void Fly(Creature* vehicle)
    {
        vehicle->SetReactState(REACT_PASSIVE);
        vehicle->SetCanFly(true);
        vehicle->SetDisableGravity(true);
    }

    Player* Rider(Creature* vehicle)
    {
        if (Vehicle* kit = vehicle->GetVehicleKit())
            if (Unit* passenger = kit->GetPassenger(0))
                return passenger->ToPlayer();

        return nullptr;
    }
}

// A ground emplacement is shared. Board a personal copy so the next player
// can still click the gun, and keep the pilot's spline separate from aiming.
struct npc_jade_board_gun : public ScriptedAI
{
    explicit npc_jade_board_gun(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        bool skyfire = me->GetEntry() == NPC_SKYFIRE_GYROCOPTER;
        if (!Needs(player, skyfire ? QUEST_UNLEASH_HELL : QUEST_PAINT_IT_RED) || !player->IsAlive() ||
            player->GetVehicle() || player->IsInCombat() || !player->IsWithinDistInMap(me, INTERACTION_DISTANCE))
            return;

        player->RemoveAurasByType(SPELL_AURA_MOUNTED);
        TempSummon* gun = player->SummonCreature(skyfire ? NPC_GYROCOPTER_TURRET : NPC_GUNSHIP_TURRET,
            me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 600000, 0, true);
        if (!gun)
            return;

        gun->setFaction(player->getFaction());
        if (skyfire)
        {
            TempSummon* aircraft = player->SummonCreature(NPC_FLYING_GYROCOPTER, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 601000, 0, true);
            if (!aircraft)
            {
                gun->DespawnOrUnsummon();
                return;
            }

            Fly(aircraft);
            aircraft->SetSpeedRate(MOVE_FLIGHT, 3.5f);
            aircraft->SetSpeedRate(MOVE_RUN, 3.5f);
            gun->EnterVehicle(aircraft, 0);
        }
        else
            gun->SetControlled(true, UNIT_STATE_ROOT);

        player->EnterVehicle(gun, 0);
        result = true;
    }
};

struct npc_jade_gunner : public ScriptedAI
{
    explicit npc_jade_gunner(Creature* creature) : ScriptedAI(creature)
    {
        Fly(me);
    }

    void OnCharmed(bool /*apply*/) override { }

    void GetPassengerSavePosition(Player const* /*passenger*/, Position& position) const override
    {
        position = _deck;
    }

    void PassengerBoarded(Unit* who, int8 /*seat*/, bool apply) override
    {
        Player* player = who->ToPlayer();
        if (!player)
            return;

        if (!apply)
        {
            _scheduler.CancelAll();
            ClearTargets();
            if (player->IsAlive() && player->IsInWorld() && !player->IsBeingTeleported() && player->GetMapId() == 870)
                After(player, 100, [deck = _deck, gunship = me->GetEntry() == NPC_GUNSHIP_TURRET](Player* pilot)
                {
                    if (pilot->IsAlive() && !pilot->GetVehicle() && !pilot->IsBeingTeleported() && pilot->GetMapId() == 870)
                    {
                        if (gunship)
                            PhasingHandler::OnAreaChange(pilot);
                        pilot->NearTeleportTo(deck);
                    }
                });
            if (Unit* aircraft = me->GetVehicleBase())
                aircraft->ToCreature()->DespawnOrUnsummon(500);
            me->DespawnOrUnsummon(100);
            return;
        }

        if (me->GetEntry() == NPC_GUNSHIP_TURRET)
        {
            // Stand behind the particular gun the player used.
            _deck = me->GetPosition();
            _deck.m_positionX -= 3.0f * std::cos(_deck.GetOrientation());
            _deck.m_positionY -= 3.0f * std::sin(_deck.GetOrientation());
            PhasingHandler::RemovePhase(player, PHASE_GUNSHIP_EMPLACEMENTS, true);
            Speak(player, NPC_GUNSHIP_NAZGRIM, 68804);
            SpawnField(player, ThunderHold, NPC_CANNON);
            SpawnField(player, ThunderHoldReinforcements, NPC_GUNSHIP_SOLDIER);
        }
        else
        {
            if (NextRun(player) == Run::Base)
            {
                Speak(player, NPC_GUNSHIP_SULLY, 68005);
                QueueLine(3, NPC_SKYFIRE_RELL, 68006);
                QueueLine(7, NPC_SKYFIRE_ROGERS, 68007);
                QueueLine(10, NPC_SKYFIRE_RELL, 68008);
            }
            // The aircraft and its gun board on separate vehicle events.
            _scheduler.Schedule(Milliseconds(500), [this](TaskContext)
            {
                if (Player* pilot = Rider(me))
                    EnterRun(pilot, NextRun(pilot), true);
            });
        }
    }

    void Speak(Player* player, uint32 entry, uint32 line)
    {
        JadeForest::Talk(player, me->FindNearestCreature(entry, 500.0f), line);
    }

    void QueueLine(uint32 delay, uint32 entry, uint32 line)
    {
        _scheduler.Schedule(Seconds(delay), [this, entry, line](TaskContext)
        {
            if (Player* player = Rider(me))
                Speak(player, entry, line);
        });
    }

    void ClearTargets()
    {
        for (ObjectGuid const& guid : _targets)
            if (Creature* target = ObjectAccessor::GetCreature(*me, guid))
                target->DespawnOrUnsummon();

        _targets.clear();
    }

    void AddTarget(Player* player, uint32 entry, Position const& position)
    {
        if (TempSummon* target = player->SummonCreature(entry, position, TEMPSUMMON_TIMED_DESPAWN, 600000, 0, true))
        {
            target->SetReactState(REACT_PASSIVE);
            target->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            target->setActive(true);
            player->UpdateVisibilityOf(target);
            _targets.push_back(target->GetGUID());
        }
    }

    template<std::size_t N>
    void SpawnField(Player* player, Position const (&positions)[N], uint32 entry)
    {
        bool horde = entry != NPC_SHREDDER;
        for (Position const& pos : positions)
        {
            AddTarget(player, entry, pos);
            for (uint32 i = 0; i < 8; ++i)
            {
                Position dest = pos;
                float angle = i * M_PI / 4.0f;
                float distance = horde ? (i % 2 ? 4.0f : 3.0f) : (i % 2 ? 6.0f : 4.0f);
                dest.m_positionX += distance * std::cos(angle);
                dest.m_positionY += distance * std::sin(angle);
                dest.SetOrientation(angle);
                float floor = me->GetMap()->GetHeight(player->GetPhaseShift(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ() + 2.0f, true, 6.0f);
                if (std::abs(floor - pos.GetPositionZ()) > 4.0f)
                    continue;

                dest.m_positionZ = floor + 0.1f;
                AddTarget(player, horde ? (i % 3 ? NPC_GUNSHIP_SOLDIER : NPC_LABORER) : NPC_GRUNT, dest);
            }
        }
    }

    Run NextRun(Player* player) const
    {
        if (player->GetReqKillOrCastCurrentCount(QUEST_UNLEASH_HELL, NPC_GRUNT) < 60 ||
            player->GetReqKillOrCastCurrentCount(QUEST_UNLEASH_HELL, NPC_SHREDDER) < 8)
            return Run::Base;
        if (!player->GetReqKillOrCastCurrentCount(QUEST_UNLEASH_HELL, CREDIT_REAPER))
            return Run::Reaper;
        if (!player->GetReqKillOrCastCurrentCount(QUEST_UNLEASH_HELL, CREDIT_SCAR))
            return Run::Scar;
        return Run::Return;
    }

    // The pilot sets the centre of the turret's firing arc. Approach each
    // ship broadside, even when resuming directly from the Skyfire.
    void ApproachShip(Unit* aircraft, Run run, bool fromDeck)
    {
        float y = run == Run::Reaper ? -1622.0f : -1471.0f;
        std::vector<Position> path = { aircraft->GetPosition() };
        if (fromDeck)
            path.emplace_back(-723.0f, -1480.0f, 172.0f);
        else if (run == Run::Scar)
            path.emplace_back(-855.0f, -1540.0f, 98.0f);
        path.emplace_back(-842.0f, y, 90.0f);
        path.emplace_back(-885.0f, y, 74.0f);
        aircraft->GetMotionMaster()->MoveSmoothPath(run == Run::Reaper ? 2 : 3, path.data(), path.size(), false, true);
    }

    void EnterRun(Player* player, Run run, bool fromDeck = false)
    {
        Unit* aircraft = me->GetVehicleBase();
        if (!aircraft)
            return;

        ClearTargets();
        _run = run;
        switch (run)
        {
            case Run::Base:
                SpawnField(player, GarrosharPoint, NPC_SHREDDER);
                aircraft->GetMotionMaster()->MoveSmoothPath(1, Patrol, std::size(Patrol), false, true);
                break;
            case Run::Reaper:
                Speak(player, NPC_SKYFIRE_ROGERS, 68012);
                QueueLine(2, NPC_SKYFIRE_RELL, 68010);
                for (Position const& barrel : ReaperPowder)
                    AddTarget(player, NPC_REAPER_EXPLOSIVES, barrel);
                ApproachShip(aircraft, run, fromDeck);
                break;
            case Run::Scar:
                Speak(player, NPC_SKYFIRE_RELL, 68011);
                QueueLine(2, NPC_SKYFIRE_ROGERS, 68019);
                for (Position const& barrel : ScarPowder)
                    AddTarget(player, NPC_SCAR_EXPLOSIVES, barrel);
                ApproachShip(aircraft, run, fromDeck);
                break;
            case Run::Return:
            {
                Speak(player, NPC_SKYFIRE_ROGERS, 68013);
                QueueLine(2, NPC_SKYFIRE_ROGERS, 68014);
                QueueLine(5, NPC_SKYFIRE_RELL, 68015);
                QueueLine(9, NPC_SKYFIRE_ROGERS, 68020);
                Position const path[] =
                {
                    aircraft->GetPosition(), { -817.0f, -1430.0f, 148.0f }, { -733.0f, -1445.0f, 173.0f },
                    { -678.0f, -1478.0f, 151.0f }, { -657.0f, -1482.0f, 135.0f }
                };
                aircraft->GetMotionMaster()->MoveSmoothPath(4, path, std::size(path), false, true);
                break;
            }
        }
    }

    void Strike(Player* player, WorldLocation const& impact)
    {
        bool horde = me->GetEntry() == NPC_GUNSHIP_TURRET;
        if (Rider(me) != player || !Needs(player, horde ? QUEST_PAINT_IT_RED : QUEST_UNLEASH_HELL) ||
            me->GetExactDist(&impact) > 210.0f)
            return;

        float radius = horde ? sSpellMgr->AssertSpellInfo(SPELL_SHREDDER_ROUND)->GetEffect(EFFECT_0)->CalcRadius() : 10.0f;
        // A rocket touching any powder keg ignites the rest of that pile.
        Position blast = impact;
        if (_run == Run::Reaper || _run == Run::Scar)
            for (ObjectGuid const& guid : _targets)
                if (Creature* keg = ObjectAccessor::GetCreature(*me, guid))
                    if (keg->GetExactDist(&impact) <= radius)
                    {
                        blast = keg->GetPosition();
                        break;
                    }

        for (auto itr = _targets.begin(); itr != _targets.end();)
        {
            Creature* target = ObjectAccessor::GetCreature(*me, *itr);
            if (!target || target->GetExactDist(&blast) > radius)
            {
                ++itr;
                continue;
            }

            uint32 entry = target->GetEntry();
            target->CastSpell(target, SPELL_EXPLOSION, true);
            itr = _targets.erase(itr);
            if (entry == NPC_REAPER_EXPLOSIVES || entry == NPC_SCAR_EXPLOSIVES)
            {
                if (_targets.empty())
                {
                    ExplodeShip(player, entry == NPC_REAPER_EXPLOSIVES ? ReaperPowder : ScarPowder);
                    // Nearby pilots on this leg of the attack share the sinking.
                    uint32 credit = entry == NPC_REAPER_EXPLOSIVES ? CREDIT_REAPER : CREDIT_SCAR;
                    player->KilledMonsterCredit(credit);
                    std::list<Player*> pilots;
                    target->GetPlayerListInGrid(pilots, 150.0f);
                    for (Player* other : pilots)
                        if (other != player && Needs(other, QUEST_UNLEASH_HELL) && other->GetVehicleBase() &&
                            other->GetVehicleBase()->GetEntry() == NPC_GYROCOPTER_TURRET && NextRun(other) == _run)
                            other->KilledMonsterCredit(credit);
                }
            }
            else
                // Thunder Hold Laborers also credit the soldier objective through KillCredit1.
                player->KilledMonster(target->GetCreatureTemplate(), target->GetGUID());

            target->DespawnOrUnsummon(500);
        }
    }

    void ExplodeShip(Player* player, Position const* powder)
    {
        // Run the explosions down the deck without changing the hull under
        // another player's flight. The Reaper is part of the terrain.
        constexpr uint32 explosions[] = { SPELL_SHIP_EXPLOSION, SPELL_SHIP_EXPLOSION_2, SPELL_SHIP_EXPLOSION_3, SPELL_SHIP_EXPLOSION_4 };
        for (uint32 i = 0; i < std::size(explosions); ++i)
        {
            float t = float(i) / (std::size(explosions) - 1);
            Position point(powder[0].GetPositionX() * (1.0f - t) + powder[3].GetPositionX() * t,
                powder[0].GetPositionY() * (1.0f - t) + powder[3].GetPositionY() * t,
                powder[0].GetPositionZ() * (1.0f - t) + powder[3].GetPositionZ() * t);
            if (Creature* flare = Actor(player, WORLD_TRIGGER, point, 4500))
                Perform(player, flare, 100 + 400 * i, [spell = explosions[i]](Player*, Creature* trigger)
                {
                    trigger->CastSpell(trigger, spell, true);
                });
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
        if (_check > diff)
        {
            _check -= diff;
            return;
        }

        _check = 500;
        Player* player = Rider(me);
        if (!player)
        {
            me->DespawnOrUnsummon();
            return;
        }

        bool horde = me->GetEntry() == NPC_GUNSHIP_TURRET;
        uint32 quest = horde ? QUEST_PAINT_IT_RED : QUEST_UNLEASH_HELL;
        if (player->GetQuestStatus(quest) == QUEST_STATUS_NONE)
        {
            player->ExitVehicle();
            return;
        }

        if (horde)
        {
            if (player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE)
            {
                Speak(player, NPC_GUNSHIP_NAZGRIM, 68800);
                player->ExitVehicle();
            }
            return;
        }

        Unit* aircraft = me->GetVehicleBase();
        if (!aircraft)
        {
            player->ExitVehicle();
            return;
        }

        Run next = NextRun(player);
        if (next != _run)
            EnterRun(player, next);
        else if (aircraft->movespline->Finalized())
        {
            if (_run == Run::Base)
                aircraft->GetMotionMaster()->MoveSmoothPath(1, Patrol + 1, std::size(Patrol) - 1, false, true);
            else if (_run == Run::Return)
                player->ExitVehicle();
        }
    }

private:
    Position _deck = SkyfireDeck;
    std::vector<ObjectGuid> _targets;
    TaskScheduler _scheduler;
    Run _run = Run::Base;
    uint32 _check = 1500;
};

class spell_jade_bombardment : public SpellScript
{
    PrepareSpellScript(spell_jade_bombardment);

    void LaunchRocket(SpellEffIndex /*index*/)
    {
        // The projectile visual is on the triggered spell (130721), whose
        // unconditional kill credits are replaced by the hit test below.
        if (WorldLocation const* dest = GetHitDest())
            GetCaster()->SendPlaySpellVisual(*dest, GetCaster()->GetAngle(dest), 27973, 0, 0, GetSpellInfo()->Speed);
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Never apply the round's generic area damage to bystanders. Only
        // this gunner's personal battlefield participates in the hit.
        targets.clear();
    }

    void HandleMissile(SpellEffIndex index)
    {
        Creature* gun = GetCaster()->ToCreature();
        if (!gun || (gun->GetEntry() != NPC_GYROCOPTER_TURRET && gun->GetEntry() != NPC_GUNSHIP_TURRET))
            return;

        // The generic impact spells also contain unconditional credit effects.
        // Resolve the actual hit against this gunner's live targets instead.
        PreventHitDefaultEffect(index);
        if (Player* player = Rider(gun))
            if (WorldLocation const* dest = GetHitDest())
                if (auto* ai = CAST_AI(npc_jade_gunner, gun->AI()))
                    ai->Strike(player, *dest);
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_SHREDDER_ROUND)
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_jade_bombardment::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENTRY);
            OnEffectHit += SpellEffectFn(spell_jade_bombardment::HandleMissile, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        }
        else
        {
            OnEffectLaunch += SpellEffectFn(spell_jade_bombardment::LaunchRocket, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
            OnEffectHit += SpellEffectFn(spell_jade_bombardment::HandleMissile, EFFECT_0, SPELL_EFFECT_TRIGGER_MISSILE);
        }
    }
};

class go_jade_disembark : public GameObjectScript
{
public:
    go_jade_disembark() : GameObjectScript("go_jade_disembark") { }

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        bool parachute = go->GetEntry() == 215682;
        if (!Needs(player, parachute ? QUEST_ALLIANCE_LANDING : QUEST_HORDE_LANDING) ||
            player->GetVehicle() || player->IsInCombat() || !player->IsAlive())
            return true;

        player->RemoveAurasByType(SPELL_AURA_MOUNTED);
        if (TempSummon* ride = player->SummonCreature(parachute ? NPC_PARACHUTE : NPC_RAPPELLING_ROPE,
            go->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 30000, parachute ? 2476 : 2478, true))
            player->EnterVehicle(ride, 0);
        return true;
    }
};

struct npc_jade_descent : public ScriptedAI
{
    explicit npc_jade_descent(Creature* creature) : ScriptedAI(creature)
    {
        Fly(me);
    }

    void GetPassengerSavePosition(Player const* /*passenger*/, Position& position) const override
    {
        position = me->GetEntry() == NPC_PARACHUTE ? SkyfireParachutes : HellscreamsFistDeck;
    }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        if (!apply)
        {
            passenger->RemoveAurasDueToSpell(SPELL_GUNSHIP_ROPE);
            if (Creature* anchor = ObjectAccessor::GetCreature(*me, _anchor))
                anchor->DespawnOrUnsummon();
            passenger->RemoveAurasDueToSpell(SPELL_GUNSHIP_PARACHUTE);
            passenger->RemoveAurasDueToSpell(SPELL_PARACHUTE_PACK);
            me->DespawnOrUnsummon(500);
            return;
        }

        if (me->GetEntry() == NPC_PARACHUTE)
        {
            passenger->CastSpell(passenger, SPELL_PARACHUTE_PACK, true);
            passenger->CastSpell(passenger, SPELL_GUNSHIP_PARACHUTE, true);
        }
        else
        {
            // Effect 0 of the rope aura needs a stationary endpoint. Keep it
            // personal so simultaneous descents never share the same tether.
            Position const anchors[] =
            {
                { 3135.41f, -749.25f, 301.891f }, { 3155.0f, -743.207f, 300.971f }, { 3167.35f, -737.977f, 301.856f }
            };
            if (TempSummon* anchor = passenger->SummonCreature(NPC_ROPE_ANCHOR, anchors[RopeIndex()], TEMPSUMMON_TIMED_DESPAWN, 30000, 0, true))
                _anchor = anchor->GetGUID();
        }

        _start = 600;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_start)
            return;
        if (_start > diff)
        {
            _start -= diff;
            return;
        }

        _start = 0;
        me->SetSpeedRate(MOVE_FLIGHT, 1.7f);
        if (me->GetEntry() == NPC_PARACHUTE)
        {
            Position const path[] =
            {
                me->GetPosition(), { -667.0f, -1510.0f, 135.0f },
                { -664.0f, -1518.0f, 119.0f }, { -631.5f, -1556.5f, 77.0f },
                { -581.2f, -1577.0f, 38.0f }, { -567.4f, -1593.0f, 14.5f }
            };
            me->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path), false, true);
        }
        else
        {
            Position const exits[] =
            {
                { 3133.95f, -749.47f, 229.6f }, { 3156.28f, -742.87f, 228.0f }, { 3168.55f, -738.02f, 230.5f }
            };
            if (Player* player = Rider(me))
                player->CastSpell(player, SPELL_GUNSHIP_ROPE, true);

            Position const& exit = exits[RopeIndex()];
            float x = exit.GetPositionX(), y = exit.GetPositionY();
            Position const path[] =
            {
                me->GetPosition(), { x, y, me->GetPositionZ() + 0.8f }, { x, y, 295.0f },
                { x, y, 278.0f }, { x, y, 253.0f }, exit
            };
            me->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path), false, true);
        }
    }

    void MovementInform(uint32 /*type*/, uint32 id) override
    {
        if (id != 1)
            return;

        if (Player* player = Rider(me))
        {
            bool parachute = me->GetEntry() == NPC_PARACHUTE;
            if (Needs(player, parachute ? QUEST_ALLIANCE_LANDING : QUEST_HORDE_LANDING))
                player->KilledMonsterCredit(parachute ? CREDIT_PARACHUTE : CREDIT_RAPPEL);

            player->ExitVehicle();
        }
        me->DespawnOrUnsummon(500);
    }

private:
    uint32 RopeIndex() const { return me->GetPositionX() < 3145.0f ? 0 : me->GetPositionX() < 3160.0f ? 1 : 2; }

    ObjectGuid _anchor;
    uint32 _start = 0;
};

class player_jade_air_battle : public PlayerScript
{
public:
    player_jade_air_battle() : PlayerScript("player_jade_air_battle") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (player->GetMapId() != 870 || player->GetVehicle())
            return;

        if (Needs(player, QUEST_ALLIANCE_LANDING))
        {
            player->RemoveAurasDueToSpell(SPELL_PARACHUTE_PACK);
            player->RemoveAurasDueToSpell(SPELL_GUNSHIP_PARACHUTE);
        }
        else if (Needs(player, QUEST_HORDE_LANDING))
            player->RemoveAurasDueToSpell(SPELL_GUNSHIP_ROPE);
    }

    void OnQuestStatusChange(Player* player, uint32 quest) override
    {
        if (!player->IsInWorld() || player->GetMapId() != 870 || !Needs(player, quest))
            return;

        if (quest == QUEST_UNLEASH_HELL)
            Line(player, player->FindNearestCreature(NPC_NODD, 40.0f), 68502, 500);
        else if (quest == QUEST_ALLIANCE_LANDING)
        {
            Creature* admiral = player->FindNearestCreature(NPC_SKYFIRE_ROGERS, 30.0f);
            Line(player, admiral, 68303, 500);
            Line(player, admiral, 68304, 3800);
            Line(player, admiral, 68306, 10200);
            Line(player, admiral, 68307, 17500);
        }
    }
};

// The Alliance and Horde beachheads

namespace
{
    enum BeachheadQuests
    {
        QUEST_WELCOME_WAGONS = 31734,
        QUEST_RIGHT_TOOL     = 31735,
        QUEST_FINISH_THEM    = 31767,
        QUEST_FIRE           = 31768,
        QUEST_FINAL_BLOW     = 31769,
        QUEST_WITH_US_OR     = 31770
    };

    enum BeachheadCreatures
    {
        NPC_WAGON               = 66339,
        NPC_GARROSHAR_GRUNT     = 66282,
        NPC_DOCK_FIRST          = 66383,
        NPC_DOCK_SECOND         = 66384,
        NPC_GATRUL              = 66396,
        NPC_GATRUL_FLEEING      = 66406,
        NPC_RELL_RUNNING        = 66407,
        NPC_BEACHHEAD_TARAN_ZHU = 66583,
        NPC_SUNKE_KHANG         = 65910,
        NPC_MUNITIONS           = 66308,
        NPC_HOLD_FIRST          = 66554,
        NPC_HOLD_SECOND         = 66555,
        NPC_HOLD_THIRD          = 66556,
        NPC_DOREN               = 66283,
        NPC_DOREN_FLEEING       = 66796,
        NPC_DOREN_GYROCOPTER    = 66798,
        NPC_BEACHHEAD_NAZGRIM   = 66190,
        NPC_NAZGRIM_ROOF        = 66656,
        NPC_TARAN_ZHU_ROOF      = 66657,
        NPC_MAYOR_HONEYDEW      = 66220
    };

    enum BeachheadEvents
    {
        SPELL_WAGON_EXPLOSION = 130445,
        SPELL_WOOD_EXPLOSION  = 130548,
        SPELL_DEMONIC_CIRCLE  = 130624,
        SPELL_GATRUL_TELEPORT = 130625,
        DISPLAY_ONYX_SERPENT  = 41990,
        SCENE_CRASH           = 96,
        PACKAGE_NAVAL_FINALE  = 241,
        PACKAGE_CRASH         = 251,
        PACKAGE_CONSEQUENCES  = 254
    };

    void BreachDock(Player* player, uint32 barricade)
    {
        Position const position = barricade == NPC_DOCK_FIRST
            ? Position(-775.0f, -1753.9f, 10.96f, 1.4f) : Position(-826.0f, -1762.0f, 8.34f, 0.0f);
        if (TempSummon* grunt = player->SummonCreature(NPC_GARROSHAR_GRUNT, position, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 90000, 0, true))
        {
            grunt->SetReactState(REACT_DEFENSIVE);
            grunt->AI()->AttackStart(player);
        }
    }

    void ConfrontGatrul(Player* player, Creature* warlock)
    {
        if (FindCompanion(player, NPC_RELL_RUNNING))
            return;

        Creature* rell = Actor(player, NPC_RELL_RUNNING, { -831.0f, -1772.0f, 7.63f, 4.7f }, 6000);
        if (!rell)
            return;

        JadeForest::Talk(player, warlock, 67592);
        rell->SetWalk(false);
        rell->GetMotionMaster()->MovePoint(1, -829.82f, -1793.19f, 5.23f, false);
        Perform(player, rell, 3200, [position = warlock->GetPosition()](Player* owner, Creature* scout)
        {
            scout->DespawnOrUnsummon(100);
            if (!owner->IsAlive() || !owner->IsWithinDistInMap(scout, 40.0f) || !Needs(owner, QUEST_RIGHT_TOOL) ||
                !owner->GetReqKillOrCastCurrentCount(QUEST_RIGHT_TOOL, NPC_DOCK_SECOND))
                return;

            // Credit exchanges the shared Ga'trul for Rell. Only the player
            // confronting him should see the demonic circle teleport.
            owner->KilledMonsterCredit(NPC_GATRUL);
            if (Creature* escaping = Actor(owner, NPC_GATRUL_FLEEING, position, 950))
            {
                escaping->CastSpell(escaping, SPELL_DEMONIC_CIRCLE, true);
                escaping->CastSpell(escaping, SPELL_GATRUL_TELEPORT, true);
            }
            Line(owner, owner->FindNearestCreature(NPC_SKYFIRE_RELL, 30.0f), 67593, 1050);
        });
    }

    void ClearEscape(Player* player)
    {
        if (TempSummon* captain = FindCompanion(player, NPC_DOREN_FLEEING))
            captain->DespawnOrUnsummon();
        if (TempSummon* gyro = FindCompanion(player, NPC_DOREN_GYROCOPTER))
            gyro->DespawnOrUnsummon();
    }

    // The client scene has Nazgrim and the attack flight, but no Doren.
    // Keep the jump and the pilot personal so other parties can start their own escape.
    void EscapeThunderHold(Player* player)
    {
        Creature* doren = Actor(player, NPC_DOREN_FLEEING, { 3158.06f, -894.28f, 324.695f, 4.676f }, 14000);
        if (!doren)
            return;

        Creature* gyro = Actor(player, NPC_DOREN_GYROCOPTER, { 3155.18f, -884.69f, 328.60f, 1.9f }, 14000, 2458);
        JadeForest::Talk(player, doren, 67885, CHAT_MSG_MONSTER_YELL);
        if (!gyro)
            return;

        doren->setActive(true);
        gyro->setActive(true);
        gyro->SetCanFly(true);
        gyro->SetDisableGravity(true);
        gyro->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        Perform(player, doren, 2200, [landing = gyro->GetPosition()](Player*, Creature* captain)
        {
            captain->GetMotionMaster()->MoveJump(landing, 11.0f, 11.0f);
        });
        Perform(player, doren, 3300, [guid = gyro->GetGUID()](Player*, Creature* captain)
        {
            if (Creature* aircraft = ObjectAccessor::GetCreature(*captain, guid))
                captain->EnterVehicle(aircraft, 0);
        });
        Perform(player, gyro, 3800, [](Player*, Creature* aircraft)
        {
            Position const path[] =
            {
                aircraft->GetPosition(), { 3146.0f, -850.0f, 342.0f }, { 3105.0f, -795.0f, 360.0f },
                { 3022.0f, -769.0f, 371.0f }, { 2914.14f, -804.09f, 380.0f }
            };
            aircraft->SetSpeedRate(MOVE_FLIGHT, 4.5f);
            aircraft->SetSpeedRate(MOVE_RUN, 4.5f);
            aircraft->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path), false, true);
        });
    }
}

// Each scene supplies its own actors. The 7.3.5 client can leave a matching
// world NPC hidden at the end if it remained in sight throughout playback.
class condition_jade_beachhead : public ConditionScript
{
public:
    condition_jade_beachhead() : ConditionScript("condition_jade_beachhead") { }

    bool OnConditionCheck(Condition const* condition, ConditionSourceInfo& info) override
    {
        Player* player = info.mConditionTargets[0]->ToPlayer();
        if (!player)
            return false;

        switch (condition->SourceGroup)
        {
            case 827: // Rell, Garrosh'ar Point
                return !player->GetSceneMgr().GetActiveSceneCount(PACKAGE_NAVAL_FINALE);
            case 833: // Doren and Dubs, Thunder Hold
                return !player->GetSceneMgr().GetActiveSceneCount(PACKAGE_CRASH);
            case 834: // Nazgrim
            case 974: // Taran Zhu and the Kor'kron
                return !player->GetSceneMgr().GetActiveSceneCount(PACKAGE_CONSEQUENCES);
            default:
                return true;
        }
    }
};

struct npc_jade_dubs : public ScriptedAI
{
    explicit npc_jade_dubs(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (Needs(player, QUEST_FINAL_BLOW) && me->IsWithinDistInMap(player, 16.0f) &&
            player->GetReqKillOrCastCurrentCount(QUEST_FINAL_BLOW, NPC_HOLD_THIRD) && _greeted.insert(player->GetGUID()).second)
            JadeForest::Talk(player, me, 68290);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer <= diff)
        {
            _greeted.clear();
            _timer = 60000;
        }
        else
            _timer -= diff;
    }

private:
    uint32 _timer = 60000;
    GuidSet _greeted;
};

// The flares have TARGET_UNIT_NEARBY_ENTRY. Spell conditions select the
// right type at client spell range. Barricades change phase for one player,
// while a supply wagon or munitions stack is destroyed in the shared world.
class spell_jade_signal_flare : public SpellScript
{
    PrepareSpellScript(spell_jade_signal_flare);

    void HandleFlare(SpellEffIndex /*index*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* target = GetHitCreature();
        if (!player || !target || player->GetMapId() != 870 || !player->IsInPhase(target))
            return;

        uint32 entry = target->GetEntry();
        uint32 quest;
        uint32 previous = 0;
        switch (entry)
        {
            case NPC_WAGON:       quest = QUEST_WELCOME_WAGONS; break;
            case NPC_MUNITIONS:   quest = QUEST_FIRE;           break;
            case NPC_DOCK_FIRST:  quest = QUEST_RIGHT_TOOL;     break;
            case NPC_DOCK_SECOND: quest = QUEST_RIGHT_TOOL; previous = NPC_DOCK_FIRST; break;
            case NPC_HOLD_FIRST:  quest = QUEST_FINAL_BLOW;     break;
            case NPC_HOLD_SECOND: quest = QUEST_FINAL_BLOW; previous = NPC_HOLD_FIRST; break;
            case NPC_HOLD_THIRD:  quest = QUEST_FINAL_BLOW; previous = NPC_HOLD_SECOND; break;
            default: return;
        }

        if (!Needs(player, quest) || (previous && !player->GetReqKillOrCastCurrentCount(quest, previous)))
            return;

        bool supplies = entry == NPC_WAGON || entry == NPC_MUNITIONS;
        if (supplies && target->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE))
            return;
        if (!supplies && player->GetReqKillOrCastCurrentCount(quest, entry))
            return;

        if (quest == QUEST_RIGHT_TOOL)
            target->CastSpell(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), SPELL_WOOD_EXPLOSION, true);
        else
            target->CastSpell(target, entry == NPC_WAGON ? SPELL_WAGON_EXPLOSION : SPELL_EXPLOSION, true);

        if (supplies)
        {
            target->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            target->DespawnOrUnsummon(1000);
        }

        player->KilledMonsterCredit(entry, target->GetGUID());
        if (!supplies)
            PhasingHandler::OnConditionChange(player);
        if (quest == QUEST_RIGHT_TOOL)
            BreachDock(player, entry);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_signal_flare::HandleFlare, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

struct npc_jade_beachhead : public ScriptedAI
{
    explicit npc_jade_beachhead(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 10.0f))
            return;

        switch (me->GetEntry())
        {
            case NPC_GATRUL:
                if (Needs(player, QUEST_RIGHT_TOOL) && player->GetReqKillOrCastCurrentCount(QUEST_RIGHT_TOOL, NPC_DOCK_SECOND))
                    ConfrontGatrul(player, me);
                break;
            case NPC_DOREN:
                if (Needs(player, QUEST_FINAL_BLOW) && player->GetReqKillOrCastCurrentCount(QUEST_FINAL_BLOW, NPC_HOLD_THIRD) &&
                    !player->GetSceneMgr().GetActiveSceneCount(PACKAGE_CRASH))
                    player->GetSceneMgr().PlayScene(SCENE_CRASH);
                break;
            case NPC_SUNKE_KHANG:
                if (Needs(player, QUEST_ENVOY))
                    player->KilledMonsterCredit(NPC_SUNKE_KHANG);
                break;
            case NPC_MAYOR_HONEYDEW:
                if (Needs(player, QUEST_WITH_US_OR))
                    player->KilledMonsterCredit(NPC_MAYOR_HONEYDEW);
                break;
        }
    }
};

class scene_jade_beachhead : public SceneScript
{
public:
    scene_jade_beachhead() : SceneScript("scene_jade_beachhead") { }

    void OnSceneStart(Player* player, uint32 /*instanceId*/, SceneTemplate const* scene) override
    {
        if (player->GetMapId() != 870)
            return;

        PhasingHandler::OnConditionChange(player);
        if (scene->ScenePackageId == PACKAGE_CRASH)
            EscapeThunderHold(player);
    }

    void OnSceneComplete(Player* player, uint32 /*sceneId*/, SceneTemplate const* scene) override
    {
        if (player->GetMapId() != 870)
            return;

        switch (scene->ScenePackageId)
        {
            case PACKAGE_CRASH:
                FinishCrash(player, false);
                break;
            case PACKAGE_CONSEQUENCES:
            {
                PhasingHandler::OnConditionChange(player);
                // The revised second scene ends with Nazgrim's question.
                Creature* zhu = player->FindNearestCreature(NPC_TARAN_ZHU_ROOF, 35.0f);
                Line(player, zhu, 67875, 800);
                Line(player, player->FindNearestCreature(NPC_NAZGRIM_ROOF, 35.0f), 67874, 10500);
                Line(player, zhu, 67876, 18300);
                break;
            }
            case PACKAGE_NAVAL_FINALE:
            {
                PhasingHandler::OnConditionChange(player);
                Creature* rell = player->FindNearestCreature(NPC_SKYFIRE_RELL, 30.0f);
                if (!rell || !player->GetQuestRewardStatus(QUEST_RIGHT_TOOL))
                    return;

                // Continue from the client scene's final position on the pier.
                if (Creature* zhu = Actor(player, NPC_BEACHHEAD_TARAN_ZHU, { -835.39f, -1790.02f, 5.64f, 5.76f }, 51000))
                {
                    zhu->SetFacingToObject(rell);
                    Line(player, rell, 67741, 1000);
                    Line(player, zhu, 67742, 7000);
                    Line(player, rell, 67743, 17000);
                    Line(player, zhu, 67744, 22000);
                    Perform(player, zhu, 36000, [](Player*, Creature* monk)
                    {
                        Position const pier[] =
                        {
                            monk->GetPosition(), { -832.5f, -1783.6f, 6.32f }, { -832.2f, -1771.9f, 7.65f },
                            { -829.04f, -1759.38f, 8.61f }
                        };
                        monk->GetMotionMaster()->MoveSmoothPath(1, pier, std::size(pier));
                    });
                    Perform(player, zhu, 41000, [](Player*, Creature* monk)
                    {
                        monk->setActive(true);
                        monk->Mount(DISPLAY_ONYX_SERPENT);
                        monk->SetCanFly(true);
                        monk->SetDisableGravity(true);
                        monk->SetSpeedRate(MOVE_FLIGHT, 3.0f);
                        monk->SetSpeedRate(MOVE_RUN, 3.0f);
                        Position const path[] =
                        {
                            monk->GetPosition(), { -833.0f, -1730.0f, 23.0f }, { -793.0f, -1701.0f, 54.0f },
                            { -705.0f, -1685.0f, 96.0f }
                        };
                        monk->GetMotionMaster()->MoveSmoothPath(2, path, std::size(path), false, true);
                    });
                }
                break;
            }
        }
    }

    void OnSceneCancel(Player* player, uint32 /*instanceId*/, SceneTemplate const* scene) override
    {
        if (player->GetMapId() != 870)
            return;

        // The crash precedes the turn-in. Skipping it still advances the encounter.
        if (scene->ScenePackageId == PACKAGE_CRASH)
            FinishCrash(player, true);
        else
            PhasingHandler::OnConditionChange(player);
    }

private:
    static void FinishCrash(Player* player, bool skipped)
    {
        ClearEscape(player);

        if (Needs(player, QUEST_FINAL_BLOW) && player->GetReqKillOrCastCurrentCount(QUEST_FINAL_BLOW, NPC_HOLD_THIRD))
            player->KilledMonsterCredit(NPC_DOREN);
        PhasingHandler::OnConditionChange(player);

        // Package 251 ends with the explosion. The quest giver reacts to the wreck.
        if (!skipped && player->GetQuestStatus(QUEST_FINAL_BLOW) == QUEST_STATUS_COMPLETE)
            JadeForest::Talk(player, player->FindNearestCreature(NPC_NAZGRIM_ROOF, 35.0f), 67871, CHAT_MSG_MONSTER_YELL);
    }
};

class player_jade_beachhead : public PlayerScript
{
public:
    player_jade_beachhead() : PlayerScript("player_jade_beachhead") { }

    void OnLogout(Player* player) override
    {
        // Logout discards the scene and player events. The temporary actors
        // would otherwise still be visible when the player rejoins on the roof.
        if (player->IsInWorld() && player->GetMapId() == 870)
        {
            if (Needs(player, QUEST_FINAL_BLOW))
                ClearEscape(player);
            if (Needs(player, QUEST_RIGHT_TOOL))
                if (TempSummon* scout = FindCompanion(player, NPC_RELL_RUNNING))
                    scout->DespawnOrUnsummon();
        }
    }

    void OnQuestStatusChange(Player* player, uint32 quest) override
    {
        if ((quest == QUEST_FINISH_THEM || quest == QUEST_FIRE) && player->IsInWorld() && Needs(player, quest) &&
            player->GetQuestStatus(quest == QUEST_FIRE ? QUEST_FINISH_THEM : QUEST_FIRE) == QUEST_STATUS_NONE)
            Line(player, player->FindNearestCreature(NPC_BEACHHEAD_NAZGRIM, 15.0f), 67771, 500);
    }
};

// Replaying the Alliance and Horde scouting reports

namespace JadeReports
{
    enum Quests
    {
        LOST_IN_THE_WOODS      = 29733,
        FIRE_FROM_THE_SKY      = 29725,
        LITTLE_LU_REPORT       = 29726,
        TAKE_NO_PRISONERS      = 29727,
        RIKO_REPORT            = 29730,
        ON_THE_RIGHT_TRACK     = 29731,
        FRIEND_OF_MY_ENEMY     = 29823,
        LIKE_JINYU_IN_A_BARREL = 29824
    };

    struct Report
    {
        uint32 Quest;
        uint32 Teller;
        uint32 Entry;
        uint32 Summon;
        uint32 Ride;
        uint32 Menu;
        uint32 Text;
        float Facing;
        Position Return;
    };

    namespace
    {
        Report const Stories[] =
        {
            { LOST_IN_THE_WOODS, 55333, 55335, 103425, 103422, 53008, 870030, 0.02f, { -156.0f, -2664.2f, 1.18f, 1.5f } },
            { FIRE_FROM_THE_SKY, 55282, 55286, 103237, 103274, 53009, 870031, 2.64f, { -150.1f, -2658.0f, 0.76f, 1.5f } },
            { LITTLE_LU_REPORT,  55284, 55371, 103564, 103570, 53010, 870032, 5.2f,  { -159.5f, -2669.3f, 1.41f, 4.7f } },
            { TAKE_NO_PRISONERS, 55283, 55405, 103609, 103616, 53011, 870033, 2.25f, { -161.0f, -2661.0f, 1.21f, 4.7f } },
            { RIKO_REPORT,       55648, 55671, 104348, 104342, 53020, 870040, 4.6f,  { 1443.7f, -544.0f, 353.33f, 5.6f } },
            { ON_THE_RIGHT_TRACK, 55646, 55680, 104365, 104343, 53021, 870041, 4.85f, { 1444.1f, -547.0f, 353.0f, 4.3f } },
            { FRIEND_OF_MY_ENEMY, 55648, 55686, 104399, 104344, 53022, 870042, 3.2f, { 1443.7f, -544.0f, 353.33f, 5.6f } },
            { LIKE_JINYU_IN_A_BARREL, 55647, 55702, 104462, 104345, 53023, 870043, 2.25f, { 1445.3f, -548.6f, 353.32f, 0.0f } }
        };
    }

    Report const* Lookup(uint32 quest)
    {
        for (Report const& report : Stories)
            if (report.Quest == quest)
                return &report;
        return nullptr;
    }

    Player* Listener(Creature* actor, uint32 quest)
    {
        if (TempSummon* summon = actor->ToTempSummon())
            if (Player* player = ObjectAccessor::GetPlayer(*actor, summon->GetSummonerGUID()))
                if (Needs(player, quest) && player->GetVehicleBase() && player->GetVehicleBase()->GetEntry() == Lookup(quest)->Entry)
                    return player;
        return nullptr;
    }

    // The player owns all the participants, even the opponents. This keeps
    // a second listener's fight and progress separate in the same clearing.
    struct ReportAI : public ScriptedAI
    {
        ReportAI(Creature* creature, uint32 quest) : ScriptedAI(creature), _quest(quest), _actors(me) { }

        void OnCharmed(bool /*apply*/) override { }
        void AttackStart(Unit* /*target*/) override { }
        void MoveInLineOfSight(Unit* /*who*/) override { }
        void GetPassengerSavePosition(Player const* /*passenger*/, Position& position) const override { position = Lookup(_quest)->Return; }
        void PassengerBoarded(Unit* who, int8 seat, bool apply) override;
        void UpdateAI(uint32 diff) override;

        virtual void Begin(Player* player) = 0;
        virtual void Progress(Player* player, uint32 diff) = 0;

        Creature* Spawn(Player* player, uint32 entry, Position const& pos);
        Creature* Get(uint32 entry) const;
        void Speak(Player* player, uint32 entry, uint32 text, uint32 delay = 0);
        void Narrate(Player* player, uint32 text);
        void Return(Player* player);
        void ClearActors() { _actors.DespawnAll(); }

    private:
        uint32 _quest;
        ObjectGuid _listener;
        SummonList _actors;
        uint32 _reportDuration = 0;
        uint32 _withoutPassenger = 0;
        bool _finished = false;
    };

    Creature* ReportAI::Spawn(Player* player, uint32 entry, Position const& pos)
    {
        Creature* actor = Actor(player, entry, pos, 605000);
        if (actor)
            _actors.Summon(actor);
        return actor;
    }

    Creature* ReportAI::Get(uint32 entry) const
    {
        if (entry == me->GetEntry())
            return me;

        for (ObjectGuid guid : _actors)
            if (guid.GetEntry() == entry)
                if (Creature* actor = ObjectAccessor::GetCreature(*me, guid))
                    if (actor->IsAlive())
                        return actor;

        return nullptr;
    }

    void ReportAI::Speak(Player* player, uint32 entry, uint32 text, uint32 delay)
    {
        Line(player, Get(entry), text, delay);
    }

    void ReportAI::Narrate(Player* player, uint32 text)
    {
        me->Whisper(text, player);
    }

    void ReportAI::Return(Player* player)
    {
        if (player->GetVehicleBase() == me)
            player->ExitVehicle();
    }

    void ReportAI::PassengerBoarded(Unit* who, int8 /*seat*/, bool apply)
    {
        Player* player = who->ToPlayer();
        if (!player || _finished)
            return;

        if (apply)
        {
            _listener = player->GetGUID();
            Begin(player);
            return;
        }

        _finished = true;
        ClearActors();
        me->CombatStop(true);
        me->DespawnOrUnsummon(200);
        if (player->IsInWorld() && !player->IsBeingTeleported())
            After(player, 200, [where = Lookup(_quest)->Return](Player* listener)
            {
                if (listener->IsAlive() && !listener->GetVehicle())
                    listener->NearTeleportTo(where);
            });
    }

    void ReportAI::UpdateAI(uint32 diff)
    {
        if (_finished)
            return;

        _reportDuration += diff;
        Player* player = ObjectAccessor::GetPlayer(*me, _listener);
        if (!player || player->GetVehicleBase() != me)
        {
            // A nearby player can update this vehicle between ChangeSeat and
            // the rider's queued join event. Count consecutive time without
            // a passenger, even when the report is already well underway.
            _withoutPassenger += diff;
            if (_withoutPassenger >= 5000)
            {
                ClearActors();
                me->DespawnOrUnsummon();
            }
            return;
        }

        _withoutPassenger = 0;
        if (_reportDuration > 600000 || player->GetQuestStatus(_quest) == QUEST_STATUS_NONE || !me->IsAlive())
        {
            Return(player);
            return;
        }

        Progress(player, diff);
    }
}

using namespace JadeReports;

namespace
{
    // The teleport acknowledgement can arrive after the map update in
    // which the story was accepted. Only board at the actual destination.
    class BoardReport : public BasicEvent
    {
    public:
        BoardReport(Player* player, Report const* story, Position const& destination)
            : _player(player), _story(story), _destination(destination) { }

        bool Execute(uint64 /*time*/, uint32 /*diff*/) override
        {
            if (!_player->IsInWorld() || !_player->IsAlive() || _player->GetMapId() != 870 ||
                !Needs(_player, _story->Quest) || _player->GetVehicle())
                return true;

            if (_player->IsBeingTeleported() && ++_tries < 300)
            {
                _player->m_Events.AddEvent(this, _player->m_Events.CalculateTime(100), false);
                return false;
            }

            if (_player->IsBeingTeleported() || !_player->IsWithinDist3d(&_destination, 15.0f))
                return true;

            // Use the ride spell from the summon effect. The generic
            // vehicle summoner would make the character visible to others.
            if (TempSummon* hero = _player->SummonCreature(_story->Entry, _destination, TEMPSUMMON_TIMED_DESPAWN, 610000, 0, true))
            {
                _player->CastSpell(hero, _story->Ride, true);
                Perform(_player, hero, 2500, [story = _story](Player* listener, Creature* actor)
                {
                    if (listener->GetVehicleBase() != actor && !listener->GetVehicle() && listener->IsAlive())
                        listener->NearTeleportTo(story->Return);
                });
            }
            else
                _player->NearTeleportTo(_story->Return);

            return true;
        }

    private:
        Player* _player;
        Report const* _story;
        Position _destination;
        uint32 _tries = 0;
    };

    void Listen(Player* player, Report const* report)
    {
        if (!report || player->GetMapId() != 870 || !Needs(player, report->Quest) || player->IsInCombat() ||
            !player->IsAlive() || player->IsBeingTeleported() || player->GetVehicle())
            return;

        if (SpellTargetPosition const* start = sSpellMgr->GetSpellTargetPosition(report->Summon, EFFECT_0))
        {
            Position destination(start->target_X, start->target_Y, start->target_Z, report->Facing);
            player->RemoveAurasByType(SPELL_AURA_MOUNTED);
            player->NearTeleportTo(destination);
            player->m_Events.AddEvent(new BoardReport(player, report, destination), player->m_Events.CalculateTime(300));
        }
    }
}

class npc_jade_report_teller : public CreatureScript
{
public:
    npc_jade_report_teller() : CreatureScript("npc_jade_report_teller") { }

    bool OnGossipHello(Player* player, Creature* teller) override
    {
        for (Report const& report : Stories)
            if (report.Teller == teller->GetEntry() && Needs(player, report.Quest))
            {
                player->PrepareQuestMenu(teller->GetGUID());
                AddGossipItemFor(player, report.Menu, 0, GOSSIP_SENDER_MAIN, report.Quest);
                SendGossipMenuFor(player, report.Text, teller);
                return true;
            }

        return false;
    }

    bool OnGossipSelect(Player* player, Creature* teller, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (Report const* report = Lookup(action))
            if (report->Teller == teller->GetEntry())
                Listen(player, report);
        return true;
    }
};

class quest_jade_report : public QuestScript
{
public:
    quest_jade_report() : QuestScript("quest_jade_report") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus oldStatus, QuestStatus status) override
    {
        Report const* report = Lookup(quest->GetQuestId());
        if (!report)
            return;

        if (status == QUEST_STATUS_INCOMPLETE && oldStatus == QUEST_STATUS_NONE)
            After(player, 500, [report](Player* owner) { Listen(owner, report); });
        else if (status == QUEST_STATUS_NONE && player->GetVehicleBase() && player->GetVehicleBase()->GetEntry() == report->Entry)
            player->ExitVehicle();
        else if (status == QUEST_STATUS_REWARDED && report->Quest == LOST_IN_THE_WOODS)
            Line(player, player->FindNearestCreature(55283, 55.0f), 53989, 700);
        else if (status == QUEST_STATUS_REWARDED && report->Quest == FIRE_FROM_THE_SKY)
            Line(player, player->FindNearestCreature(55282, 55.0f), 53997, 700);
        else if (status == QUEST_STATUS_REWARDED && report->Quest == LITTLE_LU_REPORT)
            Line(player, player->FindNearestCreature(55283, 55.0f), 54129, 700);
        else if (status == QUEST_STATUS_REWARDED && report->Quest == RIKO_REPORT)
            Line(player, player->FindNearestCreature(55647, 55.0f), 54359, 700);
        else if (status == QUEST_STATUS_REWARDED && report->Quest == ON_THE_RIGHT_TRACK)
            Line(player, player->FindNearestCreature(55648, 55.0f), 54416, 700);
        else if (status == QUEST_STATUS_REWARDED && report->Quest == FRIEND_OF_MY_ENEMY)
            Line(player, player->FindNearestCreature(55647, 55.0f), 54457, 700);
    }
};

// Paw'don Village - The Cost of War and Critical Condition

namespace
{
    enum PawdonQuests
    {
        QUEST_COST_OF_WAR        = 31737,
        QUEST_CRITICAL_CONDITION = 29552
    };

    enum PawdonCreatures
    {
        NPC_PAWDON_SULLY       = 66919,
        NPC_MARINE             = 66300,
        NPC_DEFENDER           = 66666,
        NPC_KHANG              = 65910,
        NPC_ZHU                = 66296,
        NPC_PAWDON_MISHKA      = 54614,
        NPC_DANIEL             = 65911,
        NPC_STANTON            = 65912,
        NPC_TENG               = 64596,
        NPC_PILOT              = 61492,
        NPC_TERRIBLY_WOUNDED   = 66564,
        NPC_CRITICALLY_WOUNDED = 66565,
        NPC_MORTALLY_WOUNDED   = 66567,
        NPC_SAVED_PILOT        = 54929
    };

    enum PawdonSpells
    {
        SPELL_WOUNDED            = 130851,
        SPELL_TERRIBLY_WOUNDED   = 130852,
        SPELL_CRITICALLY_WOUNDED = 130854,
        SPELL_MORTALLY_WOUNDED   = 130855,
        SPELL_FEIGN_DEATH        = 130865,
        SPELL_FIRST_AID          = 131845
    };

    uint32 const Wounds[] = { SPELL_WOUNDED, SPELL_TERRIBLY_WOUNDED, SPELL_CRITICALLY_WOUNDED, SPELL_MORTALLY_WOUNDED };
    uint32 const Thanks[] = { 61007, 53195, 61003, 53197, 61004, 61006, 53196, 61005 };
}

struct npc_jade_village_greeting : public ScriptedAI
{
    explicit npc_jade_village_greeting(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!Needs(player, QUEST_ENVOY) || !me->IsWithinDistInMap(player, 28.0f) || !_greeted.insert(player->GetGUID()).second)
            return;

        if (me->GetEntry() == NPC_PAWDON_SULLY)
        {
            JadeForest::Talk(player, me, 67661);
            Line(player, me, 67656, 6000);
            Line(player, me, 67662, 11000);
            Line(player, me, 67660, 19000);
        }
        else if (me->GetEntry() == NPC_DEFENDER)
            JadeForest::Talk(player, me, 68561);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_reset <= diff)
        {
            _greeted.clear();
            _reset = 60000;
        }
        else
            _reset -= diff;
    }

private:
    GuidSet _greeted;
    uint32 _reset = 60000;
};

// First Aid, bandages and players' own healing spells all go through HealReceived.
struct npc_jade_wounded_pilot : public PassiveAI
{
    explicit npc_jade_wounded_pilot(Creature* creature) : PassiveAI(creature) { }

    void Reset() override
    {
        _rescued = false;
        _timer = 20000;
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        me->SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH);
        me->CastSpell(me, SPELL_FEIGN_DEATH, true);

        switch (me->GetEntry())
        {
            case NPC_TERRIBLY_WOUNDED:   _stage = 1; break;
            case NPC_CRITICALLY_WOUNDED: _stage = 2; break;
            case NPC_MORTALLY_WOUNDED:   _stage = 3; break;
            default:                     _stage = 0; break;
        }
        ApplyWound();
    }

    void HealReceived(Unit* healer, uint32& heal) override
    {
        if (_rescued || !healer || !heal)
            return;

        Player* player = healer->ToPlayer();
        if (!Needs(player, QUEST_CRITICAL_CONDITION) || !player->IsInPhase(me))
        {
            heal = 0;
            return;
        }

        if (heal < me->GetMaxHealth() - me->GetHealth())
            return;

        _rescued = true;
        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        me->RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH);
        me->RemoveAurasDueToSpell(SPELL_FEIGN_DEATH);
        me->RemoveAurasDueToSpell(Wounds[_stage]);
        player->KilledMonsterCredit(NPC_SAVED_PILOT);
        JadeForest::Talk(player, me, Trinity::Containers::SelectRandomContainerElement(Thanks));
        _timer = 3000;
        me->DespawnOrUnsummon(9500);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_timer || me->HasAura(SPELL_FIRST_AID))
            return;
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 0;
        if (_rescued)
        {
            me->SetWalk(false);
            me->GetMotionMaster()->MovePoint(1, me->GetFirstCollisionPosition(25.0f, me->GetAngle(-290.0f, -1777.0f) - me->GetOrientation()));
            return;
        }

        me->RemoveAurasDueToSpell(Wounds[_stage]);
        if (++_stage == 4)
        {
            me->DespawnOrUnsummon();
            return;
        }
        ApplyWound();
        _timer = 20000;
    }

private:
    void ApplyWound()
    {
        me->CastSpell(me, Wounds[_stage], true);
        me->SetHealth(std::max<uint32>(1, me->CountPctFromMaxHealth(_stage == 3 ? 1 : 75 - 25 * _stage)));
    }

    bool _rescued = false;
    uint32 _timer = 0;
    uint8 _stage = 0;
};

class player_jade_pawdon : public PlayerScript
{
public:
    player_jade_pawdon() : PlayerScript("player_jade_pawdon") { }

    void OnQuestStatusChange(Player* player, uint32 quest) override
    {
        if (!player->IsInWorld() || player->GetMapId() != 870)
            return;

        switch (quest)
        {
            case QUEST_ENVOY:
                if (player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE)
                {
                    Line(player, player->FindNearestCreature(NPC_TENG, 25.0f), 67702, 100);
                    Line(player, player->FindNearestCreature(NPC_KHANG, 25.0f), 67703, 3900);
                }
                else if (player->GetQuestRewardStatus(quest))
                    After(player, 300, &TreatMarines);
                break;
            case QUEST_COST_OF_WAR:
                if (Needs(player, quest))
                    Line(player, player->FindNearestCreature(NPC_MARINE, 25.0f), 67651, 1000);
                else if (player->GetQuestRewardStatus(quest))
                {
                    Line(player, player->FindNearestCreature(NPC_ZHU, 20.0f), 68152, 2000);
                    After(player, 1000, [](Player* visitor)
                    {
                        if (TempSummon* rell = FindCompanion(visitor, 66603))
                        {
                            rell->GetMotionMaster()->MovePoint(1, -294.26f, -1778.09f, 61.62f);
                            rell->DespawnOrUnsummon(15000);
                        }
                    });
                }
                break;
        }
    }

private:
    static void TreatMarines(Player* player)
    {
        if (TempSummon* controller = FindCompanion(player, 66573))
            controller->DespawnOrUnsummon();

        Creature* mishka = player->FindNearestCreature(NPC_PAWDON_MISHKA, 30.0f);
        Creature* daniel = player->FindNearestCreature(NPC_DANIEL, 30.0f);
        Creature* stanton = player->FindNearestCreature(NPC_STANTON, 30.0f);

        Line(player, mishka, 67715, 100);
        Line(player, mishka, 67716, 3300);
        Line(player, mishka, 67719, 6800);
        Line(player, stanton, 67720, 11200);
        Line(player, mishka, 67717, 13200);
        Line(player, daniel, 67718, 19400);
        Line(player, stanton, 67777, 26000);
        Line(player, daniel, 67776, 31000);
    }
};

// Twinspire Keep and the Fall of Ga'trul

namespace
{
    enum TwinspireQuests
    {
        QUEST_SMOKE_BEFORE_FIRE = 31743,
        QUEST_UNFAIR_TRADE      = 31744,
        QUEST_FALL_OF_GATRUL    = 30070,
        QUEST_ONWARD_AND_INWARD = 31745
    };

    enum TwinspireCreatures
    {
        NPC_CAPTIVE_CUB          = 66366,
        NPC_TWINSPIRE_RELL       = 66581,
        NPC_TWINSPIRE_TARAN_ZHU  = 66582,
        NPC_TWINSPIRE_GYROCOPTER = 67068,
        NPC_XHUDAGGAB            = 67069,
        NPC_VILLAGE_CREDIT       = 67070,
        NPC_ADMIRAL_ROGERS       = 66292,
        NPC_TARAN_ZHU_TOWN       = 66583
    };

    enum TwinspireSpells
    {
        SPELL_GAZE                    = 130489,
        SPELL_FEL_BLAST               = 130900,
        SPELL_METEORS                 = 130848,
        SPELL_TWINSPIRE_SHA_EFFECT    = 130458,
        SPELL_TWINSPIRE_SHA_TRANSFORM = 130461,
        SPELL_NAGGING_DOUBT           = 130906,
        SPELL_EYE_BEAM                = 131867,
        SPELL_WRECKAGE                = 130894
    };

    struct BombSite
    {
        uint32 Credit;
        uint32 Scene;
        Position Center;
    };

    // Impact points from the four Twinspire scenes. The four demolishers
    // form one objective, which can be targeted at any of the four engines.
    BombSite const AirstrikeSites[] =
    {
        { 66301, 81, { -132.014f, -1565.36f, 72.8402f } },
        { 66302, 82, { -145.791f, -1348.14f, 79.1000f } },
        { 66303, 83, { -184.932f, -1403.29f, 73.4859f } },
        { 66304, 84, { -144.386f, -1465.83f, 83.3739f } },
        { 66304, 84, { -144.793f, -1451.82f, 83.3739f } },
        { 66304, 84, { -144.989f, -1438.81f, 83.3739f } },
        { 66304, 84, { -143.881f, -1423.36f, 83.3739f } }
    };
}

class spell_jade_call_airstrike : public SpellScript
{
    PrepareSpellScript(spell_jade_call_airstrike);

    SpellCastResult CheckTarget()
    {
        Player* player = GetCaster()->ToPlayer();
        WorldLocation const* dest = GetExplTargetDest();
        if (!dest || !Needs(player, QUEST_SMOKE_BEFORE_FIRE) || player->GetMapId() != 870)
            return SPELL_FAILED_BAD_TARGETS;

        for (BombSite const& site : AirstrikeSites)
        {
            if (site.Center.GetExactDist2d(dest) <= 7.0f && std::abs(dest->GetPositionZ() - site.Center.GetPositionZ()) < 10.0f &&
                !player->GetReqKillOrCastCurrentCount(QUEST_SMOKE_BEFORE_FIRE, site.Credit))
            {
                _site = &site;
                return SPELL_CAST_OK;
            }
        }
        return SPELL_FAILED_NOT_HERE;
    }

    void Strike()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!_site || !Needs(player, QUEST_SMOKE_BEFORE_FIRE))
            return;

        player->GetSceneMgr().PlayScene(_site->Scene);
        After(player, 6000, [credit = _site->Credit](Player* spotter)
        {
            if (Needs(spotter, QUEST_SMOKE_BEFORE_FIRE) && !spotter->GetReqKillOrCastCurrentCount(QUEST_SMOKE_BEFORE_FIRE, credit))
            {
                spotter->KilledMonsterCredit(credit);
                PhasingHandler::OnConditionChange(spotter);
            }
        });
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_call_airstrike::CheckTarget);
        AfterCast += SpellCastFn(spell_jade_call_airstrike::Strike);
    }

    BombSite const* _site = nullptr;
};

struct npc_jade_eye_of_gatrul : public ScriptedAI
{
    explicit npc_jade_eye_of_gatrul(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _gaze = 600;
    }

    void UpdateAI(uint32 diff) override
    {
        if (UpdateVictim())
        {
            DoMeleeAttackIfReady();
            return;
        }

        if (_gaze <= diff)
        {
            DoCastSelf(SPELL_GAZE);
            _gaze = 10000;
        }
        else
            _gaze -= diff;
    }

    void JustDied(Unit* killer) override
    {
        Player* player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player)
            return;

        Creature* cub = me->FindNearestCreature(NPC_CAPTIVE_CUB, 8.0f, true);
        if (!cub || cub->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE))
            return;

        cub->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        cub->RemoveAurasDueToSpell(SPELL_GAZE);
        cub->SetUInt32Value(UNIT_NPC_EMOTESTATE, 0);
        player->RewardPlayerAndGroupAtEvent(NPC_CAPTIVE_CUB, cub);
        JadeForest::Talk(player, cub, urand(67545, 67551));
        cub->SetWalk(false);
        cub->GetMotionMaster()->MovePoint(1, cub->GetFirstCollisionPosition(22.0f, M_PI - cub->GetOrientation()));
        cub->DespawnOrUnsummon(4000);
    }

private:
    uint32 _gaze = 0;
};

struct npc_jade_gatrul : public ScriptedAI
{
    explicit npc_jade_gatrul(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _sha = false;
        _transforming = false;
        me->RemoveAurasDueToSpell(SPELL_METEORS);
        me->RemoveAurasDueToSpell(SPELL_TWINSPIRE_SHA_TRANSFORM);
        me->RemoveAurasDueToSpell(SPELL_TWINSPIRE_SHA_EFFECT);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void EnterCombat(Unit* who) override
    {
        if (Player* player = who->GetCharmerOrOwnerPlayerOrPlayerItself())
            JadeForest::Talk(player, me, 67494);
        _events.ScheduleEvent(EVENT_BLAST, 1000);
        _events.ScheduleEvent(EVENT_METEORS, 6000);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (_sha || !me->HealthBelowPctDamaged(50, damage) || damage >= me->GetHealth())
            return;

        _sha = true;
        _transforming = true;
        _events.Reset();
        me->InterruptNonMeleeSpells(true);
        me->StopMoving();
        me->RemoveAurasDueToSpell(SPELL_METEORS);
        DoCastSelf(SPELL_TWINSPIRE_SHA_EFFECT, true);
        if (Player* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr)
        {
            JadeForest::Talk(player, me, 67495);
            Line(player, me, 67496, 3200);
            Line(player, me, 67497, 7900);
            Line(player, me, 67498, 11700);
        }
        _events.ScheduleEvent(EVENT_TRANSFORM, 6500);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_BLAST:
                DoCastVictim(SPELL_FEL_BLAST);
                _events.ScheduleEvent(EVENT_BLAST, 4200);
                break;
            case EVENT_METEORS:
                DoCastSelf(SPELL_METEORS);
                _events.ScheduleEvent(EVENT_STOP_METEORS, 7500);
                _events.ScheduleEvent(EVENT_METEORS, 18000);
                break;
            case EVENT_STOP_METEORS:
                me->RemoveAurasDueToSpell(SPELL_METEORS);
                break;
            case EVENT_TRANSFORM:
                DoCastSelf(SPELL_TWINSPIRE_SHA_TRANSFORM, true);
                _transforming = false;
                _events.ScheduleEvent(EVENT_REJECTION, 1200);
                _events.ScheduleEvent(EVENT_DOUBT, 6000);
                break;
            case EVENT_REJECTION:
                DoCastSelf(SPELL_REJECTION);
                _events.ScheduleEvent(EVENT_REJECTION, 5000);
                break;
            case EVENT_DOUBT:
                me->SetFacingToObject(me->GetVictim());
                DoCastSelf(SPELL_NAGGING_DOUBT);
                _events.ScheduleEvent(EVENT_DOUBT, 13000);
                break;
        }

        if (!_transforming)
            DoMeleeAttackIfReady();
    }

private:
    enum Events
    {
        EVENT_BLAST = 1,
        EVENT_METEORS,
        EVENT_STOP_METEORS,
        EVENT_TRANSFORM,
        EVENT_REJECTION,
        EVENT_DOUBT
    };

    bool _sha = false;
    bool _transforming = false;
    EventMap _events;
};

struct npc_jade_rell_gyrocopter : public PassiveAI
{
    explicit npc_jade_rell_gyrocopter(Creature* creature) : PassiveAI(creature) { }

    void Reset() override
    {
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        if (!Needs(player, QUEST_ONWARD_AND_INWARD) || player->GetVehicle() || player->IsInCombat() || !player->IsAlive())
            return;

        player->RemoveAurasByType(SPELL_AURA_MOUNTED);
        if (TempSummon* ride = player->SummonCreature(NPC_TWINSPIRE_GYROCOPTER, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 90000, 2458, true))
        {
            player->EnterVehicle(ride, 0);
            result = true;
        }
    }
};

struct npc_jade_return_flight : public PassiveAI
{
    explicit npc_jade_return_flight(Creature* creature) : PassiveAI(creature)
    {
        me->SetCanFly(true);
        me->SetDisableGravity(true);
    }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        if (apply)
        {
            _start = 600;
            return;
        }

        passenger->RemoveAurasDueToSpell(SPELL_GUNSHIP_PARACHUTE);
        passenger->RemoveAurasDueToSpell(SPELL_PARACHUTE_PACK);
        if (!_landed)
            passenger->CastSpell(passenger, 45472, true);
        me->DespawnOrUnsummon(500);
    }

    void MovementInform(uint32 /*type*/, uint32 id) override
    {
        if (id == POINT_ATTACK)
        {
            if (Player* pilot = Pilot())
                if (TempSummon* eye = pilot->SummonCreature(NPC_XHUDAGGAB, { -208.8f, -1494.8f, 151.0f, 4.64f },
                    TEMPSUMMON_TIMED_DESPAWN, 9000, 0, true))
                {
                    eye->SetDisableGravity(true);
                    eye->SetFacingToObject(me);
                    JadeForest::Talk(pilot, eye, 68518);
                    // The beam hits only this aircraft. Its unfiltered area
                    // would also hit the passenger and other flights.
                    if (Aura* beam = eye->AddAura(SPELL_EYE_BEAM, me))
                        beam->SetDuration(3000);
                }
            _stage = POINT_BAIL_OUT;
            _start = 600;
        }
        else if (id == POINT_BAIL_OUT)
        {
            _stage = POINT_LAND;
            _start = 200;
        }
        else if (id == POINT_LAND)
        {
            _landed = true;
            if (Player* pilot = Pilot())
            {
                if (Needs(pilot, QUEST_ONWARD_AND_INWARD))
                    pilot->KilledMonsterCredit(NPC_VILLAGE_CREDIT);
                pilot->ExitVehicle();
            }
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_start)
            return;
        if (_start > diff)
        {
            _start -= diff;
            return;
        }

        _start = 0;
        Player* player = Pilot();
        if (!player)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (_stage == POINT_ATTACK)
        {
            me->SetWalk(false);
            me->SetSpeedRate(MOVE_RUN, 4.0f);
            me->SetSpeedRate(MOVE_FLIGHT, 4.0f);
            Position const path[] =
            {
                me->GetPosition(), { -81.4f, -1433.0f, 151.0f }, { -128.3f, -1409.0f, 166.0f },
                { -162.9f, -1452.4f, 174.0f }, { -195.7f, -1544.2f, 174.8f }
            };
            me->GetMotionMaster()->MoveSmoothPath(POINT_ATTACK, path, std::size(path), false, true);
        }
        else if (_stage == POINT_BAIL_OUT)
        {
            Position const path[] = { me->GetPosition(), { -226.1f, -1613.5f, 153.2f }, { -269.2f, -1711.9f, 133.8f } };
            me->GetMotionMaster()->MoveSmoothPath(POINT_BAIL_OUT, path, std::size(path), false, true);
        }
        else
        {
            // Keep the passenger on the same transport through the transition.
            me->CastSpell(me, SPELL_WRECKAGE, true);
            me->SetDisplayId(11686);
            player->CastSpell(player, SPELL_PARACHUTE_PACK, true);
            player->CastSpell(player, SPELL_GUNSHIP_PARACHUTE, true);
            me->SetSpeedRate(MOVE_RUN, 1.65f);
            me->SetSpeedRate(MOVE_FLIGHT, 1.65f);
            Position const path[] =
            {
                me->GetPosition(), { -285.8f, -1743.8f, 115.1f }, { -300.0f, -1762.6f, 93.0f },
                { -299.3f, -1775.0f, 61.75f }
            };
            me->GetMotionMaster()->MoveSmoothPath(POINT_LAND, path, std::size(path), false, true);
        }
    }

private:
    enum Points { POINT_ATTACK = 1, POINT_BAIL_OUT, POINT_LAND };

    Player* Pilot() const
    {
        if (Vehicle* kit = me->GetVehicleKit())
            if (Unit* passenger = kit->GetPassenger(0))
                return passenger->ToPlayer();
        return nullptr;
    }

    uint32 _start = 0;
    uint32 _stage = POINT_ATTACK;
    bool _landed = false;
};

struct npc_jade_rogers_village : public ScriptedAI
{
    explicit npc_jade_rogers_village(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (Needs(player, QUEST_ONWARD_AND_INWARD) && player->IsAlive() && me->IsWithinDistInMap(player, 12.0f))
            player->KilledMonsterCredit(NPC_VILLAGE_CREDIT);
    }
};

class player_jade_twinspire : public PlayerScript
{
public:
    player_jade_twinspire() : PlayerScript("player_jade_twinspire") { }

    void OnQuestStatusChange(Player* player, uint32 quest) override
    {
        if (!player->IsInWorld() || player->GetMapId() != 870)
            return;

        if (quest == QUEST_FALL_OF_GATRUL && player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE)
            After(player, 800, &AfterBattle);
        else if (quest == QUEST_ONWARD_AND_INWARD && player->GetQuestRewardStatus(quest))
            After(player, 500, &Audience);
    }

private:
    static void AfterBattle(Player* player)
    {
        Creature* rell = player->FindNearestCreature(NPC_TWINSPIRE_RELL, 95.0f);
        if (!rell)
            return;
        TempSummon* zhu = player->SummonCreature(NPC_TWINSPIRE_TARAN_ZHU, { -36.9f, -1443.5f, 138.5f, 0.0f },
            TEMPSUMMON_TIMED_DESPAWN, 72000, 0, true);
        if (!zhu)
            return;
        zhu->GetMotionMaster()->MovePoint(1, -31.0f, -1446.0f, 138.5f);
        Line(player, rell, 67705, 1500);
        Line(player, zhu, 67706, 5700);
        Line(player, zhu, 68486, 14200);
        Line(player, rell, 67707, 19800);
        Line(player, rell, 68485, 23200);
        Line(player, zhu, 67708, 28000);
        Line(player, rell, 67709, 34500);
        Line(player, zhu, 67710, 40800);
        Line(player, zhu, 67817, 47600);
        Line(player, zhu, 67818, 53000);
        After(player, 61000, [guid = zhu->GetGUID()](Player* visitor)
        {
            if (Creature* actor = ObjectAccessor::GetCreature(*visitor, guid))
                actor->GetMotionMaster()->MovePoint(2, -76.0f, -1447.0f, 128.1f);
        });
    }

    static void Audience(Player* player)
    {
        Creature* rogers = player->FindNearestCreature(NPC_ADMIRAL_ROGERS, 20.0f);
        if (!rogers)
            return;

        TempSummon* zhu = FindCompanion(player, NPC_TARAN_ZHU_TOWN);
        if (!zhu)
            zhu = player->SummonCreature(NPC_TARAN_ZHU_TOWN, { -461.6f, -1900.1f, 53.4f, 1.35f },
                TEMPSUMMON_TIMED_DESPAWN, 45000, 0, true);

        if (zhu)
        {
            Line(player, rogers, 67711, 500);
            Line(player, zhu, 67712, 6200);
            Line(player, zhu, 67713, 13800);
            Line(player, zhu, 67714, 22300);
            After(player, 29200, [guid = zhu->GetGUID()](Player* visitor)
            {
                if (Creature* actor = ObjectAccessor::GetCreature(*visitor, guid))
                {
                    actor->SetCanFly(true);
                    actor->SetDisableGravity(true);
                    actor->GetMotionMaster()->MovePoint(2, -150.0f, -1880.0f, 174.0f, false);
                    actor->DespawnOrUnsummon(13000);
                }
            });
        }
    }
};

// The White Pawn and The Missing Admiral

namespace
{
    enum VanguardQuests
    {
        QUEST_WHITE_PAWN      = 29555,
        QUEST_HOZEN_ENEMIES   = 29556,
        QUEST_MISSING_ADMIRAL = 29553
    };

    enum VanguardCreatures
    {
        NPC_CLUE_CREDIT   = 55161,
        NPC_BOLD_KARASSHI = 55196
    };

    struct Inspection
    {
        uint32 Entry;
        uint32 Text;
        bool Royal;
    };

    Inspection const Evidence[] =
    {
        { 55168, 870010, true  }, // Alliance Bodyguard
        { 55155, 870011, true  }, // Fine Leather Journal
        { 55167, 870012, true  }, // Alliance Banner
        { 55173, 870013, false }, // Horde Seadog
        { 55174, 870014, false }, // Naval Map
        { 55175, 870015, false }, // Alliance Cannon
        { 55176, 870016, false }  // Alliance Orders
    };
}

class npc_jade_vanguard_clue : public CreatureScript
{
public:
    npc_jade_vanguard_clue() : CreatureScript("npc_jade_vanguard_clue") { }

    bool OnGossipHello(Player* player, Creature* clue) override
    {
        for (Inspection const& item : Evidence)
            if (clue->GetEntry() == item.Entry)
            {
                SendGossipMenuFor(player, item.Text, clue);
                if (item.Royal && Needs(player, QUEST_WHITE_PAWN) && !player->GetReqKillOrCastCurrentCount(QUEST_WHITE_PAWN, item.Entry))
                {
                    player->KilledMonsterCredit(item.Entry);
                    player->KilledMonsterCredit(NPC_CLUE_CREDIT);
                }
                return true;
            }

        return false;
    }
};

class quest_jade_vanguard : public QuestScript
{
public:
    quest_jade_vanguard() : QuestScript("quest_jade_vanguard") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus /*oldStatus*/, QuestStatus status) override
    {
        if (player->GetMapId() != 870 || !player->IsInWorld())
            return;

        if (quest->GetQuestId() == QUEST_MISSING_ADMIRAL)
        {
            if (status == QUEST_STATUS_REWARDED)
                Line(player, player->FindNearestCreature(NPC_BOLD_KARASSHI, 20.0f), 57950, 700);
            return;
        }

        if (status == QUEST_STATUS_COMPLETE)
        {
            uint32 other = quest->GetQuestId() == QUEST_WHITE_PAWN ? QUEST_HOZEN_ENEMIES : QUEST_WHITE_PAWN;
            if (player->GetQuestStatus(other) == QUEST_STATUS_COMPLETE || player->GetQuestRewardStatus(other))
                Line(player, player->FindNearestCreature(NPC_NODD, 85.0f), 67491, 400);
        }
        else if (status == QUEST_STATUS_REWARDED && quest->GetQuestId() == QUEST_WHITE_PAWN)
            Line(player, player->FindNearestCreature(NPC_NODD, 20.0f), 58269, 400);
    }
};

// Slingtail Pits

namespace
{
    enum SlingtailQuests
    {
        QUEST_FREEING_OUR_BROTHERS = 29559,
        QUEST_KUNG_DIN             = 29759
    };

    enum SlingtailCreatures
    {
        NPC_JINYU_PRISONER    = 55201,
        NPC_ALLIANCE_PRISONER = 55490,
        NPC_KUNG_DIN          = 59037
    };

    enum SlingtailSpells
    {
        SPELL_POUNCE         = 116481,
        SPELL_MAKE_VEHICLE   = 116480,
        SPELL_RIDE_PLAYER    = 116489,
        SPELL_RAVAGE         = 116487,
        SPELL_FIGHT_FOR_LIFE = 116504
    };

    Creature* Prisoner(GameObject* cage)
    {
        if (!cage || cage->GetEntry() != 209586 || cage->getLootState() != GO_READY)
            return nullptr;

        for (uint32 entry : { NPC_JINYU_PRISONER, NPC_ALLIANCE_PRISONER })
            if (Creature* captive = cage->FindNearestCreature(entry, 2.0f))
                if (captive->GetStandState() == UNIT_STAND_STATE_SIT)
                    return captive;

        return nullptr;
    }
}

// The item casts Opening. Let the core check the lock, consume the key and
// animate the cage. Its area effect must not free a second nearby prisoner.
class spell_jade_bamboo_key : public SpellScript
{
    PrepareSpellScript(spell_jade_bamboo_key);

    SpellCastResult CheckCage()
    {
        return Needs(GetCaster()->ToPlayer(), QUEST_FREEING_OUR_BROTHERS) && Prisoner(GetExplTargetGObj()) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Release(SpellEffIndex /*index*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* captive = Prisoner(GetHitGObj());
        if (!Needs(player, QUEST_FREEING_OUR_BROTHERS) || !captive)
            return;

        captive->SetStandState(UNIT_STAND_STATE_STAND);
        Talk(player, captive, captive->GetEntry() == NPC_JINYU_PRISONER ? urand(53948, 53952) : urand(53953, 53957));
        captive->SetWalk(false);
        captive->DespawnOrUnsummon(6000);
        After(player, 1200, [guid = captive->GetGUID()](Player* owner)
        {
            if (Creature* prisoner = ObjectAccessor::GetCreature(*owner, guid))
                prisoner->GetMotionMaster()->MovePoint(1, prisoner->GetNearPosition(18.0f, 0.0f));
        });
        player->KilledMonsterCredit(NPC_JINYU_PRISONER);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_bamboo_key::CheckCage);
        OnEffectHitTarget += SpellEffectFn(spell_jade_bamboo_key::Release, EFFECT_0, SPELL_EFFECT_OPEN_LOCK);
    }
};

struct npc_jade_kung_din : public ScriptedAI
{
    explicit npc_jade_kung_din(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        ReleaseVictim();
        _events.Reset();
    }

    void EnterCombat(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_POUNCE, 4200);
    }

    void JustDied(Unit* /*killer*/) override
    {
        ReleaseVictim();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_victim.IsEmpty())
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _victim);
            if (!Needs(player, QUEST_KUNG_DIN) || !player->IsAlive())
            {
                ReleaseVictim();
                _events.Reset();
                EnterEvadeMode();
                return;
            }
        }
        else if (!UpdateVictim())
            return;

        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case EVENT_POUNCE:
            {
                Player* player = me->GetVictim() ? me->GetVictim()->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
                if (!Needs(player, QUEST_KUNG_DIN) || !player->IsAlive() || player->GetVehicle() || player->GetVehicleKit() ||
                    !me->IsWithinDistInMap(player, 12.0f))
                {
                    _events.ScheduleEvent(EVENT_POUNCE, 3000);
                    break;
                }

                _victim = player->GetGUID();
                me->StopMoving();
                DoCast(player, SPELL_POUNCE, true);
                if (!player->HasAura(SPELL_MAKE_VEHICLE, me->GetGUID()))
                    DoCast(player, SPELL_MAKE_VEHICLE, true);
                _events.ScheduleEvent(EVENT_GRAB, 150);
                break;
            }
            case EVENT_GRAB:
                if (Player* player = ObjectAccessor::GetPlayer(*me, _victim))
                    if (player->HasAura(SPELL_MAKE_VEHICLE, me->GetGUID()) && player->GetVehicleKit())
                        DoCast(player, SPELL_RIDE_PLAYER, true);
                _events.ScheduleEvent(EVENT_RAVAGE, 350);
                break;
            case EVENT_RAVAGE:
                if (Player* player = ObjectAccessor::GetPlayer(*me, _victim))
                    if (me->GetVehicleBase() == player)
                    {
                        JadeForest::Talk(player, me, 59814, CHAT_MSG_RAID_BOSS_EMOTE);
                        DoCastSelf(SPELL_RAVAGE, true);
                        DoCastSelf(SPELL_FIGHT_FOR_LIFE, true);
                        _events.ScheduleEvent(EVENT_RELEASE, 5600);
                        break;
                    }
                // A dismount or a failed boarding must not leave the victim stunned.
                [[fallthrough]];
            case EVENT_RELEASE:
                ReleaseVictim();
                if (Unit* victim = me->GetVictim())
                    me->GetMotionMaster()->MoveChase(victim);
                _events.ScheduleEvent(EVENT_POUNCE, 12000);
                break;
            default:
                break;
        }

        if (_victim.IsEmpty())
            DoMeleeAttackIfReady();
    }

private:
    void ReleaseVictim()
    {
        if (_victim.IsEmpty())
            return;

        me->RemoveAurasDueToSpell(SPELL_RAVAGE);
        if (Player* player = ObjectAccessor::GetPlayer(*me, _victim))
        {
            player->RemoveAurasDueToSpell(SPELL_FIGHT_FOR_LIFE, me->GetGUID());
            player->RemoveAurasDueToSpell(SPELL_RIDE_PLAYER, me->GetGUID());
            player->RemoveAurasDueToSpell(SPELL_MAKE_VEHICLE, me->GetGUID());
        }
        _victim.Clear();
    }

    enum Events
    {
        EVENT_POUNCE = 1,
        EVENT_GRAB,
        EVENT_RAVAGE,
        EVENT_RELEASE
    };

    EventMap _events;
    ObjectGuid _victim;
};

class spell_jade_fight_for_your_life : public SpellScript
{
    PrepareSpellScript(spell_jade_fight_for_your_life);

    SpellCastResult CheckAttacker()
    {
        Player* player = GetCaster()->ToPlayer();
        if (Needs(player, QUEST_KUNG_DIN) && player->GetVehicleKit())
            if (Unit* attacker = player->GetVehicleKit()->GetPassenger(0))
                if (attacker->GetEntry() == NPC_KUNG_DIN && player->HasAura(SPELL_FIGHT_FOR_LIFE, attacker->GetGUID()))
                    return SPELL_CAST_OK;
        return SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_fight_for_your_life::CheckAttacker);
    }
};

// Jailbreak

namespace
{
    enum JailbreakCreatures
    {
        NPC_KARASSHI_ESCAPE       = 55387,
        NPC_TAYLOR_ESCAPE         = 59043,
        NPC_KARASSHI_VILLAGE      = 59067,
        NPC_JAILBREAK_RELL        = 59068,
        NPC_JAILBREAK_SULLY       = 59069,
        NPC_JAILBREAK_MISHKA      = 59070,
        NPC_JAILBREAK_POOLWATCHER = 55793
    };

    constexpr uint32 QUEST_JAILBREAK = 29562;
    constexpr uint32 SPELL_ESCAPE = 103592;
    constexpr uint32 PHASE_TRUCE = 898;

    Position const EscapeRoute[] =
    {
        { -186.2f, -2333.4f, 35.94f }, { -185.0f, -2336.0f, 35.25f }, { -178.0f, -2341.0f, 33.33f },
        { -177.0f, -2351.0f, 32.72f }, { -171.0f, -2365.0f, 33.85f },
        { -167.5f, -2371.6f, 33.98f }, { -161.0f, -2384.0f, 30.83f },
        { -159.0f, -2392.3f, 28.22f }, { -155.0f, -2409.0f, 27.02f },
        { -151.7f, -2418.0f, 25.38f }, { -147.0f, -2431.0f, 20.78f },
        { -146.4f, -2441.6f, 19.81f },
        { -146.0f, -2450.0f, 16.84f }, { -142.0f, -2461.0f, 12.93f },
        { -141.0f, -2476.0f, 7.74f },  { -139.0f, -2491.0f, 2.58f },
        { -138.0f, -2503.0f, 0.1f },   { -138.0f, -2514.0f, 0.02f },
        { -138.0f, -2524.0f, 0.02f },  { -143.0f, -2533.0f, 1.15f },
        { -145.5f, -2540.4f, 0.02f },  { -149.0f, -2551.0f, 1.03f },
        { -154.9f, -2557.9f, 0.02f },  { -160.0f, -2564.0f, 0.8f },
        { -164.0f, -2578.0f, 1.86f },  { -162.8f, -2586.6f, 2.2f },
        { -162.0f, -2592.0f, 1.23f },  { -161.2f, -2597.4f, 0.02f },
        { -158.0f, -2619.0f, 0.02f },
        { -158.0f, -2641.0f, 0.02f },  { -151.0f, -2663.0f, 1.23f }
    };

    void Escape(Player* player)
    {
        if (!Needs(player, QUEST_JAILBREAK))
            return;

        // The summon chain uses the two cage positions from spell_target_position.
        player->CastSpell(player, SPELL_ESCAPE, true);
        After(player, 300, [](Player* rescuer)
        {
            TempSummon* karasshi = FindCompanion(rescuer, NPC_KARASSHI_ESCAPE);
            TempSummon* taylor = FindCompanion(rescuer, NPC_TAYLOR_ESCAPE);
            if (karasshi)
                karasshi->DespawnOrUnsummon(70000);
            if (taylor)
                taylor->DespawnOrUnsummon(69000);
            if (!karasshi || !taylor)
                return;

            taylor->SetStandState(UNIT_STAND_STATE_SLEEP);
            karasshi->GetMotionMaster()->MoveJump(-186.2f, -2333.4f, 35.94f, 4.0f, 3.0f);
            Line(rescuer, karasshi, 53796, 700);
            Line(rescuer, karasshi, 58025, 7600);

            ObjectGuid carrier = karasshi->GetGUID();
            After(rescuer, 2000, [carrier, rider = taylor->GetGUID()](Player* owner)
            {
                if (Creature* leader = ObjectAccessor::GetCreature(*owner, carrier))
                    if (Creature* admiral = ObjectAccessor::GetCreature(*owner, rider))
                        admiral->EnterVehicle(leader, 0);
            });
            After(rescuer, 13000, [carrier](Player* owner)
            {
                if (Creature* leader = ObjectAccessor::GetCreature(*owner, carrier))
                    leader->GetMotionMaster()->MoveSmoothPath(1, EscapeRoute, std::size(EscapeRoute));
            });
            After(rescuer, 48500, [carrier](Player* owner)
            {
                if (ObjectAccessor::GetCreature(*owner, carrier))
                    Talk(owner, owner->FindNearestCreature(NPC_JAILBREAK_POOLWATCHER, 45.0f), 58035);
            });
        });
    }

    void Disarm(Player* player)
    {
        for (uint32 entry : { NPC_KARASSHI_VILLAGE, NPC_JAILBREAK_RELL, NPC_JAILBREAK_SULLY, NPC_JAILBREAK_MISHKA })
            if (TempSummon* actor = FindCompanion(player, entry))
                actor->SetSheath(SHEATH_STATE_UNARMED);
    }

    void Standoff(Player* player)
    {
        // The 7.3.5 reward spell 113087 already summons all four actors for
        // this player. Hide their questgiver counterparts during the exchange.
        TempSummon* karasshi = FindCompanion(player, NPC_KARASSHI_VILLAGE);
        TempSummon* rell = FindCompanion(player, NPC_JAILBREAK_RELL);
        TempSummon* sully = FindCompanion(player, NPC_JAILBREAK_SULLY);
        TempSummon* mishka = FindCompanion(player, NPC_JAILBREAK_MISHKA);
        for (TempSummon* actor : { karasshi, rell, sully, mishka })
            if (actor)
                actor->DespawnOrUnsummon(41300);
        if (!karasshi || !rell || !sully || !mishka)
            return;

        PhasingHandler::RemovePhase(player, PHASE_TRUCE, true);
        for (TempSummon* actor : { rell, sully, mishka })
        {
            actor->SetWalk(false);
            actor->SetSheath(SHEATH_STATE_MELEE);
            actor->CastSpell(actor, 1784, true); // Stealth
        }

        karasshi->SetSheath(SHEATH_STATE_MELEE);
        karasshi->SetFacingToObject(rell);
        rell->GetMotionMaster()->MovePoint(1, -159.2f, -2662.6f, 1.1f);
        sully->GetMotionMaster()->MovePoint(1, -157.3f, -2659.7f, 1.2f);
        mishka->GetMotionMaster()->MovePoint(1, -154.7f, -2659.4f, 1.2f);
        Line(player, karasshi, 58013, 1000);
        After(player, 4800, [](Player* listener)
        {
            for (uint32 entry : { NPC_JAILBREAK_RELL, NPC_JAILBREAK_SULLY, NPC_JAILBREAK_MISHKA })
                if (TempSummon* agent = FindCompanion(listener, entry))
                {
                    agent->RemoveAurasDueToSpell(1784);
                    if (TempSummon* defender = FindCompanion(listener, NPC_KARASSHI_VILLAGE))
                        agent->SetFacingToObject(defender);
                }
        });
        Line(player, sully, 58020, 5400);
        Line(player, karasshi, 58014, 8300);
        Line(player, mishka, 58019, 12800);
        Line(player, rell, 58017, 15800);
        Line(player, karasshi, 61289, 21900);
        After(player, 24300, &Disarm);
        Line(player, karasshi, 58015, 27100);
        Line(player, karasshi, 58016, 31500);
        Line(player, karasshi, 61153, 36900);
        After(player, 41400, [](Player* listener) { PhasingHandler::OnAreaChange(listener); });
    }
}

// Abandoning the quest restores the cages before the quest script runs.
// Check from the summon so a phase change cannot hide it from cleanup.
struct npc_jade_escapee : public PassiveAI
{
    explicit npc_jade_escapee(Creature* creature) : PassiveAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (TempSummon* escapee = me->ToTempSummon())
        {
            Player* owner = ObjectAccessor::GetPlayer(*me, escapee->GetSummonerGUID());
            if (!owner || (owner->GetQuestStatus(QUEST_JAILBREAK) != QUEST_STATUS_COMPLETE && !Needs(owner, QUEST_JAILBREAK)))
                escapee->UnSummon();
        }
    }
};

class quest_jade_jailbreak : public QuestScript
{
public:
    quest_jade_jailbreak() : QuestScript("quest_jade_jailbreak") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus status) override
    {
        if (status == QUEST_STATUS_INCOMPLETE)
            After(player, 300, &Escape);
        else if (status == QUEST_STATUS_REWARDED)
            After(player, 500, &Standoff);
    }
};

// Pearlfin Village and the Spirits of the Water

namespace
{
    enum PearlfinQuests
    {
        QUEST_PEARLFIN_SITUATION = 29883,
        QUEST_ROAD_RATIONS       = 29885,
        QUEST_FAMILY_HEIRLOOMS   = 29762,
        QUEST_ELDERS_INSTRUMENTS = 29887,
        QUEST_SPIRITS_OF_WATER   = 29894
    };

    enum PearlfinCreatures
    {
        NPC_FUJIN               = 59058,
        NPC_OT_TEMMDO           = 56693,
        NPC_SHARPFIN            = 56690,
        NPC_KARASSHI            = 56222,
        NPC_PEARLFIN_RELL       = 66949,
        NPC_RELL_SCOUT          = 56364,
        NPC_SULLY_SCOUT         = 56365,
        NPC_PEARLFIN_LITTLE_LU  = 56363,
        NPC_TAYLOR              = 66379,
        NPC_PEARLFIN_ROGERS     = 66369,
        NPC_PEARLFIN_GYROCOPTER = 66370,
        NPC_SKYFIRE             = 66642,
        NPC_VILLAGER            = 59348,
        NPC_WATERSPEAKER        = 56398,
        NPC_STAFF               = 56271,
        NPC_RASSHAROM           = 54894,
        NPC_JINYU_WARRIOR       = 56399,
        NPC_HOZEN_WARRIOR       = 55511,
        NPC_VISION_PLAYER       = 59174,
        NPC_ALLIANCE_FLAG       = 59176
    };

    enum PearlfinSpells
    {
        SPELL_SUMMON_ELDER    = 105938,
        SPELL_SUMMON_WARRIORS = 105940,
        SPELL_SUMMON_SPIRIT   = 105941,
        SPELL_SUMMON_STAFF    = 105975,
        SPELL_STAFF           = 105970,
        SPELL_WATERY_RIFT     = 105994,
        SPELL_WATERSPEAKING   = 106001,
        SPELL_SUMMON_PLAYER   = 106004,
        SPELL_SUMMON_FLAG     = 106007,
        SPELL_COPY_WEAPON     = 41055
    };

    constexpr uint32 PHASE_AT_POOL = 902;
    constexpr uint32 ITEM_HEIRLOOM = 79811;

    struct Villager
    {
        uint32 Entry;
        uint32 Menu;
        uint32 Text;
        uint32 Reply;
    };

    Villager const Interviews[] =
    {
        { NPC_FUJIN,     53003, 870020, 58055 },
        { NPC_OT_TEMMDO, 53004, 870021, 58057 },
        { NPC_SHARPFIN,  53005, 870022, 58063 },
        { NPC_LUSSHAN,   53006, 870023, 58066 }
    };

    void Scout(Player* player, Creature* agent)
    {
        Position const path[] =
        {
            agent->GetPosition(), { -158.0f, -2641.0f, 0.02f }, { -158.0f, -2619.0f, 0.02f }, { -162.0f, -2592.0f, 1.23f },
            { -164.0f, -2578.0f, 1.86f }, { -160.0f, -2564.0f, 0.8f }, { -149.0f, -2551.0f, 1.03f }
        };
        agent->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path));
        if (agent->GetEntry() == NPC_PEARLFIN_LITTLE_LU)
            Talk(player, agent, 55003);
    }

    void SendScouts(Player* player)
    {
        // These are private copies. The questgivers at the shore remain
        // available to other players still delivering the two requests.
        Creature* karasshi = player->FindNearestCreature(NPC_KARASSHI, 45.0f);
        Creature* rell = Actor(player, NPC_RELL_SCOUT, { -161.36f, -2662.83f, 1.12f, 0.21f }, 99000);
        Creature* sully = Actor(player, NPC_SULLY_SCOUT, { -157.1f, -2649.7f, 0.2f, 4.5f }, 99500);
        Creature* lu = Actor(player, NPC_PEARLFIN_LITTLE_LU, { -151.6f, -2666.5f, 1.46f, 2.17f }, 103000);
        Creature* taylor = Actor(player, NPC_TAYLOR, { -153.9f, -2662.66f, 1.04f, 3.06f }, 106000);
        Creature* ship = Actor(player, NPC_SKYFIRE, { -205.29f, -2627.22f, 87.48f, 0.0f }, 64000);
        Creature* gyro = Actor(player, NPC_PEARLFIN_GYROCOPTER, { -174.49f, -2585.53f, 39.28f, 4.6f }, 54000, 2458);
        Creature* rogers = Actor(player, NPC_PEARLFIN_ROGERS, { -174.49f, -2585.53f, 39.28f, 4.6f }, 53000);
        if (!gyro || !rogers || !taylor)
            return;

        if (ship)
        {
            ship->SetDisableGravity(true);
            ship->SetCanFly(true);
            ship->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            Perform(player, ship, 48000, [](Player*, Creature* skyfire)
            {
                skyfire->SetSpeedRate(MOVE_FLIGHT, 3.0f);
                skyfire->GetMotionMaster()->MovePoint(1, 119.0f, -2627.22f, 122.0f, false);
            });
        }

        gyro->SetDisableGravity(true);
        gyro->SetCanFly(true);
        gyro->SetSpeedRate(MOVE_FLIGHT, 1.9f);
        gyro->SetSpeedRate(MOVE_RUN, 1.9f);
        rogers->EnterVehicle(gyro, 0);
        Perform(player, gyro, 500, [](Player*, Creature* aircraft)
        {
            Position const approach[] =
            {
                aircraft->GetPosition(), { -171.5f, -2613.0f, 18.0f },
                { -166.0f, -2640.0f, 7.1f }, { -165.0f, -2654.0f, 0.65f }
            };
            aircraft->GetMotionMaster()->MoveSmoothPath(1, approach, std::size(approach), false, true);
        });
        Perform(player, rogers, 7900, [](Player*, Creature* admiral)
        {
            admiral->ExitVehicle();
        });
        Perform(player, rogers, 8700, [](Player*, Creature* admiral)
        {
            Position const walk[] = { admiral->GetPosition(), { -160.0f, -2659.0f, 1.1f }, { -156.5f, -2661.9f, 1.13f } };
            admiral->GetMotionMaster()->MoveSmoothPath(1, walk, std::size(walk), true);
        });
        Line(player, rogers, 67503, 11500);
        Line(player, taylor, 67508, 14300);
        Line(player, rogers, 67504, 18000);
        Line(player, taylor, 67509, 20200);
        Line(player, rogers, 67505, 21300);
        Line(player, taylor, 67510, 26400);
        Perform(player, rogers, 31500, [](Player*, Creature* admiral) { admiral->HandleEmoteCommand(EMOTE_ONESHOT_LAUGH); });
        Line(player, rogers, 67506, 32600);
        Perform(player, rogers, 36900, [](Player*, Creature* admiral)
        {
            admiral->GetMotionMaster()->MovePoint(2, -164.0f, -2654.0f, 0.52f, false);
        });
        Perform(player, rogers, 41100, [](Player* owner, Creature* admiral)
        {
            if (Creature* aircraft = FindCompanion(owner, NPC_PEARLFIN_GYROCOPTER))
                admiral->EnterVehicle(aircraft, 0);
        });
        Line(player, rogers, 67507, 41500);
        Line(player, taylor, 67511, 44900);
        Perform(player, gyro, 45500, [](Player*, Creature* aircraft)
        {
            aircraft->GetMotionMaster()->MovePoint(2, -173.0f, -2597.9f, 75.0f, false);
        });
        Perform(player, taylor, 46200, [](Player*, Creature* admiral) { admiral->HandleEmoteCommand(EMOTE_ONESHOT_SALUTE); });
        Line(player, taylor, 67512, 47000);
        Line(player, taylor, 67513, 49500);
        Line(player, taylor, 67514, 53400);
        Line(player, rell, 54972, 58800);
        Line(player, karasshi, 54977, 62600);
        Line(player, karasshi, 54979, 67300);
        Line(player, lu, 54985, 69700);
        Line(player, karasshi, 54981, 72000);
        Line(player, rell, 54973, 76200);
        Perform(player, rell, 80200, [](Player* owner, Creature* officer)
        {
            if (officer->IsWithinDistInMap(owner, 60.0f))
                officer->Whisper(54976, owner);
        });
        Perform(player, rell, 85000, &Scout);
        Perform(player, sully, 86000, &Scout);
        Perform(player, lu, 88500, &Scout);
    }

    bool AtPool(Player* player)
    {
        return Needs(player, QUEST_SPIRITS_OF_WATER) && player->IsAlive() &&
            player->IsWithinDist3d(-211.0f, -2641.0f, 0.0f, 42.0f);
    }

    void EndPearlfinVision(Player* player)
    {
        for (uint32 entry : { NPC_STAFF, NPC_RASSHAROM, NPC_HOZEN_WARRIOR, NPC_JINYU_WARRIOR,
            NPC_VISION_PLAYER, NPC_ALLIANCE_FLAG, NPC_WATERSPEAKER })
            if (TempSummon* actor = FindCompanion(player, entry))
                actor->UnSummon();

        player->RemoveAurasDueToSpell(SPELL_SUMMON_ELDER);
        PhasingHandler::OnAreaChange(player);
    }

    void Fight(Creature* attacker, Creature* victim)
    {
        if (!attacker || !victim)
            return;

        attacker->SetFacingToObject(victim);
        victim->SetFacingToObject(attacker);
        attacker->SetSheath(SHEATH_STATE_MELEE);
        attacker->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);
        victim->HandleEmoteCommand(EMOTE_ONESHOT_WOUND);
    }
}

// The spell supplies the personal actors and the first objective. The
// second one requires watching the vision, including the flag at the end.
struct npc_jade_waterspeaker : public PassiveAI
{
    explicit npc_jade_waterspeaker(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        _owner = summoner->GetGUID();
        me->DespawnOrUnsummon(55000);
        _events.ScheduleEvent(1, 400);
    }

    void UpdateAI(uint32 diff) override
    {
        Player* owner = ObjectAccessor::GetPlayer(*me, _owner);
        if (!owner || !AtPool(owner))
        {
            if (owner)
                EndPearlfinVision(owner);
            me->DespawnOrUnsummon();
            return;
        }

        _events.Update(diff);
        while (uint32 step = _events.ExecuteEvent())
        {
            switch (step)
            {
                case 1:
                    PhasingHandler::RemovePhase(owner, PHASE_AT_POOL, true);
                    JadeForest::Talk(owner, me, 58129);
                    owner->CastSpell(owner, SPELL_SUMMON_STAFF, true);
                    _events.ScheduleEvent(2, 2400);
                    break;
                case 2:
                    me->CastSpell(me, SPELL_WATERSPEAKING, true);
                    if (Creature* staff = FindCompanion(owner, NPC_STAFF))
                        staff->CastSpell(staff, SPELL_STAFF, true);
                    JadeForest::Talk(owner, me, 55045);
                    Line(owner, me, 55046, 2300);
                    Line(owner, me, 55047, 5300);
                    Line(owner, me, 55048, 8000);
                    _events.ScheduleEvent(3, 10400);
                    break;
                case 3:
                    owner->CastSpell(owner, SPELL_SUMMON_SPIRIT, true);
                    _events.ScheduleEvent(4, 800);
                    break;
                case 4:
                    if (Creature* spirit = FindCompanion(owner, NPC_RASSHAROM))
                    {
                        spirit->CastSpell(spirit, SPELL_WATERY_RIFT, true);
                        spirit->SetFacingToObject(me);
                        JadeForest::Talk(owner, spirit, 55032);
                        Line(owner, spirit, 55033, 5900);
                        Line(owner, spirit, 55034, 10800);
                        Line(owner, spirit, 55035, 17700);
                    }
                    _events.ScheduleEvent(5, 3000);
                    break;
                case 5:
                    owner->CastSpell(owner, SPELL_SUMMON_WARRIORS, true);
                    _events.ScheduleEvent(6, 1200);
                    break;
                case 6:
                    Fight(FindCompanion(owner, NPC_JINYU_WARRIOR), FindCompanion(owner, NPC_HOZEN_WARRIOR));
                    _events.ScheduleEvent(7, 2700);
                    break;
                case 7:
                    Fight(FindCompanion(owner, NPC_HOZEN_WARRIOR), FindCompanion(owner, NPC_JINYU_WARRIOR));
                    _events.ScheduleEvent(8, 1100);
                    break;
                case 8:
                    if (Creature* warrior = FindCompanion(owner, NPC_JINYU_WARRIOR))
                        warrior->SetStandState(UNIT_STAND_STATE_DEAD);
                    _events.ScheduleEvent(9, 4500);
                    break;
                case 9:
                    owner->CastSpell(owner, SPELL_SUMMON_PLAYER, true);
                    _events.ScheduleEvent(10, 400);
                    break;
                case 10:
                    if (Creature* image = FindCompanion(owner, NPC_VISION_PLAYER))
                    {
                        owner->CastSpell(image, SPELL_CLONE, true);
                        owner->CastSpell(image, SPELL_COPY_WEAPON, true);
                        image->SetWalk(true);
                        image->GetMotionMaster()->MovePoint(1, -213.7f, -2641.7f, -0.24f);
                    }
                    _events.ScheduleEvent(11, 6700);
                    break;
                case 11:
                    Fight(FindCompanion(owner, NPC_VISION_PLAYER), FindCompanion(owner, NPC_HOZEN_WARRIOR));
                    _events.ScheduleEvent(12, 900);
                    break;
                case 12:
                    if (Creature* hozen = FindCompanion(owner, NPC_HOZEN_WARRIOR))
                        hozen->SetStandState(UNIT_STAND_STATE_DEAD);
                    owner->CastSpell(owner, SPELL_SUMMON_FLAG, true);
                    _events.ScheduleEvent(13, 4100);
                    break;
                case 13:
                    JadeForest::Talk(owner, me, 55049);
                    _events.ScheduleEvent(14, 4800);
                    break;
                case 14:
                    owner->KilledMonsterCredit(NPC_RASSHAROM);
                    EndPearlfinVision(owner);
                    return;
            }
        }
    }

private:
    ObjectGuid _owner;
    EventMap _events;
};

class npc_jade_pearlfin_village : public CreatureScript
{
public:
    npc_jade_pearlfin_village() : CreatureScript("npc_jade_pearlfin_village") { }

    bool OnGossipHello(Player* player, Creature* villager) override
    {
        if (villager->GetEntry() == NPC_LUSSHAN && AtPool(player))
        {
            if (!FindCompanion(player, NPC_WATERSPEAKER))
                AddGossipItemFor(player, 53007, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
            SendGossipMenuFor(player, 870024, villager);
            return true;
        }

        for (Villager const& npc : Interviews)
            if (npc.Entry == villager->GetEntry())
            {
                if (villager->IsQuestGiver())
                    player->PrepareQuestMenu(villager->GetGUID());
                if (Needs(player, QUEST_PEARLFIN_SITUATION) && !player->GetReqKillOrCastCurrentCount(QUEST_PEARLFIN_SITUATION, npc.Entry))
                    AddGossipItemFor(player, npc.Menu, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
                if (villager->IsVendor())
                    AddGossipItemFor(player, 0, 1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_TRADE);
                SendGossipMenuFor(player, npc.Text, villager);
                return true;
            }

        return false;
    }

    bool OnGossipSelect(Player* player, Creature* villager, uint32 /*sender*/, uint32 action) override
    {
        if (action == GOSSIP_ACTION_INFO_DEF + 1 && villager->GetEntry() == NPC_LUSSHAN && AtPool(player))
        {
            CloseGossipMenuFor(player);
            if (!FindCompanion(player, NPC_WATERSPEAKER))
                player->CastSpell(player, SPELL_SUMMON_ELDER, true);
            return true;
        }

        if (action == GOSSIP_ACTION_TRADE && villager->IsVendor())
        {
            player->GetSession()->SendListInventory(villager->GetGUID());
            return true;
        }

        if (action != GOSSIP_ACTION_INFO_DEF)
            return false;

        CloseGossipMenuFor(player);
        if (Needs(player, QUEST_PEARLFIN_SITUATION))
            for (Villager const& npc : Interviews)
                if (npc.Entry == villager->GetEntry() && !player->GetReqKillOrCastCurrentCount(QUEST_PEARLFIN_SITUATION, npc.Entry))
                {
                    Talk(player, villager, npc.Reply);
                    player->KilledMonsterCredit(npc.Entry, villager->GetGUID());
                    break;
                }

        return true;
    }
};

struct npc_jade_fallen_villager : public PassiveAI
{
    explicit npc_jade_fallen_villager(Creature* creature) : PassiveAI(creature) { }

    void Reset() override
    {
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        // Search Glassfin Villager (113343) uses the pickpocket effect.
        // Normal pickpocket loot is restricted to rogues and hostile targets.
        Player* player = clicker->ToPlayer();
        if (!Needs(player, QUEST_FAMILY_HEIRLOOMS) || !me->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) ||
            !me->IsWithinDistInMap(player, INTERACTION_DISTANCE) || !player->AddItem(ITEM_HEIRLOOM, 1))
            return;

        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        me->DespawnOrUnsummon(2500);
        result = true;
    }
};

struct npc_jade_rell_pearlfin : public PassiveAI
{
    explicit npc_jade_rell_pearlfin(Creature* creature) : PassiveAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_ROAD_RATIONS) != QUEST_STATUS_COMPLETE ||
            !me->IsWithinDistInMap(player, 35.0f) || FindCompanion(player, NPC_VILLAGER))
            return;

        uint32 const answers[] = { 68474, 68476, 68475 };
        for (uint32 i = 0; i < std::size(answers); ++i)
        {
            Creature* villager = Actor(player, NPC_VILLAGER, { -168.0f, -2655.0f + 2.0f * i, 0.12f, 3.14f }, 85000);
            Line(player, villager, answers[i], 500 + i * 2800);
        }
    }
};

class quest_jade_pearlfin : public QuestScript
{
public:
    quest_jade_pearlfin() : QuestScript("quest_jade_pearlfin") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus /*oldStatus*/, QuestStatus status) override
    {
        if (quest->GetQuestId() == QUEST_SPIRITS_OF_WATER && status == QUEST_STATUS_NONE)
            EndPearlfinVision(player);

        if (status != QUEST_STATUS_REWARDED)
            return;

        switch (quest->GetQuestId())
        {
            case QUEST_PEARLFIN_SITUATION:
            case QUEST_ROAD_RATIONS:
                if (quest->GetQuestId() == QUEST_PEARLFIN_SITUATION)
                    Talk(player, player->FindNearestCreature(NPC_PEARLFIN_RELL, 30.0f), 61160);
                if (player->GetQuestRewardStatus(QUEST_PEARLFIN_SITUATION) && player->GetQuestRewardStatus(QUEST_ROAD_RATIONS))
                    After(player, 400, &SendScouts);
                break;
            case QUEST_ELDERS_INSTRUMENTS:
                Talk(player, player->FindNearestCreature(NPC_FUJIN, 20.0f), 58104);
                break;
            default:
                break;
        }
    }
};

// Rell's report - Lost in the Woods

namespace
{
    enum FoxGroveCreatures
    {
        NPC_FOX_GROVE_RELL      = 55335,
        NPC_FOX_GROVE_SULLY     = 55337,
        NPC_FOX_GROVE_LITTLE_LU = 55338,
        NPC_FOX_GROVE_AMBER     = 55343,
        NPC_NIMM                = 55590,
        NPC_FIRE                = 55620,
        NPC_FOX_GROVE_HOZEN     = 55344,
        NPC_RIK_RIK             = 55454
    };

    enum FoxGroveActions
    {
        ACTION_PROTECT_AMBER = 1,
        ACTION_AMBUSHER_DIED,
        ACTION_GENERAL_DIED
    };

    enum FoxGroveEvents
    {
        EVENT_FALLEN_TREE = 1,
        EVENT_RUN_TO_CRASH,
        EVENT_ALERT,
        EVENT_AMBUSH,
        EVENT_GENERAL,
        EVENT_END,
        EVENT_FOX_GROVE_RETURN
    };

    Position const CrashSite = { 334.0f, -2011.0f, 64.1f, 3.2f };
    Position const FoxGroveAmbush[] =
    {
        { 348.0f, -1999.0f, 64.0f, 3.9f },
        { 350.5f, -2015.0f, 63.5f, 3.1f },
        { 330.4f, -2025.0f, 61.7f, 1.5f }
    };
}

struct npc_jade_rell_report : public ReportAI
{
    explicit npc_jade_rell_report(Creature* creature) : ReportAI(creature, LOST_IN_THE_WOODS) { }

    void Begin(Player* player) override
    {
        if (Creature* sully = Spawn(player, NPC_FOX_GROVE_SULLY, { 277.0f, -2011.2f, 69.73f, 0.4f }))
            sully->SetWalk(false);
        if (Creature* lu = Spawn(player, NPC_FOX_GROVE_LITTLE_LU, { 274.0f, -2007.4f, 69.9f, 5.9f }))
            lu->GetMotionMaster()->MoveFollow(me, 3.5f, 2.4f);

        if (Creature* amber = Spawn(player, NPC_FOX_GROVE_AMBER, CrashSite))
        {
            amber->SetStandState(UNIT_STAND_STATE_KNEEL);
            amber->CastSpell(amber, 103444, true);
        }

        if (Creature* plane = Spawn(player, NPC_BOMBER, { 337.0f, -2006.0f, 64.65f, 5.0f }))
        {
            plane->SetDisplayId(27885);
            plane->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        }
        if (Creature* fire = Spawn(player, NPC_FIRE, { 335.0f, -2008.0f, 64.6f, 0.0f }))
            fire->CastSpell(fire, 93393, true);
        if (Creature* nimm = Spawn(player, NPC_NIMM, { 336.25f, -2012.9f, 63.65f, 3.7f }))
            nimm->SetStandState(UNIT_STAND_STATE_DEAD);

        Narrate(player, 53990);
        _events.ScheduleEvent(EVENT_FALLEN_TREE, 2800);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_PROTECT_AMBER && _ready)
        {
            _ready = false;
            if (Creature* amber = Get(NPC_FOX_GROVE_AMBER))
            {
                amber->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                if (Creature* lu = Get(NPC_FOX_GROVE_LITTLE_LU))
                    lu->GetMotionMaster()->MovePoint(1, 333.4f, -2012.2f, 63.99f);
            }
            _events.ScheduleEvent(EVENT_ALERT, 100);
        }
        else if (action == ACTION_AMBUSHER_DIED && ++_defeated == std::size(FoxGroveAmbush))
            _events.ScheduleEvent(EVENT_GENERAL, 1200);
        else if (action == ACTION_GENERAL_DIED)
            _events.ScheduleEvent(EVENT_END, 500);
    }

    void Progress(Player* player, uint32 diff) override
    {
        if (me->GetDistance(CrashSite) > 120.0f)
        {
            Return(player);
            return;
        }

        _events.Update(diff);
        while (uint32 event = _events.ExecuteEvent())
        {
            switch (event)
            {
                case EVENT_FALLEN_TREE:
                    Narrate(player, 53994);
                    Speak(player, NPC_FOX_GROVE_RELL, 53831, 2200);
                    Speak(player, NPC_FOX_GROVE_SULLY, 53832, 5500);
                    Speak(player, NPC_FOX_GROVE_LITTLE_LU, 53833, 9600);
                    Speak(player, NPC_FOX_GROVE_SULLY, 53834, 13300);
                    Speak(player, NPC_FOX_GROVE_SULLY, 53835, 16400);
                    Speak(player, NPC_FOX_GROVE_LITTLE_LU, 53836, 20300);
                    _events.ScheduleEvent(EVENT_RUN_TO_CRASH, 16500);
                    break;
                case EVENT_RUN_TO_CRASH:
                    if (Creature* sully = Get(NPC_FOX_GROVE_SULLY))
                    {
                        Position const path[] =
                        {
                            sully->GetPosition(), { 293.0f, -2012.0f, 68.75f }, { 309.0f, -2011.0f, 67.47f },
                            { 326.0f, -2014.0f, 63.0f }, { 335.0f, -2010.1f, 64.12f }
                        };
                        sully->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path));
                        Speak(player, NPC_FOX_GROVE_SULLY, 53837, 8200);
                    }
                    if (Creature* amber = Get(NPC_FOX_GROVE_AMBER))
                        amber->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                    _ready = true;
                    break;
                case EVENT_ALERT:
                    Speak(player, NPC_FOX_GROVE_RELL, 53838);
                    Speak(player, NPC_FOX_GROVE_RELL, 53839, 2800);
                    Speak(player, NPC_FOX_GROVE_RELL, 53840, 7000);
                    _events.ScheduleEvent(EVENT_AMBUSH, 9500);
                    break;
                case EVENT_AMBUSH:
                    Narrate(player, 54022);
                    me->SetSheath(SHEATH_STATE_MELEE);
                    for (Position const& pos : FoxGroveAmbush)
                        SendFoe(player, NPC_FOX_GROVE_HOZEN, pos);
                    break;
                case EVENT_GENERAL:
                    SendFoe(player, NPC_RIK_RIK, { 373.93f, -2006.06f, 61.65f, 3.14f });
                    break;
                case EVENT_END:
                    if (Creature* amber = Get(NPC_FOX_GROVE_AMBER))
                    {
                        amber->RemoveAurasDueToSpell(103444);
                        amber->SetStandState(UNIT_STAND_STATE_STAND);
                    }
                    Speak(player, NPC_FOX_GROVE_RELL, 53882);
                    Speak(player, NPC_FOX_GROVE_AMBER, 53883, 4600);
                    Speak(player, NPC_FOX_GROVE_SULLY, 53884, 8100);
                    Speak(player, NPC_FOX_GROVE_AMBER, 53885, 12000);
                    Speak(player, NPC_FOX_GROVE_LITTLE_LU, 53886, 16300);
                    _events.ScheduleEvent(EVENT_FOX_GROVE_RETURN, 20200);
                    break;
                case EVENT_FOX_GROVE_RETURN:
                    player->KilledMonsterCredit(67152);
                    Return(player);
                    return;
            }
        }
    }

private:
    void SendFoe(Player* player, uint32 entry, Position const& pos)
    {
        if (Creature* attacker = Spawn(player, entry, pos))
        {
            attacker->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            attacker->AI()->AttackStart(me);
        }
    }

    EventMap _events;
    uint8 _defeated = 0;
    bool _ready = false;
};

class npc_jade_wounded_amber : public CreatureScript
{
public:
    npc_jade_wounded_amber() : CreatureScript("npc_jade_wounded_amber") { }

    bool OnGossipHello(Player* player, Creature* amber) override
    {
        if (player != Listener(amber, LOST_IN_THE_WOODS))
            return true;
        AddGossipItemFor(player, 53012, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, 870034, amber);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* amber, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && player == Listener(amber, LOST_IN_THE_WOODS))
            player->GetVehicleBase()->GetAI()->DoAction(ACTION_PROTECT_AMBER);
        return true;
    }
};

struct npc_jade_report_ambusher : public ScriptedAI
{
    explicit npc_jade_report_ambusher(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        Player* player = Listener(me, LOST_IN_THE_WOODS);
        if (!player || attacker != player->GetVehicleBase())
            damage = 0;
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Player* player = Listener(me, LOST_IN_THE_WOODS))
            player->GetVehicleBase()->GetAI()->DoAction(me->GetEntry() == NPC_RIK_RIK ? ACTION_GENERAL_DIED : ACTION_AMBUSHER_DIED);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (me->GetVictim())
            DoMeleeAttackIfReady();
    }
};

// Sully's report - Fire from the Sky

namespace
{
    enum SerpentCreatures
    {
        NPC_SERPENT_SULLY = 55286,
        NPC_SERPENT_AMBER = 55353,
        NPC_SERPENT_LU    = 55354,
        NPC_SERPENT_RELL  = 55355,
        NPC_GIZMO         = 55637,
        NPC_SERPENT_HOZEN = 55589
    };

    enum SerpentEvents
    {
        EVENT_PERCH = 1,
        EVENT_RACCOON,
        EVENT_GIZMO,
        EVENT_SOCKS,
        EVENT_DISTRESS,
        EVENT_SERPENT_RETURN
    };

    struct Shrine
    {
        uint32 Credit;
        Position Location;
        Position Tiger;
    };

    Shrine const Shrines[] =
    {
        { 55349, { 700.0f, -2033.0f, 74.7f }, { 713.0f, -2021.0f, 75.3f } },
        { 55350, { 735.0f, -1700.0f, 69.0f }, { 727.0f, -1716.0f, 69.0f } },
        { 55351, { 997.0f, -1901.0f, 70.0f }, { 970.0f, -1891.0f, 70.4f } }
    };

    Position const Camp = { 717.0f, -2104.0f, 65.7f };
    Position const SerpentAmbush[] =
    {
        { 725.0f, -2101.0f, 66.65f }, { 709.0f, -2107.0f, 65.3f }, { 712.0f, -2099.0f, 66.2f }
    };
}

struct npc_jade_sully_report : public ReportAI
{
    explicit npc_jade_sully_report(Creature* creature) : ReportAI(creature, FIRE_FROM_THE_SKY) { }

    void Begin(Player* player) override
    {
        Spawn(player, NPC_SERPENT_RELL, Camp);
        Spawn(player, NPC_SERPENT_AMBER, { 715.03f, -2109.59f, 65.58f, 1.2f });
        Spawn(player, NPC_SERPENT_LU, { 719.21f, -2111.33f, 65.81f, 1.9f });

        Narrate(player, 54019);
        Speak(player, NPC_SERPENT_RELL, 53998, 2500);
        Speak(player, NPC_SERPENT_LU, 53999, 4300);
        Speak(player, NPC_SERPENT_RELL, 54000, 6500);
        Speak(player, NPC_SERPENT_SULLY, 54001, 10800);
        Speak(player, NPC_SERPENT_RELL, 54002, 15800);
        Speak(player, NPC_SERPENT_LU, 54003, 19000);
        Speak(player, NPC_SERPENT_RELL, 54004, 20300);
        Speak(player, NPC_SERPENT_RELL, 54005, 24800);
        Speak(player, NPC_SERPENT_SULLY, 54006, 29100);
        Speak(player, NPC_SERPENT_AMBER, 54007, 30200);
        Speak(player, NPC_SERPENT_AMBER, 54008, 32300);
        Speak(player, NPC_SERPENT_AMBER, 54009, 35100);
        _events.ScheduleEvent(EVENT_PERCH, 36300);

        // Partial shrine progress survives a voluntary vehicle exit.
        for (uint8 i = 0; i < std::size(Shrines); ++i)
            if (player->GetReqKillOrCastCurrentCount(FIRE_FROM_THE_SKY, Shrines[i].Credit))
                _visited |= 1 << i;
        if (_visited & 2)
            BringSocks(player);
    }

    void DoAction(int32 action) override
    {
        if (action == NPC_SERPENT_HOZEN && ++_cleared == std::size(SerpentAmbush))
            _events.ScheduleEvent(EVENT_DISTRESS, 900);
    }

    void Progress(Player* player, uint32 diff) override
    {
        if (!me->IsWithinDist2d(847.0f, -1895.0f, 395.0f))
        {
            Return(player);
            return;
        }

        for (uint8 i = 0; i < std::size(Shrines); ++i)
        {
            Shrine const& shrine = Shrines[i];
            if (_visited & (1 << i))
                continue;

            if (!(_hunting & (1 << i)) && me->IsWithinDist2d(&shrine.Location, 52.0f))
            {
                _hunting |= 1 << i;
                if (Creature* tiger = Threat(player, NPC_TIGER, shrine.Tiger))
                    tiger->AI()->AttackStart(me);
            }

            if (me->IsWithinDist2d(&shrine.Location, 25.0f) && me->IsWithinDist3d(&shrine.Location, 40.0f))
            {
                _visited |= 1 << i;
                player->KilledMonsterCredit(shrine.Credit);
                if (shrine.Credit == 55350)
                {
                    Narrate(player, 54026);
                    _events.ScheduleEvent(EVENT_RACCOON, 2200);
                }
                else if (shrine.Credit == 55351)
                    Narrate(player, 54038);

                if (_visited == 7)
                {
                    Speak(player, NPC_SERPENT_SULLY, 54039, 3500);
                    Speak(player, NPC_SERPENT_SULLY, 54040, 6100);
                }
            }
        }

        if (_visited == 7 && !_ambushed && me->IsWithinDist3d(&Camp, 65.0f))
        {
            _ambushed = true;
            Creature* rell = Get(NPC_SERPENT_RELL);
            if (rell)
            {
                rell->SetStandState(UNIT_STAND_STATE_KNEEL);
                Speak(player, NPC_SERPENT_RELL, 58591);
                Speak(player, NPC_SERPENT_RELL, 58589, 1100);
                Speak(player, NPC_SERPENT_RELL, 58590, 7900);
            }
            Speak(player, NPC_SERPENT_SULLY, 54067, 2100);
            Speak(player, NPC_SERPENT_SULLY, 54068, 5200);
            for (Position const& pos : SerpentAmbush)
                if (Creature* enemy = Threat(player, NPC_SERPENT_HOZEN, pos))
                    enemy->AI()->AttackStart(rell ? rell : me);
        }

        _events.Update(diff);
        while (uint32 event = _events.ExecuteEvent())
        {
            switch (event)
            {
                case EVENT_PERCH:
                    if (Creature* amber = Get(NPC_SERPENT_AMBER))
                        amber->GetMotionMaster()->MoveJump(700.0f, -2033.0f, 123.47f, 20.0f, 34.0f);
                    Narrate(player, 54021);
                    Speak(player, NPC_SERPENT_SULLY, 54023, 3000);
                    break;
                case EVENT_RACCOON:
                    if (Creature* gizmo = Spawn(player, NPC_GIZMO, me->GetNearPosition(3.0f, 0.0f)))
                        gizmo->GetMotionMaster()->MoveFollow(me, 2.5f, 2.8f);
                    Narrate(player, 54027);
                    Speak(player, NPC_SERPENT_SULLY, 54031, 3000);
                    Speak(player, NPC_GIZMO, 54128, 5600);
                    _events.ScheduleEvent(EVENT_GIZMO, 6600);
                    break;
                case EVENT_GIZMO:
                    if (Creature* gizmo = Get(NPC_GIZMO))
                    {
                        gizmo->GetMotionMaster()->Clear();
                        gizmo->SetStandState(UNIT_STAND_STATE_DEAD);
                        gizmo->DespawnOrUnsummon(4700);
                    }
                    Speak(player, NPC_SERPENT_SULLY, 54029);
                    Speak(player, NPC_SERPENT_SULLY, 54032, 1800);
                    _events.ScheduleEvent(EVENT_SOCKS, 6000);
                    break;
                case EVENT_SOCKS:
                    BringSocks(player);
                    Narrate(player, 54033);
                    Speak(player, NPC_SERPENT_SULLY, 54035, 3300);
                    break;
                case EVENT_DISTRESS:
                    Speak(player, NPC_SERPENT_SULLY, 54044);
                    _events.ScheduleEvent(EVENT_SERPENT_RETURN, 3400);
                    break;
                case EVENT_SERPENT_RETURN:
                    player->KilledMonsterCredit(55352);
                    Return(player);
                    return;
            }
        }
    }

private:
    Creature* Threat(Player* player, uint32 entry, Position const& pos)
    {
        Creature* enemy = Spawn(player, entry, pos);
        if (enemy)
            enemy->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        return enemy;
    }

    void BringSocks(Player* player)
    {
        if (Creature* socks = Spawn(player, NPC_SOCKS, me->GetNearPosition(2.0f, 1.2f)))
            socks->GetMotionMaster()->MoveFollow(me, 2.5f, 2.5f);
    }

    EventMap _events;
    uint8 _visited = 0;
    uint8 _hunting = 0;
    uint8 _cleared = 0;
    bool _ambushed = false;
};

struct npc_jade_scope_target : public ScriptedAI
{
    explicit npc_jade_scope_target(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (spell->Id == 104005)
            if (Player* player = Listener(me, FIRE_FROM_THE_SKY))
                if (player->GetVehicleBase() == caster && !_timer)
                    _timer = 1000;
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        // Kiryn's Smoke Bomb makes the marked tiger trigger Sniper Shot
        // on itself. Sully's scope uses an external shooter instead.
        if (Player* listener = Listener(me, ON_THE_RIGHT_TRACK))
        {
            if (attacker != me && attacker != listener->GetVehicleBase())
                damage = 0;
            return;
        }

        Player* player = Listener(me, FIRE_FROM_THE_SKY);
        if (!player || (attacker != player->GetVehicleBase() && attacker != FindCompanion(player, NPC_SERPENT_AMBER)))
            damage = 0;
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Player* player = Listener(me, FIRE_FROM_THE_SKY))
        {
            if (me->GetEntry() == NPC_SERPENT_HOZEN)
                player->GetVehicleBase()->GetAI()->DoAction(NPC_SERPENT_HOZEN);
            else
                JadeForest::Talk(player, player->GetVehicleBase()->ToCreature(), urand(54010, 54017));
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer)
        {
            if (_timer > diff)
                _timer -= diff;
            else
            {
                _timer = 0;
                if (Player* player = Listener(me, FIRE_FROM_THE_SKY))
                {
                    // Amber can be beyond the loaded grid, on the other
                    // side of the island. The scope still marks her target.
                    Unit* shooter = FindCompanion(player, NPC_SERPENT_AMBER);
                    if (!shooter || !shooter->IsWithinDistInMap(me, 95.0f))
                        shooter = player->GetVehicleBase();
                    shooter->CastSpell(me, 103621, true);
                    if (me->IsAlive())
                        shooter->Kill(me);
                }
                return;
            }
        }
        if (me->GetVictim() && me->GetEntry() == NPC_TIGER)
            DoMeleeAttackIfReady();
        else if (me->GetEntry() == NPC_SERPENT_HOZEN && me->isAttackReady())
        {
            me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);
            me->resetAttackTimer();
        }
    }

private:
    uint32 _timer = 0;
};

// Little Lu and Riko - Hostile Natives

namespace
{
    enum WitchCreatures
    {
        NPC_WITCH_LITTLE_LU = 55371,
        NPC_WITCH_AMBER     = 55372,
        NPC_WITCH_RELL      = 55373,
        NPC_WITCH_SULLY     = 55374,
        NPC_STATUE          = 55378,
        NPC_ORC_STATUE      = 55380,
        NPC_WIDOW_GREENPAW  = 55381,
        NPC_WITCH_RIKO      = 55668,
        NPC_WITCH_SHOKIA    = 55669,
        NPC_WITCH_KIRYN     = 55670,
        NPC_WITCH_GORROK    = 55671
    };

    constexpr uint32 GO_WARNING = 209615;
    constexpr uint32 SPELL_JADEFICATION = 103475;
    constexpr uint32 SPELL_JADE_FLAY = 103555;

    Position const Statues[] =
    {
        { 1488.0f, -1275.0f, 245.33f, 1.2f }, { 1492.0f, -1264.0f, 244.45f, 0.06f },
        { 1502.0f, -1261.0f, 244.23f, 4.1f }, { 1515.0f, -1262.0f, 244.56f, 2.6f },
        { 1521.0f, -1283.0f, 246.04f, 0.87f }
    };

    uint32 ActiveReport(Player* player)
    {
        if (Unit* vehicle = player->GetVehicleBase())
        {
            if (vehicle->GetEntry() == NPC_WITCH_LITTLE_LU && Needs(player, LITTLE_LU_REPORT))
                return LITTLE_LU_REPORT;
            if (vehicle->GetEntry() == NPC_WITCH_GORROK && Needs(player, RIKO_REPORT))
                return RIKO_REPORT;
        }

        return 0;
    }

    bool Investigated(Player* player, uint32 quest)
    {
        return player->GetReqKillOrCastCurrentCount(quest, GO_WARNING) && player->GetReqKillOrCastCurrentCount(quest, NPC_STATUE) &&
            (quest == RIKO_REPORT || player->GetReqKillOrCastCurrentCount(quest, NPC_ORC_STATUE));
    }

    void Flee(Player*, Creature* runner)
    {
        runner->SetWalk(false);
        runner->GetMotionMaster()->MovePoint(1, 1522.0f, -1230.0f, 241.94f);
    }
}

struct npc_jade_hut_report : public ReportAI
{
    explicit npc_jade_hut_report(Creature* creature) : ReportAI(creature, creature->GetEntry() == NPC_WITCH_LITTLE_LU ? LITTLE_LU_REPORT : RIKO_REPORT),
        _alliance(creature->GetEntry() == NPC_WITCH_LITTLE_LU) { }

    void Begin(Player* player) override
    {
        for (Position const& pos : Statues)
            PlaceStatue(player, NPC_STATUE, pos);

        if (_alliance)
        {
            // This is the very orc that Greenpaw petrifies in Riko's report.
            PlaceStatue(player, NPC_ORC_STATUE, { 1494.0f, -1268.0f, 244.76f, 4.85f });
            if (Creature* rell = Spawn(player, NPC_WITCH_RELL, { 1528.49f, -1212.56f, 239.55f, 3.0f }))
                rell->SetStandState(UNIT_STAND_STATE_KNEEL);
            Spawn(player, NPC_WITCH_AMBER, { 1533.57f, -1212.19f, 240.08f, 3.0f });
            if (Creature* sully = Spawn(player, NPC_WITCH_SULLY, { 1518.0f, -1220.0f, 239.02f, 1.2f }))
                sully->GetMotionMaster()->MoveFollow(me, 2.75f, 2.7f);
            if (Creature* socks = Spawn(player, NPC_SOCKS, me->GetNearPosition(2.0f, 2.2f)))
                socks->GetMotionMaster()->MoveFollow(me, 3.5f, 3.7f);
            Narrate(player, 54071);
            Speak(player, NPC_WITCH_AMBER, 53897, 2700);
            Speak(player, NPC_WITCH_SULLY, 53898, 6500);
            Speak(player, NPC_WITCH_LITTLE_LU, 53899, 10000);
            Speak(player, NPC_WITCH_AMBER, 53900, 13300);
            Speak(player, NPC_WITCH_SULLY, 53901, 17400);
            Speak(player, NPC_WITCH_AMBER, 53902, 18600);
        }
        else
        {
            Creature* shokia = Spawn(player, NPC_WITCH_SHOKIA, { 1546.0f, -1185.0f, 243.03f, 3.6f });
            Creature* kiryn = Spawn(player, NPC_WITCH_KIRYN, { 1541.0f, -1184.0f, 243.14f, 0.0f });
            if (Creature* riko = Spawn(player, NPC_WITCH_RIKO, { 1541.0f, -1186.0f, 242.94f, 0.7f }))
                riko->GetMotionMaster()->MoveFollow(me, 3.25f, 2.85f);
            Narrate(player, 54298);
            Speak(player, NPC_WITCH_GORROK, 54312, 3200);
            Speak(player, NPC_WITCH_RIKO, 54300, 5500);
            Speak(player, NPC_WITCH_RIKO, 54301, 8400);
            Speak(player, NPC_WITCH_SHOKIA, 54313, 11000);
            Perform(player, shokia, 12500, [](Player*, Creature* scout)
            {
                scout->GetMotionMaster()->MovePoint(1, 1538.0f, -1165.0f, 245.15f);
                scout->DespawnOrUnsummon(5800);
            });
            Perform(player, kiryn, 13200, [](Player*, Creature* scout)
            {
                scout->GetMotionMaster()->MovePoint(1, 1542.0f, -1165.0f, 245.18f);
                scout->DespawnOrUnsummon(5800);
            });
            Speak(player, NPC_WITCH_RIKO, 54310, 14500);
            Speak(player, NPC_WITCH_GORROK, 54314, 18200);
            Speak(player, NPC_WITCH_RIKO, 54315, 22000);
        }
    }

    void DoAction(int32 action) override
    {
        Player* player = Listener(me, _alliance ? LITTLE_LU_REPORT : RIKO_REPORT);
        if (!player || _ending)
            return;

        switch (action)
        {
            case GO_WARNING:
                Narrate(player, _alliance ? 54083 : 54316);
                Speak(player, _alliance ? NPC_WITCH_SULLY : NPC_WITCH_RIKO, _alliance ? 54086 : 54317, 2400);
                break;
            case NPC_STATUE:
                Narrate(player, _alliance ? 54084 : 54318);
                Speak(player, _alliance ? NPC_WITCH_SULLY : NPC_WITCH_RIKO, _alliance ? 54087 : 54319, 3200);
                if (!_alliance)
                    Speak(player, NPC_WITCH_RIKO, 54341, 6100);
                break;
            case NPC_ORC_STATUE:
                Narrate(player, 54085);
                Speak(player, NPC_WITCH_SULLY, 54088, 3000);
                break;
            case NPC_WIDOW_GREENPAW:
                _ending = true;
                Confront(player);
                break;
        }
    }

    void Progress(Player* player, uint32 diff) override
    {
        if (!me->IsWithinDist2d(1514.0f, -1250.0f, 160.0f))
        {
            Return(player);
            return;
        }

        if (!_ending && !Get(NPC_WIDOW_GREENPAW) && Investigated(player, _alliance ? LITTLE_LU_REPORT : RIKO_REPORT))
        {
            Position entrance = _alliance ? Position(1500.92f, -1295.4f, 249.68f, 1.47f) : Position(1548.0f, -1315.0f, 242.75f, 2.0f);
            if (Creature* widow = Spawn(player, NPC_WIDOW_GREENPAW, entrance))
            {
                widow->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                Speak(player, _alliance ? NPC_WITCH_LITTLE_LU : NPC_WITCH_RIKO, _alliance ? 54115 : 54311, 5000);
            }
        }
        else if (_ending)
        {
            _elapsed += diff;
            if (_elapsed >= (_alliance ? 27400 : 17000))
            {
                player->KilledMonsterCredit(NPC_WIDOW_GREENPAW);
                Return(player);
            }
        }
    }

private:
    void PlaceStatue(Player* player, uint32 entry, Position const& pos)
    {
        if (Creature* statue = Spawn(player, entry, pos))
        {
            statue->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            statue->CastSpell(statue, SPELL_JADEFICATION, true);
        }
    }

    void Confront(Player* player)
    {
        Creature* widow = Get(NPC_WIDOW_GREENPAW);
        if (!widow)
            return;

        widow->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        if (_alliance)
        {
            Creature* sully = Get(NPC_WITCH_SULLY);
            Creature* socks = Get(NPC_SOCKS);
            Speak(player, NPC_WIDOW_GREENPAW, 54089);
            Speak(player, NPC_WITCH_SULLY, 54090, 4900);
            Speak(player, NPC_WIDOW_GREENPAW, 54091, 8450);
            Perform(player, widow, 10500, [](Player* owner, Creature* witch)
            {
                if (Creature* target = FindCompanion(owner, NPC_WITCH_SULLY))
                    witch->CastSpell(target, SPELL_JADE_FLAY, true);
            });
            Speak(player, NPC_WITCH_SULLY, 54092, 11800);
            Speak(player, NPC_WITCH_LITTLE_LU, 54094, 14300);
            Speak(player, NPC_WITCH_LITTLE_LU, 54093, 16300);
            Perform(player, socks, 18100, [](Player* owner, Creature* raccoon)
            {
                if (Creature* witch = FindCompanion(owner, NPC_WIDOW_GREENPAW))
                {
                    Position landing = witch->GetNearPosition(2.0f, 0.0f);
                    raccoon->GetMotionMaster()->MoveJump(landing, 11.0f, 5.0f);
                }
                JadeForest::Talk(owner, raccoon, 54128);
            });
            Perform(player, socks, 19100, [](Player*, Creature* raccoon) { raccoon->CastSpell(raccoon, SPELL_JADEFICATION, true); });
            Speak(player, NPC_WIDOW_GREENPAW, 54095, 19800);
            Speak(player, NPC_WITCH_SULLY, 54096, 21600);
            Speak(player, NPC_WITCH_SULLY, 54127, 24000);
            Perform(player, sully, 24600, &Flee);
        }
        else
        {
            Speak(player, NPC_WIDOW_GREENPAW, 54320);
            Speak(player, NPC_WIDOW_GREENPAW, 54321, 3350);
            Perform(player, me, 6500, [](Player*, Creature* gorrok) { gorrok->CastSpell(gorrok, SPELL_JADEFICATION, true); });
            Speak(player, NPC_WITCH_RIKO, 54322, 7200);
            Speak(player, NPC_WITCH_RIKO, 54323, 11500);
            Perform(player, Get(NPC_WITCH_RIKO), 12900, &Flee);
        }
    }

    bool _alliance;
    bool _ending = false;
    uint32 _elapsed = 0;
};

class go_jade_witch_sign : public GameObjectScript
{
public:
    go_jade_witch_sign() : GameObjectScript("go_jade_witch_sign") { }

    bool OnGossipHello(Player* player, GameObject* sign) override
    {
        uint32 quest = ActiveReport(player);
        if (quest && !player->GetReqKillOrCastCurrentCount(quest, GO_WARNING))
        {
            player->KillCreditGO(GO_WARNING, sign->GetGUID());
            player->GetVehicleBase()->GetAI()->DoAction(GO_WARNING);
        }
        return true;
    }
};

class npc_jade_witch_hut : public CreatureScript
{
public:
    npc_jade_witch_hut() : CreatureScript("npc_jade_witch_hut") { }

    bool OnGossipHello(Player* player, Creature* actor) override
    {
        uint32 quest = ActiveReport(player);
        if (!quest || player != Listener(actor, quest))
            return true;

        uint32 entry = actor->GetEntry();
        if (entry == NPC_WIDOW_GREENPAW)
        {
            if (Investigated(player, quest))
            {
                AddGossipItemFor(player, quest == LITTLE_LU_REPORT ? 53013 : 53014, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
                SendGossipMenuFor(player, quest == LITTLE_LU_REPORT ? 870035 : 870036, actor);
            }
        }
        else if (!player->GetReqKillOrCastCurrentCount(quest, entry))
        {
            player->KilledMonsterCredit(entry, actor->GetGUID());
            player->GetVehicleBase()->GetAI()->DoAction(entry);
        }
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* actor, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        uint32 quest = ActiveReport(player);
        if (quest && action == GOSSIP_ACTION_INFO_DEF && actor->GetEntry() == NPC_WIDOW_GREENPAW &&
            player == Listener(actor, quest) && Investigated(player, quest))
            player->GetVehicleBase()->GetAI()->DoAction(NPC_WIDOW_GREENPAW);
        return true;
    }
};

// Amber and Shokia - Take No Prisoners and Like Jinyu in a Barrel

namespace
{
    enum SniperActors
    {
        NPC_SNIPER_AMBER       = 55405,
        NPC_SNIPER_LU          = 55406,
        NPC_SNIPER_RELL        = 55407,
        NPC_SNIPER_SULLY       = 55408,
        NPC_EXPLOSIVES         = 55410,
        NPC_WHOMPER            = 55411,
        NPC_CHARGER            = 55473,
        NPC_ROAMER             = 55484,
        NPC_PATROL             = 55485,
        NPC_VANGUARD           = 55498,
        NPC_REINFORCEMENT      = 55505,

        NPC_SNIPER_KIRYN       = 55667,
        NPC_SNIPER_SHOKIA      = 55702,
        NPC_SNIPER_RIKO        = 55704,
        NPC_SNIPER_POOLWATCHER = 55709,
        NPC_WATCH_PATROL       = 55710,
        NPC_WATCH_ROAMER       = 55711,
        NPC_SNIPER_SOLDIER     = 55781,
        NPC_POISON             = 55784,
        NPC_PURSUER            = 55791,
        NPC_SNIPER_JINYU       = 55793
    };

    // Vehicle seats 10252 and 10323 use fixed CameraModes 494 and 495.
    // Center the scope on the action and place the attackers across the
    // camera's line of sight. Turning the vehicle does not turn the camera.
    Position const Grookin[] =
    {
        { 1296.0f, -426.0f, 343.09f, 0.57f },
        { 1295.0f, -456.0f, 344.16f, 0.20f },
        { 1302.0f, -477.0f, 344.68f, 6.19f },
        { 1305.0f, -497.0f, 346.76f, 5.95f },
        { 1311.0f, -525.0f, 344.34f, 6.02f },
        { 1342.0f, -522.0f, 346.54f, 5.87f }
    };

    Position const Pearlfin[] =
    {
        { -247.0f, -2705.0f, 0.17f, 2.36f },
        { -256.0f, -2673.0f, 0.12f, 2.22f },
        { -281.0f, -2661.0f, 0.78f, 2.30f },
        { -279.0f, -2647.0f, 0.12f, 2.23f },
        { -295.0f, -2686.0f, 0.54f, 2.51f },
        { -292.0f, -2655.0f, 0.36f, 2.33f }
    };

    // Offsets relative to the direction from the rifle to the escort.
    Position const HillApproaches[] =
    {
        { 6.0f, -12.0f }, { 10.0f, 7.0f }, { 6.0f, 12.0f },
        { 10.0f, -6.0f }, { -3.0f, 11.0f }, { -3.0f, -11.0f }
    };

    // Keep the other waves clear of the willow branches and the huts.
    Position const Approaches[] =
    {
        { 2.0f, -7.0f }, { 6.0f, 4.0f }, { 1.0f, 8.0f },
        { 5.0f, -4.0f }, { -4.0f, 5.0f }, { -5.0f, -6.0f }
    };
}

struct npc_jade_sniper_report : ReportAI
{
    npc_jade_sniper_report(Creature* creature) :
        ReportAI(creature, creature->GetEntry() == NPC_SNIPER_AMBER ? TAKE_NO_PRISONERS : LIKE_JINYU_IN_A_BARREL),
        _alliance(creature->GetEntry() == NPC_SNIPER_AMBER), _escort(_alliance ? NPC_SNIPER_SULLY : NPC_SNIPER_KIRYN) { }

    void Begin(Player* player) override
    {
        if (_alliance)
        {
            Spawn(player, NPC_SNIPER_RELL, { 1138.69f, -600.94f, 397.08f, 2.5f });
            Spawn(player, NPC_SNIPER_LU, { 1137.1f, -600.0f, 397.2f, 5.7f });
            if (Creature* rell = Get(NPC_SNIPER_RELL))
                rell->SetStandState(UNIT_STAND_STATE_DEAD);
            Narrate(player, 54132);
            Speak(player, NPC_SNIPER_RELL, 54134, 3000);
            Speak(player, NPC_SNIPER_AMBER, 54135, 5900);
        }
        else
        {
            if (Creature* prisoner = Spawn(player, NPC_SNIPER_SOLDIER, { -161.4f, -2929.2f, 104.26f, 5.6f }))
            {
                // The captive's faction is normally hostile to Shokia.
                prisoner->setFaction(35);
                prisoner->CombatStop(true);
                prisoner->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED);
            }
            Narrate(player, 54469);
            Speak(player, NPC_SNIPER_SHOKIA, 54470, 3100);
            Speak(player, NPC_SNIPER_SOLDIER, 54471, 5900);
            Perform(player, Get(NPC_SNIPER_SOLDIER), 6500, [](Player*, Creature* prisoner)
            {
                if (Player* listener = Listener(prisoner, LIKE_JINYU_IN_A_BARREL))
                {
                    listener->GetVehicleBase()->SendPlaySpellVisual(prisoner->GetGUID(), 21907, 0, 0, 0.0f);
                    prisoner->SetStandState(UNIT_STAND_STATE_DEAD);
                }
            });
        }
        Speak(player, me->GetEntry(), _alliance ? 54133 : 54472, 7900);
    }

    void PassengerBoarded(Unit* who, int8 seat, bool apply) override
    {
        // ChangeSeat removes the passenger from the walking seat before
        // attaching them to the rifle camera. Only an actual exit ends the report.
        if (_scoped && ((seat == 0 && !apply) || (seat == 1 && apply)))
            return;
        ReportAI::PassengerBoarded(who, seat, apply);
    }

    void DoAction(int32 /*action*/) override
    {
        Vehicle* vehicle = me->GetVehicleKit();
        if (_scoped || !vehicle)
            return;

        if (Unit* shooter = vehicle->GetPassenger(0))
        {
            _scoped = true;
            shooter->ChangeSeat(1);
            me->SetControlled(true, UNIT_STATE_ROOT);
            me->SetDisableGravity(true);
            me->SetDisplayId(11686);
            ClearActors();
            _wait = 1000;
        }
    }

    Position const& Current() const
    {
        return (_alliance ? Grookin : Pearlfin)[_stage];
    }

    Position Ground(float forward, float side) const
    {
        Position position = Current();
        position.RelocateOffset({ forward, side, 0.0f, 0.0f });
        float z = me->GetMap()->GetWaterOrGroundLevel(me->GetPhaseShift(), position.GetPositionX(),
            position.GetPositionY(), position.GetPositionZ() + 3.0f);
        if (z > INVALID_HEIGHT && fabs(z - position.GetPositionZ()) < 9.0f)
            position.m_positionZ = z + 0.1f;
        return position;
    }

    void Approach(Creature* enemy)
    {
        // Leave room to click individual attackers once they reach the escort.
        float angle = Current().GetRelativeAngle(enemy);
        enemy->GetMotionMaster()->MovePoint(2, Ground(3.8f * std::cos(angle), 3.8f * std::sin(angle)), false);
    }

    void Target(Player* player, uint32 entry, Position const& position)
    {
        if (Creature* target = Spawn(player, entry, position))
        {
            target->setRegeneratingHealth(false);
            if ((!_alliance && _stage >= 2) || _stage == 5)
                target->SetObjectScale(1.2f);
            target->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            target->SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_ALLOW_ENEMY_INTERACT);
            // In the rifle seat the passenger sits 30 yards below the camera
            // focus. The client checks reach before sending CMSG_SPELL_CLICK.
            // Only the shooter's private, non-combat targets get this reach.
            target->SetFloatValue(UNIT_FIELD_COMBATREACH, 40.0f);
            target->SetFacingToObject(me);
            _targets.emplace(target->GetGUID(), entry == NPC_VANGUARD ? urand(3, 4) : 1);
            if (entry == NPC_PATROL || entry == NPC_WATCH_PATROL)
                target->GetMotionMaster()->MovePoint(1, _alliance && _stage == 1 ? Ground(-5.0f, -1.0f) : Ground(-3.0f, -4.0f), false);
            else if (entry == NPC_ROAMER || entry == NPC_WATCH_ROAMER)
            {
                Position const path[] = { position, Ground(7.0f, -3.0f), Ground(5.0f, 3.0f) };
                target->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path), true);
            }
            else if (entry == NPC_CHARGER || entry == NPC_REINFORCEMENT || entry == NPC_PURSUER || entry == NPC_SNIPER_JINYU)
            {
                target->CastSpell(target, 104766, true);
                Approach(target);
            }
        }
    }

    void Hurt(Creature* ally, uint32 percent)
    {
        if (ally->GetHealthPct() <= percent)
        {
            ally->SetStandState(UNIT_STAND_STATE_DEAD);
            _failed = true;
        }
        else
            ally->ModifyHealth(-int64(ally->CountPctFromMaxHealth(percent)));
    }

    bool Shoot(Player* player, Creature* target)
    {
        auto shot = _targets.find(target->GetGUID());
        if (shot == _targets.end() || _failed || _reload || !me->IsInMap(target) || me->GetExactDist(target) > 20.0f ||
            !Needs(player, _alliance ? TAKE_NO_PRISONERS : LIKE_JINYU_IN_A_BARREL))
            return false;

        _reload = 375;
        me->SendPlaySpellVisual(target->GetGUID(), 21741, 0, 0, 135.0f);
        if (--shot->second && !roll_chance_i(15))
        {
            target->SetHealth(target->GetMaxHealth() * shot->second / (shot->second + 1));
            return true;
        }

        _targets.erase(shot);
        target->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        if (_stage == 2)
        {
            // Play only the visual. The unrestricted area spell would also
            // damage unrelated players' reports at the same coordinates.
            target->SendPlaySpellVisual(target->GetGUID(), _alliance ? 21790 : 24471, 0, 0, 0.0f);
            if (Creature* ally = Get(_escort))
                if (ally->GetExactDist(target) <= 6.0f)
                {
                    Speak(player, _escort, _alliance ? 54147 : 54488);
                    Hurt(ally, 20);
                }
        }
        else
        {
            target->StopMoving();
            target->SetStandState(UNIT_STAND_STATE_DEAD);
        }
        target->DespawnOrUnsummon(900);
        return true;
    }

    static void ShowHealth(Player* player, Creature* ally)
    {
        // The area aura displays its caster in the owner's unit frame.
        ally->SetOwnerGUID(player->GetGUID());
        ally->CastSpell(ally, 103843, true); // Sully's Unit Frame
    }

    void EnterScreen(Player* player)
    {
        Position const& screen = Current();
        // 103620 and 103623 supply the first view and Sully's spawn.
        Position view = !_stage && _alliance ? Position(1296.96f, -430.16f, 344.72f, 1.57f) : screen;
        me->GetMap()->LoadGrid(view.GetPositionX(), view.GetPositionY());
        me->NearTeleportTo(view);
        _elapsed = 0;
        // The opening dialogue bubbles cover the rifle sights for several
        // seconds. Let players see the guards before they close in.
        _nextAttack = _stage ? 10000 : 15000;
        _nextCharge = 0;
        _waveDuration = 0;

        if (!_stage)
        {
            Position start = _alliance ? Position(1299.44f, -402.29f, 340.62f, 4.7f) : screen;
            if (Creature* escort = Spawn(player, _escort, start))
            {
                escort->setRegeneratingHealth(false);
                if (_alliance)
                {
                    Position const path[] = { start, { 1300.0f, -411.0f, 342.56f }, screen };
                    escort->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path));
                }
                ShowHealth(player, escort);
            }
            Narrate(player, _alliance ? 54136 : 54473);
            Speak(player, me->GetEntry(), _alliance ? 54137 : 54474, 3200);
            Speak(player, _escort, _alliance ? 54138 : 54475, 6100);
            _delay = 6500;
            return;
        }

        _delay = 4900;
        if (_stage == 4 && !_alliance)
        {
            if (Creature* kiryn = Get(NPC_SNIPER_KIRYN))
            {
                kiryn->RemoveAurasDueToSpell(103843);
                kiryn->CastSpell(kiryn, 104716, true);
            }
            Narrate(player, 54482);
            Speak(player, NPC_SNIPER_SHOKIA, 54483, 2900);
            if (Creature* riko = Spawn(player, NPC_SNIPER_RIKO, screen))
            {
                riko->setRegeneratingHealth(false);
                ShowHealth(player, riko);
            }
            Speak(player, NPC_SNIPER_RIKO, 54484, 5500);
            _delay = 6000;
            return;
        }

        if (Creature* ally = Get(_escort))
        {
            if (_alliance && _stage >= 3)
            {
                Position const turns[] =
                {
                    { 1303.7f, -489.0f, 346.7f }, { 1308.0f, -512.0f, 344.8f }, { 1335.0f, -531.0f, 345.07f }
                };
                Position const path[] = { ally->GetPosition(), turns[_stage - 3], screen };
                ally->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path));
            }
            else if (_stage != 5)
                ally->GetMotionMaster()->MovePoint(1, screen, false);
        }
        if (_stage == 1)
            Speak(player, _escort, _alliance ? 54139 : 54476, 900);
        else if (_stage == 2)
        {
            Speak(player, _escort, _alliance ? 54141 : 54477, 1200);
            Speak(player, me->GetEntry(), _alliance ? 54140 : 54478, 5200);
        }
        else if (_stage == 3)
        {
            Speak(player, _escort, _alliance ? 54142 : 54479);
            if (!_alliance)
                Speak(player, NPC_SNIPER_KIRYN, 54480, 3900);
        }
        else if (_stage == 4)
            Speak(player, NPC_SNIPER_SULLY, 54143);
        else if (_alliance)
        {
            Narrate(player, 54144);
            Speak(player, NPC_SNIPER_AMBER, 54145, 4400);
            _delay = 5500;
        }
        else if (Creature* riko = Get(NPC_SNIPER_RIKO))
        {
            riko->RemoveAurasDueToSpell(103843);
            if (Creature* kiryn = Get(NPC_SNIPER_KIRYN))
                ShowHealth(player, kiryn);
            Speak(player, NPC_SNIPER_RIKO, 54485);
            riko->GetMotionMaster()->MovePoint(1, Ground(0.0f, -2.5f), false);
            _delay = 5700;
            Speak(player, NPC_SNIPER_KIRYN, 54486, 4000);
        }
    }

    void Deploy(Player* player)
    {
        if (_stage == 2)
        {
            // The escort has to reach and plant each barrel, then get clear.
            if (Creature* ally = Get(_escort))
            {
                if (_barrels)
                {
                    Target(player, _alliance ? NPC_EXPLOSIVES : NPC_POISON, ally->GetPosition());
                    ally->HandleEmoteCommand(EMOTE_ONESHOT_LOOT);
                    if (_alliance)
                        Speak(player, NPC_SNIPER_SULLY, 54147 + _barrels);
                }

                if (_barrels < 3)
                {
                    ally->GetMotionMaster()->MovePoint(2, Ground(2.0f, 8.0f * (_barrels - 1)), false);
                    ++_barrels;
                    _delay = 3300;
                }
                else
                    ally->GetMotionMaster()->MovePoint(3, Ground(-7.0f, 0.0f), false);
            }
            return;
        }

        if (_stage < 2 || (_stage == 3 && _alliance))
        {
            Target(player, _alliance ? NPC_WHOMPER : NPC_SNIPER_POOLWATCHER, _alliance && _stage == 1 ? Ground(6.0f, -2.0f) : Ground(2.0f, -7.0f));
            Target(player, _alliance ? NPC_PATROL : NPC_WATCH_PATROL, Ground(3.0f, 7.0f));
            Target(player, _alliance ? NPC_ROAMER : NPC_WATCH_ROAMER, Ground(6.0f, 0.0f));
            if (_stage)
                Target(player, _alliance ? NPC_WHOMPER : NPC_SNIPER_POOLWATCHER, Ground(-3.0f, 5.0f));
            return;
        }

        if (_stage == 5 && _alliance)
        {
            Target(player, NPC_VANGUARD, Ground(9.0f, -5.0f));
            Target(player, NPC_VANGUARD, Ground(17.0f, 0.0f));
            Target(player, NPC_VANGUARD, Ground(9.0f, 5.0f));
        }

        // The two hozen rushes have 30 and 35 second timer summons
        // (103849 and 103871). A gap between attackers isn't a clear screen.
        _waveDuration = _alliance ? (_stage == 4 ? 30000 : 35000) : 18000;
        _nextCharge = _elapsed;
    }

    void Progress(Player* player, uint32 diff) override
    {
        if (!_scoped)
            return;

        if (_failed)
        {
            Return(player);
            return;
        }

        if (_wait)
        {
            if (diff < _wait)
            {
                _wait -= diff;
                return;
            }
            _wait = 0;
            if (_stage == 6)
            {
                player->KilledMonsterCredit(_escort);
                Return(player);
                return;
            }
            EnterScreen(player);
        }

        Creature* ally = Get(_stage == 4 && !_alliance ? NPC_SNIPER_RIKO : _escort);
        if (!ally || !Get(_escort))
        {
            Return(player);
            return;
        }

        _reload -= std::min(diff, _reload);
        _elapsed += diff;
        if (_delay)
        {
            _delay -= std::min(_delay, diff);
            if (!_delay)
                Deploy(player);
            return;
        }

        if (_waveDuration)
        {
            if (_elapsed >= _nextCharge)
            {
                uint32 guard = _alliance ? (_stage == 4 ? NPC_CHARGER : NPC_REINFORCEMENT) :
                    (_stage == 3 ? NPC_PURSUER : NPC_SNIPER_JINYU);
                auto const& approaches = guard == NPC_CHARGER ? HillApproaches : Approaches;
                Position const& lane = approaches[_lane++ % std::size(approaches)];
                Target(player, guard, Ground(lane.GetPositionX(), lane.GetPositionY()));
                _nextCharge = _elapsed + 3000;
            }
            _waveDuration -= std::min(diff, _waveDuration);
        }

        if (_stage != 2 && _elapsed >= _nextAttack)
        {
            _nextAttack = _elapsed + 2000;
            for (auto const& target : _targets)
                if (Creature* enemy = ObjectAccessor::GetCreature(*me, target.first))
                {
                    // The vanguard holds the road while the hozen rush Sully.
                    if (_waveDuration && enemy->GetEntry() == NPC_VANGUARD)
                        continue;

                    if (enemy->GetExactDist(ally) > 5.0f)
                        Approach(enemy);
                    else
                    {
                        enemy->SetFacingToObject(ally);
                        enemy->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);
                        Hurt(ally, 4);
                    }
                }
        }

        if (!_targets.empty() || _waveDuration)
            return;

        _wait = 2100;
        if (_stage == 2 && _alliance)
            ally->HandleEmoteCommand(EMOTE_ONESHOT_DANCE);
        if (_stage == 3 && !_alliance)
        {
            Narrate(player, 54481);
            ally->GetMotionMaster()->MovePoint(3, Pearlfin[5], false);
            _wait = 2800;
        }

        if (++_stage == 6)
        {
            _wait = 6200;
            if (_alliance)
            {
                _wait = 8800;
                Speak(player, NPC_SNIPER_SULLY, 54146);
                Position const path[] =
                {
                    ally->GetPosition(), { 1339.0f, -534.0f, 344.74f }, { 1340.0f, -547.0f, 344.98f }, { 1340.0f, -554.0f, 344.73f },
                    { 1335.0f, -559.0f, 344.83f }, { 1314.0f, -576.0f, 345.0f }
                };
                ally->GetMotionMaster()->MoveSmoothPath(4, path, std::size(path));
            }
            else
            {
                Speak(player, NPC_SNIPER_RIKO, 54487);
                ally->RemoveAurasDueToSpell(104716);
                Position const path[] = { ally->GetPosition(), { -308.0f, -2640.0f, 0.12f }, { -315.0f, -2622.0f, 0.12f } };
                ally->GetMotionMaster()->MoveSmoothPath(4, path, std::size(path));
                if (Creature* riko = Get(NPC_SNIPER_RIKO))
                    riko->GetMotionMaster()->MoveFollow(ally, 2.0f, 2.6f);
            }
        }
    }

private:
    bool const _alliance;
    uint32 const _escort;
    bool _scoped = false;
    bool _failed = false;
    uint8 _stage = 0;
    uint8 _lane = 0;
    int32 _barrels = 0;
    uint32 _wait = 0;
    uint32 _delay = 0;
    uint32 _elapsed = 0;
    uint32 _reload = 0;
    uint32 _nextAttack = 0;
    uint32 _nextCharge = 0;
    uint32 _waveDuration = 0;
    std::map<ObjectGuid, uint32> _targets;
};

struct npc_jade_sniper_target : public PassiveAI
{
    npc_jade_sniper_target(Creature* creature) : PassiveAI(creature) { }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        if (!player || !me->IsSummon() || me->ToTempSummon()->GetSummonerGUID() != player->GetGUID())
            return;

        if (Unit* scope = player->GetVehicleBase())
            if (scope->GetEntry() == NPC_SNIPER_AMBER || scope->GetEntry() == NPC_SNIPER_SHOKIA)
                if (npc_jade_sniper_report* report = CAST_AI(npc_jade_sniper_report, scope->GetAI()))
                    result = report->Shoot(player, me);
    }
};

class go_jade_sniper_rifle : public GameObjectScript
{
public:
    go_jade_sniper_rifle() : GameObjectScript("go_jade_sniper_rifle") { }

    bool OnGossipHello(Player* player, GameObject* rifle) override
    {
        uint32 quest = rifle->GetEntry() == 209621 ? TAKE_NO_PRISONERS : LIKE_JINYU_IN_A_BARREL;
        if (Needs(player, quest) && player->GetVehicleBase() && player->GetVehicleBase()->GetEntry() == Lookup(quest)->Entry)
            player->GetVehicleBase()->GetAI()->DoAction(1);
        return true;
    }
};

// Shokia's quest reward summons a personal Nazgrim (106409). Keep his
// usual quest-giver out of sight for the duration of the interrogation.
struct npc_jade_nazgrim_anduin : public PassiveAI
{
    explicit npc_jade_nazgrim_anduin(Creature* creature) : PassiveAI(creature) { }

    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* listener = summoner->ToPlayer();
        if (!listener)
            return;

        me->DespawnOrUnsummon(22500);
        Perform(listener, me, 200, [](Player* player, Creature* nazgrim)
        {
            Creature* anduin = player->FindNearestCreature(56562, 30.0f);
            Creature* general = player->FindNearestCreature(56339, 30.0f);
            if (!anduin || !general)
            {
                nazgrim->DespawnOrUnsummon();
                return;
            }

            Position post = general->GetPosition();
            PhasingHandler::RemovePhase(player, 948, true);
            After(player, 22400, [](Player* owner) { PhasingHandler::OnAreaChange(owner); });
            nazgrim->NearTeleportTo(post);
            nazgrim->SetWalk(true);
            nazgrim->GetMotionMaster()->MovePoint(1, 1443.8f, -548.8f, 353.12f);
            Line(player, nazgrim, 55377, 500);
            Line(player, nazgrim, 55363, 3600);
            Line(player, anduin, 55366, 7900);
            Line(player, nazgrim, 55365, 11300);
            Line(player, nazgrim, 55384, 16200);
            Perform(player, nazgrim, 20200, [post](Player*, Creature* actor)
            {
                actor->GetMotionMaster()->MovePoint(2, post);
            });
        });
    }
};

// Training the Pearlfin Jinyu

namespace
{
    enum Training
    {
        QUEST_PERFECT_MATCH = 29903,
        QUEST_BIGGER_FISH   = 29904,
        NPC_EQUIPPED        = 56601,
        NPC_WILDLIFE        = 56655,
        SPELL_TRAINING      = 106565,
        SPELL_DEPLOYMENT    = 106783,
        SPELL_LEVEL         = 47292,
        MENU_EQUIPMENT      = 53024
    };

    enum Role
    {
        WAVEGUARD,
        MISTWEAVER,
        WATERSHAPER,
        TIDESTRIKER
    };

    // The four responses correspond to the shield, prayer book, staff
    // and daggers respectively. The two staves have different textures.
    struct Aqualyte
    {
        uint32 Entry;
        uint32 Responses[4];
        uint32 MainHand;
        uint32 OffHand;
    };

    Aqualyte const Students[] =
    {
        { 54959, { 55422, 55426, 55427, 55428 }, 21573, 21572 },
        { 56585, { 55445, 55438, 55448, 55450 }, 37120, 77595 },
        { 56591, { 55464, 55463, 55460, 55465 }, 43014,     0 },
        { 56592, { 55471, 55470, 55472, 55466 }, 21551, 21551 }
    };

    struct Apprentice
    {
        uint32 Entry;
        uint32 Summon;
        Role Class;
    };

    Apprentice const Adepts[] =
    {
        { 56672, 106574, MISTWEAVER },
        { 56674, 106576, TIDESTRIKER },
        { 56673, 106573, WAVEGUARD },
        { 56670, 106575, WATERSHAPER }
    };

    Apprentice const StrikeTeam[] =
    {
        { 56725, 106781, WATERSHAPER },
        { 56726, 106780, MISTWEAVER },
        { 56727, 106782, TIDESTRIKER },
        { 56728, 106779, WAVEGUARD }
    };

    TempSummon* FindAdept(Player* player, uint32 entry)
    {
        std::list<TempSummon*> summons;
        player->GetAllMinionsByEntry(summons, entry);
        for (TempSummon* summon : summons)
            if (summon->IsAlive() && summon->IsInWorld())
                return summon;
        return nullptr;
    }

    float FollowAngle(Role role)
    {
        return 1.8f + 0.9f * role;
    }

    TempSummon* SummonAdept(Player* player, Apprentice const& adept)
    {
        player->CastSpell(player, adept.Summon, true);
        TempSummon* pupil = FindAdept(player, adept.Entry);
        if (!pupil)
            return nullptr;

        // All four summons target the player. Move them out of the
        // player's hitbox and retain their individual slots after combat.
        float angle = FollowAngle(adept.Class);
        if (pupil->HasUnitTypeMask(UNIT_MASK_MINION))
            static_cast<Minion*>(pupil)->SetFollowAngle(angle);
        pupil->GetMotionMaster()->MovePoint(1, player->GetFirstCollisionPosition(3.5f, angle));
        return pupil;
    }

    bool Following(Player* player, Apprentice const& adept)
    {
        TempSummon* pupil = FindAdept(player, adept.Entry);
        if (!pupil)
            return false;

        if (!pupil->IsWithinDistInMap(player, 60.0f))
        {
            // A long flight or teleport can strand a summon on another
            // grid. Let it leave the control list before the next tick.
            pupil->UnSummon();
            player->RemoveAurasDueToSpell(adept.Summon);
        }
        return true;
    }

    void Train(Player* player)
    {
        if (!player || !player->IsAlive() || !Needs(player, QUEST_BIGGER_FISH))
            return;

        uint32 progress = player->GetReqKillOrCastCurrentCount(QUEST_BIGGER_FISH, NPC_WILDLIFE);
        if (progress >= 24)
            return;

        // The objective is saved by the core. Use its count for both the
        // current pupil and their level, including on relog or re-entry.
        uint32 index = progress / 6;
        Apprentice const& adept = Adepts[index];
        if (Following(player, adept))
            return;

        if (TempSummon* pupil = SummonAdept(player, adept))
        {
            pupil->SetLevel(82 + (progress % 6) / 2);
            Line(player, pupil, 61238 + index, 500);
        }
    }
}

class npc_jade_aqualyte : public CreatureScript
{
public:
    npc_jade_aqualyte() : CreatureScript("npc_jade_aqualyte") { }

    bool OnGossipHello(Player* player, Creature* student) override
    {
        if (!Needs(player, QUEST_PERFECT_MATCH))
            return false;

        for (uint32 role = 0; role < 4; ++role)
            if (student->GetEntry() == Students[role].Entry)
            {
                for (uint32 choice = 0; choice < 4; ++choice)
                    AddGossipItemFor(player, MENU_EQUIPMENT, choice, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + choice);
                SendGossipMenuFor(player, 870050 + 4 * role + urand(0, 3), student);
                return true;
            }
        return false;
    }

    bool OnGossipSelect(Player* player, Creature* student, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        uint32 choice = action - GOSSIP_ACTION_INFO_DEF;
        if (choice >= 4 || !Needs(player, QUEST_PERFECT_MATCH) || !student->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP))
            return false;

        for (uint32 role = 0; role < 4; ++role)
        {
            Aqualyte const& setup = Students[role];
            if (student->GetEntry() != setup.Entry)
                continue;

            Talk(player, student, setup.Responses[choice]);
            if (role == choice)
            {
                student->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                student->SetVirtualItem(0, setup.MainHand);
                student->SetVirtualItem(1, setup.OffHand);
                player->KilledMonsterCredit(NPC_EQUIPPED);
                student->DespawnOrUnsummon(3000);
            }
            return true;
        }
        return false;
    }
};

class quest_jade_training : public QuestScript
{
public:
    quest_jade_training() : QuestScript("quest_jade_training") { }

    void OnQuestObjectiveChange(Player* player, Quest const* /*quest*/, QuestObjective const& objective, int32 oldCount, int32 count) override
    {
        if (objective.ObjectID != NPC_WILDLIFE || count <= oldCount || count > 24 || count % 2)
            return;

        uint32 index = (count - 1) / 6;
        if (TempSummon* pupil = FindAdept(player, Adepts[index].Entry))
        {
            pupil->SetLevel(83 + ((count - 1) % 6) / 2);
            pupil->CastSpell(pupil, SPELL_LEVEL, true);
            if (count % 6)
                Talk(player, pupil, RAND(55611, 55612, 55613, 55614, 55642));
            else
            {
                Talk(player, pupil, 61234 + index);
                pupil->DespawnOrUnsummon(1500);
                player->RemoveAurasDueToSpell(Adepts[index].Summon);
            }
        }
    }
};

// 106565 - Bigger Fish to Fry: Guardian Aura
// 106783 - Carpe Diem: Guardian Aura
class spell_jade_training : public AuraScript
{
    PrepareAuraScript(spell_jade_training);

    void MakePeriodic(AuraEffect const*, bool& periodic, int32& period)
    {
        periodic = true;
        period = 2000;
    }

    void Update(AuraEffect const*)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player || !player->IsAlive())
            return;

        if (GetId() == SPELL_TRAINING)
        {
            Train(player);
            return;
        }

        uint32 const lines[] = { 61257, 61254, 61255, 61256 };
        for (uint32 i = 0; i < 4; ++i)
        {
            Apprentice const& member = StrikeTeam[i];
            if (Following(player, member))
                continue;

            Line(player, SummonAdept(player, member), lines[i], 300 + 1400 * i);
        }
    }

    void Leave(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            Apprentice const* team = GetId() == SPELL_TRAINING ? Adepts : StrikeTeam;
            for (uint32 i = 0; i < 4; ++i)
            {
                player->RemoveAllMinionsByEntry(team[i].Entry);
                player->RemoveAurasDueToSpell(team[i].Summon);
            }
        }
    }

    void Register() override
    {
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_jade_training::MakePeriodic, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_jade_training::Update, EFFECT_0, SPELL_AURA_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_training::Leave, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

struct npc_jade_adept : public ScriptedAI
{
    npc_jade_adept(Creature* creature) : ScriptedAI(creature)
    {
        for (Apprentice const& adept : Adepts)
            if (adept.Entry == me->GetEntry())
                _role = adept.Class;

        for (Apprentice const& ally : StrikeTeam)
            if (ally.Entry == me->GetEntry())
            {
                _role = ally.Class;
                _aura = SPELL_DEPLOYMENT;
            }
    }

    void MoveInLineOfSight(Unit*) override { }

    void AttackStart(Unit* target) override
    {
        if (_role == MISTWEAVER || _role == WATERSHAPER)
            AttackStartCaster(target, 12.0f);
        else
            ScriptedAI::AttackStart(target);
    }

    void EnterCombat(Unit*) override
    {
        if (_aura == SPELL_TRAINING)
            if (Player* player = me->GetCharmerOrOwnerPlayerOrPlayerItself())
                JadeForest::Talk(player, me, RAND(55631, 55634, 55635, 55637));

        if (_role == WAVEGUARD)
            DoCast(me, 106563, true); // Bubble Shield
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = me->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!player || !player->IsAlive() || !player->HasAura(_aura))
        {
            me->DespawnOrUnsummon();
            return;
        }

        // A nearby prowler can engage the group before the player attacks.
        // Let the player direct the trainees to their chosen target.
        if (player->IsInCombat())
            if (Unit* enemy = player->getAttackerForHelper())
                if (enemy != me->GetVictim() && enemy->GetTypeId() == TYPEID_UNIT &&
                    me->IsValidAttackTarget(enemy) && enemy->IsWithinDistInMap(me, 40.0f))
                    AttackStart(enemy);

        if (!UpdateVictim())
        {
            if (!me->HasUnitState(UNIT_STATE_FOLLOW) && me->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                me->GetMotionMaster()->MoveFollow(player, 2.0f, FollowAngle(_role));
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_ability <= diff)
        {
            switch (_role)
            {
                case WAVEGUARD:
                    if (_bash)
                        DoCastVictim(106739); // Wave Bash
                    else
                        DoCast(me, 114111); // Challenging Shout
                    _bash = !_bash;
                    break;
                case MISTWEAVER:
                    if (player->HealthBelowPct(85))
                        DoCast(player, 119575); // Healing Wave
                    else
                        DoCastVictim(32011); // Water Bolt
                    break;
                case WATERSHAPER:
                    DoCastVictim(106740); // Ice Lance
                    break;
                case TIDESTRIKER:
                    DoCastVictim(22416); // Backstab
                    break;
            }
            _ability = _role == WAVEGUARD ? 10500 : (_role == WATERSHAPER ? 2600 : 5500);
        }
        else
            _ability -= diff;

        DoMeleeAttackIfReady();
    }

private:
    uint32 _aura = SPELL_TRAINING;
    Role _role = WAVEGUARD;
    uint32 _ability = 800;
    bool _bash = false;
};

// The Slingtail assault and Chief Gukgut

namespace
{
    enum GukgutEvents
    {
        EVENT_PIERCING_JAB = 1,
        EVENT_TANTRUM,
        EVENT_BARRAGE,
        EVENT_SLAP_SLAP
    };

    enum Battle
    {
        QUEST_LET_THEM_BURN = 29905,
        QUEST_CARP_DIEM     = 29906,
        NPC_WAVEGUARD       = 56728,
        NPC_GUKGUT          = 54868,

        SPELL_PIERCING_JAB  = 31551,
        SPELL_TANTRUM       = 114140,
        SPELL_BARRAGE       = 114143,
        SPELL_BANANA        = 114145,
        SPELL_SLAP_SLAP     = 114149
    };
}

struct npc_jade_chief_gukgut : public ScriptedAI
{
    explicit npc_jade_chief_gukgut(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void EnterCombat(Unit*) override
    {
        _events.ScheduleEvent(EVENT_PIERCING_JAB, 3000);
        _events.ScheduleEvent(EVENT_SLAP_SLAP, 7500);
        _events.ScheduleEvent(EVENT_BARRAGE, 9200);
        _events.ScheduleEvent(EVENT_TANTRUM, 24000);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_PIERCING_JAB:
                DoCastVictim(SPELL_PIERCING_JAB);
                _events.ScheduleEvent(EVENT_PIERCING_JAB, 15000);
                break;
            case EVENT_SLAP_SLAP:
                DoCast(me, SPELL_SLAP_SLAP);
                _events.ScheduleEvent(EVENT_SLAP_SLAP, 30000);
                break;
            case EVENT_BARRAGE:
                DoCast(me, SPELL_BARRAGE);
                _events.ScheduleEvent(EVENT_BARRAGE, 30000);
                break;
            case EVENT_TANTRUM:
                if (Player* player = me->GetVictim()->GetCharmerOrOwnerPlayerOrPlayerItself())
                    JadeForest::Talk(player, FindCompanion(player, NPC_WAVEGUARD), RAND(58357, 58358, 58360));
                DoCast(me, SPELL_TANTRUM);
                _events.ScheduleEvent(EVENT_TANTRUM, 30000);
                break;
            default:
                break;
        }

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

// Banana Barrage's periodic dummy launches the missile, which triggers
// the ground damage at the impact point instead of tracking the victim.
class spell_jade_banana_barrage : public AuraScript
{
    PrepareAuraScript(spell_jade_banana_barrage);

    void Throw(AuraEffect const*)
    {
        Unit* chief = GetTarget();
        if (chief->GetEntry() == NPC_GUKGUT)
            if (Unit* victim = chief->GetVictim())
                chief->CastSpell(victim, SPELL_BANANA, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_jade_banana_barrage::Throw, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

class quest_jade_slingtail_assault : public QuestScript
{
public:
    quest_jade_slingtail_assault() : QuestScript("quest_jade_slingtail_assault") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus, QuestStatus status) override
    {
        if (status == QUEST_STATUS_REWARDED && player->GetQuestRewardStatus(
            quest->GetQuestId() == QUEST_CARP_DIEM ? QUEST_LET_THEM_BURN : QUEST_CARP_DIEM))
            Line(player, player->FindNearestCreature(NPC_LUSSHAN, 25.0f), 58231, 400);
    }
};

// A Visit with Lorewalker Cho

namespace
{
    enum Visit
    {
        QUEST_BORROWED_BREW = 29889,
        QUEST_VISIT         = 31130,
        NPC_TASTED_BREW     = 56260,
        NPC_PERSONAL_CHO    = 61218,
        NPC_TREE            = 63140,
        NPC_WALL            = 63141,
        NPC_BIRDS           = 63142,

        GO_SHAPELESS_TREE   = 211659,
        GO_ART              = 211661,
        GO_FEED             = 213191,
        MENU_ART            = 14280,

        SPELL_DRINK         = 105583,
        SPELL_DREAM         = 127894,
        SPELL_TRIM          = 123303,
        SPELL_TREE_DONE     = 123307,
        SPELL_ORIGINAL_TREE = 123308,
        SPELL_SHAPED_TREE   = 123310,
        SPELL_PAINT         = 123346,
        SPELL_ANDUIN        = 123371,
        SPELL_ORIGINAL_ART  = 123374,
        SPELL_ABSTRACT      = 123923,
        SPELL_HERO          = 123924,
        SPELL_FEED          = 123945,
        SPELL_BIRDS_DONE    = 123946,
        SPELL_VISIT         = 123331
    };

    Position const Garden[] =
    {
        { -583.4f, -2299.2f, 19.83f, 0.0f },
        { -568.1f, -2321.6f, 18.46f, 4.9f },
        { -596.9f, -2320.7f, 18.53f, 3.0f }
    };

    struct Painting
    {
        uint32 Option;
        uint32 FinishSpell;
        uint32 Detection;
        uint32 Response;
    };

    Painting const Choices[] =
    {
        { 0, SPELL_ANDUIN,   123373, 62652 },
        { 2, SPELL_ABSTRACT, 123920, 63370 },
        { 3, SPELL_HERO,     123921, 63372 }
    };

    uint32 Errand(Player* player)
    {
        if (!player->GetReqKillOrCastCurrentCount(QUEST_VISIT, NPC_TREE))
            return 0;
        if (!player->GetReqKillOrCastCurrentCount(QUEST_VISIT, NPC_WALL))
            return 1;
        if (!player->GetReqKillOrCastCurrentCount(QUEST_VISIT, NPC_BIRDS))
            return 2;
        return 3;
    }

    void WalkTo(Creature* cho, uint32 stop)
    {
        cho->SetWalk(true);
        cho->GetMotionMaster()->MovePoint(stop + 1, Garden[stop]);
    }

    void Invite(Player* player)
    {
        if (!player || !player->IsAlive() || !player->HasAura(SPELL_VISIT))
            return;

        if (!Needs(player, QUEST_VISIT))
        {
            // A saved aura without its guide must not hide the pavilion on login.
            if (!FindCompanion(player, NPC_PERSONAL_CHO))
                player->RemoveAurasDueToSpell(SPELL_VISIT);
            return;
        }

        uint32 stage = Errand(player);
        player->CastSpell(player, stage ? SPELL_SHAPED_TREE : SPELL_ORIGINAL_TREE, true);
        if (stage < 2)
            player->CastSpell(player, SPELL_ORIGINAL_ART, true);
        else if (!player->HasAura(123373) && !player->HasAura(123920) && !player->HasAura(123921))
            player->CastSpell(player, Choices[0].Detection, true);

        if (FindCompanion(player, NPC_PERSONAL_CHO))
            return;

        Position start = stage ? Garden[std::min(stage, 2u)] : Position(-602.15f, -2294.62f, 21.72f, 5.16f);
        if (TempSummon* cho = player->SummonCreature(NPC_PERSONAL_CHO, start, TEMPSUMMON_MANUAL_DESPAWN, 0, 0, true))
        {
            cho->setActive(true);
            cho->SetReactState(REACT_PASSIVE);
            cho->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            if (stage < 3)
                cho->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
            if (!stage)
            {
                Line(player, cho, 62625, 500);
                WalkTo(cho, 0);
                // The client substitutes the actor's name in this emote.
                Perform(player, cho, 8200, [](Player* visitor, Creature* guide)
                {
                    Talk(visitor, guide, 62628, CHAT_MSG_MONSTER_EMOTE);
                });
            }
        }
    }

    bool CanStart(Player* player, uint32 step)
    {
        return Needs(player, QUEST_VISIT) && player->HasAura(SPELL_VISIT) && Errand(player) == step &&
            !player->HasAura(SPELL_TRIM) && !player->HasAura(SPELL_PAINT) && !player->HasAura(SPELL_FEED);
    }

    void FinishDream(Player* player)
    {
        player->RemoveAurasDueToSpell(SPELL_DRINK);
        player->RemoveAurasDueToSpell(SPELL_DREAM);
        if (Needs(player, QUEST_BORROWED_BREW))
            player->KilledMonsterCredit(NPC_TASTED_BREW);
    }
}

class go_jade_dream_brew : public GameObjectScript
{
public:
    go_jade_dream_brew() : GameObjectScript("go_jade_dream_brew") { }

    bool OnGossipHello(Player* player, GameObject*) override
    {
        if (Needs(player, QUEST_BORROWED_BREW) && !player->HasAura(SPELL_DREAM) && !player->IsInCombat())
        {
            player->CastSpell(player, SPELL_DRINK, true);
            player->CastSpell(player, SPELL_DREAM, true);
        }
        return true;
    }
};

class scene_jade_dream_brew : public SceneScript
{
public:
    scene_jade_dream_brew() : SceneScript("scene_jade_dream_brew") { }

    void OnSceneComplete(Player* player, uint32, SceneTemplate const*) override { FinishDream(player); }
    void OnSceneCancel(Player* player, uint32, SceneTemplate const*) override { FinishDream(player); }
};

// 123331 - Summon Personal Cho. Summon him at the active stop rather
// than at the player's feet, including when resuming a partial visit.
class spell_jade_summon_cho : public SpellScript
{
    PrepareSpellScript(spell_jade_summon_cho);

    void Personal(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_jade_summon_cho::Personal, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class spell_jade_cho_visit : public AuraScript
{
    PrepareAuraScript(spell_jade_cho_visit);

    void Arrive(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
            After(player, 300, Invite);
    }

    void Leave(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            if (TempSummon* cho = FindCompanion(player, NPC_PERSONAL_CHO))
                cho->UnSummon();
            for (uint32 spell : { SPELL_TRIM, SPELL_PAINT, SPELL_FEED, SPELL_ORIGINAL_TREE, SPELL_SHAPED_TREE, SPELL_ORIGINAL_ART })
                player->RemoveAurasDueToSpell(spell);
            for (Painting const& painting : Choices)
                player->RemoveAurasDueToSpell(painting.Detection);
            After(player, 100, [](Player* visitor) { PhasingHandler::OnConditionChange(visitor); });
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_jade_cho_visit::Arrive, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_cho_visit::Leave, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class go_jade_cho_garden : public GameObjectScript
{
public:
    go_jade_cho_garden() : GameObjectScript("go_jade_cho_garden") { }

    bool OnGossipHello(Player* player, GameObject* object) override
    {
        switch (object->GetEntry())
        {
            case GO_SHAPELESS_TREE:
                if (CanStart(player, 0))
                {
                    Invite(player);
                    player->CastSpell(player, SPELL_TRIM, true);
                    Creature* cho = FindCompanion(player, NPC_PERSONAL_CHO);
                    Line(player, cho, 62630, 1000);
                    Line(player, cho, 62631, 5400);
                }
                break;
            case GO_ART:
                if (CanStart(player, 1))
                {
                    Invite(player);
                    for (Painting const& painting : Choices)
                        AddGossipItemFor(player, MENU_ART, painting.Option, GOSSIP_SENDER_MAIN, painting.FinishSpell);
                    SendGossipMenuFor(player, 20127, object->GetGUID());
                }
                break;
            case GO_FEED:
                if (CanStart(player, 2))
                {
                    Invite(player);
                    player->CastSpell(player, SPELL_FEED, true);
                    Creature* cho = FindCompanion(player, NPC_PERSONAL_CHO);
                    Line(player, cho, 63374, 900);
                    Line(player, cho, 63375, 5900);
                    Line(player, cho, 63376, 11700);
                }
                break;
        }
        return true;
    }

    bool OnGossipSelect(Player* player, GameObject* object, uint32, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (object->GetEntry() != GO_ART || !CanStart(player, 1))
            return false;

        for (Painting const& painting : Choices)
            if (painting.FinishSpell == action)
            {
                player->CastCustomSpell(SPELL_PAINT, SPELLVALUE_BASE_POINT0, int32(action), player, true);
                Creature* cho = FindCompanion(player, NPC_PERSONAL_CHO);
                Line(player, cho, 62646, 600);
                Line(player, cho, 62647, 5700);
                return true;
            }
        return false;
    }
};

// Cho is a private companion. His lines and movement are handled here
// instead of sending the client spells' generic summon pings (target 120).
class spell_jade_cho_activity : public SpellScript
{
    PrepareSpellScript(spell_jade_cho_activity);

    void HandlePing(SpellEffIndex index)
    {
        uint32 spell = GetEffectInfo()->TriggerSpell;
        if (spell >= 123320 && spell <= 123327)
            PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_cho_activity::HandlePing, EFFECT_ALL, SPELL_EFFECT_FORCE_CAST_2);
    }
};

// Each activity stores its completion spell in the stun effect. Only a
// full cast grants credit, a new painting or tree and the next interaction.
class spell_jade_cho_errand : public AuraScript
{
    PrepareAuraScript(spell_jade_cho_errand);

    void Finish(AuraEffect const* effect, AuraEffectHandleModes)
    {
        Player* player = GetTarget()->ToPlayer();
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE || !Needs(player, QUEST_VISIT) ||
            !player->HasAura(SPELL_VISIT) || !player->IsAlive())
            return;

        Creature* cho = FindCompanion(player, NPC_PERSONAL_CHO);
        if (GetId() == SPELL_TRIM && Errand(player) == 0)
        {
            player->CastSpell(player, SPELL_TREE_DONE, true);
            Line(player, cho, 62632, 300);
            Perform(player, cho, 6000, [](Player*, Creature* guide) { WalkTo(guide, 1); });
            Line(player, cho, 62633, 7900);
            Line(player, cho, 62634, 14600);
        }
        else if (GetId() == SPELL_PAINT && Errand(player) == 1)
        {
            for (Painting const& painting : Choices)
                if (int32(painting.FinishSpell) == effect->GetAmount())
                {
                    player->CastSpell(player, painting.FinishSpell, true);
                    Line(player, cho, painting.Response, 300);
                    Line(player, cho, painting.Response + 1, 6100);
                    Perform(player, cho, 10700, [](Player*, Creature* guide) { WalkTo(guide, 2); });
                    Line(player, cho, 62654, 11800);
                    break;
                }
        }
        else if (GetId() == SPELL_FEED && Errand(player) == 2)
        {
            player->CastSpell(player, SPELL_BIRDS_DONE, true);
            Line(player, cho, 63377, 400);
            if (cho)
                cho->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
        }
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_cho_errand::Finish, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// A teleport can move the player beyond the garden's grid before the
// aura removal hook can find Cho. Avoid leaving a private copy behind.
struct npc_jade_personal_cho : public PassiveAI
{
    npc_jade_personal_cho(Creature* creature) : PassiveAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (TempSummon* summon = me->ToTempSummon())
        {
            Unit* owner = summon->GetSummoner();
            Player* visitor = owner ? owner->ToPlayer() : nullptr;
            if (!visitor || !visitor->HasAura(SPELL_VISIT))
            {
                summon->UnSummon();
                return;
            }

            // The guide can finish the visit and offer the ingredients here.
            // A visitor following the quest marker can also do both at the table.
            if (!Needs(visitor, QUEST_VISIT) && !me->IsWithinDistInMap(visitor, 20.0f))
                visitor->RemoveAurasDueToSpell(SPELL_VISIT);
            else if (!me->IsWithinDistInMap(visitor, 120.0f))
                summon->UnSummon();
        }
    }
};

struct npc_jade_exotic_crane : public PassiveAI
{
    npc_jade_exotic_crane(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* who) override
    {
        if (Player* player = who->ToPlayer())
            if (Needs(player, QUEST_VISIT))
            {
                me->SetWalk(false);
                me->GetMotionMaster()->MovePoint(1, player->GetNearPosition(2.0f, frand(0.0f, 6.28f)));
                me->DespawnOrUnsummon(24000);
            }
    }
};

class quest_jade_visit : public QuestScript
{
public:
    quest_jade_visit() : QuestScript("quest_jade_visit") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus, QuestStatus status) override
    {
        if (quest->GetQuestId() == QUEST_BORROWED_BREW && status == QUEST_STATUS_NONE)
        {
            player->RemoveAurasDueToSpell(SPELL_DRINK);
            player->RemoveAurasDueToSpell(SPELL_DREAM);
        }

        if (quest->GetQuestId() == QUEST_VISIT)
        {
            if (status == QUEST_STATUS_INCOMPLETE)
                After(player, 400, Invite);
            else if (status == QUEST_STATUS_NONE)
                player->RemoveAurasDueToSpell(SPELL_VISIT);
        }
    }
};

// Gathering mist and amberfly wings

namespace
{
    enum Bog
    {
        QUEST_POTENCY     = 29891,
        QUEST_HUE         = 29893,
        NPC_CREEPER       = 56304,
        NPC_HORROR        = 56310,
        NPC_MIST          = 56330,
        NPC_AMBERFLY      = 54559,
        ITEM_HEART        = 76129,
        ITEM_WING         = 76115,
        SPELL_GATHERING   = 105781,
        SPELL_DENSE_MIST  = 105782,
        SPELL_MIST_SCREEN = 105783,
        SPELL_SWAMP_GAS   = 116560,
        SPELL_WING        = 106219
    };

    bool Ready(Player* player)
    {
        return Needs(player, QUEST_POTENCY) && player->IsAlive() && player->HasAura(SPELL_GATHERING) &&
            player->GetReqKillOrCastCurrentCount(QUEST_POTENCY, NPC_CREEPER) >= 8 && !player->HasItemCount(ITEM_HEART, 1) &&
            !FindCompanion(player, NPC_HORROR);
    }

    void Gather(Player* player)
    {
        if (!Needs(player, QUEST_POTENCY) || !player->HasAura(SPELL_GATHERING))
            return;

        uint32 count = player->GetReqKillOrCastCurrentCount(QUEST_POTENCY, NPC_CREEPER);
        if (count >= 4 && !player->HasAura(SPELL_DENSE_MIST))
            player->CastSpell(player, SPELL_DENSE_MIST, true);
        if (count >= 6 && !player->HasAura(SPELL_MIST_SCREEN))
            player->CastSpell(player, SPELL_MIST_SCREEN, true);
    }

    // If the encounter was missed, the player can call the Horror back
    // from the cloud on returning to the bog, without abandoning the quest.
    void Mist(Player* player)
    {
        Gather(player);
        if (Ready(player) && !FindCompanion(player, NPC_MIST))
            if (TempSummon* cloud = Actor(player, NPC_MIST, player->GetNearPosition(3.0f, 2.5f), 300000))
            {
                cloud->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                cloud->GetMotionMaster()->MoveFollow(player, 2.5f, 2.5f);
            }
    }

    void Emerge(Player* player)
    {
        if (!Ready(player))
            return;

        Position position = player->GetFirstCollisionPosition(7.0f, 3.14f);
        if (TempSummon* horror = player->SummonCreature(NPC_HORROR, position, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 300000, 0, true))
        {
            if (TempSummon* cloud = FindCompanion(player, NPC_MIST))
                cloud->UnSummon();

            JadeForest::Talk(player, horror, 54892, CHAT_MSG_RAID_BOSS_EMOTE);
            JadeForest::Talk(player, horror, 55203, CHAT_MSG_MONSTER_YELL);
            horror->AI()->AttackStart(player);
        }
        else
            Mist(player);
    }
}

class quest_jade_potency : public QuestScript
{
public:
    quest_jade_potency() : QuestScript("quest_jade_potency") { }

    void OnQuestObjectiveChange(Player* player, Quest const*, QuestObjective const& objective, int32 oldCount, int32 count) override
    {
        if (objective.ObjectID != NPC_CREEPER || count <= oldCount)
            return;

        switch (count)
        {
            case 1: JadeForest::Talk(player, nullptr, 54888, CHAT_MSG_RAID_BOSS_EMOTE); break;
            case 2: JadeForest::Talk(player, nullptr, 54889, CHAT_MSG_RAID_BOSS_EMOTE); break;
            case 4: JadeForest::Talk(player, nullptr, 54890, CHAT_MSG_RAID_BOSS_EMOTE); break;
            case 6: JadeForest::Talk(player, nullptr, 54891, CHAT_MSG_RAID_BOSS_EMOTE); break;
            case 8: After(player, 800, Emerge); break;
            default: return;
        }

        After(player, 250, Gather);
    }
};

class spell_jade_gathering_mist : public AuraScript
{
    PrepareAuraScript(spell_jade_gathering_mist);

    void Enter(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
            After(player, 500, Mist);
    }

    void Leave(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            player->RemoveAurasDueToSpell(SPELL_DENSE_MIST);
            player->RemoveAurasDueToSpell(SPELL_MIST_SCREEN);
            if (TempSummon* cloud = FindCompanion(player, NPC_MIST))
                cloud->UnSummon();
            if (TempSummon* horror = FindCompanion(player, NPC_HORROR))
                horror->UnSummon();
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_jade_gathering_mist::Enter, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_gathering_mist::Leave, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

struct npc_jade_inconspicuous_mist : public PassiveAI
{
    npc_jade_inconspicuous_mist(Creature* creature) : PassiveAI(creature) { }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        if (player && me->IsSummon() && me->ToTempSummon()->GetSummonerGUID() == player->GetGUID() &&
            me->IsWithinDistInMap(player, 6.0f) && Ready(player))
        {
            result = true;
            Emerge(player);
        }
    }
};

struct npc_jade_mist_horror : public ScriptedAI
{
    npc_jade_mist_horror(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _breath = 3000;
    }

    void UpdateAI(uint32 diff) override
    {
        if (TempSummon* horror = me->ToTempSummon())
        {
            Unit* owner = horror->GetSummoner();
            if (!owner || !owner->HasAura(SPELL_GATHERING) || !me->IsWithinDistInMap(owner, 120.0f))
            {
                horror->UnSummon();
                return;
            }
        }

        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_breath <= diff)
        {
            me->SetFacingToObject(me->GetVictim());
            DoCast(me, SPELL_SWAMP_GAS);
            _breath = 11000;
        }
        else
            _breath -= diff;

        DoMeleeAttackIfReady();
    }

private:
    uint32 _breath = 3000;
};

// A corpse can supply one wing per eligible player. Do not consume it
// when the inventory is full or another member of the group loots it.
struct npc_jade_amberfly : public ScriptedAI
{
    npc_jade_amberfly(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override { Sheared.clear(); }

    GuidSet Sheared;
};

class spell_jade_shear_wings : public SpellScript
{
    PrepareSpellScript(spell_jade_shear_wings);

    npc_jade_amberfly* GetCorpse(Unit* target)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!Needs(player, QUEST_HUE) || !target || target->GetEntry() != NPC_AMBERFLY || target->IsAlive())
            return nullptr;

        Creature* fly = target->ToCreature();
        if (!fly || !fly->isTappedBy(player))
            return nullptr;

        npc_jade_amberfly* ai = CAST_AI(npc_jade_amberfly, fly->AI());
        if (!ai || ai->Sheared.count(player->GetGUID()))
            return nullptr;
        return ai;
    }

    SpellCastResult CheckTarget()
    {
        return GetCorpse(GetExplTargetUnit()) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Shear(SpellEffIndex /*index*/)
    {
        if (npc_jade_amberfly* fly = GetCorpse(GetHitUnit()))
        {
            Player* player = GetCaster()->ToPlayer();
            uint32 count = player->GetItemCount(ITEM_WING);
            player->CastSpell(player, SPELL_WING, true);
            if (player->GetItemCount(ITEM_WING) > count)
                fly->Sheared.insert(player->GetGUID());
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_shear_wings::CheckTarget);
        OnEffectHitTarget += SpellEffectFn(spell_jade_shear_wings::Shear, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Finding Your Center

namespace
{
    enum Meditation
    {
        QUEST_FINDING_CENTER    = 29890,
        NPC_WALKING_CHO         = 64492,
        NPC_MEDITATING          = 56268,
        NPC_TEACHER             = 56269,
        NPC_GONG                = 64285,
        SPELL_MEDITATION        = 105113,
        SPELL_MIST              = 105716,
        SPELL_STRIKE            = 105153,
        SPELL_FRYING_PAN        = 125494,
        SPELL_RING_GONG         = 125917,
        SPELL_FIREWORKS         = 125923,
        SPELL_DOZE              = 105280,
        SPELL_WATER             = 105719,
        SPELL_MEDITATION_CREDIT = 105675,
        SPELL_VISION            = 132401
    };

    // The seats, Cho and the gong use the positions of the original
    // summons (105664, 105667 and 125515).
    Position const Seat = { -624.063f, -2358.86f, 22.8657f, 3.91f };
    Position const Teacher = { -630.465f, -2366.95f, 22.9746f, 0.90f };
    Position const Gong = { -626.964f, -2361.55f, 22.8657f, 3.89f };

    // Climb the slope from the table, then pass between the pillars and
    // the row of candles. A straight line cuts across the meditation seat.
    Position const ToPagoda[] =
    {
        { -565.94f, -2302.01f, 18.47f, 3.75f }, { -585.00f, -2321.00f, 18.46f },
        { -592.00f, -2327.80f, 18.46f }, { -597.00f, -2332.80f, 19.48f },
        { -604.00f, -2339.80f, 22.10f }, { -607.00f, -2342.80f, 22.87f },
        { -618.50f, -2354.25f, 22.87f }, { -621.15f, -2355.56f, 22.87f },
        { -624.50f, -2355.70f, 22.87f }, { -626.18f, -2356.75f, 22.87f },
        { -626.45f, -2359.80f, 22.87f }, { -627.92f, -2362.86f, 22.87f },
        Teacher
    };

    struct Distraction
    {
        uint32 Time;
        Position Approach;
        uint32 Spell;
        int32 Power;
        uint32 Line;
    };

    Distraction const Lesson[] =
    {
        {  8000, { -625.60f, -2360.65f, 22.87f, 0.86f }, SPELL_STRIKE,     22, 64128 },
        { 13300, { -621.26f, -2361.05f, 22.87f, 2.48f }, SPELL_STRIKE,     22, 0     },
        { 19400, { -621.12f, -2356.72f, 22.87f, 3.77f }, SPELL_FRYING_PAN, 32, 64129 },
        { 26400, { -626.00f, -2355.94f, 22.87f, 5.30f }, SPELL_STRIKE,     22, 0     },
        { 36300, { -628.40f, -2362.90f, 22.87f, 0.74f }, SPELL_RING_GONG,  42, 64131 }
    };

    void ClearLesson(Player* player)
    {
        player->RemoveAurasDueToSpell(SPELL_MEDITATION);
        player->RemoveAurasDueToSpell(SPELL_MIST);
        if (TempSummon* gong = FindCompanion(player, NPC_GONG))
            gong->UnSummon();
    }

    void EndAnduinVision(Player* player)
    {
        player->RemoveAurasDueToSpell(SPELL_VISION);
        if (player->GetQuestStatus(QUEST_FINDING_CENTER) == QUEST_STATUS_COMPLETE)
            if (Creature* cho = Actor(player, NPC_TEACHER, Teacher, 11000))
                Line(player, cho, 64690, 600);
    }
}

class quest_jade_finding_center : public QuestScript
{
public:
    quest_jade_finding_center() : QuestScript("quest_jade_finding_center") { }

    void OnQuestStatusChange(Player* player, Quest const*, QuestStatus, QuestStatus status) override
    {
        if (status == QUEST_STATUS_NONE)
        {
            if (Unit* seat = player->GetVehicleBase())
                if (seat->GetEntry() == NPC_MEDITATING)
                    player->ExitVehicle();

            for (uint32 entry : { NPC_WALKING_CHO, NPC_TEACHER })
                if (TempSummon* cho = FindCompanion(player, entry))
                    cho->UnSummon();
            ClearLesson(player);
            return;
        }

        if (status == QUEST_STATUS_INCOMPLETE)
            if (Creature* guide = Actor(player, NPC_WALKING_CHO, ToPagoda[0], 180000))
            {
                Line(player, guide, 64697, 200);
                Perform(player, guide, 2100, [](Player*, Creature* cho)
                {
                    cho->SetWalk(false);
                    cho->GetMotionMaster()->MoveSmoothPath(1, ToPagoda, std::size(ToPagoda));
                });
                Line(player, guide, 64699, 16300);
                Line(player, guide, 64702, 25700);
            }
    }
};

class go_jade_potent_dream_brew : public GameObjectScript
{
public:
    go_jade_potent_dream_brew() : GameObjectScript("go_jade_potent_dream_brew") { }

    bool OnGossipHello(Player* player, GameObject*) override
    {
        if (!Needs(player, QUEST_FINDING_CENTER) || !player->IsAlive() || player->IsInCombat() ||
            player->GetVehicle() || player->HasAura(SPELL_DOZE) || FindCompanion(player, NPC_MEDITATING))
            return true;

        if (TempSummon* seat = Actor(player, NPC_MEDITATING, Seat, 90000))
        {
            for (uint32 entry : { NPC_WALKING_CHO, NPC_TEACHER })
                if (TempSummon* guide = FindCompanion(player, entry))
                    guide->UnSummon();
            player->EnterVehicle(seat, 1);
        }
        return true;
    }
};

struct npc_jade_meditation : public PassiveAI
{
    npc_jade_meditation(Creature* creature) : PassiveAI(creature) { }

    void OnCharmed(bool /*apply*/) override { }

    void PassengerBoarded(Unit* who, int8 /*seat*/, bool apply) override
    {
        Player* player = who->ToPlayer();
        if (!player)
            return;

        if (!apply)
        {
            ClearLesson(player);
            if (!_finished)
                if (Creature* guide = ObjectAccessor::GetCreature(*me, _teacher))
                    guide->DespawnOrUnsummon();
            _finished = true;
            me->DespawnOrUnsummon(200);
            return;
        }

        _student = player->GetGUID();
        me->SetControlled(true, UNIT_STATE_ROOT);
        if (Creature* guide = Actor(player, NPC_TEACHER, Teacher, 82000))
        {
            _teacher = guide->GetGUID();
            guide->SetWalk(true);
            JadeForest::Talk(player, guide, 64687, CHAT_MSG_RAID_BOSS_EMOTE);
            Line(player, guide, 64127, 600);
            guide->Whisper(58157, player);
        }
        player->CastSpell(player, SPELL_MEDITATION, true);
        player->SetPower(POWER_ALTERNATE_POWER, 50);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_finished)
            return;

        _elapsed += diff;
        Player* player = ObjectAccessor::GetPlayer(*me, _student);
        if (!player || player->GetVehicleBase() != me)
        {
            if (_elapsed >= 5000)
                me->DespawnOrUnsummon();
            return;
        }

        Creature* cho = ObjectAccessor::GetCreature(*me, _teacher);
        if (!cho || !Needs(player, QUEST_FINDING_CENTER) || !player->HasAura(SPELL_MEDITATION))
        {
            player->ExitVehicle();
            return;
        }

        // The two vehicle abilities energize seat 1 directly. Relax pulls
        // the spark left and Focus pushes it right. Drift and Cho's
        // distractions continue even while both actions are on cooldown.
        int32 power = player->GetPower(POWER_ALTERNATE_POWER);
        bool failed = power <= 0 || power >= player->GetMaxPower(POWER_ALTERNATE_POWER);
        if (!failed && _elapsed >= _nextTick)
        {
            _nextTick += 500;
            player->ModifyPower(POWER_ALTERNATE_POWER, -1);
        }

        if (!failed && _step < std::size(Lesson))
        {
            Distraction const& action = Lesson[_step];
            if (!_moving && _elapsed + 4200 >= action.Time)
            {
                _moving = true;
                cho->GetMotionMaster()->MovePoint(_step + 1, action.Approach, false);
                if (action.Spell == SPELL_RING_GONG)
                {
                    Actor(player, NPC_GONG, Gong, 8200);
                    Line(player, cho, 64130, 1400);
                }
            }

            if (_elapsed >= action.Time)
            {
                cho->SetFacingToObject(player);
                cho->CastSpell(player, action.Spell, true);
                if (action.Spell == SPELL_RING_GONG)
                    cho->CastSpell(cho, SPELL_FIREWORKS, true);
                if (action.Line)
                    Line(player, cho, action.Line, 1300);
                player->ModifyPower(POWER_ALTERNATE_POWER, action.Power);
                ++_step;
                _moving = false;
            }
        }

        power = player->GetPower(POWER_ALTERNATE_POWER);
        if (failed || power <= 0 || power >= player->GetMaxPower(POWER_ALTERNATE_POWER))
        {
            _finished = true;
            player->ExitVehicle();
            player->CastSpell(player, SPELL_DOZE, true);
            Line(player, cho, 64686, 400);
            Perform(player, cho, 4800, [](Player* student, Creature* teacher)
            {
                teacher->CastSpell(student, SPELL_WATER, true);
                student->RemoveAurasDueToSpell(SPELL_DOZE);
                teacher->DespawnOrUnsummon(4900);
            });
        }
        else if (_elapsed >= 42500)
        {
            _finished = true;
            player->RemoveAurasDueToSpell(SPELL_MEDITATION);
            player->CastSpell(player, SPELL_MEDITATION_CREDIT, true);
            Line(player, cho, 64146);
            Line(player, cho, 64148, 9200);
            Line(player, cho, 64459, 14800);
            Perform(player, cho, 9200, [](Player* student, Creature*)
            {
                if (Unit* seat = student->GetVehicleBase())
                    if (seat->GetEntry() == NPC_MEDITATING)
                        student->CastSpell(student, SPELL_MIST, true);
            });
            Perform(player, cho, 27800, [](Player* student, Creature* teacher)
            {
                if (Unit* seat = student->GetVehicleBase())
                    if (seat->GetEntry() == NPC_MEDITATING)
                        student->ExitVehicle();
                student->RemoveAurasDueToSpell(SPELL_MIST);
                teacher->DespawnOrUnsummon();
                if (student->IsAlive() && student->GetQuestStatus(QUEST_FINDING_CENTER) == QUEST_STATUS_COMPLETE &&
                    student->IsWithinDist3d(Seat.GetPositionX(), Seat.GetPositionY(), Seat.GetPositionZ(), 15.0f))
                    student->CastSpell(student, SPELL_VISION, true);
            });
        }
    }

private:
    ObjectGuid _student;
    ObjectGuid _teacher;
    uint32 _elapsed = 0;
    uint32 _nextTick = 500;
    uint32 _step = 0;
    bool _moving = false;
    bool _finished = false;
};

// The seat, the instructor and their timers are temporary. The client
// must not resume the power bar or the stun without the lesson.
class player_jade_meditation : public PlayerScript
{
public:
    player_jade_meditation() : PlayerScript("player_jade_meditation") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (player->GetMapId() != 870 || player->GetVehicle())
            return;

        player->RemoveAurasDueToSpell(SPELL_MEDITATION);
        player->RemoveAurasDueToSpell(SPELL_MIST);
        player->RemoveAurasDueToSpell(SPELL_DOZE);
    }
};

class scene_jade_anduin_vision : public SceneScript
{
public:
    scene_jade_anduin_vision() : SceneScript("scene_jade_anduin_vision") { }

    void OnSceneComplete(Player* player, uint32, SceneTemplate const*) override { EndAnduinVision(player); }
    void OnSceneCancel(Player* player, uint32, SceneTemplate const*) override { EndAnduinVision(player); }
};

// The Den of Sorrow

namespace
{
    enum DenOfSorrow
    {
        QUEST_SACRED_WATERS   = 29898,
        NPC_TORTURED_SPIRIT   = 56444,
        NPC_FREED_SPIRIT      = 56463,
        NPC_LING              = 56441,
        NPC_FREED_LING        = 56442,
        NPC_ANDUIN            = 56461,
        NPC_CORRUPTION        = 60286,

        SPELL_SUMMON_ANDUIN   = 106077,
        SPELL_SOOTHE          = 106084,
        SPELL_PURIFY          = 106102,
        SPELL_ANGUISH         = 116293,
        SPELL_DEEP_CORRUPTION = 116319,
        SPELL_CORRUPTION      = 116318,
        SPELL_SHADOW_NOVA     = 116471
    };

    struct SacredWater
    {
        uint32 Bowl;
        uint32 Credit;
    };

    SacredWater const Waters[] =
    {
        { 209885, 56457 }, // Body
        { 209888, 56458 }, // Mind
        { 209889, 56459 }, // Spirit
        { 209890, 56460 }  // Heart
    };

    void FreeSpirit(Player* player, Creature* prince, Position const& position)
    {
        prince->CastSpell(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), SPELL_SOOTHE, true);
        Talk(player, prince, RAND(55100, 55101, 55102, 55103));
        if (Creature* spirit = Actor(player, NPC_FREED_SPIRIT, position, 7500))
        {
            spirit->SetFacingToObject(prince);
            Line(player, spirit, RAND(55104, 55106, 55109, 55110, 55114), 1500);
        }
    }

    void FreeLing(Player* player, Creature* prince, Position const& position)
    {
        prince->CastSpell(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), SPELL_PURIFY, true);
        Creature* ling = Actor(player, NPC_FREED_LING, position, 63000);
        if (!ling)
            return;

        ling->SetFacingToObject(prince);
        Line(player, prince, 55135);
        Line(player, ling, 55127, 4500);
        Line(player, prince, 55133, 10900);
        Line(player, ling, 55128, 13600);
        Line(player, ling, 55129, 19400);
        Line(player, ling, 55130, 25100);
        Line(player, ling, 55131, 31900);
        Line(player, prince, 55134, 38700);
        Line(player, ling, 55132, 42300);
        Line(player, ling, 58191, 49500);
        Line(player, prince, 58192, 56100);
    }
}

// Spell 106077 is an area aura. Its original summon point is at the
// Whitepaws' camp, even when the player logs back in inside the cave.
class spell_jade_summon_anduin : public SpellScript
{
    PrepareSpellScript(spell_jade_summon_anduin);

    void SetDestination(SpellDestination& destination)
    {
        Unit* player = GetCaster();
        if (player->GetExactDist(destination._position) > 20.0f)
            destination.Relocate(player->GetNearPosition(1.5f, 2.2f));
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_jade_summon_anduin::SetDestination, EFFECT_0, TARGET_DEST_DB);
    }
};

struct npc_jade_anduin_follower : public PassiveAI
{
    npc_jade_anduin_follower(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* player) override
    {
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->setActive(true);
        me->GetMotionMaster()->MoveFollow(player, 2.0f, 2.3f);
    }

    void UpdateAI(uint32 diff) override
    {
        if (TempSummon* prince = me->ToTempSummon())
        {
            Unit* owner = prince->GetSummoner();
            if (!owner || !owner->IsAlive() || !owner->HasAura(SPELL_SUMMON_ANDUIN))
            {
                prince->UnSummon();
                return;
            }

            if (IsStranded(me, owner, diff, _behind))
            {
                me->GetMotionMaster()->Clear(false);
                me->NearTeleportTo(owner->GetFirstCollisionPosition(2.0f, 2.3f));
            }
            else if (!me->HasUnitState(UNIT_STATE_FOLLOW))
                me->GetMotionMaster()->MoveFollow(owner, 2.0f, 2.3f);
        }
    }

private:
    uint32 _behind = 0;
};

class go_jade_sacred_waters : public GameObjectScript
{
public:
    go_jade_sacred_waters() : GameObjectScript("go_jade_sacred_waters") { }

    bool OnGossipHello(Player* player, GameObject* bowl) override
    {
        if (Needs(player, QUEST_SACRED_WATERS))
            for (SacredWater const& water : Waters)
                if (bowl->GetEntry() == water.Bowl && !player->GetReqKillOrCastCurrentCount(QUEST_SACRED_WATERS, water.Credit))
                {
                    player->KilledMonsterCredit(water.Credit);
                    break;
                }
        return true;
    }
};

struct npc_jade_deep_corruption : public PassiveAI
{
    npc_jade_deep_corruption(Creature* creature) : PassiveAI(creature) { }

    void Reset() override
    {
        me->CastSpell(me, SPELL_CORRUPTION, true);
    }
};

struct npc_jade_spirit_guardian : public ScriptedAI
{
    npc_jade_spirit_guardian(Creature* creature) : ScriptedAI(creature), _pools(me) { }

    void Reset() override
    {
        _pools.DespawnAll();
        _events.Reset();
    }

    void EnterCombat(Unit* /*who*/) override
    {
        if (me->GetEntry() == NPC_LING)
        {
            me->Yell(55118);
            _events.ScheduleEvent(EVENT_CORRUPTION, urand(6000, 12000));
            _events.ScheduleEvent(EVENT_NOVA, 13500);
        }
        else
            _events.ScheduleEvent(EVENT_ANGUISH, urand(2000, 5000));
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_CORRUPTION)
            _pools.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _pools.Despawn(summon);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _pools.DespawnAll();
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 70.0f);
        for (Player* player : players)
            if (me->isTappedBy(player) && player->HasAura(SPELL_SUMMON_ANDUIN))
                if (Creature* anduin = FindCompanion(player, NPC_ANDUIN))
                {
                    if (me->GetEntry() == NPC_TORTURED_SPIRIT)
                        FreeSpirit(player, anduin, *me);
                    else
                        FreeLing(player, anduin, *me);
                }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_ANGUISH:
                DoCastVictim(SPELL_ANGUISH);
                _events.ScheduleEvent(EVENT_ANGUISH, urand(12000, 20000));
                break;
            case EVENT_CORRUPTION:
                if (Unit* victim = SelectTarget(SELECT_TARGET_RANDOM, 0, 30.0f, true))
                    DoCast(victim, SPELL_DEEP_CORRUPTION);
                _events.ScheduleEvent(EVENT_CORRUPTION, urand(8000, 14000));
                break;
            case EVENT_NOVA:
                DoCast(me, SPELL_SHADOW_NOVA);
                _events.ScheduleEvent(EVENT_NOVA, 15500);
                break;
        }
        DoMeleeAttackIfReady();
    }

private:
    enum Events
    {
        EVENT_ANGUISH = 1,
        EVENT_CORRUPTION,
        EVENT_NOVA
    };

    EventMap _events;
    SummonList _pools;
};

// Anduin's Decision

namespace
{
    enum Decision
    {
        QUEST_DECISION      = 29901,
        NPC_PRINCE          = 56485,
        NPC_REN             = 56486,
        NPC_LINA            = 56487,
        NPC_DECISION_SULLY  = 56488,
        NPC_DECISION_AMBER  = 54620,
        NPC_ADMIRAL         = 60970,

        SPELL_SUMMON_PRINCE = 106176,
        SPELL_SUMMON_SCOUTS = 106179,
        SPELL_CONTROL       = 106185,
        SPELL_CONTROLLED    = 106186
    };

    void Prepare(Creature* actor, uint32 duration)
    {
        actor->SetReactState(REACT_PASSIVE);
        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        actor->DespawnOrUnsummon(duration);
    }

    void LeaveCamp(Player* player, Creature* actor, float offset)
    {
        Perform(player, actor, 32700, [offset](Player*, Creature* runner)
        {
            runner->SetWalk(false);
            // Follow the curve of the road up the hill, keeping the three abreast.
            Position const road[] =
            {
                runner->GetPosition(), { -33.0f + offset, -3156.0f, 86.25f }, { -28.0f + offset, -3162.0f, 88.45f },
                { -24.0f + offset, -3169.0f, 89.42f }, { -20.0f + offset, -3174.0f, 89.3f },
                { -13.0f + offset, -3181.0f, 88.73f }, { -6.0f + offset, -3187.0f, 87.6f }
            };
            runner->GetMotionMaster()->MoveSmoothPath(1, road, std::size(road));
        });
    }

    void MoveScout(Creature* scout, bool leave)
    {
        Position sully[] =
        {
            { -64.60f, -3147.84f, 82.06f }, { -59.5f, -3148.0f, 84.06f }, { -54.0f, -3148.8f, 85.82f },
            { -49.0f, -3149.4f, 86.16f }, { -42.3f, -3149.8f, 86.2f }
        };
        Position amber[] =
        {
            { -66.6f, -3145.09f, 81.0f }, { -60.0f, -3145.9f, 83.79f }, { -54.0f, -3146.5f, 85.63f },
            { -49.0f, -3147.2f, 86.16f }, { -44.8f, -3147.5f, 86.2f }
        };
        auto& path = scout->GetEntry() == NPC_DECISION_SULLY ? sully : amber;
        if (leave)
            std::reverse(std::begin(path), std::end(path));

        scout->SetWalk(false);
        scout->GetMotionMaster()->MoveSmoothPath(leave ? 2 : 1, path, std::size(path));
    }

    void Scouts(Player* player)
    {
        Creature* prince = FindCompanion(player, NPC_PRINCE);
        Creature* sully = FindCompanion(player, NPC_DECISION_SULLY);
        Creature* amber = FindCompanion(player, NPC_DECISION_AMBER);
        if (!prince || !sully || !amber)
            return;

        Prepare(sully, 52400);
        Prepare(amber, 51700);
        MoveScout(sully, false);
        MoveScout(amber, false);
        Perform(player, prince, 3600, [](Player* listener, Creature* anduin)
        {
            if (Creature* scout = FindCompanion(listener, NPC_DECISION_SULLY))
            {
                scout->SetFacingToObject(anduin);
                anduin->SetFacingToObject(scout);
            }
        });
        Line(player, sully, 55161, 4200);
        Line(player, sully, 55162, 7600);
        Line(player, prince, 55163, 10200);
        Perform(player, prince, 14200, [](Player* listener, Creature* anduin)
        {
            anduin->CastSpell(anduin, SPELL_CONTROL, true);
            if (Creature* scout = FindCompanion(listener, NPC_DECISION_SULLY))
                scout->CastSpell(scout, SPELL_CONTROLLED, true);

            if (Creature* spy = FindCompanion(listener, NPC_DECISION_AMBER))
                if (Creature* dwarf = FindCompanion(listener, NPC_DECISION_SULLY))
                    spy->SetFacingToObject(dwarf);
        });
        Line(player, sully, 55164, 16300);
        Perform(player, prince, 21700, [](Player*, Creature* anduin) { anduin->RemoveAurasDueToSpell(SPELL_CONTROL); });
        Line(player, prince, 55165, 22300);
        Line(player, amber, 55166, 25300);
        Perform(player, sully, 27600, [](Player* listener, Creature* scout)
        {
            scout->RemoveAurasDueToSpell(SPELL_CONTROLLED);
            if (Creature* spy = FindCompanion(listener, NPC_DECISION_AMBER))
                scout->SetFacingToObject(spy);
        });
        Line(player, sully, 55167, 28600);
        Line(player, amber, 55168, 31100);
        Line(player, sully, 55170, 34900);
        Line(player, amber, 55169, 38100);
        Perform(player, amber, 41200, [](Player*, Creature* scout)
        {
            MoveScout(scout, true);
        });
        Line(player, sully, 58214, 42300);
        Perform(player, sully, 44700, [](Player*, Creature* scout)
        {
            MoveScout(scout, true);
        });
    }

    // The last of the three chained summons (106178) grants the talk
    // objective and phases out the static family for this player.
    void Refusal(Player* player)
    {
        Creature* prince = FindCompanion(player, NPC_PRINCE);
        Creature* ren = FindCompanion(player, NPC_REN);
        Creature* lina = FindCompanion(player, NPC_LINA);
        if (!prince || !ren || !lina)
            return;

        for (Creature* actor : { prince, ren, lina })
            Prepare(actor, 40500);

        prince->SetFacingToObject(player);
        ren->SetStandState(UNIT_STAND_STATE_SLEEP);
        Line(player, prince, 55159);
        Perform(player, ren, 2500, [](Player*, Creature* father)
        {
            father->SetStandState(UNIT_STAND_STATE_STAND);
        });
        Line(player, prince, 55160, 3500);
        Perform(player, prince, 8500, [](Player* listener, Creature*)
        {
            listener->CastSpell(listener, SPELL_SUMMON_SCOUTS, true);
            After(listener, 250, Scouts);
        });
        LeaveCamp(player, prince, 0.0f);
        LeaveCamp(player, lina, 1.5f);
        LeaveCamp(player, ren, -1.5f);
    }
}

class npc_jade_anduins_decision : public CreatureScript
{
public:
    npc_jade_anduins_decision() : CreatureScript("npc_jade_anduins_decision") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!Needs(player, QUEST_DECISION))
            return false;

        AddGossipItemFor(player, 13254, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, 18702, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature*, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && Needs(player, QUEST_DECISION) && !FindCompanion(player, NPC_PRINCE))
        {
            player->CastSpell(player, SPELL_SUMMON_PRINCE, true);
            After(player, 300, Refusal);
        }
        return true;
    }
};

class quest_jade_anduins_decision : public QuestScript
{
public:
    quest_jade_anduins_decision() : QuestScript("quest_jade_anduins_decision") { }

    void OnQuestStatusChange(Player* player, Quest const*, QuestStatus, QuestStatus status) override
    {
        if (status == QUEST_STATUS_NONE)
        {
            for (uint32 entry : { NPC_PRINCE, NPC_REN, NPC_LINA, NPC_DECISION_SULLY, NPC_DECISION_AMBER })
                if (TempSummon* actor = FindCompanion(player, entry))
                    actor->UnSummon();
        }
        else if (status == QUEST_STATUS_REWARDED)
            Line(player, player->FindNearestCreature(NPC_ADMIRAL, 12.0f), 61205, 800);
    }
};

// Honeydew Village - Regroup!

namespace
{
    enum HoneydewQuests
    {
        QUEST_REGROUP        = 29694,
        QUEST_CONSEQUENCE    = 31771,
        QUEST_SEEKING_ZINJUN = 31774
    };

    enum HoneydewCreatures
    {
        NPC_HONEYDEW_KIRYN     = 55141,
        NPC_HONEYDEW_RIVETT    = 55146,
        NPC_HONEYDEW_GORROK    = 55162,
        NPC_HONEYDEW_SHOKIA    = 55170,
        NPC_KAI_LIN            = 66853,
        NPC_HONEYDEW_TARAN_ZHU = 66665
    };

    struct Survivor
    {
        uint32 Entry;
        uint32 Menu;
        uint32 Text;
    };

    Survivor const Survivors[] =
    {
        { NPC_HONEYDEW_KIRYN,  13087, 18387 },
        { NPC_HONEYDEW_RIVETT, 13090, 18388 },
        { NPC_HONEYDEW_GORROK, 13091, 18389 },
        { NPC_HONEYDEW_SHOKIA, 13098, 18392 }
    };
}

class npc_jade_regroup : public CreatureScript
{
public:
    npc_jade_regroup() : CreatureScript("npc_jade_regroup") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        for (Survivor const& survivor : Survivors)
            if (survivor.Entry == creature->GetEntry())
            {
                if (CanRescue(player, creature))
                    AddGossipItemFor(player, survivor.Menu, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
                SendGossipMenuFor(player, survivor.Text, creature);
                return true;
            }
        return false;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action != GOSSIP_ACTION_INFO_DEF || !CanRescue(player, creature))
            return true;

        // Each survivor independently moves to the village. The departing
        // actor belongs to this player, so another group can still find help.
        uint32 entry = creature->GetEntry();
        Position start = creature->GetPosition();
        player->KilledMonsterCredit(entry);
        PhasingHandler::OnConditionChange(player);
        TempSummon* survivor = player->SummonCreature(entry, start, TEMPSUMMON_TIMED_DESPAWN, 31000, 0, true);
        if (!survivor)
            return true;

        survivor->SetUInt32Value(UNIT_NPC_FLAGS, 0);
        survivor->SetReactState(REACT_PASSIVE);
        survivor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
        uint32 depart = 4000;
        switch (entry)
        {
            case NPC_HONEYDEW_KIRYN:
            {
                Creature* helper = player->FindNearestCreature(NPC_KAI_LIN, 12.0f);
                survivor->SetStandState(UNIT_STAND_STATE_DEAD);
                Line(player, helper, 67992, 100);
                Line(player, helper, 67993, 4100);
                Line(player, helper, 67999, 7700);
                Line(player, helper, 67997, 11700);
                After(player, 13800, [guid = survivor->GetGUID()](Player* rescuer)
                {
                    if (Creature* kiryn = ObjectAccessor::GetCreature(*rescuer, guid))
                        kiryn->SetStandState(UNIT_STAND_STATE_STAND);
                });
                Line(player, survivor, 67998, 14000);
                Line(player, survivor, 53473, 16400);
                Line(player, survivor, 53475, 20600);
                depart = 24000;
                break;
            }
            case NPC_HONEYDEW_RIVETT:
                survivor->GetMotionMaster()->MoveJump(3314.1f, -680.4f, 224.65f, 4.0f, 3.0f);
                Line(player, survivor, 67906, 1600);
                Line(player, survivor, 67908, 4500);
                depart = 9000;
                break;
            case NPC_HONEYDEW_GORROK:
                Line(player, survivor, 53499, 200);
                depart = 6500;
                break;
            case NPC_HONEYDEW_SHOKIA:
                Line(player, survivor, 53505, 200);
                depart = 4500;
                break;
        }

        After(player, depart, [guid = survivor->GetGUID()](Player* rescuer)
        {
            if (Creature* actor = ObjectAccessor::GetCreature(*rescuer, guid))
            {
                actor->SetWalk(false);
                actor->GetMotionMaster()->MovePoint(1, actor->GetFirstCollisionPosition(33.0f,
                    actor->GetAngle(3012.0f, -583.0f) - actor->GetOrientation()));
                actor->DespawnOrUnsummon(5500);
            }
        });
        return true;
    }

private:
    static bool CanRescue(Player* player, Creature* creature)
    {
        return Needs(player, QUEST_REGROUP) && !creature->IsSummon() && player->IsInPhase(creature) &&
            !player->GetReqKillOrCastCurrentCount(QUEST_REGROUP, creature->GetEntry());
    }
};

struct npc_jade_ellie : public ScriptedAI
{
    explicit npc_jade_ellie(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!Needs(player, QUEST_REGROUP) || !me->IsWithinDistInMap(player, 18.0f) || !_visitors.insert(player->GetGUID()).second)
            return;

        Creature* rivett = me->FindNearestCreature(NPC_HONEYDEW_RIVETT, 12.0f);
        Line(player, rivett, urand(67864, 67869), 300);
        Line(player, me, urand(67887, 67892), 2900);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer <= diff)
        {
            _visitors.clear();
            _timer = 40000;
        }
        else
            _timer -= diff;
    }

private:
    uint32 _timer = 40000;
    GuidSet _visitors;
};

class player_jade_honeydew : public PlayerScript
{
public:
    player_jade_honeydew() : PlayerScript("player_jade_honeydew") { }

    void OnQuestStatusChange(Player* player, uint32 quest) override
    {
        if (!player->IsInWorld() || player->GetMapId() != 870)
            return;

        if (quest == QUEST_CONSEQUENCE && player->GetQuestRewardStatus(quest))
        {
            Creature* zhu = player->FindNearestCreature(NPC_HONEYDEW_TARAN_ZHU, 18.0f);
            Line(player, zhu, 68152, 500);
            Line(player, zhu, 68153, 8000);
        }
        else if (quest == QUEST_SEEKING_ZINJUN && Needs(player, quest))
        {
            After(player, 200, [](Player* traveler)
            {
                TempSummon* zhu = traveler->SummonCreature(NPC_HONEYDEW_TARAN_ZHU, { 3008.0f, -582.4f, 243.0f, 5.85f },
                    TEMPSUMMON_TIMED_DESPAWN, 38000, 0, true);
                if (!zhu)
                    return;

                zhu->SetUInt32Value(UNIT_NPC_FLAGS, 0);
                Line(traveler, zhu, 67712, 1000);
                Line(traveler, zhu, 67713, 8000);
                Line(traveler, zhu, 68383, 17000);
                After(traveler, 23300, [guid = zhu->GetGUID()](Player* visitor)
                {
                    if (Creature* actor = ObjectAccessor::GetCreature(*visitor, guid))
                    {
                        actor->Mount(41990);
                        actor->SetCanFly(true);
                        actor->SetDisableGravity(true);
                        actor->SetSpeedRate(MOVE_RUN, 3.5f);
                        actor->GetMotionMaster()->MovePoint(1, 2730.0f, -761.0f, 423.0f, false);
                    }
                });
            });
        }
    }
};

// Priorities!

namespace
{
    enum KegsQuests
    {
        QUEST_APPLEBLOOM = 31739,
        QUEST_ELLIE      = 31772,
        QUEST_GI_OH      = 31978
    };

    struct Delivery
    {
        uint32 Carrier;
        uint32 Credit;
        uint32 Greeting;
        uint32 Auras[6];
        uint32 Lines[6];
    };

    Delivery const Applebloom =
    {
        66209, 64354, 67365,
        { 131855, 131856, 131857, 131858, 131859, 131860 },
        { 67351, 67352, 67353, 67354, 67355, 67356 }
    };

    Delivery const Honeybrew =
    {
        66874, 66873, 68021,
        { 131417, 131433, 131418, 131434, 131419, 131435 },
        { 68128, 68110, 68126, 68111, 68129, 68133 }
    };

    uint32 ActiveDelivery(Player* owner)
    {
        if (owner && owner->GetMapId() == 870 && owner->IsAlive())
            for (uint32 quest : { QUEST_APPLEBLOOM, QUEST_ELLIE, QUEST_GI_OH })
                if (Needs(owner, quest) || owner->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE)
                    return quest;
        return 0;
    }

    Delivery const& Route(uint32 quest)
    {
        return quest == QUEST_APPLEBLOOM ? Applebloom : Honeybrew;
    }

    // The objective is authoritative even after logout or losing the follower.
    void SetKegs(Creature* carrier, Delivery const& delivery, uint32 count)
    {
        for (uint32 spell : delivery.Auras)
            carrier->RemoveAurasDueToSpell(spell);
        if (count && count <= 6)
            carrier->CastSpell(carrier, delivery.Auras[count - 1], true);
    }

    TempSummon* GetCarrier(Player* player, uint32 quest)
    {
        Delivery const& delivery = Route(quest);
        TempSummon* carrier = FindCompanion(player, delivery.Carrier);
        if (!carrier)
        {
            carrier = player->SummonCreature(delivery.Carrier, player->GetNearPosition(2.0f, 2.4f), TEMPSUMMON_MANUAL_DESPAWN, 0, 0, true);
            if (carrier)
            {
                carrier->GetMotionMaster()->MoveFollow(player, 2.0f, 2.4f);
                SetKegs(carrier, delivery, player->GetReqKillOrCastCurrentCount(quest, delivery.Credit));
            }
        }
        return carrier;
    }
}

struct npc_jade_keg_carrier : public PassiveAI
{
    explicit npc_jade_keg_carrier(Creature* creature) : PassiveAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsSummon())
            return;
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        _timer = 1000;

        Unit* owner = me->ToTempSummon()->GetSummoner();
        uint32 quest = owner ? ActiveDelivery(owner->ToPlayer()) : 0;
        if (!quest || Route(quest).Carrier != me->GetEntry() || !me->IsWithinDistInMap(owner, 100.0f))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (me->GetEntry() == Honeybrew.Carrier && ++_idle >= 45)
        {
            uint32 const lines[] = { 68119, 68115, 68114, 68116, 68121 };
            JadeForest::Talk(owner->ToPlayer(), me, lines[_line]);
            _line = (_line + 1) % std::size(lines);
            _idle = 0;
        }
    }

private:
    uint32 _timer = 1000;
    uint8 _idle = 0;
    uint8 _line = 0;
};

class go_jade_keg : public GameObjectScript
{
public:
    explicit go_jade_keg(char const* name) : GameObjectScript(name) { }

    bool OnGossipHello(Player* player, GameObject* barrel) override
    {
        uint32 quest = ActiveDelivery(player);
        if (!quest || !Needs(player, quest) || (barrel->GetEntry() == 215695) != (quest != QUEST_APPLEBLOOM) ||
            barrel->getLootState() != GO_READY || !barrel->isSpawned())
            return true;

        Delivery const& delivery = Route(quest);
        uint32 count = player->GetReqKillOrCastCurrentCount(quest, delivery.Credit);
        if (count < 6)
            if (TempSummon* carrier = GetCarrier(player, quest))
            {
                barrel->SetLootState(GO_JUST_DEACTIVATED);
                carrier->SetFacingToObject(barrel);
                carrier->HandleEmoteCommand(EMOTE_ONESHOT_LOOT);
                player->KilledMonsterCredit(delivery.Credit);
                SetKegs(carrier, delivery, count + 1);
                JadeForest::Talk(player, carrier, delivery.Lines[count]);
            }

        return true;
    }
};

class player_jade_priorities : public PlayerScript
{
public:
    player_jade_priorities() : PlayerScript("player_jade_priorities") { }

    void OnLogin(Player* player, bool /*first*/) override { RestoreCarrier(player); }
    void OnMapChanged(Player* player) override { RestoreCarrier(player); }

    void OnQuestStatusChange(Player* player, uint32 quest) override
    {
        if ((quest != QUEST_APPLEBLOOM && quest != QUEST_ELLIE && quest != QUEST_GI_OH) ||
            !player->IsInWorld() || player->GetMapId() != 870)
            return;

        Delivery const& delivery = Route(quest);
        if (Needs(player, quest))
            Line(player, GetCarrier(player, quest), delivery.Greeting, 500);
        else if (player->GetQuestStatus(quest) != QUEST_STATUS_COMPLETE)
            if (TempSummon* carrier = FindCompanion(player, delivery.Carrier))
            {
                if (quest != QUEST_APPLEBLOOM && !player->GetQuestRewardStatus(quest))
                    JadeForest::Talk(player, carrier, 68084);
                carrier->DespawnOrUnsummon();
            }
    }

private:
    static void RestoreCarrier(Player* player)
    {
        if (ActiveDelivery(player))
            After(player, 500, [](Player* owner)
            {
                if (uint32 quest = ActiveDelivery(owner))
                    GetCarrier(owner, quest);
            });
    }
};

// Seeking Zin'jun

namespace
{
    enum ZinjunQuests
    {
        QUEST_MONSTROSITY = 29743,
        QUEST_CRYIN       = 29765,
        QUEST_SEEIN_RED   = 29804
    };

    enum ZinjunCreatures
    {
        NPC_ZINJUN           = 55497,
        NPC_ZINJUN_RECOVERED = 67153,
        NPC_ZINJUN_SPIRIT    = 61868,
        NPC_SNUFF            = 61869
    };

    TempSummon* Companion(Player* player)
    {
        if (TempSummon* follower = FindCompanion(player, NPC_ZINJUN))
            return follower;
        return FindCompanion(player, NPC_ZINJUN_RECOVERED);
    }

    bool NeedsCompanion(Player* player)
    {
        return Needs(player, QUEST_CRYIN) || player->GetQuestStatus(QUEST_CRYIN) == QUEST_STATUS_COMPLETE ||
            Needs(player, QUEST_SEEIN_RED);
    }

    TempSummon* Join(Player* player, uint32 entry)
    {
        TempSummon* follower = Companion(player);
        if (!follower && player->GetMapId() == 870 && NeedsCompanion(player))
        {
            follower = player->SummonCreature(entry, player->GetNearPosition(2.0f, 2.4f), TEMPSUMMON_MANUAL_DESPAWN, 0, 0, true);
            if (follower)
            {
                follower->CastSpell(follower, 119437, true); // Zin'Jun's Blindfold
                follower->GetMotionMaster()->MoveFollow(player, 2.0f, 2.4f);
            }
        }
        return follower;
    }
}

struct npc_jade_zinjun_follower : public PassiveAI
{
    explicit npc_jade_zinjun_follower(Creature* creature) : PassiveAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (_check > diff)
        {
            _check -= diff;
            return;
        }

        _check = 1000;
        if (TempSummon* summon = me->ToTempSummon())
        {
            Player* player = ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID());
            if (!player || !me->IsWithinDistInMap(player, 100.0f) || !player->IsAlive())
                summon->UnSummon();
            else if (!NeedsCompanion(player) && player->GetQuestStatus(QUEST_SEEIN_RED) != QUEST_STATUS_COMPLETE)
            {
                // Allow time to pick up the follow-up from the moving questgiver.
                if (!player->GetQuestRewardStatus(QUEST_CRYIN) || !--_wait)
                    summon->UnSummon();
            }
        }
    }

private:
    uint32 _check = 1000;
    uint32 _wait = 120;
};

class npc_jade_zinjun : public CreatureScript
{
public:
    npc_jade_zinjun() : CreatureScript("npc_jade_zinjun") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!NeedsCompanion(player) || Companion(player))
            return false;

        player->PrepareQuestMenu(creature->GetGUID());
        AddGossipItemFor(player, 53000, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, 870000, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && NeedsCompanion(player) && !Companion(player))
            Line(player, Join(player, NPC_ZINJUN_RECOVERED), 53962, 500);
        return true;
    }
};

class quest_jade_zinjun : public QuestScript
{
public:
    quest_jade_zinjun() : QuestScript("quest_jade_zinjun") { }

    void OnQuestObjectiveChange(Player* player, Quest const* quest, QuestObjective const& objective, int32 oldAmount, int32 newAmount) override
    {
        if (quest->GetQuestId() != QUEST_CRYIN || newAmount <= oldAmount || objective.ObjectID < 74160 || objective.ObjectID > 74163)
            return;

        // Rifle, left eye, right eye and Snuff each have a distinct reaction.
        Line(player, Companion(player), 53964 + (objective.ObjectID - 74160), 300);
    }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus /*oldStatus*/, QuestStatus status) override
    {
        if (status == QUEST_STATUS_NONE)
        {
            if (TempSummon* follower = Companion(player))
                follower->UnSummon();
            return;
        }

        if (status == QUEST_STATUS_INCOMPLETE)
        {
            if (TempSummon* follower = Join(player, NPC_ZINJUN))
                Line(player, follower, quest->GetQuestId() == QUEST_CRYIN ? 53962 : 61001, 500);
            return;
        }

        if (quest->GetQuestId() != QUEST_SEEIN_RED)
            return;

        if (status == QUEST_STATUS_COMPLETE)
        {
            if (TempSummon* follower = Companion(player))
            {
                follower->GetMotionMaster()->Clear();
                follower->StopMoving();
                follower->SetStandState(UNIT_STAND_STATE_SLEEP);
                Talk(player, follower, 53969);
                follower->DespawnOrUnsummon(7500);
            }
        }
        else if (status == QUEST_STATUS_REWARDED)
        {
            for (uint32 entry : { NPC_ZINJUN_SPIRIT, NPC_SNUFF })
                if (TempSummon* spirit = player->SummonCreature(entry, player->GetNearPosition(3.0f, entry == NPC_SNUFF ? 1.6f : 1.0f),
                    TEMPSUMMON_TIMED_DESPAWN, 8500, 0, true))
                {
                    spirit->SetFacingToObject(player);
                    spirit->CastSpell(spirit, 9617, true);
                    if (entry == NPC_ZINJUN_SPIRIT)
                        Line(player, spirit, 53970, 800);
                }
        }
    }
};

class go_jade_statue : public GameObjectScript
{
public:
    go_jade_statue() : GameObjectScript("go_jade_statue") { }

    bool OnGossipHello(Player* player, GameObject* statue) override
    {
        if (Needs(player, QUEST_MONSTROSITY))
        {
            uint32 menu = statue->GetGOInfo()->goober.gossipID;
            if (!player->GetReqKillOrCastCurrentCount(QUEST_MONSTROSITY, Credit(statue)))
                AddGossipItemFor(player, menu, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);

            player->PlayerTalkClass->SendGossipMenu(player->GetGossipTextId(menu, statue), statue->GetGUID());
        }
        return true;
    }

    bool OnGossipSelect(Player* player, GameObject* statue, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && Needs(player, QUEST_MONSTROSITY))
            if (uint32 credit = Credit(statue))
                player->KilledMonsterCredit(credit);
        return true;
    }

private:
    static uint32 Credit(GameObject* statue)
    {
        switch (statue->GetEntry())
        {
            case 212182: return 55379;
            case 212183: return 55383;
            case 212184: return 55388;
            case 212186: return 55392;
            default:     return 0;
        }
    }
};

// Strongarm Airstrip

namespace
{
    enum StrongarmQuests
    {
        QUEST_CHOPPERTUNITY = 31777,
        QUEST_UNRELIABLE    = 31778
    };

    enum StrongarmCreatures
    {
        NPC_STRONGARM_GYROCOPTER = 65843,
        NPC_COGSWING             = 65882,
        NPC_LAVENDERP            = 65883,
        NPC_MECHANIC_CREDIT      = 65901,
        NPC_VOLUNTEER            = 65974,
        NPC_CHILD                = 67090
    };
}

struct npc_jade_strongarm_mechanic : public ScriptedAI
{
    explicit npc_jade_strongarm_mechanic(Creature* creature) : ScriptedAI(creature) { }

    void EnterCombat(Unit* victim) override
    {
        if (Creature* partner = FindPartner())
            if (!partner->IsInCombat())
                partner->AI()->AttackStart(victim);
        _primary = 3000;
        _secondary = me->GetEntry() == NPC_COGSWING ? 10000 : 6000;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        bool engineer = me->GetEntry() == NPC_COGSWING;
        if (_primary <= diff)
        {
            if (engineer)
                DoCastSelf(131074); // Gyrocopter Attack
            else
                DoCastVictim(131642); // Electric Shock
            _primary = engineer ? 12000 : 5000;
        }
        else
            _primary -= diff;
        if (_secondary <= diff)
        {
            DoCastVictim(engineer ? 7978 : 131643); // Throw Dynamite / Super Shrink Ray
            _secondary = engineer ? 10000 : 5000;
        }
        else
            _secondary -= diff;
        DoMeleeAttackIfReady();
    }

    void JustDied(Unit* killer) override
    {
        // Both engineers share one objective in the Legion quest log.
        if (FindPartner())
            return;

        Player* player = me->GetLootRecipient();
        if (!player && killer)
            player = killer->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (player)
            player->RewardPlayerAndGroupAtEvent(NPC_MECHANIC_CREDIT, player);
    }

private:
    Creature* FindPartner() const
    {
        return me->FindNearestCreature(me->GetEntry() == NPC_COGSWING ? NPC_LAVENDERP : NPC_COGSWING, 100.0f);
    }

    uint32 _primary = 0;
    uint32 _secondary = 0;
};

class npc_jade_volunteer : public CreatureScript
{
public:
    npc_jade_volunteer() : CreatureScript("npc_jade_volunteer") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        bool child = creature->GetEntry() == NPC_CHILD;
        if (Needs(player, QUEST_UNRELIABLE))
            AddGossipItemFor(player, child ? 53002 : 53001, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, child ? 21637 : 21636, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action != GOSSIP_ACTION_INFO_DEF || !Needs(player, QUEST_UNRELIABLE) || !creature->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP))
            return true;

        static uint32 const Responses[] = { 68653, 68654, 68655, 68657, 68658, 68659, 68660, 68661 };
        creature->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        creature->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
        Talk(player, creature, creature->GetEntry() == NPC_CHILD ? urand(67201, 67208) : Responses[urand(0, 7)]);
        creature->SetWalk(false);
        // Workers along the airstrip often face a crate or wall.
        float away = creature->GetRelativeAngle(player) + float(M_PI);
        Position exit = creature->GetFirstCollisionPosition(16.0f, away);
        for (float offset : { float(M_PI_2), -float(M_PI_2) })
        {
            if (creature->GetExactDist2d(exit) >= 8.0f)
                break;

            Position side = creature->GetFirstCollisionPosition(16.0f, away + offset);
            if (creature->GetExactDist2d(side) > creature->GetExactDist2d(exit))
                exit = side;
        }
        creature->GetMotionMaster()->MovePoint(1, exit);
        creature->DespawnOrUnsummon(4000);
        player->KilledMonsterCredit(NPC_VOLUNTEER);
        return true;
    }
};

struct npc_jade_strongarm_gyrocopter : public PassiveAI
{
    explicit npc_jade_strongarm_gyrocopter(Creature* creature) : PassiveAI(creature) { }

    void Reset() override
    {
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetReactState(REACT_PASSIVE);
        _move = urand(100, 1700);
    }

    void MovementInform(uint32 type, uint32 /*id*/) override
    {
        if (type == POINT_MOTION_TYPE)
            _move = 100;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_move > diff)
        {
            _move -= diff;
            return;
        }

        Position home = me->GetHomePosition();
        float distance = _outbound ? 24.0f : -24.0f;
        home.m_positionX += distance * std::cos(home.GetOrientation());
        home.m_positionY += distance * std::sin(home.GetOrientation());
        me->GetMotionMaster()->MovePoint(1, home, false);
        _move = 16000;
        _outbound = !_outbound;
    }

private:
    uint32 _move = 100;
    bool _outbound = true;
};

class spell_jade_fireworks_launcher : public SpellScript
{
    PrepareSpellScript(spell_jade_fireworks_launcher);

    SpellCastResult CheckTarget()
    {
        Unit* target = GetExplTargetUnit();
        if (!target || target->GetEntry() != NPC_STRONGARM_GYROCOPTER || !target->IsAlive() || !Needs(GetCaster()->ToPlayer(), QUEST_CHOPPERTUNITY))
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void ShootDown(SpellEffIndex /*index*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* target = GetHitCreature();
        if (!Needs(player, QUEST_CHOPPERTUNITY) || !target || target->GetEntry() != NPC_STRONGARM_GYROCOPTER || !target->IsAlive())
            return;

        target->CastSpell(target, 130423, true); // Explosion
        player->DealDamage(target, target->GetHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_fireworks_launcher::CheckTarget);
        OnEffectHitTarget += SpellEffectFn(spell_jade_fireworks_launcher::ShootDown, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Captain Doren and the Darkness Within

namespace
{
    enum DorenCreatures
    {
        NPC_NAZGRIM_CAMP    = 65999,
        NPC_NAZGRIM_DEN     = 66682,
        NPC_DOREN_TARAN_ZHU = 66644
    };

    enum DorenSpells
    {
        SPELL_LEAP                = 130528,
        SPELL_THRUST              = 130515,
        SPELL_BLADESTORM          = 128969,
        SPELL_DOREN_SHA_EFFECT    = 129925,
        SPELL_DOREN_SHA_TRANSFORM = 129943,
        SPELL_CRUSHING_DOUBT      = 131097
    };
}

struct npc_jade_captain_doren : public ScriptedAI
{
    explicit npc_jade_captain_doren(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _changing = false;
        _sha = false;
        _bladestorm = false;
        for (uint32 aura : { SPELL_DOREN_SHA_EFFECT, SPELL_DOREN_SHA_TRANSFORM, SPELL_BLADESTORM })
            me->RemoveAurasDueToSpell(aura);
    }

    void EnterCombat(Unit* who) override
    {
        if (Player* player = who->GetCharmerOrOwnerPlayerOrPlayerItself())
            JadeForest::Talk(player, me, 67252);
        DoCastVictim(SPELL_LEAP);
        _events.ScheduleEvent(EVENT_THRUST, 2500);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (_changing)
        {
            damage = 0;
            return;
        }

        if (_sha || damage >= me->GetHealth())
            return;

        if (!me->HealthBelowPctDamaged(50, damage))
        {
            if (!_bladestorm && me->HealthBelowPctDamaged(75, damage))
            {
                _bladestorm = true;
                DoCastSelf(SPELL_BLADESTORM, true);
            }
            return;
        }

        _changing = true;
        me->RemoveAurasDueToSpell(SPELL_BLADESTORM);
        me->InterruptNonMeleeSpells(true);
        me->StopMoving();
        DoCastSelf(SPELL_DOREN_SHA_EFFECT, true);
        if (Player* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr)
        {
            JadeForest::Talk(player, me, 67253);
            Line(player, me, 67266, 3000);
            Line(player, me, 67254, 5100);
        }

        _events.Reset();
        _events.ScheduleEvent(EVENT_TRANSFORM, 4400);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_THRUST:
                DoCastVictim(SPELL_THRUST); // Triggers Hack, then Slash.
                _events.ScheduleEvent(EVENT_THRUST, 8000);
                break;
            case EVENT_TRANSFORM:
                _changing = false;
                _sha = true;
                DoCastSelf(SPELL_DOREN_SHA_TRANSFORM, true);
                _events.ScheduleEvent(EVENT_REJECTION, 2000);
                _events.ScheduleEvent(EVENT_DOUBT, 5000);
                break;
            case EVENT_REJECTION:
                DoCastSelf(SPELL_REJECTION);
                _events.ScheduleEvent(EVENT_REJECTION, 5000);
                break;
            case EVENT_DOUBT:
                DoCastVictim(SPELL_CRUSHING_DOUBT);
                break;
            default:
                break;
        }
        if (!_changing)
            DoMeleeAttackIfReady();
    }

private:
    enum Events
    {
        EVENT_THRUST = 1,
        EVENT_TRANSFORM,
        EVENT_REJECTION,
        EVENT_DOUBT
    };

    EventMap _events;
    bool _changing = false;
    bool _sha = false;
    bool _bladestorm = false;
};

class quest_jade_darkness_within : public QuestScript
{
public:
    quest_jade_darkness_within() : QuestScript("quest_jade_darkness_within") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus status) override
    {
        if (player->GetMapId() != 870 || !player->IsInWorld())
            return;

        if (status == QUEST_STATUS_INCOMPLETE)
            Line(player, player->FindNearestCreature(NPC_NAZGRIM_CAMP, 20.0f), 67750, 500);
        else if (status == QUEST_STATUS_COMPLETE)
            After(player, 600, &Debrief);
    }

private:
    static void Debrief(Player* player)
    {
        if (player->GetDistance2d(2551.12f, -347.25f) > 85.0f)
            return;

        TempSummon* nazgrim = player->SummonCreature(NPC_NAZGRIM_DEN, { 2550.0f, -358.0f, 343.6f, 1.4f },
            TEMPSUMMON_TIMED_DESPAWN, 73000, 0, true);
        TempSummon* zhu = player->SummonCreature(NPC_DOREN_TARAN_ZHU, { 2544.0f, -355.0f, 343.7f, 0.1f },
            TEMPSUMMON_TIMED_DESPAWN, 56800, 0, true);
        if (!nazgrim || !zhu)
            return;

        nazgrim->GetMotionMaster()->MovePoint(1, 2550.4f, -352.2f, 343.7f);
        zhu->SetWalk(true);
        zhu->GetMotionMaster()->MovePoint(1, 2546.9f, -352.0f, 343.7f);
        Line(player, nazgrim, 67751, 1100);
        Line(player, nazgrim, 67752, 4300);
        Line(player, zhu, 67753, 9500);
        Line(player, zhu, 68335, 17300);
        Line(player, nazgrim, 67754, 22200);
        Line(player, nazgrim, 68334, 25500);
        Line(player, zhu, 67755, 31400);
        Line(player, nazgrim, 67756, 37000);
        Line(player, zhu, 67757, 39900);
        Line(player, zhu, 67819, 45500);
        Line(player, zhu, 67820, 50100);
        Line(player, nazgrim, 67758, 56900);
        Line(player, nazgrim, 67759, 63400);
    }
};

// Serenity Falls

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

// Acid Rain

namespace
{
    enum AcidRain
    {
        QUEST_ACID_RAIN            = 29827,
        NPC_CLUTCHPOP              = 55521,
        NPC_ACID_RAIN_GYROCOPTER   = 55676,
        NPC_NIBSTABBER             = 55701,
        NPC_ACID_RAIN_GUTRIPPER    = 55707,
        SPELL_ACID_RAIN_INITIALIZE = 104362,
        SPELL_FADE                 = 104363,
        SPELL_FLIGHT               = 104364,
        SPELL_EJECT                = 104411,
        SPELL_ACID_RAIN_ROPE       = 63413,
        SPELL_POISON               = 104236,
        SPELL_RETURN               = 104548,
        SEAT_THROWER               = 1,
        SEAT_PILOT                 = 3
    };

    uint32 const Blossom[] = { 104529, 104530, 104531, 104532, 104533, 104535, 104536, 104538, 104539 };

    // Fly over the north slope, across the ridge and back along the Hozu camp.
    Position const Circuit[] =
    {
        { }, // MoveSplineInit replaces the first point with the current position on every loop.
        { 2426.2f, -548.2f, 374.0f }, { 2404.4f, -579.5f, 379.5f },
        { 2402.8f, -624.2f, 384.5f }, { 2371.8f, -650.0f, 390.0f },
        { 2327.2f, -645.2f, 394.0f }, { 2282.8f, -611.9f, 395.0f },
        { 2298.5f, -580.4f, 391.0f }, { 2345.0f, -579.5f, 384.0f },
        { 2378.0f, -548.0f, 380.0f }, { 2342.8f, -501.0f, 375.0f },
        { 2364.5f, -482.7f, 373.0f }, { 2402.3f, -507.2f, 374.0f }
    };

    // Both buttons have SPELL_ATTR6_CAST_BY_CHARMER. Their impact spells
    // therefore come from the passenger, even though the bar is the aircraft's.
    Player* Thrower(Unit* caster)
    {
        Unit* aircraft = caster->IsPlayer() ? caster->GetVehicleBase() : caster;
        if (aircraft && aircraft->GetEntry() == NPC_ACID_RAIN_GYROCOPTER && aircraft->GetVehicleKit())
            if (Unit* passenger = aircraft->GetVehicleKit()->GetPassenger(SEAT_THROWER))
                return passenger->ToPlayer();

        return nullptr;
    }

    void ReturnToCamp(Player* player)
    {
        player->RemoveAurasDueToSpell(SPELL_ACID_RAIN_ROPE);
        player->RemoveAurasDueToSpell(SPELL_FLIGHT);
        if (player->IsAlive() && player->GetMapId() == 870 && player->GetZoneId() == 5785 && !player->GetVehicle())
            player->CastSpell(player, SPELL_RETURN, true);
    }
}

struct npc_jade_recovered_gyrocopter : public ScriptedAI
{
    npc_jade_recovered_gyrocopter(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        me->SetReactState(REACT_PASSIVE);
    }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        if (!Needs(player, QUEST_ACID_RAIN) || !player->IsAlive() || player->GetVehicle() || player->IsInCombat() ||
            !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) || player->HasAura(SPELL_ACID_RAIN_INITIALIZE) || player->HasAura(SPELL_FLIGHT))
            return;

        player->RemoveAurasByType(SPELL_AURA_MOUNTED);
        player->CastSpell(player, SPELL_ACID_RAIN_INITIALIZE, true);
        JadeForest::Talk(player, me->FindNearestCreature(NPC_CLUTCHPOP, 15.0f), 68165);
        Perform(player, me, 2600, [](Player* rider, Creature* parked)
        {
            if (!Needs(rider, QUEST_ACID_RAIN) || !rider->IsAlive() || rider->GetVehicle() || rider->IsInCombat() ||
                !rider->HasAura(SPELL_ACID_RAIN_INITIALIZE) || !rider->IsWithinDistInMap(parked, INTERACTION_DISTANCE))
                return;

            rider->CastSpell(rider, SPELL_FADE, true);
            rider->CastSpell(rider, SPELL_FLIGHT, true);
            After(rider, 1800, [](Player* passenger)
            {
                passenger->RemoveAurasDueToSpell(SPELL_FADE);
                if (passenger->HasAura(SPELL_FLIGHT) && !passenger->GetVehicle())
                    ReturnToCamp(passenger);
            });
        });
        result = true;
    }
};

struct npc_jade_acid_rain : public ScriptedAI
{
    npc_jade_acid_rain(Creature* creature) : ScriptedAI(creature) { }

    void OnCharmed(bool /*apply*/) override { }

    void IsSummonedBy(Unit* who) override
    {
        Player* rider = who->ToPlayer();
        if (!Needs(rider, QUEST_ACID_RAIN) || !me->GetVehicleKit())
        {
            me->DespawnOrUnsummon(100);
            return;
        }

        me->ToTempSummon()->SetVisibleBySummonerOnly(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetSpeed(MOVE_FLIGHT, 15.0f);
        me->SetSpeed(MOVE_RUN, 15.0f);
        Perform(rider, me, 200, [](Player* player, Creature* aircraft)
        {
            if (player->IsAlive() && !player->GetVehicle() && player->HasAura(SPELL_FLIGHT) && Needs(player, QUEST_ACID_RAIN))
            {
                // The summon effect runs before the phase aura on the same spell.
                PhasingHandler::InheritPhaseShift(aircraft, player);
                aircraft->UpdateObjectVisibility();
                if (Creature* pilot = Actor(player, NPC_CLUTCHPOP, aircraft->GetPosition(), 1200000))
                    pilot->EnterVehicle(aircraft, SEAT_PILOT);
                player->EnterVehicle(aircraft, SEAT_THROWER);
            }
        });
    }

    void GetPassengerSavePosition(Player const* /*passenger*/, Position& position) const override
    {
        if (SpellTargetPosition const* landing = sSpellMgr->GetSpellTargetPosition(SPELL_RETURN, EFFECT_0))
            position.Relocate(landing->target_X, landing->target_Y, landing->target_Z, landing->target_Orientation);
    }

    void PassengerBoarded(Unit* who, int8 seat, bool apply) override
    {
        Player* rider = who->ToPlayer();
        if (seat != SEAT_THROWER || !rider)
            return;

        if (apply)
        {
            // Vehicle 1801 has separate seats for the pilot and the player
            // hanging below the fuselage. Only the latter has the action bar.
            me->CastSpell(rider, SPELL_ACID_RAIN_ROPE, true);
            if (TempSummon* pilot = FindCompanion(rider, NPC_CLUTCHPOP))
            {
                Line(rider, pilot, 68166, 2900);
                Line(rider, pilot, 68167, 8700);
            }
            return;
        }

        if (rider->IsInWorld() && !rider->IsBeingTeleported())
        {
            me->CastSpell(me, SPELL_EJECT, true);
            After(rider, 200, ReturnToCamp);
        }
        Cleanup();
    }

    void Cleanup()
    {
        // Logout can remove the vehicle kit before the last AI update.
        if (Vehicle* vehicle = me->GetVehicleKit())
            if (Unit* pilot = vehicle->GetPassenger(SEAT_PILOT))
                if (Creature* rivett = pilot->ToCreature())
                    rivett->DespawnOrUnsummon(100);
        me->DespawnOrUnsummon(300);
    }

    void UpdateAI(uint32 diff) override
    {
        if (diff < _check)
        {
            _check -= diff;
            return;
        }

        _check = 500;
        Player* rider = Thrower(me);
        if (!rider)
        {
            Cleanup();
            return;
        }

        if (!Needs(rider, QUEST_ACID_RAIN) || !rider->HasAura(SPELL_FLIGHT) || !rider->IsAlive())
        {
            rider->ExitVehicle();
            return;
        }

        if (me->movespline->Finalized())
            me->GetMotionMaster()->MoveSmoothPath(1, Circuit, std::size(Circuit), false, true);
    }

private:
    uint32 _check = 1500;
};

class spell_jade_poison_blossom : public SpellScript
{
    PrepareSpellScript(spell_jade_poison_blossom);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo(Blossom);
    }

    void Throw(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (Needs(Thrower(caster), QUEST_ACID_RAIN))
            for (uint32 star : Blossom)
                caster->CastSpell(caster, star, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_poison_blossom::Throw, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// The client supplies a different direction and radius for each star.
// Project them onto the sloping hillside below the moving aircraft.
class spell_jade_blossom_destination : public SpellScript
{
    PrepareSpellScript(spell_jade_blossom_destination);

    void Aim(SpellDestination& destination)
    {
        Unit* aircraft = GetCaster();
        Position pos = destination._position;
        float floor = aircraft->GetMap()->GetHeight(aircraft->GetPhaseShift(), pos.GetPositionX(),
            pos.GetPositionY(), aircraft->GetPositionZ(), true, 80.0f);
        if (floor > INVALID_HEIGHT)
        {
            pos.m_positionZ = floor;
            destination.Relocate(pos);
        }
    }

    void Register() override
    {
        uint32 direction = sSpellMgr->GetSpellInfo(m_scriptSpellId)->GetEffect(EFFECT_0)->TargetA.GetTarget();
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_jade_blossom_destination::Aim, EFFECT_0, direction);
    }
};

class spell_jade_poisoned_star : public SpellScript
{
    PrepareSpellScript(spell_jade_poisoned_star);

    void Hit(SpellEffIndex /*effIndex*/)
    {
        Player* player = Thrower(GetCaster());
        Creature* target = GetHitCreature();
        if (!Needs(player, QUEST_ACID_RAIN) || !target || !target->IsAlive() ||
            (target->GetEntry() != NPC_ACID_RAIN_GUTRIPPER && target->GetEntry() != NPC_NIBSTABBER))
            return;

        target->CastSpell(target, SPELL_POISON, true);
        player->DealDamage(target, target->GetHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NATURE, GetSpellInfo(), false);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_poisoned_star::Hit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class player_jade_acid_rain : public PlayerScript
{
public:
    player_jade_acid_rain() : PlayerScript("player_jade_acid_rain") { }

    void OnLogin(Player* player, bool /*first*/) override
    {
        if (player->HasAura(SPELL_FLIGHT) && !player->GetVehicle())
            ReturnToCamp(player);
    }
};

// Lay of the Land and Ooked the Dooker

namespace
{
    enum LayOfTheLand
    {
        QUEST_LAY_OF_THE_LAND  = 29822,
        QUEST_OOKED_THE_DOOKER = 31195,
        NPC_SUN                = 63058,
        NPC_DOOK               = 55622,
        NPC_DOOK_GUTRIPPER     = 63513,
        NPC_GROUNDPOUNDER      = 63514,
        NPC_DOOK_CHO           = 63515,
        SPELL_SUN              = 123190,
        SPELL_MOON             = 123191,
        SPELL_BANANARANG       = 116845,
        SPELL_BARREL_TOSS      = 116886,
        SPELL_HOZEN_FACTION    = 123984,
        SPELL_HOZEN_SLAYER     = 124013,
        SPELL_DOOK_SUMMON_CHO  = 123932
    };

    void Spectator(Creature* dook, uint32 entry, uint8 line)
    {
        if (Creature* hozen = dook->FindNearestCreature(entry, 28.0f))
            hozen->AI()->Talk(line);
    }
}

struct npc_jade_lay_of_the_land : public ScriptedAI
{
    npc_jade_lay_of_the_land(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!Needs(player, QUEST_LAY_OF_THE_LAND) || !player->IsAlive() || player->IsInFlight() ||
            !me->IsWithinDistInMap(player, 12.0f) || player->GetReqKillOrCastCurrentCount(QUEST_LAY_OF_THE_LAND, me->GetEntry()))
            return;

        player->CastSpell(player, me->GetEntry() == NPC_SUN ? SPELL_SUN : SPELL_MOON, true);
    }
};

struct npc_jade_dook_ookem : public ScriptedAI
{
    npc_jade_dook_ookem(Creature* creature) : ScriptedAI(creature) { }

    enum Events
    {
        EVENT_BANANARANG = 1,
        EVENT_BARREL,
        EVENT_CHEER
    };

    void Reset() override
    {
        _events.Reset();
    }

    void EnterCombat(Unit*) override
    {
        Talk(0);
        Spectator(me, NPC_GROUNDPOUNDER, 0);
        _events.ScheduleEvent(EVENT_CHEER, 3000);
        _events.ScheduleEvent(EVENT_BANANARANG, urand(2000, 5000));
        _events.ScheduleEvent(EVENT_BARREL, urand(8000, 10000));
    }

    void JustDied(Unit*) override
    {
        Spectator(me, NPC_DOOK_GUTRIPPER, 2);
        Spectator(me, NPC_GROUNDPOUNDER, 1);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_CHEER:
                Spectator(me, NPC_DOOK_GUTRIPPER, urand(0, 1));
                _events.ScheduleEvent(EVENT_CHEER, 14000);
                break;
            case EVENT_BANANARANG:
                DoCastVictim(SPELL_BANANARANG);
                _events.ScheduleEvent(EVENT_BANANARANG, urand(12000, 20000));
                break;
            case EVENT_BARREL:
                DoCastVictim(SPELL_BARREL_TOSS);
                _events.ScheduleEvent(EVENT_BARREL, urand(20000, 25000));
                break;
            default:
                break;
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

// Effects 0 and 1 supply the faction and absolute standing. Effect 3 is
// the original tracking quest. Never take away standing on a repeat kill.
class spell_jade_forest_hozen : public SpellScript
{
    PrepareSpellScript(spell_jade_forest_hozen);

    void SetStanding(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->GetTeam() != HORDE || player->GetQuestRewardStatus(QUEST_OOKED_THE_DOOKER))
            return;

        if (FactionEntry const* faction = sFactionStore.LookupEntry(GetEffectValue()))
        {
            int32 standing = GetSpellInfo()->GetEffect(EFFECT_1)->BasePoints;
            if (player->GetReputationMgr().GetReputation(faction) < standing)
                player->GetReputationMgr().SetReputation(faction, standing);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_forest_hozen::SetStanding, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_jade_hozen_slayer : public SpellScript
{
    PrepareSpellScript(spell_jade_hozen_slayer);

    void Scare(SpellEffIndex /*effIndex*/)
    {
        Creature* hozen = GetHitCreature();
        if (!hozen || !hozen->IsAlive() || hozen->GetVehicle() || hozen->HasUnitState(UNIT_STATE_FLEEING) ||
            !GetCaster()->HasAura(SPELL_HOZEN_SLAYER))
            return;

        hozen->AttackStop();
        hozen->GetMotionMaster()->MoveFleeing(GetCaster(), 4500);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_hozen_slayer::Scare, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class quest_jade_lay_of_the_land : public QuestScript
{
public:
    quest_jade_lay_of_the_land() : QuestScript("quest_jade_lay_of_the_land") { }

    void OnQuestObjectiveChange(Player* player, Quest const*, QuestObjective const& objective, int32 oldCount, int32 count) override
    {
        if (objective.ObjectID != NPC_DOOK || count <= oldCount || player->GetTeam() != HORDE)
            return;

        player->CastSpell(player, SPELL_HOZEN_FACTION, true);
        if (!player->GetQuestRewardStatus(QUEST_SWALLOWED_WHOLE))
            player->CastSpell(player, SPELL_HOZEN_SLAYER, true);
        if (!FindCompanion(player, NPC_DOOK_CHO))
            player->CastSpell(player, SPELL_DOOK_SUMMON_CHO, true);
    }
};

struct npc_jade_cho_dook : public PassiveAI
{
    npc_jade_cho_dook(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* who) override
    {
        if (Player* player = who->ToPlayer())
        {
            me->SetFacingToObject(player);
            Line(player, me, player->getRace() == RACE_TROLL ? 63361 : 63360, 1200);
            Line(player, me, 63363, 8200);
            Line(player, me, 63364, 16500);
            me->DespawnOrUnsummon(24000);
        }
    }
};

struct npc_jade_cave_of_words : public ScriptedAI
{
    npc_jade_cave_of_words(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (player && player->GetQuestStatus(QUEST_LAY_OF_THE_LAND) == QUEST_STATUS_COMPLETE &&
            me->IsWithinDistInMap(player, 12.0f) && _greeted.insert(player->GetGUID()).second)
            JadeForest::Talk(player, me, 62621);
    }

private:
    GuidSet _greeted;
};

// Lorewalker Cho's lesson

namespace
{
    enum ChoLesson
    {
        QUEST_STAY_A_WHILE      = 31121,
        QUEST_MILE              = 31132,
        CREDIT_LISTEN           = 63114,
        NPC_CHO_ON_THE_ROAD     = 63193,
        SPELL_TEAPOT            = 123246,
        SPELL_LESSON            = 123312,
        SPELL_LESSON_SUMMON_CHO = 123464,
        SCENE_LESSON            = 147
    };

    // Start inside the cave. The road descends along the eastern face
    // before turning towards the standing stones.
    Position const ToCircleOfBone[] =
    {
        { 2130.74f, -474.68f, 392.95f }, { 2150.0f, -462.0f, 392.4f },
        { 2165.0f, -459.0f, 392.0f }, { 2168.0f, -459.0f, 392.1f },
        { 2171.0f, -459.0f, 391.4f }, { 2177.0f, -465.0f, 389.7f },
        { 2177.0f, -486.0f, 390.6f }, { 2177.0f, -507.0f, 392.7f },
        { 2177.0f, -528.0f, 393.2f }, { 2177.0f, -549.0f, 391.3f },
        { 2177.0f, -570.0f, 391.4f }, { 2168.0f, -591.0f, 391.0f },
        { 2153.0f, -606.0f, 389.1f }, { 2144.0f, -615.0f, 388.7f },
        { 2141.0f, -618.0f, 388.2f }, { 2135.0f, -624.0f, 384.0f },
        { 2129.0f, -630.0f, 381.3f }, { 2117.0f, -642.0f, 373.8f },
        { 2105.0f, -660.0f, 364.0f }, { 2099.0f, -666.0f, 363.5f },
        { 2093.0f, -672.0f, 361.0f }, { 2090.0f, -678.0f, 356.4f },
        { 2087.0f, -684.0f, 354.6f }, { 2067.9f, -701.1f, 354.6f }
    };

    void EndLesson(Player* player)
    {
        player->RemoveAurasDueToSpell(SPELL_TEAPOT);
        player->RemoveAurasDueToSpell(SPELL_LESSON);
        if (Needs(player, QUEST_STAY_A_WHILE))
            player->KilledMonsterCredit(CREDIT_LISTEN);
    }

    void EndRide(Player* player, TempSummon* guide)
    {
        if (guide)
            guide->DespawnOrUnsummon();
        player->RemoveAurasDueToSpell(SPELL_LESSON_SUMMON_CHO);
        PhasingHandler::OnConditionChange(player);
    }
}

class go_jade_chos_teapot : public GameObjectScript
{
public:
    go_jade_chos_teapot() : GameObjectScript("go_jade_chos_teapot") { }

    bool OnGossipHello(Player* player, GameObject*) override
    {
        if (Needs(player, QUEST_STAY_A_WHILE) && !player->GetSceneMgr().GetActiveSceneCount(SCENE_LESSON))
        {
            player->CastSpell(player, SPELL_TEAPOT, true);
            player->CastSpell(player, SPELL_LESSON, true);
        }
        return true;
    }
};

// Cho, his dialogue and the visions of the mogu are part of the client scene.
class scene_jade_stay_a_while : public SceneScript
{
public:
    scene_jade_stay_a_while() : SceneScript("scene_jade_stay_a_while") { }

    void OnSceneComplete(Player* player, uint32, SceneTemplate const*) override { EndLesson(player); }
    void OnSceneCancel(Player* player, uint32, SceneTemplate const*) override { EndLesson(player); }
};

class quest_jade_lesson : public QuestScript
{
public:
    quest_jade_lesson() : QuestScript("quest_jade_lesson") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus, QuestStatus status) override
    {
        if (quest->GetQuestId() == QUEST_STAY_A_WHILE)
        {
            if (status == QUEST_STATUS_NONE)
            {
                player->GetSceneMgr().CancelSceneByPackageId(SCENE_LESSON);
                player->RemoveAurasDueToSpell(SPELL_LESSON);
                player->RemoveAurasDueToSpell(SPELL_TEAPOT);
            }
            return;
        }

        // A Mile in My Shoes is a delivery quest, complete on acceptance.
        if (status == QUEST_STATUS_COMPLETE)
            player->CastSpell(player, SPELL_LESSON_SUMMON_CHO, true);
        else if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_REWARDED)
            EndRide(player, FindCompanion(player, NPC_CHO_ON_THE_ROAD));
    }
};

struct npc_jade_mile_in_my_shoes : public PassiveAI
{
    npc_jade_mile_in_my_shoes(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* who) override
    {
        if (Player* player = who->ToPlayer())
        {
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            Line(player, me, 62659, 500);
            Perform(player, me, 3400, [](Player*, Creature* cho)
            {
                cho->Mount(MOUNT_DRAGON_TURTLE);
                cho->SetSpeed(MOVE_RUN, 6.5f);
                cho->GetMotionMaster()->MoveSmoothPath(1, ToCircleOfBone, std::size(ToCircleOfBone));
            });
            Line(player, me, 62657, 6500);
            Line(player, me, 62662, 13300);
            Line(player, me, 62663, 22500);
            Line(player, me, 62670, 30200);
            Line(player, me, 62664, 42100);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_check > diff)
        {
            _check -= diff;
            return;
        }

        _check = 1000;
        TempSummon* guide = me->ToTempSummon();
        Player* player = guide ? ObjectAccessor::GetPlayer(*me, guide->GetSummonerGUID()) : nullptr;
        if (!player || !player->HasAura(SPELL_LESSON_SUMMON_CHO))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (me->movespline->Finalized() || !me->IsWithinDistInMap(player, 95.0f))
        {
            if (me->IsWithinDistInMap(player, 50.0f))
                JadeForest::Talk(player, me, 62665);
            EndRide(player, guide);
        }
    }

private:
    uint32 _check = 5200;
};

// If These Stones Could Speak

namespace
{
    enum Stones
    {
        QUEST_STONES         = 31134,
        NPC_STONES_CHO       = 63217,
        NPC_SAUROK           = 63279,
        CREDIT_FIRST         = 63235,
        CREDIT_SECOND        = 63236,
        CREDIT_THIRD         = 63237,
        SPELL_FIRST          = 123589,
        SPELL_SECOND         = 123544,
        SPELL_THIRD          = 123590,
        SPELL_DECRYPT_FIRST  = 123542,
        SPELL_DECRYPT_SECOND = 123602,
        SPELL_DECRYPT_THIRD  = 123545,
        SPELL_SAUROK_JUMP    = 123603,
        SPELL_SECOND_CREDIT  = 123546,
        SPELL_PING_CHO       = 123623,
        SPELL_CALL_LIGHTNING = 123938,
        SPELL_SCENT_OF_BLOOD = 124389,
        SPELL_SCENT_DAMAGE   = 124390,
        SPELL_SCENT_AURA     = 124434
    };

    uint32 NextStone(Player* player)
    {
        if (!Needs(player, QUEST_STONES))
            return 0;

        if (!player->GetReqKillOrCastCurrentCount(QUEST_STONES, CREDIT_FIRST))
            return SPELL_FIRST;
        if (!player->GetReqKillOrCastCurrentCount(QUEST_STONES, CREDIT_SECOND))
            return SPELL_SECOND;
        if (!player->GetReqKillOrCastCurrentCount(QUEST_STONES, CREDIT_THIRD))
            return SPELL_THIRD;
        return 0;
    }
}

class spell_jade_monolith : public SpellScript
{
    PrepareSpellScript(spell_jade_monolith);

    SpellCastResult CheckStone()
    {
        Player* player = GetCaster()->ToPlayer();
        if (NextStone(player) != GetSpellInfo()->Id)
            return SPELL_FAILED_BAD_TARGETS;
        if (FindCompanion(player, NPC_SAUROK))
            return SPELL_FAILED_SPELL_IN_PROGRESS;
        return SPELL_CAST_OK;
    }

    void Translate(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        if (NextStone(player) != GetSpellInfo()->Id)
            return;

        Creature* cho = player->FindNearestCreature(NPC_STONES_CHO, 65.0f);
        switch (GetSpellInfo()->Id)
        {
            case SPELL_FIRST:
                player->CastSpell(player, SPELL_DECRYPT_FIRST, true);
                Line(player, cho, 62703);
                break;
            case SPELL_SECOND:
                // The deciphering cast can be interrupted. Killing the
                // raider supplies credit for the second inscription.
                After(player, 100, [](Player* reader)
                {
                    if (NextStone(reader) == SPELL_SECOND && !FindCompanion(reader, NPC_SAUROK))
                        reader->CastSpell(reader, SPELL_DECRYPT_SECOND, false);
                });
                break;
            case SPELL_THIRD:
                player->CastSpell(player, SPELL_DECRYPT_THIRD, true);
                Line(player, cho, 62716);
                break;
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_monolith::CheckStone);
        OnEffectHitTarget += SpellEffectFn(spell_jade_monolith::Translate, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

struct npc_jade_bloodthirsty_saurok : public ScriptedAI
{
    npc_jade_bloodthirsty_saurok(Creature* creature) : ScriptedAI(creature) { }

    enum Events
    {
        EVENT_JUMP_IN = 1,
        EVENT_ATTACK,
        EVENT_LIGHTNING,
        EVENT_CHARGE_IN,
        EVENT_END_CHARGE
    };

    void IsSummonedBy(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (NextStone(player) != SPELL_SECOND)
        {
            me->DespawnOrUnsummon(100);
            return;
        }

        me->ToTempSummon()->SetVisibleBySummonerOnly(true);
        me->SetReactState(REACT_PASSIVE);
        Line(player, player->FindNearestCreature(NPC_STONES_CHO, 65.0f), 62705);
        Line(player, me, 62704, 1600);
        _events.ScheduleEvent(EVENT_JUMP_IN, 1100);
        _events.ScheduleEvent(EVENT_ATTACK, 2300);
        me->DespawnOrUnsummon(120000);
    }

    void JustDied(Unit*) override
    {
        if (Player* owner = Summoner())
            if (owner->IsAlive() && NextStone(owner) == SPELL_SECOND && me->IsWithinDistInMap(owner, 60.0f))
            {
                me->CastSpell(me, SPELL_SECOND_CREDIT, true);
                owner->CastSpell(owner, SPELL_PING_CHO, true);
            }
        me->DespawnOrUnsummon(5000);
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = Summoner();
        if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 65.0f) || !Needs(player, QUEST_STONES))
        {
            me->DespawnOrUnsummon();
            return;
        }
        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_JUMP_IN:
                DoCastSelf(SPELL_SAUROK_JUMP, true);
                break;
            case EVENT_ATTACK:
                AttackStart(player);
                _events.ScheduleEvent(EVENT_LIGHTNING, urand(5000, 10000));
                _events.ScheduleEvent(EVENT_CHARGE_IN, urand(10000, 15000));
                break;
            case EVENT_LIGHTNING:
                DoCastSelf(SPELL_CALL_LIGHTNING);
                _events.ScheduleEvent(EVENT_LIGHTNING, 10000);
                break;
            case EVENT_CHARGE_IN:
                me->SetFacingToObject(player);
                DoCastSelf(SPELL_SCENT_OF_BLOOD);
                _events.ScheduleEvent(EVENT_END_CHARGE, 750);
                _events.ScheduleEvent(EVENT_CHARGE_IN, urand(15000, 20000));
                break;
            case EVENT_END_CHARGE:
                me->RemoveAurasDueToSpell(SPELL_SCENT_AURA);
                AttackStart(player);
                break;
            default:
                break;
        }

        if (me->GetVictim())
            DoMeleeAttackIfReady();
    }

private:
    Player* Summoner() const
    {
        if (TempSummon* saurok = me->ToTempSummon())
            return ObjectAccessor::GetPlayer(*me, saurok->GetSummonerGUID());
        return nullptr;
    }

    EventMap _events;
};

// The attacker is a personal ambush. Its charge must not hit bystanders.
class spell_jade_scent_of_blood : public SpellScript
{
    PrepareSpellScript(spell_jade_scent_of_blood);

    void SelectVictims(std::list<WorldObject*>& targets)
    {
        if (GetCaster()->GetEntry() != NPC_SAUROK)
            return;

        if (TempSummon* saurok = GetCaster()->ToTempSummon())
            targets.remove_if([saurok](WorldObject* target)
            {
                return target->GetGUID() != saurok->GetSummonerGUID() || target->ToUnit()->HasAura(SPELL_SCENT_DAMAGE);
            });
    }

    void KnockBack(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (caster->GetEntry() == NPC_SAUROK)
            if (Player* victim = GetHitPlayer())
                victim->KnockbackFrom(caster->GetPositionX(), caster->GetPositionY(), 4.0f, 3.0f);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_jade_scent_of_blood::SelectVictims, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_jade_scent_of_blood::SelectVictims, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_jade_scent_of_blood::KnockBack, EFFECT_0, SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }
};

class spell_jade_stones_read : public SpellScript
{
    PrepareSpellScript(spell_jade_stones_read);

    void Respond(SpellEffIndex /*effIndex*/)
    {
        if (Player* player = GetCaster()->ToPlayer())
            Line(player, GetHitCreature(), 62712, 500);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_stones_read::Respond, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Peering into the Past and Family Tree

namespace
{
    enum FamilyTree
    {
        QUEST_MILE_IN_MY_SHOES      = 31132,
        QUEST_PEERING_INTO_THE_PAST = 31152,
        QUEST_FAMILY_TREE           = 31167,
        NPC_TRAVELLING_CHO          = 63290,
        NPC_CHO_AT_THE_CIRCLE       = 63307,
        CREDIT_CHO_ESCORT           = 63305,
        SPELL_RIDE_FROM_CAVE        = 123464,
        SPELL_FAMILY_SUMMON_CHO     = 123630,
        SPELL_IGNITING              = 123729
    };

    Position const ToCircleOfStone[] =
    {
        { 2067.9f, -701.1f, 354.6f }, { 2087.0f, -684.0f, 354.6f },
        { 2090.0f, -678.0f, 356.4f }, { 2090.0f, -672.0f, 360.2f },
        { 2096.0f, -666.0f, 363.5f }, { 2102.0f, -660.0f, 364.3f },
        { 2123.0f, -639.0f, 375.4f }, { 2132.0f, -624.0f, 384.7f },
        { 2138.0f, -615.0f, 389.1f }, { 2138.0f, -603.0f, 391.3f },
        { 2138.0f, -582.0f, 391.5f }, { 2133.76f, -560.16f, 391.52f }
    };

    struct Lineage
    {
        uint32 Detection;
        uint32 Text;
    };

    Lineage FamilyFor(Player const* player)
    {
        switch (player->getRace())
        {
            case RACE_ORC:            return { 123749, 62824 };
            case RACE_UNDEAD_PLAYER:  return { 123751, 62825 };
            case RACE_TAUREN:         return { 123752, 62826 };
            case RACE_TROLL:          return { 123753, 62827 };
            case RACE_BLOODELF:       return { 123754, 62828 };
            case RACE_GOBLIN:         return { 123755, 62829 };
            case RACE_PANDAREN_HORDE: return { 123756, 62830 };
            // The client has only seven groups. Allied races see the
            // human figures without the Forsaken-specific voice-over.
            default:                  return { 123751, 0 };
        }
    }
}

class quest_jade_family : public QuestScript
{
public:
    quest_jade_family() : QuestScript("quest_jade_family") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus, QuestStatus status) override
    {
        if (quest->GetQuestId() == QUEST_PEERING_INTO_THE_PAST)
        {
            if (status == QUEST_STATUS_INCOMPLETE)
                player->CastSpell(player, SPELL_FAMILY_SUMMON_CHO, true);
            else
            {
                if (TempSummon* cho = FindCompanion(player, NPC_TRAVELLING_CHO))
                    cho->DespawnOrUnsummon();
                player->RemoveAurasDueToSpell(SPELL_FAMILY_SUMMON_CHO);
            }
        }
        else if (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE)
        {
            uint32 text = status == QUEST_STATUS_INCOMPLETE ? 62823 : FamilyFor(player).Text;
            if (text)
                Line(player, player->FindNearestCreature(NPC_CHO_AT_THE_CIRCLE, 40.0f), text, 600);
        }
    }
};

class player_jade_cho_escort : public PlayerScript
{
public:
    player_jade_cho_escort() : PlayerScript("player_jade_cho_escort") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        // Neither travelling guide persists across logout. The first ride
        // just leads to a turn-in, the second is a required escort.
        if (player->HasAura(SPELL_RIDE_FROM_CAVE) && player->GetQuestStatus(QUEST_MILE_IN_MY_SHOES) == QUEST_STATUS_COMPLETE)
            player->RemoveAurasDueToSpell(SPELL_RIDE_FROM_CAVE);
        if (Needs(player, QUEST_PEERING_INTO_THE_PAST))
            player->FailQuest(QUEST_PEERING_INTO_THE_PAST);
    }
};

struct npc_jade_peering_into_the_past : public PassiveAI
{
    npc_jade_peering_into_the_past(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* who) override
    {
        if (Player* player = who->ToPlayer())
        {
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            Line(player, me, 62717, 200);
            Perform(player, me, 3100, [](Player*, Creature* cho)
            {
                cho->Mount(MOUNT_DRAGON_TURTLE);
                cho->SetSpeed(MOVE_RUN, 6.5f);
                cho->GetMotionMaster()->MoveSmoothPath(1, ToCircleOfStone, std::size(ToCircleOfStone));
            });
            Line(player, me, 62718, 5200);
            Line(player, me, 62719, 12200);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_check > diff)
        {
            _check -= diff;
            return;
        }

        _check = 500;
        TempSummon* guide = me->ToTempSummon();
        Player* player = guide ? ObjectAccessor::GetPlayer(*me, guide->GetSummonerGUID()) : nullptr;
        if (!Needs(player, QUEST_PEERING_INTO_THE_PAST))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (!player->HasAura(SPELL_FAMILY_SUMMON_CHO) || !me->IsWithinDistInMap(player, 65.0f))
        {
            player->FailQuest(QUEST_PEERING_INTO_THE_PAST);
            return;
        }

        if (!_arrived && me->movespline->Finalized() && me->IsWithinDist3d(&ToCircleOfStone[std::size(ToCircleOfStone) - 1], 3.0f))
        {
            _arrived = true;
            me->Dismount();
            me->SetFacingTo(5.39f);
            Line(player, me, 62731);
            Line(player, me, 62760, 8600);
            Line(player, me, 62761, 16200);
            Perform(player, me, 22800, [](Player* owner, Creature* cho)
            {
                if (Needs(owner, QUEST_PEERING_INTO_THE_PAST))
                {
                    if (cho->IsWithinDistInMap(owner, 40.0f))
                        owner->KilledMonsterCredit(CREDIT_CHO_ESCORT);
                    else
                        owner->FailQuest(QUEST_PEERING_INTO_THE_PAST);
                }
            });
        }
    }

private:
    uint32 _check = 4600;
    bool _arrived = false;
};

// The Incense Bundle casts 123732. Start the interruptible channel after
// that spell has finished. Igniting itself grants the objective credit.
class spell_jade_incense_bundle : public SpellScript
{
    PrepareSpellScript(spell_jade_incense_bundle);

    void Light(SpellEffIndex)
    {
        if (Player* player = GetHitPlayer())
            After(player, 100, [](Player* owner)
            {
                if (Needs(owner, QUEST_FAMILY_TREE) && owner->FindNearestGameObject(212969, 8.0f))
                    owner->CastSpell(owner, SPELL_IGNITING, false);
            });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_incense_bundle::Light, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// Re-entering the circle after lighting the incense restores the same
// vision until the player turns in Family Tree.
class spell_jade_family_tree : public AuraScript
{
    PrepareAuraScript(spell_jade_family_tree);

    void Reveal(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            _detection = FamilyFor(player).Detection;
            player->CastSpell(player, _detection, true);
        }
    }

    void Hide(AuraEffect const*, AuraEffectHandleModes)
    {
        if (_detection)
            GetTarget()->RemoveAurasDueToSpell(_detection);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_jade_family_tree::Reveal, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_family_tree::Hide, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    uint32 _detection = 0;
};

// Lake Kittitata

namespace
{
    enum LakeKittitata
    {
        NPC_EXPELLED_HOZEN   = 56186,
        SPELL_GORGE          = 115054,
        SPELL_CROCOLISK_PUKE = 105414,
        ITEM_SPECKLED_TROUT  = 75202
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

// Tigers' Wood

namespace
{
    enum TigersWood
    {
        SPELL_PARATROOPER_PARACHUTE = 56093,
        SPELL_AIR_STRIKE            = 125997,
        SPELL_SHIELD_SLAM           = 125978,
        NPC_PARATROOPER             = 63782,
        POINT_LANDING               = 1,
        EVENT_AIR_STRIKE            = 1,
        EVENT_SHIELD_SLAM           = 2
    };
}

// The Battleworn Paratroopers in the canopy use a different entry from
// those already on patrol. Anchor evades at the landing site on the slope.
struct npc_jade_battleworn_paratrooper : public ScriptedAI
{
    npc_jade_battleworn_paratrooper(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _descending = false;
        if (me->GetEntry() != NPC_PARATROOPER)
            return;

        Position end = me->GetPosition();
        float floor = me->GetMap()->GetHeight(me->GetPhaseShift(), end.GetPositionX(), end.GetPositionY(), end.GetPositionZ() + 1.0f, true, 90.0f);
        if (floor <= INVALID_HEIGHT || end.GetPositionZ() < floor + 3.0f)
            return;

        _descending = true;
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        me->CastSpell(me, SPELL_PARATROOPER_PARACHUTE, true);
        end.m_positionZ = floor + 0.1f;
        me->SetHomePosition(end);
        me->SetWalk(false);
        me->SetSpeed(MOVE_RUN, 3.5f);
        me->GetMotionMaster()->MovePoint(POINT_LANDING, end, false);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (!_descending || type != POINT_MOTION_TYPE || id != POINT_LANDING)
            return;

        _descending = false;
        me->RemoveAurasDueToSpell(SPELL_PARATROOPER_PARACHUTE);
        me->SetDisableGravity(false);
        me->SetSpeedRate(MOVE_RUN, me->GetCreatureTemplate()->speed_run);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void EnterCombat(Unit*) override
    {
        _events.ScheduleEvent(EVENT_AIR_STRIKE, urand(2000, 5000));
        _events.ScheduleEvent(EVENT_SHIELD_SLAM, urand(8000, 10000));
    }

    void UpdateAI(uint32 diff) override
    {
        if (_descending || !UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_AIR_STRIKE:
                DoCastVictim(SPELL_AIR_STRIKE);
                _events.Repeat(12000, 20000);
                break;
            case EVENT_SHIELD_SLAM:
                DoCastVictim(SPELL_SHIELD_SLAM);
                _events.Repeat(20000, 25000);
                break;
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    bool _descending = false;
};

// Grookin Hill - Instant Messaging

namespace
{
    enum GrookinHill
    {
        QUEST_INSTANT_MESSAGING  = 29936,
        QUEST_BEYOND_HORIZON     = 29941,
        GO_SIGNAL_POINT          = 209872,
        NPC_CAMERA               = 56412,
        NPC_SIGNAL_FLARE         = 56413,
        NPC_IMAGE                = 56405,
        SPELL_GROOKIN_INITIALIZE = 105960,
        SPELL_SUMMON_CAMERA      = 105971,
        SPELL_FLARE              = 105993,
        SPELL_SIGNAL_CREDIT      = 106033,
        SPELL_RETURN_TO_CAMP     = 106009
    };

    Position const CameraTrack[] =
    {
        { 1460.24f, -489.851f, 351.0f }, { 1464.49f, -488.49f, 351.87f },
        { 1469.12f, -487.19f, 351.56f }, { 1474.46f, -487.54f, 350.23f },
        { 1478.11f, -491.40f, 348.62f }
    };

    struct Veteran
    {
        uint32 Entry;
        Position From;
        Position To;
    };

    Veteran const Veterans[] =
    {
        { 56407, { 1468.2f, -526.1f, 344.92f }, { 1472.2f, -505.2f, 344.7f, 1.0f } },
        { 56408, { 1463.8f, -526.3f, 344.94f }, { 1468.1f, -505.0f, 344.7f, 0.4f } },
        { 56409, { 1466.3f, -529.0f, 345.04f }, { 1470.2f, -507.5f, 344.7f, 0.8f } },
        { 56410, { 1470.8f, -529.7f, 344.96f }, { 1475.9f, -507.9f, 344.7f, 2.1f } },
        { 56411, { 1473.0f, -526.5f, 344.89f }, { 1478.0f, -504.4f, 344.7f, 2.6f } }
    };

    struct GrookinScout
    {
        uint32 Entry;
        uint32 Menu;
        uint32 Greeting;
        uint32 Reply;
    };

    GrookinScout const GrookinScouts[] =
    {
        { 56340, 13257, 18706, 18707 }, // Shokia
        { 56477, 13259, 18708, 18709 }, // Gorrok
        { 56478, 13261, 18710, 18711 }, // Kiryn
        { 56336, 13264, 18712, 18713 }  // Kah Kah
    };

    bool AtSignalPoint(Player* player)
    {
        return Needs(player, QUEST_INSTANT_MESSAGING) && player->IsAlive() && !player->GetVehicle() &&
            !player->IsInCombat() && !player->GetViewpoint() && player->FindNearestGameObject(GO_SIGNAL_POINT, 10.0f);
    }

    void EndSignal(Player* player)
    {
        player->RemoveAurasDueToSpell(SPELL_GROOKIN_INITIALIZE);
        player->RemoveAurasDueToSpell(SPELL_SUMMON_CAMERA);
    }
}

// The spell focus on Hellscream's Fist Signal Flare checks the location
// before the item is used. Only normal expiry starts the camera sequence.
class spell_jade_instant_messaging : public AuraScript
{
    PrepareAuraScript(spell_jade_instant_messaging);

    void Launch(AuraEffect const*, AuraEffectHandleModes)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Player* player = GetTarget()->ToPlayer();
        if (AtSignalPoint(player) && !player->HasAura(SPELL_SUMMON_CAMERA))
            player->CastSpell(player, SPELL_SUMMON_CAMERA, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_instant_messaging::Launch, EFFECT_0, SPELL_AURA_SCREEN_EFFECT, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_jade_signal_camera : public AuraScript
{
    PrepareAuraScript(spell_jade_signal_camera);

    void Start(AuraEffect const*, AuraEffectHandleModes)
    {
        // A lost summon or interrupted sequence must not leave the player
        // in the camera's private phase for the spell's full 20 minutes.
        SetDuration(24000);
    }

    void Stop(AuraEffect const*, AuraEffectHandleModes)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player || !player->IsInWorld())
            return;

        if (WorldObject* view = player->GetViewpoint())
            if (view->GetEntry() == NPC_CAMERA)
            {
                player->SetViewpoint(view, false);
                player->SetClientControl(player, true);
            }
        // A player can abandon and reuse the flare before the actors' own
        // lifetimes expire. Remove only the cast belonging to this player.
        for (uint32 entry : { NPC_IMAGE, NPC_SIGNAL_FLARE })
            if (TempSummon* actor = FindCompanion(player, entry))
                actor->DespawnOrUnsummon();
        for (Veteran const& veteran : Veterans)
            if (TempSummon* actor = FindCompanion(player, veteran.Entry))
                actor->DespawnOrUnsummon();
        if (TempSummon* camera = FindCompanion(player, NPC_CAMERA))
            camera->DespawnOrUnsummon();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_jade_signal_camera::Start, EFFECT_1, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_jade_signal_camera::Stop, EFFECT_1, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
    }
};

struct npc_jade_signal_camera : public PassiveAI
{
    npc_jade_signal_camera(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (Player* player = summoner->ToPlayer())
        {
            me->SetDisableGravity(true);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            _owner = player->GetGUID();
            _events.ScheduleEvent(EVENT_START, 300);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || !player->HasAura(SPELL_SUMMON_CAMERA))
        {
            me->DespawnOrUnsummon();
            return;
        }
        if (!Needs(player, QUEST_INSTANT_MESSAGING) || !player->IsAlive() || player->IsInCombat() ||
            !player->IsWithinDist3d(1474.5f, -502.0f, 344.6f, 18.0f))
        {
            EndSignal(player);
            return;
        }

        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case EVENT_START:
            {
                if (player->GetViewpoint())
                {
                    EndSignal(player);
                    return;
                }
                PhasingHandler::InheritPhaseShift(me, player);
                player->SetClientControl(player, false);
                player->SetViewpoint(me, true);
                me->SetSpeed(MOVE_RUN, 4.0f);
                me->GetMotionMaster()->MovePoint(1, CameraTrack[0], false);
                if (TempSummon* image = Actor(player, NPC_IMAGE, { 1474.5f, -501.9f, 344.7f, 4.5f }, 18400))
                {
                    player->CastSpell(image, SPELL_CLONE, true);
                    image->HandleEmoteCommand(EMOTE_ONESHOT_SHOUT);
                }
                if (TempSummon* flare = Actor(player, NPC_SIGNAL_FLARE, { 1474.5f, -502.0f, 344.7f }, 9000))
                    flare->CastSpell(flare, SPELL_FLARE, true);
                _events.ScheduleEvent(EVENT_PAN, 6800);
                _events.ScheduleEvent(EVENT_ARRIVAL, 8200);
                _events.ScheduleEvent(EVENT_FINISH, 18200);
                break;
            }
            case EVENT_PAN:
                me->SetSpeed(MOVE_RUN, 2.0f);
                me->GetMotionMaster()->MoveSmoothPath(2, CameraTrack, std::size(CameraTrack), false, true);
                break;
            case EVENT_ARRIVAL:
                for (Veteran const& veteran : Veterans)
                    if (TempSummon* actor = Actor(player, veteran.Entry, veteran.From, 10200))
                    {
                        actor->SetWalk(false);
                        actor->GetMotionMaster()->MovePoint(1, veteran.To, false);
                        Perform(player, actor, 5600, [angle = veteran.To.GetOrientation()](Player*, Creature* soldier)
                        {
                            soldier->SetFacingTo(angle);
                            soldier->HandleEmoteCommand(EMOTE_ONESHOT_SALUTE);
                        });
                    }
                break;
            case EVENT_FINISH:
                if (player->GetViewpoint() == me)
                    me->CastSpell(player, SPELL_SIGNAL_CREDIT, true);
                EndSignal(player);
                if (player->GetQuestStatus(QUEST_INSTANT_MESSAGING) == QUEST_STATUS_COMPLETE)
                    player->CastSpell(player, SPELL_RETURN_TO_CAMP, true);
                break;
        }
    }

private:
    enum Events { EVENT_START = 1, EVENT_PAN, EVENT_ARRIVAL, EVENT_FINISH };
    ObjectGuid _owner;
    EventMap _events;
};

class quest_jade_instant_messaging : public QuestScript
{
public:
    quest_jade_instant_messaging() : QuestScript("quest_jade_instant_messaging") { }

    void OnQuestStatusChange(Player* player, Quest const*, QuestStatus, QuestStatus status) override
    {
        if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_FAILED)
            EndSignal(player);
    }
};

class npc_jade_away_team : public CreatureScript
{
public:
    npc_jade_away_team() : CreatureScript("npc_jade_away_team") { }

    bool OnGossipHello(Player* player, Creature* npc) override
    {
        for (GrookinScout const& scout : GrookinScouts)
            if (scout.Entry == npc->GetEntry())
            {
                if (npc->IsQuestGiver())
                    player->PrepareQuestMenu(npc->GetGUID());
                bool dispatched = (Needs(player, QUEST_BEYOND_HORIZON) || player->GetQuestStatus(QUEST_BEYOND_HORIZON) == QUEST_STATUS_COMPLETE) &&
                    player->GetReqKillOrCastCurrentCount(QUEST_BEYOND_HORIZON, scout.Entry) != 0;
                if (!dispatched && Needs(player, QUEST_BEYOND_HORIZON))
                    AddGossipItemFor(player, scout.Menu, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
                SendGossipMenuFor(player, dispatched ? scout.Reply : scout.Greeting, npc);
                return true;
            }
        return false;
    }

    bool OnGossipSelect(Player* player, Creature* npc, uint32 /*sender*/, uint32 action) override
    {
        player->PlayerTalkClass->ClearMenus();
        if (action == GOSSIP_ACTION_INFO_DEF && Needs(player, QUEST_BEYOND_HORIZON))
            for (GrookinScout const& scout : GrookinScouts)
                if (scout.Entry == npc->GetEntry() && !player->GetReqKillOrCastCurrentCount(QUEST_BEYOND_HORIZON, scout.Entry))
                {
                    player->KilledMonsterCredit(scout.Entry, npc->GetGUID());
                    SendGossipMenuFor(player, scout.Reply, npc);
                    return true;
                }
        CloseGossipMenuFor(player);
        return true;
    }
};

// Murky Bank - Boom Bait

namespace
{
    enum BoomBait
    {
        QUEST_BOOM_BAIT     = 29939,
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
        if (!player || !rivett || rivett->GetEntry() != NPC_GROOKIN_RIVETT)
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

// Kiryn's report - On the Right Track

namespace
{
    enum KirynReport
    {
        NPC_TRACKING_RIKO    = 55678,
        NPC_TRACKING_SHOKIA  = 55679,
        NPC_TRACKING_KIRYN   = 55680,
        NPC_TRACKING_SOLDIER = 55770,
        NPC_RACCOON          = 55771,
        SPELL_MARK_PREY      = 104677
    };

    enum KirynEvents
    {
        EVENT_LEAVE = 1,
        EVENT_COVER,
        EVENT_BOMBS,
        EVENT_SHOT,
        EVENT_MARK,
        EVENT_SURRENDER,
        EVENT_QUARRY,
        EVENT_LEAVE_CAMP
    };

    Position const Campfire = { 849.93f, -1944.67f, 61.45f };
    Position const Tigers[] =
    {
        { 761.77f, -1633.19f, 58.36f, 0.41f },
        { 812.76f, -1676.58f, 55.81f, 5.36f },
        { 797.64f, -1773.41f, 56.82f, 2.71f }
    };
    Position const Overlook[] =
    {
        { 802.0f, -1565.0f, 62.9f }, { 815.0f, -1579.0f, 59.7f },
        { 823.0f, -1587.0f, 61.9f }, { 835.0f, -1599.0f, 62.4f },
        { 839.0f, -1627.0f, 63.3f }
    };
}

struct npc_jade_kiryn_report : public ReportAI
{
    explicit npc_jade_kiryn_report(Creature* creature) : ReportAI(creature, ON_THE_RIGHT_TRACK) { }

    void Begin(Player* player) override
    {
        Spawn(player, NPC_TRACKING_RIKO, { 798.0f, -1565.0f, 62.74f, 0.9f });
        Spawn(player, NPC_TRACKING_SHOKIA, Overlook[0]);
        Narrate(player, 54365);
        Speak(player, NPC_TRACKING_SHOKIA, 54376, 2200);
        Speak(player, NPC_TRACKING_SHOKIA, 54377, 3700);
        Speak(player, NPC_TRACKING_SHOKIA, 54378, 4900);
        Speak(player, NPC_TRACKING_KIRYN, 54379, 10100);
        Speak(player, NPC_TRACKING_RIKO, 54380, 13100);
        Speak(player, NPC_TRACKING_SHOKIA, 54381, 16800);
        Speak(player, NPC_TRACKING_RIKO, 54382, 20400);
        Speak(player, NPC_TRACKING_SHOKIA, 54383, 22700);
        Speak(player, NPC_TRACKING_SHOKIA, 54384, 24800);
        Speak(player, NPC_TRACKING_SHOKIA, 54385, 29600);
        _events.ScheduleEvent(EVENT_LEAVE, 21300);
        _events.ScheduleEvent(EVENT_COVER, 31000);
        _events.ScheduleEvent(EVENT_BOMBS, 32000);
        _events.ScheduleEvent(EVENT_SHOT, 36000);
    }

    void Progress(Player* player, uint32 diff) override
    {
        if (!_confronting)
        {
            // Kiryn can sneak around the tigers. Her objective is the camp,
            // and there is no quota of marked targets.
            for (uint32 i = 0; i < std::size(Tigers); ++i)
            {
                if (_tigers[i].IsEmpty() && me->IsWithinDist3d(&Tigers[i], 70.0f))
                    if (Creature* tiger = Spawn(player, NPC_TIGER, Tigers[i]))
                    {
                        tiger->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                        _tigers[i] = tiger->GetGUID();
                    }
                if (!_tigers[i].IsEmpty())
                    if (Creature* tiger = ObjectAccessor::GetCreature(*me, _tigers[i]))
                        if (tiger->IsAlive() && !tiger->GetVictim() && tiger->IsWithinDistInMap(me, 17.0f))
                            tiger->AI()->AttackStart(me);
            }

            if (!_smoke && me->IsWithinDist3d(&Campfire, 110.0f))
            {
                _smoke = true;
                Narrate(player, 54368);
            }

            if (me->IsWithinDist3d(&Campfire, 19.0f))
                Confront(player);
        }

        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case EVENT_LEAVE:
                if (Creature* riko = Get(NPC_TRACKING_RIKO))
                {
                    riko->GetMotionMaster()->MovePoint(1, 784.0f, -1570.0f, 61.23f);
                    riko->DespawnOrUnsummon(4500);
                }
                break;
            case EVENT_COVER:
                if (Creature* shokia = Get(NPC_TRACKING_SHOKIA))
                    shokia->GetMotionMaster()->MoveSmoothPath(1, Overlook, std::size(Overlook));
                break;
            case EVENT_BOMBS:
                Narrate(player, 54366);
                break;
            case EVENT_SHOT:
                Narrate(player, 54367);
                break;
            case EVENT_MARK:
                if (Creature* prey = Get(NPC_RACCOON))
                {
                    me->SetFacingToObject(prey);
                    me->CastSpell(prey->GetPositionX(), prey->GetPositionY(), prey->GetPositionZ(), SPELL_MARK_PREY, true);
                }
                break;
            case EVENT_SURRENDER:
                if (Creature* soldier = Get(NPC_TRACKING_SOLDIER))
                {
                    me->SetFacingToObject(soldier);
                    soldier->HandleEmoteCommand(EMOTE_ONESHOT_TALK);
                    Speak(player, NPC_TRACKING_SOLDIER, 54388);
                    Speak(player, NPC_TRACKING_KIRYN, 54389, 1800);
                }
                break;
            case EVENT_QUARRY:
                Narrate(player, 54371);
                break;
            case EVENT_LEAVE_CAMP:
                if (Get(NPC_TRACKING_SOLDIER) && me->IsWithinDist3d(&Campfire, 24.0f))
                    player->KilledMonsterCredit(NPC_TRACKING_SOLDIER);
                Return(player);
                break;
        }
    }

private:
    void Confront(Player* player)
    {
        Creature* soldier = Spawn(player, NPC_TRACKING_SOLDIER, { 853.0f, -1950.0f, 61.3f, 2.0f });
        if (!soldier)
            return;

        _confronting = true;
        _events.Reset();
        me->SetControlled(true, UNIT_STATE_ROOT);
        me->SetFacingToObject(soldier);
        soldier->SetFacingToObject(me);
        if (Creature* raccoon = Spawn(player, NPC_RACCOON, { 862.0f, -1948.0f, 60.65f, 1.8f }))
            raccoon->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);

        Narrate(player, 54370);
        Speak(player, NPC_TRACKING_KIRYN, 54386, 2000);
        Speak(player, NPC_TRACKING_SOLDIER, 54387, 4800);
        Speak(player, NPC_TRACKING_KIRYN, 58609, 8600);
        _events.ScheduleEvent(EVENT_MARK, 10900);
        _events.ScheduleEvent(EVENT_SURRENDER, 15000);
        _events.ScheduleEvent(EVENT_QUARRY, 22800);
        _events.ScheduleEvent(EVENT_LEAVE_CAMP, 26300);
    }

    ObjectGuid _tigers[std::size(Tigers)];
    EventMap _events;
    bool _smoke = false;
    bool _confronting = false;
};

// Marking a tiger is a private interaction. The client's Smoke Bomb aura
// applies fear, then makes the tiger take Shokia's shot after two seconds.
class spell_jade_kiryn_smoke_bomb : public SpellScript
{
    PrepareSpellScript(spell_jade_kiryn_smoke_bomb);

    SpellCastResult Check()
    {
        Creature* target = GetExplTargetUnit() ? GetExplTargetUnit()->ToCreature() : nullptr;
        if (target && target->GetEntry() == NPC_TIGER)
            if (Player* player = Listener(target, ON_THE_RIGHT_TRACK))
                if (player->GetVehicleBase() == GetCaster())
                    return SPELL_CAST_OK;

        return SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_kiryn_smoke_bomb::Check);
    }
};

// Riko's report - The Friend of My Enemy

namespace
{
    enum Rescue
    {
        NPC_RESCUE_RIKO    = 55686,
        NPC_RESCUE_SHOKIA  = 55687,
        NPC_RESCUE_KIRYN   = 55688,
        NPC_RESCUE_JINYU   = 55692,
        NPC_SCOUT          = 55693,
        NPC_RESCUE_SOLDIER = 55780,
        SPELL_HELMET       = 104720,
        SPELL_STEALTH      = 1784,
        SPELL_NET          = 104716,
        SPELL_REMOVE_MASK  = 104696
    };

    enum RikoActions
    {
        ACTION_DEFEND = 1,
        ACTION_JINYU_DIED,
        ACTION_SCOUT_DIED
    };

    enum RikoEvents
    {
        EVENT_SCOUT_AHEAD = 1,
        EVENT_TEMPER,
        EVENT_FOLLOW,
        EVENT_TRAP,
        EVENT_HELP,
        EVENT_PREPARE,
        EVENT_RIKO_ATTACK,
        EVENT_SCOUT,
        EVENT_REWARD,
        EVENT_UNMASK,
        EVENT_FLEE,
        EVENT_RESCUE_RETURN
    };

    Position const ToPlane[] =
    {
        { 435.4f, -2033.2f, 49.46f }, { 421.0f, -2029.0f, 49.18f }, { 409.0f, -2029.0f, 51.23f },
        { 389.0f, -2029.0f, 54.58f }, { 375.5f, -2026.9f, 56.58f }
    };
    Position const RescueAmbush[] =
    {
        { 352.14f, -2007.82f, 64.4f, 5.14f },
        { 358.0f, -2053.0f, 57.09f, 0.91f },
        { 352.14f, -2007.82f, 64.4f, 5.14f }
    };
}

struct npc_jade_riko_rescue : public ReportAI
{
    explicit npc_jade_riko_rescue(Creature* creature) : ReportAI(creature, FRIEND_OF_MY_ENEMY) { }

    void Begin(Player* player) override
    {
        Spawn(player, NPC_RESCUE_SHOKIA, { 435.0f, -2027.0f, 49.99f, 3.2f });
        Spawn(player, NPC_RESCUE_KIRYN, { 435.4f, -2033.2f, 49.46f, 3.2f });
        if (Creature* prisoner = Spawn(player, NPC_RESCUE_SOLDIER, { 436.0f, -2026.0f, 49.89f, 3.9f }))
        {
            // The captive is normally hostile to the Horde.
            prisoner->setFaction(35);
            prisoner->CastSpell(prisoner, SPELL_HELMET, true);
            prisoner->SetStandState(UNIT_STAND_STATE_KNEEL);
        }
        if (Creature* plane = Spawn(player, NPC_BOMBER, { 365.0f, -2021.0f, 58.99f, 5.0f }))
        {
            plane->SetDisplayId(27885);
            plane->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        }

        Narrate(player, 54428);
        Speak(player, NPC_RESCUE_SHOKIA, 54433, 2300);
        Speak(player, NPC_RESCUE_KIRYN, 54434, 5200);
        _events.ScheduleEvent(EVENT_SCOUT_AHEAD, 8200);
        _events.ScheduleEvent(EVENT_TEMPER, 16400);
        _events.ScheduleEvent(EVENT_FOLLOW, 22200);
        _events.ScheduleEvent(EVENT_TRAP, 24100);
        _events.ScheduleEvent(EVENT_HELP, 26300);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (!attacker || (attacker->GetEntry() != NPC_RESCUE_JINYU && attacker->GetEntry() != NPC_SCOUT))
            damage = 0;
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_DEFEND:
                if (Creature* kiryn = Get(NPC_RESCUE_KIRYN))
                    if (kiryn->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP))
                    {
                        kiryn->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                        _events.ScheduleEvent(EVENT_PREPARE, 100);
                    }
                break;
            case ACTION_JINYU_DIED:
                if (++_defeated == std::size(RescueAmbush))
                    _events.ScheduleEvent(EVENT_SCOUT, 1200);
                break;
            case ACTION_SCOUT_DIED:
                _events.ScheduleEvent(EVENT_REWARD, 800);
                break;
        }
    }

    void Progress(Player* player, uint32 diff) override
    {
        if (!me->IsWithinDist3d(&ToPlane[std::size(ToPlane) - 1], 105.0f))
        {
            Return(player);
            return;
        }

        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case EVENT_SCOUT_AHEAD:
                if (Creature* kiryn = Get(NPC_RESCUE_KIRYN))
                {
                    kiryn->CastSpell(kiryn, SPELL_STEALTH, true);
                    kiryn->GetMotionMaster()->MoveSmoothPath(1, ToPlane, std::size(ToPlane));
                }
                Narrate(player, 54429);
                Speak(player, NPC_RESCUE_SHOKIA, 54435, 1200);
                Speak(player, NPC_RESCUE_RIKO, 54436, 5100);
                break;
            case EVENT_TEMPER:
                Narrate(player, 54430);
                Speak(player, NPC_RESCUE_RIKO, 54437, 1600);
                break;
            case EVENT_FOLLOW:
                Narrate(player, 54431);
                break;
            case EVENT_TRAP:
                if (Creature* kiryn = Get(NPC_RESCUE_KIRYN))
                {
                    kiryn->RemoveAurasDueToSpell(SPELL_STEALTH);
                    kiryn->CastSpell(kiryn, SPELL_NET, true);
                    kiryn->SetFacingToObject(me);
                    Speak(player, NPC_RESCUE_KIRYN, 54438);
                }
                break;
            case EVENT_HELP:
                Narrate(player, 54449);
                Speak(player, NPC_RESCUE_RIKO, 54439, 1800);
                if (Creature* kiryn = Get(NPC_RESCUE_KIRYN))
                    kiryn->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                break;
            case EVENT_PREPARE:
                me->HandleEmoteCommand(EMOTE_ONESHOT_FLEX);
                Speak(player, NPC_RESCUE_RIKO, 54452);
                Speak(player, NPC_RESCUE_RIKO, 54450, 2300);
                _events.ScheduleEvent(EVENT_RIKO_ATTACK, 4300);
                break;
            case EVENT_RIKO_ATTACK:
                if (!_sent)
                    Narrate(player, 54432);
                Attack(player, NPC_RESCUE_JINYU, RescueAmbush[_sent++]);
                if (_sent < std::size(RescueAmbush))
                    _events.ScheduleEvent(EVENT_RIKO_ATTACK, 5100);
                break;
            case EVENT_SCOUT:
                Attack(player, NPC_SCOUT, { 352.18f, -2027.27f, 58.74f, 5.96f });
                Speak(player, NPC_SCOUT, 54454);
                Speak(player, NPC_RESCUE_RIKO, 54453, 1900);
                break;
            case EVENT_REWARD:
                Narrate(player, 54456);
                if (Creature* kiryn = Get(NPC_RESCUE_KIRYN))
                {
                    kiryn->RemoveAurasDueToSpell(SPELL_NET);
                    kiryn->SetFacingToObject(me);
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_REMOVE_CLIENT_CONTROL);
                    me->GetMotionMaster()->MovePoint(2, kiryn->GetNearPosition(2.0f, 0.0f));
                    Speak(player, NPC_RESCUE_KIRYN, 54440, 3200);
                    Speak(player, NPC_RESCUE_RIKO, 54441, 6100);
                    Speak(player, NPC_RESCUE_KIRYN, 54442, 9800);
                }
                _events.ScheduleEvent(EVENT_UNMASK, 12700);
                break;
            case EVENT_UNMASK:
                if (Creature* kiryn = Get(NPC_RESCUE_KIRYN))
                {
                    me->SetFacingToObject(kiryn);
                    kiryn->CastSpell(kiryn, SPELL_REMOVE_MASK, true);
                }
                me->HandleEmoteCommand(EMOTE_ONESHOT_COWER);
                Speak(player, NPC_RESCUE_RIKO, 54443, 700);
                _events.ScheduleEvent(EVENT_FLEE, 5200);
                break;
            case EVENT_FLEE:
                Speak(player, NPC_RESCUE_RIKO, 54455);
                me->GetMotionMaster()->MovePoint(3, ToPlane[1]);
                _events.ScheduleEvent(EVENT_RESCUE_RETURN, 4300);
                break;
            case EVENT_RESCUE_RETURN:
                Return(player);
                break;
        }
    }

private:
    void Attack(Player* player, uint32 entry, Position const& position)
    {
        if (Creature* enemy = Spawn(player, entry, position))
        {
            enemy->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            enemy->AI()->AttackStart(me);
        }
    }

    EventMap _events;
    uint8 _sent = 0;
    uint8 _defeated = 0;
};

class npc_jade_trapped_kiryn : public CreatureScript
{
public:
    npc_jade_trapped_kiryn() : CreatureScript("npc_jade_trapped_kiryn") { }

    bool OnGossipHello(Player* player, Creature* kiryn) override
    {
        if (player == Listener(kiryn, FRIEND_OF_MY_ENEMY))
        {
            AddGossipItemFor(player, 53026, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
            SendGossipMenuFor(player, 870067, kiryn);
        }
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* kiryn, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && player == Listener(kiryn, FRIEND_OF_MY_ENEMY))
            player->GetVehicleBase()->GetAI()->DoAction(ACTION_DEFEND);
        return true;
    }
};

struct npc_jade_riko_ambusher : public ScriptedAI
{
    explicit npc_jade_riko_ambusher(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        Player* player = Listener(me, FRIEND_OF_MY_ENEMY);
        if (!player || attacker != player->GetVehicleBase())
            damage = 0;
    }

    void JustDied(Unit* /*killer*/) override
    {
        // The scout's death can already have completed the quest before JustDied.
        if (TempSummon* summon = me->ToTempSummon())
            if (Player* player = ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()))
                if (Unit* riko = player->GetVehicleBase())
                    if (riko->GetEntry() == NPC_RESCUE_RIKO)
                    {
                        if (me->GetEntry() == NPC_SCOUT && Needs(player, FRIEND_OF_MY_ENEMY))
                            player->KilledMonsterCredit(NPC_SCOUT);
                        riko->GetAI()->DoAction(me->GetEntry() == NPC_SCOUT ? ACTION_SCOUT_DIED : ACTION_JINYU_DIED);
                    }
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (me->GetVictim())
            DoMeleeAttackIfReady();
    }
};

class spell_jade_riko_attack : public SpellScript
{
    PrepareSpellScript(spell_jade_riko_attack);

    SpellCastResult Check()
    {
        Creature* target = GetExplTargetUnit() ? GetExplTargetUnit()->ToCreature() : nullptr;
        if (target && (target->GetEntry() == NPC_RESCUE_JINYU || target->GetEntry() == NPC_SCOUT))
            if (Player* player = Listener(target, FRIEND_OF_MY_ENEMY))
                if (player->GetVehicleBase() == GetCaster())
                    return SPELL_CAST_OK;

        return SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_riko_attack::Check);
    }
};

// The Scenic Overlook

namespace
{
    enum ScenicOverlook
    {
        QUEST_GUERRILLAS     = 29943,
        QUEST_BURNING_DOWN   = 29966,
        NPC_OVERLOOK_NAZGRIM = 56339,
        NPC_INFILTRATOR      = 56303,
        NPC_COMPANION        = 56490,
        NPC_CAMP             = 56509,
        SPELL_SUMMON         = 106181,
        SPELL_NAZGRIM_NEAR   = 106188,
        SPELL_AXE_SWING      = 106203,
        SPELL_AXE_CHOP       = 106209,
        SPELL_BURN_CAMP      = 106245,
        SPELL_REPLACE_GROG   = 106256,
        ITEM_GROG            = 76336,
        ACTION_FIRE          = 1
    };

    bool Hunting(Player const* player)
    {
        QuestStatus camp = player->GetQuestStatus(QUEST_BURNING_DOWN);
        return player->GetQuestStatus(QUEST_GUERRILLAS) != QUEST_STATUS_NONE &&
            (camp == QUEST_STATUS_NONE || camp == QUEST_STATUS_INCOMPLETE);
    }

    bool NeedsGrog(Player const* player)
    {
        return Needs(player, QUEST_BURNING_DOWN) && !player->HasItemCount(ITEM_GROG, 1, true);
    }
}

// 106188 is an area aura from the companion. When he is out of range or
// dismissed, the player must be able to speak to Nazgrim at Grookin again.
class spell_jade_near_nazgrim : public AuraScript
{
    PrepareAuraScript(spell_jade_near_nazgrim);

    void Refresh(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* owner = GetTarget()->ToPlayer())
            After(owner, 100, [](Player* player) { PhasingHandler::OnConditionChange(player); });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_jade_near_nazgrim::Refresh, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_near_nazgrim::Refresh, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class npc_jade_nazgrim : public CreatureScript
{
public:
    npc_jade_nazgrim() : CreatureScript("npc_jade_nazgrim") { }

    bool OnQuestAccept(Player* player, Creature*, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_GUERRILLAS)
            After(player, 800, [](Player* owner) { Talk(owner, FindCompanion(owner, NPC_COMPANION), 55185); });
        return false;
    }

    bool OnGossipHello(Player* player, Creature* general) override
    {
        if (!Hunting(player))
            return false;

        player->PrepareQuestMenu(general->GetGUID());
        if (general->GetEntry() == NPC_OVERLOOK_NAZGRIM && !player->HasAura(SPELL_NAZGRIM_NEAR))
            AddGossipItemFor(player, 53027, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        if (NeedsGrog(player))
            AddGossipItemFor(player, 53027, 1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        SendGossipMenuFor(player, 870068, general);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* general, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && general->GetEntry() == NPC_OVERLOOK_NAZGRIM &&
            Hunting(player) && !player->HasAura(SPELL_NAZGRIM_NEAR))
            player->CastSpell(player, SPELL_SUMMON, true);
        else if (action == GOSSIP_ACTION_INFO_DEF + 1 && NeedsGrog(player))
            player->CastSpell(player, SPELL_REPLACE_GROG, true);
        return true;
    }

    struct Companion : public ScriptedAI
    {
        explicit Companion(Creature* creature) : ScriptedAI(creature) { }

        void IsSummonedBy(Unit* owner) override
        {
            me->SetReactState(REACT_PASSIVE);
            me->setActive(true);
            me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER | UNIT_NPC_FLAG_GOSSIP);
            me->CastSpell(me, SPELL_NAZGRIM_NEAR, true);
            me->GetMotionMaster()->MoveFollow(owner, 2.6f, 2.6f);
        }

        void MoveInLineOfSight(Unit* /*who*/) override { }

        void EnterEvadeMode(EvadeReason /*why*/) override
        {
            me->CombatStop(true);
            if (Unit* owner = me->GetOwner())
                me->GetMotionMaster()->MoveFollow(owner, 2.6f, 2.6f);
        }

        void DoAction(int32 action) override
        {
            if (action != ACTION_FIRE || _leaving)
                return;

            if (Player* owner = me->GetOwner() ? me->GetOwner()->ToPlayer() : nullptr)
            {
                _leaving = true;
                me->CombatStop(true);
                me->GetMotionMaster()->MoveIdle();
                me->SetFacingToObject(owner);
                Line(owner, me, 55280, 700);
                Line(owner, me, 55317, 4700);
                me->DespawnOrUnsummon(9500);
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (_leaving)
                return;
            Unit* owner = me->GetOwner();
            if (!owner || !owner->IsAlive() || !owner->HasAura(SPELL_SUMMON))
            {
                me->DespawnOrUnsummon();
                return;
            }

            if (IsStranded(me, owner, diff, _behind))
            {
                me->CombatStop(true);
                // A cross-cell relocation is queued until the end of the
                // map update. Resume following from the new cell next tick.
                me->GetMotionMaster()->Clear(false);
                me->NearTeleportTo(owner->GetFirstCollisionPosition(2.6f, 2.6f));
                return;
            }

            // Only assist against the infiltrators that the player is fighting.
            Unit* target = owner->GetVictim();
            if (!target || target->GetEntry() != NPC_INFILTRATOR || !target->IsAlive() ||
                !owner->IsWithinDistInMap(target, 40.0f) || !me->IsValidAttackTarget(target))
            {
                if (me->GetVictim() || !me->HasUnitState(UNIT_STATE_FOLLOW))
                    EnterEvadeMode(EVADE_REASON_NO_HOSTILES);
                return;
            }

            if (me->GetVictim() != target)
                AttackStart(target);
            if (_swing > diff)
                _swing -= diff;
            else if (me->IsWithinMeleeRange(target))
            {
                me->SetFacingToObject(target);
                if (target->HealthBelowPct(15))
                    DoCast(target, SPELL_AXE_SWING);
                else
                    DoCastSelf(SPELL_AXE_CHOP);
                _swing = 4800;
            }

            DoMeleeAttackIfReady();
        }

    private:
        uint32 _swing = 1300;
        uint32 _behind = 0;
        bool _leaving = false;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->GetEntry() == NPC_COMPANION)
            return new Companion(creature);
        return nullptr;
    }
};

class spell_jade_nazgrim_grog : public SpellScript
{
    PrepareSpellScript(spell_jade_nazgrim_grog);

    SpellCastResult Check()
    {
        if (!Needs(GetCaster()->ToPlayer(), QUEST_BURNING_DOWN))
            return SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
        return SPELL_CAST_OK;
    }

    void Ignite(SpellEffIndex /*index*/)
    {
        if (Creature* camp = GetHitCreature())
            if (camp->GetEntry() == NPC_CAMP)
                camp->CastSpell(GetCaster(), SPELL_BURN_CAMP, true);
    }

    void Recall(SpellEffIndex /*index*/)
    {
        if (Creature* general = GetHitCreature())
            if (general->GetEntry() == NPC_COMPANION && general->GetOwner() == GetCaster())
                general->AI()->DoAction(ACTION_FIRE);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_nazgrim_grog::Check);
        OnEffectHitTarget += SpellEffectFn(spell_jade_nazgrim_grog::Ignite, EFFECT_1, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_jade_nazgrim_grog::Recall, EFFECT_2, SPELL_EFFECT_DUMMY);
    }
};

// Rivett and Green-ish Energy

namespace
{
    constexpr uint32 SPELL_RIVETT_IN_FIELD = 113016;
    Position const RivettFieldPosition = { 1219.48f, -698.08f, 325.1f };

    // Out of the Dookin' Grounds, up the slope and back to the grill.
    Position const ToGrookinHill[] =
    {
        { 1216.0f, -699.0f, 325.01f }, { 1224.0f, -699.0f, 325.0f }, { 1224.0f, -678.0f, 326.1f },
        { 1224.0f, -657.0f, 327.2f }, { 1224.0f, -645.0f, 327.3f },
        { 1224.0f, -636.0f, 328.4f }, { 1230.0f, -615.0f, 327.4f },
        { 1239.0f, -606.0f, 326.7f }, { 1257.0f, -588.0f, 331.4f },
        { 1266.0f, -579.0f, 334.9f }, { 1278.0f, -567.0f, 337.0f },
        { 1281.0f, -564.0f, 338.1f }, { 1281.0f, -561.0f, 339.9f },
        { 1281.0f, -558.0f, 340.6f }, { 1278.0f, -555.0f, 341.2f },
        { 1278.0f, -549.0f, 342.8f }, { 1278.0f, -543.0f, 344.8f },
        { 1275.0f, -534.0f, 344.6f }, { 1275.0f, -528.0f, 343.8f },
        { 1275.0f, -516.0f, 345.5f }, { 1272.0f, -510.0f, 345.8f },
        { 1272.0f, -498.0f, 344.7f }, { 1272.0f, -480.0f, 345.3f },
        { 1272.0f, -474.0f, 343.6f }, { 1272.0f, -468.0f, 344.7f },
        { 1281.0f, -459.0f, 345.1f }, { 1288.0f, -451.3f, 344.15f }
    };
}

class quest_jade_green_energy : public QuestScript
{
public:
    quest_jade_green_energy() : QuestScript("quest_jade_green_energy") { }

    void OnQuestStatusChange(Player* player, Quest const*, QuestStatus oldStatus, QuestStatus status) override
    {
        if (status == QUEST_STATUS_NONE)
        {
            if (TempSummon* rivett = FindCompanion(player, 59025))
                rivett->UnSummon();
        }
        else if (status == QUEST_STATUS_INCOMPLETE && oldStatus == QUEST_STATUS_NONE &&
            player->GetMapId() == 870 && player->IsWithinDist3d(&RivettFieldPosition, 10.0f))
            player->CastSpell(player, SPELL_RIVETT_IN_FIELD, true);
    }
};

struct npc_jade_rivett_collect : public PassiveAI
{
    explicit npc_jade_rivett_collect(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (Player* player = summoner->ToPlayer())
        {
            Line(player, me, 57961, 500);
            me->GetMotionMaster()->MovePoint(1, 1216.0f, -699.0f, 325.01f);
            Perform(player, me, 1400, [](Player*, Creature* rivett)
            {
                rivett->HandleEmoteCommand(EMOTE_ONESHOT_LOOT);
            });
            Perform(player, me, 3600, [](Player*, Creature* rivett)
            {
                rivett->SetWalk(false);
                rivett->GetMotionMaster()->MoveSmoothPath(2, ToGrookinHill, std::size(ToGrookinHill));
            });
        }

        me->DespawnOrUnsummon(50000);
    }

    void MovementInform(uint32 /*type*/, uint32 id) override
    {
        if (id == 2)
            me->DespawnOrUnsummon(100);
    }
};

// The defense of Grookin Hill - Boom Goes the Doonamite!

namespace
{
    enum GrookinDefense
    {
        QUEST_DOONAMITE        = 29967,
        NPC_OUTHOUSE           = 56521,
        NPC_DOOKER             = 56530,
        NPC_VEHICLE            = 56570,
        NPC_LOADER             = 56594,
        NPC_TACTICIAN          = 56603,
        NPC_DOONAMITE_SHOKIA   = 56638,
        SPELL_THROW            = 106306,
        SPELL_STATION          = 106321,
        SPELL_LOADER           = 106411,
        SPELL_READY            = 106424,
        SPELL_PASS_BOMB        = 106426,
        SPELL_ATTACKER         = 106478,
        SPELL_KNOCKOUT         = 106481,
        SPELL_DOONAMITE_CREDIT = 106482,
        SPELL_SHOT             = 106483,
        SPELL_SHOKIA           = 106520,
        SPELL_EXTRA_TARGET     = 106529,
        SPELL_LEFT             = 106541,
        SPELL_MIDDLE           = 106542,
        SPELL_RIGHT            = 106543
    };

    Position const LinePositions[] =
    {
        { 1369.4f, -567.5f, 339.1f, 0.0f },
        { 1368.0f, -566.5f, 339.9f, 5.8f },
        { 1366.3f, -562.0f, 341.6f, 5.0f },
        { 1366.0f, -558.5f, 343.6f, 4.7f },
        { 1366.0f, -554.3f, 346.3f, 4.7f },
        { 1366.94f, -550.18f, 345.7f, 4.43f }
    };

    enum DoonamiteEvents
    {
        EVENT_LOAD = 1,
        EVENT_READY,
        EVENT_ATTACKERS,
        EVENT_FLANK,
        EVENT_SHOOT,
        EVENT_EXIT
    };

    enum DoonamiteActions
    {
        ACTION_THROW = 1,
        ACTION_BOMB_HIT,
        ACTION_SHOKIA_HIT,
        ACTION_STEAL_KILL,
        ACTION_OVERRUN
    };

    Player* Gunner(Creature* unit)
    {
        if (TempSummon* summon = unit->ToTempSummon())
            if (Player* player = ObjectAccessor::GetPlayer(*unit, summon->GetSummonerGUID()))
                if (player->GetVehicleBase() && player->GetVehicleBase()->GetEntry() == NPC_VEHICLE &&
                    player->HasAura(SPELL_STATION) && Needs(player, QUEST_DOONAMITE))
                    return player;

        return nullptr;
    }

    void Dismount(Player* player)
    {
        if (Unit* station = player->GetVehicleBase())
            if (station->GetEntry() == NPC_VEHICLE)
                player->ExitVehicle();

        player->RemoveAurasDueToSpell(SPELL_READY);
        player->RemoveAurasDueToSpell(SPELL_STATION);
        PhasingHandler::OnConditionChange(player);
    }
}

class quest_jade_doonamite : public QuestScript
{
public:
    quest_jade_doonamite() : QuestScript("quest_jade_doonamite") { }

    void OnQuestStatusChange(Player* player, Quest const*, QuestStatus oldStatus, QuestStatus status) override
    {
        if (oldStatus == QUEST_STATUS_NONE && status == QUEST_STATUS_INCOMPLETE)
            Line(player, player->FindNearestCreature(NPC_GROOKIN_RIVETT, 30.0f), 55204, 400);
        else if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_REWARDED)
            Dismount(player);
    }
};

class player_jade_doonamite : public PlayerScript
{
public:
    player_jade_doonamite() : PlayerScript("player_jade_doonamite") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        // A restored station phase would hide Rivett after the vehicle is gone.
        if (!player->GetVehicle() && (player->HasAura(SPELL_STATION) || player->HasAura(SPELL_READY)))
            Dismount(player);
    }
};

class npc_jade_rivett_defense : public CreatureScript
{
public:
    npc_jade_rivett_defense() : CreatureScript("npc_jade_rivett_defense") { }

    bool OnGossipHello(Player* player, Creature* rivett) override
    {
        if (!Needs(player, QUEST_DOONAMITE))
            return false;

        AddGossipItemFor(player, 53028, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, 870069, rivett);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature*, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && Needs(player, QUEST_DOONAMITE) && !player->HasAura(SPELL_STATION) &&
            !player->GetVehicle() && player->IsAlive() && !player->IsInCombat())
        {
            player->RemoveAurasByType(SPELL_AURA_MOUNTED);
            player->CastSpell(player, SPELL_STATION, true);
        }
        return true;
    }
};

class spell_jade_skat_shooting : public AuraScript
{
    PrepareAuraScript(spell_jade_skat_shooting);

    void Begin(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            After(player, 2500, [](Player* gunner)
            {
                if (gunner->HasAura(SPELL_STATION) && (!gunner->GetVehicleBase() || gunner->GetVehicleBase()->GetEntry() != NPC_VEHICLE))
                    Dismount(gunner);
            });
        }
    }

    void End(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
            if (Vehicle* vehicle = player->GetVehicle())
                if (vehicle->GetBase()->GetEntry() == NPC_VEHICLE && vehicle->GetPassenger(0) == player)
                    player->ExitVehicle();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_jade_skat_shooting::Begin, EFFECT_1, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_skat_shooting::End, EFFECT_1, SPELL_AURA_PHASE, AURA_EFFECT_HANDLE_REAL);
    }
};

// The queue belongs to the player at the throwing station. The outhouse
// has a single non-controlling seat. One hozen leaves with each delivery.
struct npc_jade_outhouse : public PassiveAI
{
    explicit npc_jade_outhouse(Creature* creature) : PassiveAI(creature), _dookers(me) { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || !me->GetVehicleKit())
            return;

        for (uint32 i = 0; i < std::size(LinePositions); ++i)
            Enqueue(player, i);
        Board();
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = Gunner(me);
        if (!player)
        {
            _dookers.DespawnAll();
            me->DespawnOrUnsummon();
            return;
        }

        if (_next > diff)
        {
            _next -= diff;
            return;
        }

        if (_boarding)
        {
            Board();
            _next = 2800;
        }
        else
        {
            if (Creature* dooker = ObjectAccessor::GetCreature(*me, _line[0]))
            {
                dooker->ExitVehicle();
                dooker->GetMotionMaster()->MoveJump(1370.75f, -570.15f, 339.07f, 6.0f, 5.0f);
                Perform(player, dooker, 750, [](Player*, Creature* worker)
                {
                    worker->SetFacingTo(4.57f);
                    worker->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_THROWN);
                    worker->CastSpell(worker, SPELL_THROW, true);
                });
                Perform(player, dooker, 1600, [](Player*, Creature* worker)
                {
                    worker->GetMotionMaster()->MovePoint(1, 1357.0f, -567.0f, 339.51f);
                    worker->DespawnOrUnsummon(2200);
                });
            }

            for (uint32 i = 1; i < std::size(LinePositions); ++i)
            {
                _line[i - 1] = _line[i];
                if (Creature* next = ObjectAccessor::GetCreature(*me, _line[i]))
                    next->GetMotionMaster()->MovePoint(1, LinePositions[i - 1]);
            }
            _dookers.RemoveNotExisting();
            Enqueue(player, std::size(LinePositions) - 1);
            _next = 1300;
        }
        _boarding = !_boarding;
    }

private:
    void Enqueue(Player* player, uint32 slot)
    {
        if (Creature* hozen = Actor(player, NPC_DOOKER, LinePositions[slot], 40000))
        {
            _line[slot] = hozen->GetGUID();
            _dookers.Summon(hozen);
        }
    }

    void Board()
    {
        if (Creature* hozen = ObjectAccessor::GetCreature(*me, _line[0]))
            hozen->EnterVehicle(me, 0);
    }

    ObjectGuid _line[std::size(LinePositions)];
    SummonList _dookers;
    uint32 _next = 1700;
    bool _boarding = false;
};

struct npc_jade_skat_shooting : public PassiveAI
{
    explicit npc_jade_skat_shooting(Creature* creature) : PassiveAI(creature), _targets(me) { }

    void OnCharmed(bool /*apply*/) override { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* owner = summoner->ToPlayer();
        if (!owner || !me->GetVehicleKit())
        {
            me->DespawnOrUnsummon(100);
            return;
        }

        _owner = owner->GetGUID();
        me->ToTempSummon()->SetVisibleBySummonerOnly(true);
        Perform(owner, me, 300, [](Player* gunner, Creature* station)
        {
            if (gunner->HasAura(SPELL_STATION) && Needs(gunner, QUEST_DOONAMITE) && !gunner->GetVehicle())
            {
                // 106321 summons the station before moving the player to phase 555.
                PhasingHandler::InheritPhaseShift(station, gunner);
                station->UpdateObjectVisibility();
                gunner->EnterVehicle(station, 0);
            }
        });
        me->SetControlled(true, UNIT_STATE_ROOT);
        me->SetFacingTo(4.54f);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage) override { damage = 0; }

    void PassengerBoarded(Unit* who, int8 /*seat*/, bool apply) override
    {
        Player* player = who->ToPlayer();
        if (!player || who->GetGUID() != _owner)
            return;

        if (!apply)
        {
            _targets.DespawnAll();
            for (uint32 entry : { NPC_LOADER, NPC_DOONAMITE_SHOKIA })
                if (TempSummon* helper = FindCompanion(player, entry))
                    helper->UnSummon();
            player->RemoveAurasDueToSpell(SPELL_READY);
            player->RemoveAurasDueToSpell(SPELL_STATION);
            PhasingHandler::OnConditionChange(player);
            me->DespawnOrUnsummon(100);
            return;
        }

        PhasingHandler::OnConditionChange(player);
        Actor(player, NPC_OUTHOUSE, { 1371.48f, -567.52f, 339.04f, 3.77f }, 900000);
        player->CastSpell(player, SPELL_LOADER, true);
        player->CastSpell(player, SPELL_SHOKIA, true);
        Line(player, FindCompanion(player, NPC_LOADER), 55364, 900);
        if (Creature* shokia = FindCompanion(player, NPC_DOONAMITE_SHOKIA))
        {
            // From the station the rock on the right blocks her line of fire.
            Position const flank[] =
            {
                shokia->GetPosition(),
                { 1366.0f, -562.0f, 341.61f },
                { 1365.0f, -568.0f, 340.2f },
                { 1359.0f, -578.0f, 339.68f }
            };
            shokia->GetMotionMaster()->MoveSmoothPath(1, flank, std::size(flank));
            Line(player, shokia, 55519, 4100);
        }

        _events.ScheduleEvent(EVENT_LOAD, 2700);
        _events.ScheduleEvent(EVENT_ATTACKERS, 4200);
        _events.ScheduleEvent(EVENT_SHOOT, 7900);
    }

    void JustSummoned(Creature* attacker) override
    {
        _targets.RemoveNotExisting();
        _targets.Summon(attacker);
    }

    void DoAction(int32 action) override
    {
        if (_finished)
            return;

        if (Player* player = ObjectAccessor::GetPlayer(*me, _owner))
        {
            switch (action)
            {
                case ACTION_THROW:
                    me->RemoveAurasDueToSpell(SPELL_READY);
                    player->RemoveAurasDueToSpell(SPELL_READY);
                    _events.ScheduleEvent(EVENT_LOAD, 3600);
                    break;
                case ACTION_STEAL_KILL:
                    Line(player, FindCompanion(player, NPC_DOONAMITE_SHOKIA), RAND(55524, 55525, 55526, 55527), 400);
                    break;
                case ACTION_OVERRUN:
                    if (Needs(player, QUEST_DOONAMITE))
                    {
                        _finished = true;
                        me->CastSpell(me, SPELL_KNOCKOUT, true);
                        _targets.DespawnAll();
                        _events.Reset();
                        _events.ScheduleEvent(EVENT_EXIT, 900);
                    }
                    break;
            }
        }
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, _owner);
        if (!player || player->GetVehicleBase() != me)
        {
            if ((_wait += diff) >= 4000)
            {
                _targets.DespawnAll();
                me->DespawnOrUnsummon();
            }
            return;
        }

        if (!_finished && !Needs(player, QUEST_DOONAMITE))
        {
            _finished = true;
            _events.Reset();
            if (player->GetQuestStatus(QUEST_DOONAMITE) == QUEST_STATUS_COMPLETE)
            {
                Line(player, FindCompanion(player, NPC_DOONAMITE_SHOKIA), 55540);
                Line(player, FindCompanion(player, NPC_LOADER), 55539, 1600);
            }
            _events.ScheduleEvent(EVENT_EXIT, 3800);
        }

        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case EVENT_LOAD:
                if (Creature* loader = FindCompanion(player, NPC_LOADER))
                {
                    loader->SetFacingToObject(me);
                    loader->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_THROWN);
                    loader->CastSpell(loader, SPELL_PASS_BOMB, true);
                    if (roll_chance_i(50))
                        Line(player, loader, RAND(55417, 55418, 55419, 55420, 55421, 55451));
                }
                _events.ScheduleEvent(EVENT_READY, 500);
                break;
            case EVENT_READY:
                player->CastSpell(player, SPELL_READY, true);
                break;
            case EVENT_ATTACKERS:
                if (!_started)
                {
                    _started = true;
                    player->CastSpell(player, SPELL_LEFT, true);
                    player->CastSpell(player, SPELL_MIDDLE, true);
                    player->CastSpell(player, SPELL_RIGHT, true);
                    _events.ScheduleEvent(EVENT_FLANK, 8400);
                }
                else
                    player->CastSpell(player, SPELL_ATTACKER, true);
                _events.ScheduleEvent(EVENT_ATTACKERS, 4000);
                break;
            case EVENT_FLANK:
                player->CastSpell(player, SPELL_EXTRA_TARGET, true);
                _events.ScheduleEvent(EVENT_FLANK, 6000);
                break;
            case EVENT_SHOOT:
                Cover(player);
                _events.ScheduleEvent(EVENT_SHOOT, 3700);
                break;
            case EVENT_EXIT:
                Dismount(player);
                break;
        }
    }

private:
    void Cover(Player* player)
    {
        Creature* shokia = FindCompanion(player, NPC_DOONAMITE_SHOKIA);
        if (!shokia)
            return;

        for (ObjectGuid guid : _targets)
            if (guid.GetEntry() != NPC_TACTICIAN)
                if (Creature* target = ObjectAccessor::GetCreature(*me, guid))
                    if (target->IsAlive() && target->IsStandState() && shokia->IsWithinLOSInMap(target))
                    {
                        shokia->SetFacingToObject(target);
                        shokia->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_RIFLE);
                        target->AI()->DoAction(ACTION_SHOKIA_HIT);
                        return;
                    }
    }

    SummonList _targets;
    ObjectGuid _owner;
    EventMap _events;
    uint32 _wait = 0;
    bool _started = false;
    bool _finished = false;
};

struct npc_jade_jinyu_tactician : public PassiveAI
{
    explicit npc_jade_jinyu_tactician(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* owner) override
    {
        Player* gunner = owner->ToPlayer();
        if (!gunner || !gunner->GetVehicleBase() || gunner->GetVehicleBase()->GetEntry() != NPC_VEHICLE)
        {
            me->DespawnOrUnsummon(100);
            return;
        }

        Creature* station = gunner->GetVehicleBase()->ToCreature();
        station->AI()->JustSummoned(me);
        float x = me->GetPositionX();
        bool left = x < 1365.0f;
        bool right = x > 1380.0f;
        // Climb the bank, then keep the three lanes on either side of the
        // obstacle in front of the station until they reach the ammunition.
        Position const path[] =
        {
            me->GetPosition(),
            { x, -629.0f, left ? 337.6f : right ? 336.7f : 338.4f },
            { x, -623.0f, right ? 337.55f : 338.55f },
            { x, -612.0f, right ? 337.6f : 338.7f },
            { 1370.0f + (x - 1370.0f) * 0.6f, -599.0f, 339.1f },
            { left ? 1366.0f : right ? 1376.0f : 1369.0f, -590.0f, right ? 339.3f : 339.05f },
            { 1370.0f, -577.0f, 339.05f }
        };
        me->SetSpeed(MOVE_RUN, 3.7f);
        me->GetMotionMaster()->MoveSmoothPath(1, path, std::size(path));
        me->DespawnOrUnsummon(34000);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage) override { damage = 0; }

    void DoAction(int32 action) override
    {
        if (_hit)
            return;

        if (Player* gunner = Gunner(me))
        {
            _hit = true;
            me->StopMoving();
            me->SetStandState(UNIT_STAND_STATE_DEAD);
            if (action == ACTION_BOMB_HIT)
            {
                if (me->GetEntry() != NPC_TACTICIAN)
                    gunner->GetVehicleBase()->GetAI()->DoAction(ACTION_STEAL_KILL);
                me->CastSpell(me, SPELL_DOONAMITE_CREDIT, true);
            }
            else
                me->CastSpell(me, SPELL_SHOT, true);
            me->DespawnOrUnsummon(900);
        }
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (_hit)
            return;
        Player* gunner = Gunner(me);
        if (!gunner)
            me->DespawnOrUnsummon();
        else if (me->IsWithinDistInMap(gunner->GetVehicleBase(), 6.0f))
        {
            _hit = true;
            me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_THROWN);
            gunner->GetVehicleBase()->GetAI()->DoAction(ACTION_OVERRUN);
        }
    }

private:
    bool _hit = false;
};

class spell_jade_throw_methane : public SpellScript
{
    PrepareSpellScript(spell_jade_throw_methane);

    SpellCastResult Check()
    {
        // Throw Methane Bomb is cast by the player controlling the station.
        Player* player = GetCaster()->ToPlayer();
        if (player && player->GetVehicleBase() && player->GetVehicleBase()->GetEntry() == NPC_VEHICLE)
            if (Creature* station = player->GetVehicleBase()->ToCreature())
                if (Gunner(station) == player && station->HasAura(SPELL_READY))
                    return SPELL_CAST_OK;
        return SPELL_FAILED_NOT_READY;
    }

    void Reload()
    {
        if (Unit* station = GetCaster()->GetVehicleBase())
            station->GetAI()->DoAction(ACTION_THROW);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_throw_methane::Check);
        AfterCast += SpellCastFn(spell_jade_throw_methane::Reload);
    }
};

// The missile creates a persistent area aura. Use its real radius and
// lifetime, including enemies that enter the cloud after the explosion.
class spell_jade_methane_cloud : public AuraScript
{
    PrepareAuraScript(spell_jade_methane_cloud);

    bool IsAttacker(Unit* target)
    {
        if (Creature* attacker = target->ToCreature())
            if (Player* player = Gunner(attacker))
                if (player == GetCaster())
                    return attacker->GetAI() && CAST_AI(npc_jade_jinyu_tactician, attacker->AI());
        return false;
    }

    void Hit(AuraEffect const*)
    {
        if (IsAttacker(GetTarget()))
            GetTarget()->GetAI()->DoAction(ACTION_BOMB_HIT);
    }

    void Register() override
    {
        DoCheckAreaTarget += AuraCheckAreaTargetFn(spell_jade_methane_cloud::IsAttacker);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_jade_methane_cloud::Hit, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// Dawn's Blossom

namespace
{
    enum Dawn
    {
        QUEST_WISDOM          = 29922,
        QUEST_DAWNS_BLOSSOM   = 30015,
        NPC_UT_NAM            = 56737,
        NPC_FLAPMASTER        = 60952,
        NPC_TOYA              = 63719,
        SPELL_PEARLFIN_FLIGHT = 113893,
        SPELL_DEPARTURE       = 124222,
        SPELL_TOYA            = 124276,
        PATH_GROOKIN_DAWN     = 2848,
        DISPLAY_KITE          = 41903
    };

    uint32 const CuriousCubs[] = { 124088, 124130, 124131, 124132, 124133 };

    bool Visiting(Player const* player, uint32 quest)
    {
        QuestStatus status = player->GetQuestStatus(quest);
        return status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE;
    }

    bool OffersJourney(Player const* player, Creature const* master)
    {
        if (master->GetEntry() == NPC_UT_NAM)
            return Visiting(player, QUEST_WISDOM);
        if (master->GetEntry() == NPC_FLAPMASTER)
            return Visiting(player, QUEST_DAWNS_BLOSSOM);
        return false;
    }

    uint32 Question(Player const* player)
    {
        switch (player->getRace())
        {
            case RACE_PANDAREN_ALLIANCE:
            case RACE_PANDAREN_HORDE:
            case RACE_PANDAREN_NEUTRAL:
                return 63501;
            case RACE_GNOME:     return RAND(63508, 63533, 63534);
            case RACE_GOBLIN:    return 63514;
            case RACE_TAUREN:    return 63509;
            case RACE_HUMAN:     return RAND(63510, 63535);
            case RACE_NIGHTELF:  return 63511;
            case RACE_BLOODELF:  return 63512;
            case RACE_ORC:       return RAND(63513, 63537, 63538);
            case RACE_DRAENEI:   return 63515;
            case RACE_TROLL:     return 63516;
            case RACE_DWARF:     return RAND(63530, 63531);
            default:             return 63505;
        }
    }

    void JoinVisitor(Player* visitor, Creature* cub)
    {
        uint32 spell = cub->GetUInt32Value(UNIT_CREATED_BY_SPELL);
        auto slot = std::find(std::begin(CuriousCubs), std::end(CuriousCubs), spell);
        if (slot == std::end(CuriousCubs))
            return;

        uint32 index = uint32(slot - std::begin(CuriousCubs));
        cub->GetMotionMaster()->MoveFollow(visitor, 2.0f, 1.25f + index * 0.93f);
        uint32 const greetings[] = { 63527, 63529, 63528, 63506, 63502 };
        Line(visitor, cub, greetings[index], 500 + 1300 * index);
        if (index == 1)
            Line(visitor, cub, Question(visitor), 8000);
        if (index == 2)
            Line(visitor, cub, RAND(63503, 63504), 12500);
    }

    // Initial climb of the kite route from Dawn's Blossom to the Emperor's Omen.
    Position const Farewell[] =
    {
        { 1502.5f, -1831.9f, 246.25f },
        { 1508.4f, -1820.4f, 255.2f },
        { 1528.9f, -1803.7f, 264.1f },
        { 1575.7f, -1797.6f, 272.4f },
        { 1596.6f, -1793.3f, 282.2f },
        { 1620.7f, -1804.4f, 300.9f },
        { 1647.3f, -1853.2f, 300.9f }
    };
}

class npc_jade_kitemaster : public CreatureScript
{
public:
    npc_jade_kitemaster() : CreatureScript("npc_jade_kitemaster") { }

    bool OnGossipHello(Player* player, Creature* master) override
    {
        bool learned = player->GetSession()->SendLearnNewTaxiNode(master);
        if (!OffersJourney(player, master))
        {
            if (!learned)
                player->GetSession()->SendTaxiMenu(master);
            return true;
        }

        bool pearlfin = master->GetEntry() == NPC_UT_NAM;
        uint32 menu = pearlfin ? 13538 : 53025;
        AddGossipItemFor(player, menu, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_TAXI);
        AddGossipItemFor(player, menu, 1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, pearlfin ? 19293 : 870066, master);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* master, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_TAXI)
            player->GetSession()->SendTaxiMenu(master);
        else if (action == GOSSIP_ACTION_INFO_DEF && OffersJourney(player, master) && player->IsAlive() &&
            !player->IsInCombat() && !player->IsInFlight() && !player->GetVehicle())
        {
            if (master->GetEntry() == NPC_UT_NAM)
                player->CastSpell(player, SPELL_PEARLFIN_FLIGHT, true);
            else
                player->ActivateTaxiPathTo(PATH_GROOKIN_DAWN, 0, TaxiFare::Free);
        }
        return true;
    }
};

struct npc_jade_cho_welcome : public ScriptedAI
{
    npc_jade_cho_welcome(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!player || !player->IsAlive() || player->IsInFlight() || !me->IsWithinDistInMap(player, 22.0f) ||
            player->HasAura(CuriousCubs[0]) || (!Visiting(player, QUEST_WISDOM) && !Visiting(player, QUEST_DAWNS_BLOSSOM)))
            return;

        for (uint32 spell : CuriousCubs)
            player->CastSpell(player, spell, true);
    }
};

struct npc_jade_curious_cub : public PassiveAI
{
    npc_jade_curious_cub(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* who) override
    {
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        if (Player* visitor = who->ToPlayer())
            Perform(visitor, me, 300, JoinVisitor);
    }

    void UpdateAI(uint32 diff) override
    {
        if (diff < _check)
        {
            _check -= diff;
            return;
        }

        _check = 1000;
        if (TempSummon* cub = me->ToTempSummon())
        {
            Unit* owner = cub->GetSummoner();
            if (owner && owner->HasAura(CuriousCubs[0]) && me->IsWithinDistInMap(owner, 70.0f))
                return;
            if (owner && owner->IsPlayer() && me->IsWithinDistInMap(owner, 20.0f))
                JadeForest::Talk(owner->ToPlayer(), me, urand(63543, 63545));
            cub->DespawnOrUnsummon(900);
        }
    }

private:
    uint32 _check = 1500;
};

struct npc_jade_cho_departure : public PassiveAI
{
    npc_jade_cho_departure(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* who) override
    {
        Player* visitor = who->ToPlayer();
        if (!visitor)
            return;

        me->SetFacingToObject(visitor);
        Line(visitor, me, 63540, 400);
        Perform(visitor, me, 12200, [](Player*, Creature* cho)
        {
            cho->SetWalk(true);
            cho->GetMotionMaster()->MovePoint(1, 1502.5f, -1831.9f, 246.25f);
        });
        Perform(visitor, me, 20100, [](Player*, Creature* cho)
        {
            // Keep the timed departure running beyond the village's active grids.
            cho->setActive(true);
            cho->Mount(DISPLAY_KITE);
            cho->SetCanFly(true);
            cho->SetDisableGravity(true);
            cho->SetSpeedRate(MOVE_FLIGHT, 3.0f);
            cho->SetSpeedRate(MOVE_RUN, 3.0f);
            cho->GetMotionMaster()->MoveSmoothPath(2, Farewell, std::size(Farewell), false, true);
        });
        me->DespawnOrUnsummon(33000);
    }
};

class quest_jade_dawns_blossom : public QuestScript
{
public:
    quest_jade_dawns_blossom() : QuestScript("quest_jade_dawns_blossom") { }

    void OnQuestStatusChange(Player* player, Quest const*, QuestStatus, QuestStatus status) override
    {
        if (status != QUEST_STATUS_NONE && status != QUEST_STATUS_REWARDED)
            return;

        for (uint32 spell : CuriousCubs)
            player->RemoveAurasDueToSpell(spell);

        if (status == QUEST_STATUS_REWARDED)
            After(player, 300, [](Player* visitor)
            {
                if (TempSummon* toya = FindCompanion(visitor, NPC_TOYA))
                {
                    toya->SetFacingToObject(visitor);
                    toya->DespawnOrUnsummon(33000);
                }
                visitor->RemoveAurasDueToSpell(SPELL_DEPARTURE);
                visitor->RemoveAurasDueToSpell(SPELL_TOYA);
            });
    }
};

void AddSC_zone_jade_forest()
{
    new player_pandaria_intro();
    RegisterSpellScript(spell_pandaria_assignment);
    new at_pandaria_war_council();
    RegisterCreatureAI(npc_pandaria_war_council);
    new npc_pandaria_departure();
    new scene_pandaria_arrival();

    new quest_jade_doonamite();
    new player_jade_doonamite();
    new npc_jade_rivett_defense();
    RegisterAuraScript(spell_jade_skat_shooting);
    RegisterCreatureAI(npc_jade_outhouse);
    RegisterCreatureAI(npc_jade_skat_shooting);
    RegisterCreatureAI(npc_jade_jinyu_tactician);
    RegisterSpellScript(spell_jade_throw_methane);
    RegisterAuraScript(spell_jade_methane_cloud);

    new quest_jade_green_energy();
    RegisterCreatureAI(npc_jade_rivett_collect);

    RegisterAuraScript(spell_jade_near_nazgrim);
    new npc_jade_nazgrim();
    RegisterSpellScript(spell_jade_nazgrim_grog);

    RegisterCreatureAI(npc_jade_riko_rescue);
    RegisterCreatureAI(npc_jade_riko_ambusher);
    new npc_jade_trapped_kiryn();
    RegisterSpellScript(spell_jade_riko_attack);

    RegisterCreatureAI(npc_jade_kiryn_report);
    RegisterSpellScript(spell_jade_kiryn_smoke_bomb);

    RegisterSpellScript(spell_jade_boom_bait);
    RegisterSpellScript(spell_jade_summon_slicky);
    RegisterSpellScript(spell_jade_fish_event);

    RegisterAuraScript(spell_jade_instant_messaging);
    RegisterAuraScript(spell_jade_signal_camera);
    RegisterCreatureAI(npc_jade_signal_camera);
    new quest_jade_instant_messaging();
    new npc_jade_away_team();

    RegisterCreatureAI(npc_jade_battleworn_paratrooper);

    RegisterSpellScript(spell_jade_collect_trout);
    RegisterCreatureAI(npc_jade_engorged_crocolisk);

    new quest_jade_family();
    new player_jade_cho_escort();
    RegisterCreatureAI(npc_jade_peering_into_the_past);
    RegisterSpellScript(spell_jade_incense_bundle);
    RegisterAuraScript(spell_jade_family_tree);

    RegisterSpellScript(spell_jade_monolith);
    RegisterCreatureAI(npc_jade_bloodthirsty_saurok);
    RegisterSpellScript(spell_jade_scent_of_blood);
    RegisterSpellScript(spell_jade_stones_read);

    new go_jade_chos_teapot();
    new scene_jade_stay_a_while();
    new quest_jade_lesson();
    RegisterCreatureAI(npc_jade_mile_in_my_shoes);

    RegisterCreatureAI(npc_jade_lay_of_the_land);
    RegisterCreatureAI(npc_jade_dook_ookem);
    RegisterCreatureAI(npc_jade_cho_dook);
    RegisterCreatureAI(npc_jade_cave_of_words);
    RegisterSpellScript(spell_jade_forest_hozen);
    RegisterSpellScript(spell_jade_hozen_slayer);
    new quest_jade_lay_of_the_land();

    RegisterCreatureAI(npc_jade_recovered_gyrocopter);
    RegisterCreatureAI(npc_jade_acid_rain);
    RegisterSpellScript(spell_jade_poison_blossom);
    RegisterSpellScript(spell_jade_blossom_destination);
    RegisterSpellScript(spell_jade_poisoned_star);
    new player_jade_acid_rain();

    RegisterSpellScript(spell_jade_rocket_jumpers);

    new npc_jade_kitemaster();
    RegisterCreatureAI(npc_jade_cho_welcome);
    RegisterCreatureAI(npc_jade_curious_cub);
    RegisterCreatureAI(npc_jade_cho_departure);
    new quest_jade_dawns_blossom();

    new npc_jade_anduins_decision();
    new quest_jade_anduins_decision();

    RegisterSpellScript(spell_jade_summon_anduin);
    RegisterCreatureAI(npc_jade_anduin_follower);
    RegisterCreatureAI(npc_jade_deep_corruption);
    RegisterCreatureAI(npc_jade_spirit_guardian);
    new go_jade_sacred_waters();

    new quest_jade_finding_center();
    new go_jade_potent_dream_brew();
    RegisterCreatureAI(npc_jade_meditation);
    new player_jade_meditation();
    new scene_jade_anduin_vision();

    new quest_jade_potency();
    RegisterAuraScript(spell_jade_gathering_mist);
    RegisterCreatureAI(npc_jade_inconspicuous_mist);
    RegisterCreatureAI(npc_jade_mist_horror);
    RegisterCreatureAI(npc_jade_amberfly);
    RegisterSpellScript(spell_jade_shear_wings);

    new go_jade_dream_brew();
    new scene_jade_dream_brew();
    new go_jade_cho_garden();
    new quest_jade_visit();
    RegisterSpellAndAuraScriptPair(spell_jade_summon_cho, spell_jade_cho_visit);
    RegisterSpellScript(spell_jade_cho_activity);
    RegisterAuraScript(spell_jade_cho_errand);
    RegisterCreatureAI(npc_jade_personal_cho);
    RegisterCreatureAI(npc_jade_exotic_crane);

    RegisterCreatureAI(npc_jade_chief_gukgut);
    RegisterAuraScript(spell_jade_banana_barrage);
    new quest_jade_slingtail_assault();

    new npc_jade_aqualyte();
    new quest_jade_training();
    RegisterAuraScript(spell_jade_training);
    RegisterCreatureAI(npc_jade_adept);

    RegisterCreatureAI(npc_jade_nazgrim_anduin);
    RegisterCreatureAI(npc_jade_sniper_report);
    RegisterCreatureAI(npc_jade_sniper_target);
    new go_jade_sniper_rifle();

    RegisterCreatureAI(npc_jade_hut_report);
    new go_jade_witch_sign();
    new npc_jade_witch_hut();

    RegisterCreatureAI(npc_jade_sully_report);
    RegisterCreatureAI(npc_jade_scope_target);

    RegisterCreatureAI(npc_jade_rell_report);
    RegisterCreatureAI(npc_jade_report_ambusher);
    new npc_jade_wounded_amber();

    new npc_jade_report_teller();
    new quest_jade_report();

    RegisterCreatureAI(npc_jade_rell_pearlfin);
    RegisterCreatureAI(npc_jade_waterspeaker);
    RegisterCreatureAI(npc_jade_fallen_villager);
    new npc_jade_pearlfin_village();
    new quest_jade_pearlfin();

    RegisterCreatureAI(npc_jade_escapee);
    new quest_jade_jailbreak();

    RegisterSpellScript(spell_jade_bamboo_key);
    RegisterCreatureAI(npc_jade_kung_din);
    RegisterSpellScript(spell_jade_fight_for_your_life);

    new npc_jade_vanguard_clue();
    new quest_jade_vanguard();

    RegisterCreatureAI(npc_jade_captain_doren);
    new quest_jade_darkness_within();

    RegisterCreatureAI(npc_jade_strongarm_mechanic);
    new npc_jade_volunteer();
    RegisterCreatureAI(npc_jade_strongarm_gyrocopter);
    RegisterSpellScript(spell_jade_fireworks_launcher);

    new npc_jade_zinjun();
    RegisterCreatureAI(npc_jade_zinjun_follower);
    new quest_jade_zinjun();
    new go_jade_statue();

    new npc_jade_regroup();
    RegisterCreatureAI(npc_jade_ellie);
    new player_jade_honeydew();

    new GenericCreatureScript<npc_jade_keg_carrier>("npc_jade_teng");
    new GenericCreatureScript<npc_jade_keg_carrier>("npc_jade_gi_oh");
    new go_jade_keg("go_jade_applebloom_cider");
    new go_jade_keg("go_jade_honeybrew");
    new player_jade_priorities();

    RegisterSpellScript(spell_jade_call_airstrike);
    RegisterCreatureAI(npc_jade_eye_of_gatrul);
    RegisterCreatureAI(npc_jade_gatrul);
    RegisterCreatureAI(npc_jade_rell_gyrocopter);
    RegisterCreatureAI(npc_jade_return_flight);
    RegisterCreatureAI(npc_jade_rogers_village);
    new player_jade_twinspire();

    RegisterCreatureAI(npc_jade_village_greeting);
    RegisterCreatureAI(npc_jade_wounded_pilot);
    new player_jade_pawdon();

    RegisterSpellScript(spell_jade_signal_flare);
    RegisterCreatureAI(npc_jade_beachhead);
    RegisterCreatureAI(npc_jade_dubs);
    new condition_jade_beachhead();
    new scene_jade_beachhead();
    new player_jade_beachhead();

    // The 7.3.5 extractor can omit the Stygian Scar from the gameobject
    // index even though the same WMO is present in the terrain vmaps.
    if (GameObjectDisplayInfoEntry const* display = sGameObjectDisplayInfoStore.LookupEntry(9563))
        if (display->FileDataID == 314827)
            RegisterGameObjectWmoFallback(sWorld->GetDataPath(), display->ID, "Orc_Ship_01.wmo",
                { display->GeoBoxMin.X, display->GeoBoxMin.Y, display->GeoBoxMin.Z },
                { display->GeoBoxMax.X, display->GeoBoxMax.Y, display->GeoBoxMax.Z });

    new player_jade_air_battle();
    RegisterCreatureAI(npc_jade_board_gun);
    RegisterCreatureAI(npc_jade_gunner);
    RegisterSpellScript(spell_jade_bombardment);
    new go_jade_disembark();
    RegisterCreatureAI(npc_jade_descent);
}
