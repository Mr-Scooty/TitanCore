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

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "ChatTextBuilder.h"
#include "Conversation.h"
#include "ConversationDataStore.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "DB2Stores.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "EventMap.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GossipDef.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "InstanceScenario.h"
#include "InstanceScript.h"
#include "Item.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "Position.h"
#include "QueryCallback.h"
#include "QueryCallbackProcessor.h"
#include "QuestDef.h"
#include "SceneMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedFollowerAI.h"
#include "ScriptedGossip.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "Transport.h"
#include "TransportMgr.h"
#include "Vehicle.h"
#include "WorldSession.h"
#include <algorithm>
#include <optional>

// Legion introduction and shared scenario logic

namespace
{
    WorldLocation const UlduarPad(0, -11116.0f, -1867.0f, 760.947f, 1.57f);
    constexpr uint32 SPELL_TO_KARAZHAN = 226766;
    constexpr uint32 CREDIT_MAGNIS_MESSAGE = 109962;

    enum Factions : uint32
    {
        FACTION_LEGION_INVADERS = 2780,
        FACTION_ALLIED_FORCES   = 2879
    };

    enum Quests : uint32
    {
        QUEST_THE_LEGION_RETURNS          = 40519,
        QUEST_TO_BE_PREPARED              = 42782,
        QUEST_THE_BATTLE_FOR_BROKEN_SHORE = 42740,
        QUEST_BROKEN_SHORE_BOOST          = 43806,
        QUEST_SKIPPED_INTRODUCTION        = 44659,
        QUEST_THE_FALLEN_LION             = 40517,
        QUEST_DEMONS_AMONG_US             = 40593,
        QUEST_ILLIDARI_ALLIES             = 44120,
        QUEST_A_WEAPON_OF_THE_ALLIANCE    = 44473,
        QUEST_CALLING_OF_THE_COUNCIL      = 40717,
        QUEST_THE_DIAMOND_KING            = 42970,
        QUEST_HIDING_IN_THE_STACKS        = 40755,
        QUEST_CITY_UNDER_SIEGE            = 44182,
        QUEST_ANOMALOUS_ANOMALIES         = 44421,
        QUEST_AUTHOR_AUTHOR               = 44500,
        QUEST_BLINK_PRE_LAUNCH            = 44184,
        QUEST_IN_THE_BLINK_OF_AN_EYE      = 44663
    };

    enum Maps : uint32
    {
        MAP_BROKEN_SHORE = 1460,
        MAP_ULDUAR       = 1579,
        MAP_KARAZHAN     = 1529,
        MAP_BROKEN_ISLES = 1220
    };

    constexpr uint32 SPELL_FELFIRE_BOLT = 180327;
    constexpr uint32 SPELL_SHADOW_BOLT = 183345;
    constexpr uint32 SPELL_TELEPORT_VISUAL = 226678;
    constexpr uint32 SPELL_RETURN_TO_ARCHIVE = 215606;

    // Use the destination of the usual exit spell without casting it on a
    // player whose map and auras have not yet been loaded.
    bool ExitAtSpellTarget(WorldLocation& location, uint32 spellId, SpellEffIndex effect = EFFECT_0)
    {
        SpellTargetPosition const* target = sSpellMgr->GetSpellTargetPosition(spellId, effect);
        if (!target)
            return false;

        location.WorldRelocate(target->target_mapId, target->target_X, target->target_Y, target->target_Z, target->target_Orientation);
        return true;
    }

    enum StoryData : uint32
    {
        DATA_STORY_STEP = 1,
        DATA_STORY_DIALOGUE
    };

    // The scenario owns the criteria. A single kill or interaction must only
    // advance the shared tree once, irrespective of the number of witnesses.
    class StoryScenario : public InstanceScript
    {
    public:
        explicit StoryScenario(InstanceMap* map) : InstanceScript(map) { }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            // Both faction templates carry the PvP flag. Keep their faction
            // reactions, but allow unflagged players to fight and heal here.
            if ((creature->getFaction() == FACTION_LEGION_INVADERS || creature->getFaction() == FACTION_ALLIED_FORCES) &&
                !creature->IsControlledByPlayer())
                creature->SetPvP(false);
        }

        uint32 Step() const
        {
            InstanceScenario const* scenario = instance->GetInstanceScenario();
            return scenario && scenario->GetStep() ? scenario->GetStep()->ID : 0;
        }

        uint32 GetData(uint32 type) const override
        {
            return type == DATA_STORY_STEP ? Step() : 0;
        }

        void SetData(uint32 type, uint32 value) override
        {
            if (type == DATA_STORY_DIALOGUE)
                Dialogue(value);
        }

        void Credit(uint32 eventId, Player* player = nullptr)
        {
            if (!player)
                player = Participant();

            if (player && player->GetMap() == instance)
                if (InstanceScenario* scenario = instance->GetInstanceScenario())
                    scenario->UpdateCriteria(CRITERIA_TYPE_SEND_EVENT_SCENARIO, eventId, 0, 0, nullptr, player);
        }

        Player* Participant() const
        {
            for (auto const& ref : instance->GetPlayers())
                if (Player* player = ref.GetSource())
                    if (player->IsInWorld() && !player->IsGameMaster())
                        return player;

            return nullptr;
        }

        template<class Action>
        void ForParticipants(Action action) const
        {
            for (auto const& ref : instance->GetPlayers())
                if (Player* player = ref.GetSource())
                    if (player->IsInWorld() && !player->IsGameMaster())
                        action(player);
        }

        void Dialogue(uint32 conversationId) const
        {
            ForParticipants([conversationId](Player* player)
            {
                Conversation::CreateConversation(conversationId, player, player->GetPosition(), { player->GetGUID() });
            });
        }
    };
}

// Stormwind Harbor - The Legion Returns and To Be Prepared

namespace
{
    enum HarborCreatures : uint32
    {
        NPC_GUSSOF_FORGEFIRE   = 108481,
        NPC_VORAATIOS          = 108583,
        NPC_LEN_SHU            = 108586,
        NPC_ALASDAIR_WHITEPEAK = 108051,
        NPC_RECRUITER_BURNS    = 36799,
        NPC_COMMANDER_SHARP    = 108896,
        NPC_KNIGHT_DAMERON     = 108916,
        NPC_KIRUUD             = 108767,
        NPC_SEONA              = 108765,
        CREDIT_WARMED_UP       = 108722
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

// Recruiter Lee and the introduction skip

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

// The Battle for Broken Shore - Embarkation

namespace
{
    float InvaderHealthScale(uint32 players)
    {
        return 0.20f + 0.04f * std::max(1u, std::min(players, 20u));
    }

    struct SoldierAI : public ScriptedAI
    {
        using ScriptedAI::ScriptedAI;

        static constexpr uint32 PointMarch = 1;

        static void ProtectMarch(Creature* actor, bool apply)
        {
            // Erupting Slam and Fel Stomp can replace a scripted spline
            // with a knockback. Keep the damage and protect only the march.
            actor->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, apply);
            actor->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK_DEST, apply);
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (type == EFFECT_MOTION_TYPE && id == PointMarch)
                ProtectMarch(me, false);
        }

        void EnterEvadeMode(EvadeReason why) override
        {
            // The march already takes us to the new home position. A
            // pathfinding request here would go under the summoned bridge.
            if (!me->HasReactState(REACT_PASSIVE))
                ScriptedAI::EnterEvadeMode(why);
            else if (_EnterEvadeMode(why))
                Reset();
        }
    };

    enum Steps : uint32
    {
        THE_BROKEN_SHORE    = 1504,
        STORM_THE_BEACH     = 1522,
        DEFEAT_COMMANDER    = 2685,
        FIND_VARIAN         = 1589,
        DESTROY_THE_PORTAL  = 1532,
        RAZE_THE_BLACK_CITY = 1505,
        THE_HIGHLORD        = 1506,
        KROSUS              = 1761,
        STOP_GULDAN         = 2084
    };

    enum Events : uint32
    {
        REACH_THE_SHORE = 44060,
        KILL_DEMON      = 44095,
        DESTROY_SPIRE   = 44077,
        KILL_FEL_LORD   = 52643,
        KILL_ARGANOTH   = 45131,
        LOCATE_VARIAN   = 45228,
        SHATTER_ANCHOR  = 45288,
        CITY_ONE        = 44384,
        CITY_TWO        = 53062,
        CITY_FIVE       = 53063,
        CITY_TEN        = 53064,
        LOCATE_TIRION   = 50027,
        KILL_KROSUS     = 44669,
        CONFRONT_GULDAN = 44826
    };

    enum Spells : uint32
    {
        SPELL_LEAVE_STORMWIND   = 216356,
        SPELL_INTRO_SKYBOX      = 217061,
        SPELL_ENTER_SCENARIO    = 217273,
        SPELL_SHIPWRECK         = 199357,
        SPELL_STAGE_ONE_PORT    = 199358,
        SPELL_STAGE_TWO_SCENE   = 218626,
        SPELL_STAGE_TWO_SIGHT   = 218636,
        SPELL_STAGE_TWO_PORT    = 227791,
        SPELL_FEL_ARTILLERY     = 188901,
        SPELL_STAGE_THREE_SCENE = 181926,
        SPELL_STAGE_THREE_PORT  = 181546,
        SPELL_STAGE_THREE_DONE  = 181678,
        SPELL_PORTAL_DESPAWN    = 183842,
        SPELL_SUMMON_ICE        = 220571,
        SPELL_FEL_CHAINS        = 186589,
        SPELL_GAZE_OF_SARGERAS  = 181559,
        SPELL_BROKEN_SHORE_END  = 208513,
        SPELL_RETURN_TO_SKYFIRE = 208514
    };

    enum Scenes : uint32
    {
        SCENE_TOMB_OF_SARGERAS   = 1340,
        SCENE_CANNONBALLS        = 1351,
        PACKAGE_TOMB_OF_SARGERAS = 1666,
        PACKAGE_CANNONBALLS      = 1677,
        PACKAGE_CLIFF            = 1678,
        PACKAGE_BLACK_CITY       = 1691
    };

    enum Creatures : uint32
    {
        NPC_ANGELICA               = 101084,
        NPC_TIDESONG               = 101086,
        NPC_GENN                   = 90717,
        NPC_JAINA                  = 90714,
        NPC_VARIAN                 = 90713,
        NPC_MEKKATORQUE            = 90716,
        NPC_KIRIN_TOR_MAGE         = 91353,
        NPC_KIRIN_TOR_MAGE_2       = 97496,
        NPC_IRONFORGE_CANNONEER    = 92586,
        NPC_GILNEAN_GUARD          = 93219,
        NPC_GILNEAN_GUARD_2        = 97486,
        NPC_GILNEAN_GUARD_3        = 101056,
        NPC_GILNEAN_GUARD_4        = 101057,
        NPC_GNOMEREGAN_TINKERER    = 91949,
        NPC_GNOMEREGAN_TINKERER_2  = 92122,
        NPC_STORMWIND_KNIGHT       = 94209,
        NPC_STORMWIND_KNIGHT_2     = 97503,
        NPC_DREADHOUND             = 90686,
        NPC_LEGIONNAIRE_KURDUZ     = 109591,
        NPC_LEGIONNAIRE_RAKKAN     = 109604,
        NPC_LEGIONNAIRE_ZARDAK     = 109592,
        NPC_FEL_LORD_KURDUZ        = 91588,
        NPC_FEL_LORD_RAKKAN        = 109586,
        NPC_FEL_LORD_ZARDAK        = 109587,
        NPC_ANCHOR_VEHICLE         = 109494,
        NPC_ANCHORING_CRYSTAL      = 91704,
        NPC_ARGANOTH               = 90705,
        NPC_FELBLAZE_INFERNAL      = 93060,
        NPC_EREDAR_CHAOS_GUARD     = 90525,
        NPC_MOARG_PAINBRINGER      = 92564,
        NPC_SHIELDED_ANCHOR        = 101667,
        NPC_PORTAL_FOCUS           = 55091,
        NPC_COMMAND_SHIP           = 101103,
        NPC_ARGENT_SCOUT           = 92121,
        NPC_ARGENT_CAPTIVE         = 105217,
        NPC_DAWNBRINGER            = 94223,
        NPC_DAWNBRINGER_FEMALE     = 97502,
        NPC_UNATTENDED_CANNON      = 100959,
        NPC_FELFIRE_IMP            = 90506,
        NPC_INFERNAL_SIEGEBREAKER  = 91967,
        NPC_FELGUARD_INVADER       = 91970,
        NPC_LIVING_FELBLAZE        = 94189,
        NPC_BURNING_SENTRY         = 94190,
        NPC_BURNING_TERRORHOUND    = 94191,
        NPC_SOULBOUND_DESTRUCTOR   = 97510,
        NPC_MOTHER_VIRILA          = 100621,
        NPC_FELSLAG_IMP            = 102696,
        NPC_BAELINAR               = 102697,
        NPC_ANOSTRONOTH            = 102698,
        NPC_VARUDIS                = 102699,
        NPC_CITY_PAINBRINGER       = 102701,
        NPC_WRATHGUARD_DREADBLADE  = 102702,
        NPC_FEL_LORD_DUKAZ         = 102703,
        NPC_FEL_LORD_ZARNOZ        = 102704,
        NPC_FEL_LORD_RAKAZ         = 102705,
        NPC_GRINNING_SHADOWSTALKER = 102706,
        NPC_MALIFICUS              = 110614,
        NPC_ENSLAVED_DAWNBRINGER   = 110615,
        NPC_DARK_WORSHIPPER        = 110616,
        NPC_SHADOWSWORN_HARBINGER  = 110617,
        NPC_TIRION                 = 91951,
        NPC_VOLJIN                 = 90708,
        NPC_SYLVANAS               = 90709,
        NPC_BAINE                  = 90710,
        NPC_THRALL                 = 90711,
        NPC_EARTHEN_RING_SHAMAN    = 90712,
        NPC_DARK_RANGER            = 112920,
        NPC_DARKSPEAR_HEADHUNTER   = 93704,
        NPC_THUNDER_BLUFF_BRAVE    = 97525,
        NPC_FEL_LAVA               = 113129,
        NPC_KROSUS_SENTRY          = 113130,
        NPC_KROSUS_FELBLAZE        = 113131,
        NPC_KROSUS                 = 90544,
        NPC_FELSTALKER_DREADHOUND  = 105199,
        NPC_SHADOWSTALKER          = 111074,
        NPC_SPINEBREAKER           = 105205,
        NPC_LORD_JARAXXUS          = 105179,
        NPC_BRUTALLUS              = 91902,
        NPC_TICHONDRIUS            = 90688,
        NPC_GULDAN                 = 94276
    };

    enum Actions : int32
    {
        ACTION_LAND = 1,
        ACTION_RESCUE,
        ACTION_TIRION,
        ACTION_CONFRONT_GULDAN
    };

    enum Data : uint32
    {
        DATA_CLIFF_ARRIVAL = 10,
        DATA_CITY_ARRIVAL,
        DATA_PRISONER_RESCUED,
        DATA_RESCUED,
        DATA_DEMON_SLAIN,
        DATA_DEFEND_BANK,
        DATA_EXTRACT_SURVIVORS
    };

    enum Conversations : uint32
    {
        CONVERSATION_CRYSTALS        = 949,
        CONVERSATION_FIRST_SPIRE     = 950,
        CONVERSATION_ARGANOTH        = 951,
        CONVERSATION_NEXT_SPIRE      = 952,
        CONVERSATION_LAST_SPIRE      = 953,
        CONVERSATION_LANDING         = 954,
        CONVERSATION_WOUNDED         = 957,
        CONVERSATION_DEFEATED        = 958,
        CONVERSATION_CLIFF           = 959,
        CONVERSATION_ADVANCE         = 960,
        CONVERSATION_PORTAL          = 1042,
        CONVERSATION_ANCHORS         = 1043,
        CONVERSATION_INFERNALS       = 1050,
        CONVERSATION_CRUSADE         = 1750,
        CONVERSATION_REGROUP         = 1751,
        CONVERSATION_THE_HIGHLORD    = 1788,
        CONVERSATION_FORDRING        = 1794,
        CONVERSATION_KROSUS_75       = 3581,
        CONVERSATION_KROSUS_50       = 3582,
        CONVERSATION_KROSUS_25       = 3583,
        CONVERSATION_KROSUS_DIES     = 3584,
        CONVERSATION_THE_RIDGE       = 3585,
        CONVERSATION_COMBINED_ARMIES = 3591,
        CONVERSATION_SECOND_SPIRE    = 2865
    };

    enum GameObjects : uint32
    {
        GO_BATTLESHIP       = 251513,
        GO_WRECK            = 251604,
        GO_SPIRE_OF_WOE     = 240194,
        GO_LEGION_GATEWAY   = 240211,
        GO_SIEGE_CANNON     = 240214,
        GO_PORTAL_ONE       = 254015,
        GO_PORTAL_TWO       = 254016,
        GO_PORTAL_THREE     = 254017,
        GO_PORTAL_FOUR      = 254018,
        GO_LEGION_CAGE      = 240535,
        GO_ICE_BRIDGE       = 242549,
        GO_HORDE_BRIDGE     = 254234,
        GO_LEGION_CAGE_PATH = 248819
    };

    // Beach spires and city cannons use the same rotating vehicle and
    // passengers. Only the structure under the vehicle identifies the goal.
    GameObject* FindAnchorObjective(Unit const* vehicle, uint32 step)
    {
        if (step == STORM_THE_BEACH)
            return vehicle->FindNearestGameObject(GO_SPIRE_OF_WOE, 10.0f);
        if (step == RAZE_THE_BLACK_CITY)
            return vehicle->FindNearestGameObject(GO_SIEGE_CANNON, 10.0f);
        return nullptr;
    }

    bool OnMission(Player const* player)
    {
        return player->GetTeam() == ALLIANCE &&
            (player->GetQuestStatus(QUEST_THE_BATTLE_FOR_BROKEN_SHORE) == QUEST_STATUS_INCOMPLETE ||
             player->GetQuestStatus(QUEST_BROKEN_SHORE_BOOST) == QUEST_STATUS_INCOMPLETE);
    }

    bool AssaultComplete(Player const* player)
    {
        return player->GetTeam() == ALLIANCE &&
            (player->GetQuestStatus(QUEST_THE_BATTLE_FOR_BROKEN_SHORE) == QUEST_STATUS_COMPLETE ||
             player->GetQuestStatus(QUEST_BROKEN_SHORE_BOOST) == QUEST_STATUS_COMPLETE);
    }

    bool CanSail(Player* player)
    {
        return player->GetMapId() == 0 && OnMission(player) && player->IsAlive() &&
            !player->IsInCombat() && !player->IsBeingTeleported() && !player->IsInFlight();
    }
}

class npc_legion_captain_angelica : public CreatureScript
{
public:
    npc_legion_captain_angelica() : CreatureScript("npc_legion_captain_angelica") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (CanSail(player) && !player->HasAura(SPELL_LEAVE_STORMWIND))
        {
            BroadcastTextEntry const* option = sBroadcastTextStore.LookupEntry(114581);
            BroadcastTextEntry const* confirmation = sBroadcastTextStore.LookupEntry(114582);
            if (option && confirmation)
            {
                LocaleConstant locale = player->GetSession()->GetSessionDbcLocale();
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, DB2Manager::GetBroadcastTextValue(option, locale),
                    GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF, DB2Manager::GetBroadcastTextValue(confirmation, locale), 0, false);
            }
            else
                AddGossipItemFor(player, 19870, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        }

        SendGossipMenuFor(player, 29515, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && CanSail(player) && !player->HasAura(SPELL_LEAVE_STORMWIND))
            player->CastSpell(player, SPELL_LEAVE_STORMWIND, true);

        return true;
    }
};

class scene_legion_leave_stormwind : public SceneScript
{
public:
    scene_legion_leave_stormwind() : SceneScript("scene_legion_leave_stormwind") { }

    void OnSceneCancel(Player* player, uint32 sceneId, SceneTemplate const* scene) override
    {
        OnSceneComplete(player, sceneId, scene);
    }

    void OnSceneComplete(Player* player, uint32 /*sceneId*/, SceneTemplate const* /*scene*/) override
    {
        if (!CanSail(player) || !player->IsWithinDist3d(-8336.25f, 1376.66f, 9.12f, 35.0f))
            return;

        // The LFG entrance (WorldSafeLocs 4981) is relative to the ship.
        // Transfer to the first waypoint before boarding the moving transport.
        player->TeleportTo(MAP_BROKEN_SHORE, -1067.65f, 1919.06f, 10.21f, 0.0f);
    }
};

class scene_broken_shore_cliff : public SceneScript
{
public:
    scene_broken_shore_cliff() : SceneScript("scene_broken_shore_cliff") { }

    void OnSceneTriggerEvent(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/, std::string const& trigger) override
    {
        if (player->GetMapId() != MAP_BROKEN_SHORE || !OnMission(player))
            return;

        if (trigger == "farsight" && !player->GetDynObject(SPELL_STAGE_TWO_SIGHT))
            player->CastSpell(player, SPELL_STAGE_TWO_SIGHT, true);
        else if (trigger == "teleport")
            Arrive(player);
    }

    void OnSceneCancel(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/) override
    {
        Arrive(player);
    }

    void OnSceneComplete(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/) override
    {
        Arrive(player);
    }

private:
    static void Arrive(Player* player)
    {
        player->RemoveDynObject(SPELL_STAGE_TWO_SIGHT);
        player->RemoveAurasDueToSpell(SPELL_STAGE_TWO_SIGHT);
        if (player->GetMapId() == MAP_BROKEN_SHORE && OnMission(player))
            if (InstanceScript* script = player->GetInstanceScript())
                script->SetGuidData(DATA_CLIFF_ARRIVAL, player->GetGUID());
    }
};

// Broken Shore - Landing and assault

namespace
{
    enum CombatSpells : uint32
    {
        SPELL_THROW_WATER_BUCKET   = 217784,
        SPELL_EMPOWER_SPIRE        = 185257,
        SPELL_LEAPING_RUSH         = 131942,
        SPELL_FEL_SMASH            = 218620,
        SPELL_FEL_ERUPTION         = 218621,
        SPELL_FEL_WHIRLWIND        = 218622,
        SPELL_FEL_CRACK            = 200465,
        SPELL_SUMMON_INFERNAL      = 183956,
        SPELL_CHAOS_SHIELD         = 181545,
        SPELL_BEAM_TO_PORTAL       = 182435,
        SPELL_CHAOS_BOLT           = 211571,
        SPELL_ERUPTING_SLAM        = 183707,
        SPELL_FEL_STOMP            = 213279,
        SPELL_FEL_IMMOLATION       = 218765,
        SPELL_SHADOW_TORRENT       = 183378,
        SPELL_SHADOW_REND          = 203109,
        SPELL_FEL_RAIN             = 218760,
        SPELL_SHADOW_VOLLEY        = 207422,
        SPELL_SLUMBER_FOG          = 217003,
        SPELL_CARRION_SWARM        = 224981,
        SPELL_FEL_SLAGBLAST        = 181947,
        SPELL_IMMOLATING_BLAST     = 203609,
        SPELL_ARCANE_BITE          = 182566,
        SPELL_MANA_RAGE            = 204337,
        SPELL_CORRUPTION           = 202833,
        SPELL_UNHOLY_FRENZY        = 202419,
        SPELL_DEFILED_CONSECRATION = 202703,
        SPELL_SHADOWSTRIKE         = 202821,
        SPELL_BROKEN_MIND          = 219963,
        SPELL_THE_MAW_MUST_FEED    = 215377,
        SPELL_WHIRLWIND            = 41056,
        SPELL_THUNDERCLAP          = 84622,
        SPELL_ZAPMASTER            = 183621,
        SPELL_ALLIANCE_SHOOT       = 185857,
        SPELL_ARCANE_MISSILES      = 191293,
        SPELL_FROSTFIRE_BOLT       = 199219,
        SPELL_GILNEAN_RUSH         = 200396,
        SPELL_SHIELD_BLOCK         = 32587,
        SPELL_GLACIAL_SPIKE        = 199509,
        SPELL_SWIPE                = 200397,
        SPELL_WORGEN_FORM          = 199256,
        SPELL_THREAT_5000          = 222584,
        SPELL_FOR_THE_ALLIANCE     = 185265
    };

    enum CombatEvents : uint32
    {
        EVENT_ATTACK = 1,
        EVENT_RALLY,
        EVENT_RUSH,
        EVENT_FROSTFIRE_BOLT
    };

    Position const FlightPath[] =
    {
        { 597.365f, 2124.12f, 47.3725f },
        { 568.061f, 2160.46f, 46.8529f },
        { 540.606f, 2192.85f, 46.1805f },
        { 517.568f, 2205.12f, 42.3262f },
        { 535.924f, 2202.01f, 50.6781f },
        { 613.179f, 2085.18f, 43.0993f }
    };
    Position const ArganothLanding = { 499.253f, 2078.93f, 0.845f, 3.89f };

    // NPCs can skirmish while the expedition is elsewhere, but the player
    // (or a controlled unit) must be involved to finish any encounter.
    void LimitSkirmishDamage(Creature* victim, Unit* attacker, uint32& damage)
    {
        if (attacker && !attacker->GetCharmerOrOwnerPlayerOrPlayerItself() && victim->HealthBelowPctDamaged(15, damage))
            damage = 0;
    }
}

// Only the survivors on the wreck use this script. The same officers
// aboard the moving ship are still directing the landing.
struct npc_broken_shore_crew : public NullCreatureAI
{
    explicit npc_broken_shore_crew(Creature* creature) : NullCreatureAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        if (me->GetEntry() == NPC_ANGELICA || me->GetEntry() == NPC_TIDESONG)
        {
            DoCastSelf(SPELL_THROW_WATER_BUCKET);
            _timer = urand(3500, 5500);
            return;
        }

        // Run buckets along the deck. This ship is a game object above
        // the beach, so the terrain underneath is not a valid path.
        if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() == POINT_MOTION_TYPE)
            return;

        if (_atFire)
            DoCastSelf(SPELL_THROW_WATER_BUCKET);

        Position const water = { 441.903f, 2010.69f, 4.233f };
        Position const fire = { 430.415f, 2032.63f, 4.506f };
        me->GetMotionMaster()->MovePoint(1, _atFire ? water : fire, false);
        _atFire = !_atFire;
        _timer = 5000;
    }

private:
    uint32 _timer = urand(300, 1400);
    bool _atFire = true;
};

struct npc_broken_shore_casualty : public NullCreatureAI
{
    explicit npc_broken_shore_casualty(Creature* creature) : NullCreatureAI(creature)
    {
        me->SetStandState(UNIT_STAND_STATE_DEAD);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
        me->SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH);
    }
};

struct npc_broken_shore_crystal : public NullCreatureAI
{
    explicit npc_broken_shore_crystal(Creature* creature) : NullCreatureAI(creature) { }

    void Reset() override
    {
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
        _check = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        Unit* vehicle = me->GetVehicleBase();
        if (!vehicle)
            return;

        // The next area can already be loaded during the previous step.
        if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC))
        {
            if (_check <= diff)
            {
                _check = 500;
                if (InstanceScript* script = me->GetInstanceScript())
                    if (FindAnchorObjective(vehicle, script->GetData(DATA_STORY_STEP)))
                        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
            }
            else
                _check -= diff;
        }

        // The visual's periodic trigger needs a channel caster. Applying
        // the aura directly does not start the channel.
        if (!me->HasUnitState(UNIT_STATE_CASTING))
            me->CastSpell(me, SPELL_EMPOWER_SPIRE, false);
    }

private:
    uint32 _check = 0;
};

struct npc_broken_shore_spire : public NullCreatureAI
{
    explicit npc_broken_shore_spire(Creature* creature) : NullCreatureAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (_rotate <= diff)
        {
            me->GetMotionMaster()->MoveRotate(20000, ROTATE_DIRECTION_LEFT);
            _rotate = 30000;
        }
        else
            _rotate -= diff;

        if (me->HasUnitState(UNIT_STATE_ROTATING))
            if (Vehicle* vehicle = me->GetVehicleKit())
                vehicle->RelocatePassengers();
    }

private:
    uint32 _rotate = 500;
};

struct npc_broken_shore_shielded_anchor : public NullCreatureAI
{
    explicit npc_broken_shore_shielded_anchor(Creature* creature) : NullCreatureAI(creature) { }

    void Reset() override
    {
        _guard.Clear();
        _linked = false;
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        _timer = 200;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        _timer = 500;

        InstanceScript* script = me->GetInstanceScript();
        if (!script)
            return;

        // Each guard channels only into the adjacent anchor. Killing a
        // different guard must not make all four anchors vulnerable.
        if (!_linked)
        {
            _linked = true;
            if (Creature* guard = me->FindNearestCreature(NPC_EREDAR_CHAOS_GUARD, 12.0f))
            {
                _guard = guard->GetGUID();
                guard->AddAura(SPELL_CHAOS_SHIELD, me);
            }
            if (Creature* portal = me->FindNearestCreature(NPC_PORTAL_FOCUS, 65.0f))
                me->CastSpell(portal, SPELL_BEAM_TO_PORTAL, true);
        }

        uint32 step = script->GetData(DATA_STORY_STEP);
        if (step != (me->GetPositionY() > 2400.0f ? DESTROY_THE_PORTAL : RAZE_THE_BLACK_CITY))
            return;

        if (Creature* guard = ObjectAccessor::GetCreature(*me, _guard))
            if (guard->IsAlive())
                return;

        me->RemoveAurasDueToSpell(SPELL_CHAOS_SHIELD);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
    }

private:
    ObjectGuid _guard;
    bool _linked = false;
    uint32 _timer = 200;
};

struct npc_broken_shore_demon : public ScriptedAI
{
    explicit npc_broken_shore_demon(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _rotation = 0;
        if (me->GetEntry() == NPC_ENSLAVED_DAWNBRINGER)
            DoCastSelf(SPELL_BROKEN_MIND, true);
    }

    bool CanAIAttack(Unit const* target) const override
    {
        return !target->HasAura(SPELL_STAGE_TWO_SCENE) && !target->HasAura(SPELL_STAGE_THREE_SCENE);
    }

    void EnterCombat(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_ATTACK, me->GetEntry() == NPC_DREADHOUND ? 500 : 5500);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        LimitSkirmishDamage(me, attacker, damage);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_events.ExecuteEvent() == EVENT_ATTACK)
        {
            ++_rotation;
            switch (me->GetEntry())
            {
                case NPC_DREADHOUND:
                case NPC_BURNING_TERRORHOUND:
                    DoCastVictim(SPELL_LEAPING_RUSH);
                    break;
                case NPC_FEL_LORD_KURDUZ:
                case NPC_FEL_LORD_DUKAZ:
                case NPC_FEL_LORD_ZARNOZ:
                case NPC_FEL_LORD_RAKAZ:
                    DoCastAOE(SPELL_FEL_SMASH);
                    break;
                case NPC_FEL_LORD_RAKKAN:
                    DoCastAOE(SPELL_FEL_WHIRLWIND);
                    break;
                case NPC_FEL_LORD_ZARDAK:
                case NPC_BURNING_SENTRY:
                case NPC_KROSUS_SENTRY:
                    DoCastAOE(SPELL_FEL_ERUPTION);
                    break;
                case NPC_EREDAR_CHAOS_GUARD:
                    DoCastVictim(SPELL_CHAOS_BOLT);
                    break;
                case NPC_MOARG_PAINBRINGER:
                case NPC_CITY_PAINBRINGER:
                case NPC_SPINEBREAKER:
                    DoCastAOE(SPELL_ERUPTING_SLAM);
                    break;
                case NPC_FELFIRE_IMP:
                    DoCastVictim(SPELL_FELFIRE_BOLT);
                    break;
                case NPC_FELGUARD_INVADER:
                    DoCastAOE(SPELL_FEL_STOMP);
                    break;
                case NPC_INFERNAL_SIEGEBREAKER:
                    DoCastSelf(SPELL_FEL_IMMOLATION);
                    break;
                case NPC_SOULBOUND_DESTRUCTOR:
                    DoCastSelf(_rotation % 2 ? SPELL_SHADOW_REND : SPELL_SHADOW_TORRENT);
                    break;
                case NPC_MOTHER_VIRILA:
                    DoCastSelf(SPELL_FEL_RAIN);
                    break;
                case NPC_BAELINAR:
                case NPC_ANOSTRONOTH:
                case NPC_VARUDIS:
                case NPC_MALIFICUS:
                    DoCastAOE(_rotation % 3 == 0 ? SPELL_SLUMBER_FOG : _rotation % 3 == 1 ? SPELL_SHADOW_VOLLEY : SPELL_CARRION_SWARM);
                    break;
                case NPC_FELSLAG_IMP:
                    DoCastVictim(_rotation % 2 ? SPELL_IMMOLATING_BLAST : SPELL_FEL_SLAGBLAST);
                    break;
                case NPC_GRINNING_SHADOWSTALKER:
                    if (_rotation % 2)
                        DoCastVictim(SPELL_ARCANE_BITE);
                    else
                        DoCastSelf(SPELL_MANA_RAGE);
                    break;
                case NPC_SHADOWSTALKER:
                    DoCastVictim(SPELL_ARCANE_BITE);
                    break;
                case NPC_FELSTALKER_DREADHOUND:
                    DoCastVictim(SPELL_THE_MAW_MUST_FEED);
                    break;
                case NPC_DARK_WORSHIPPER:
                    DoCastVictim(_rotation % 3 ? SPELL_SHADOW_BOLT : SPELL_CORRUPTION);
                    break;
                case NPC_SHADOWSWORN_HARBINGER:
                    if (_rotation % 3 == 1)
                        DoCastSelf(SPELL_DEFILED_CONSECRATION);
                    else if (_rotation % 3 == 2)
                        DoCastAOE(SPELL_SHADOWSTRIKE);
                    else
                        DoCastSelf(SPELL_UNHOLY_FRENZY);
                    break;
                default:
                    break;
            }
            bool caster = me->GetEntry() == NPC_EREDAR_CHAOS_GUARD || me->GetEntry() == NPC_FELFIRE_IMP ||
                me->GetEntry() == NPC_DARK_WORSHIPPER || me->GetEntry() == NPC_FELSLAG_IMP;
            _events.ScheduleEvent(EVENT_ATTACK, caster ? 4000 : urand(9000, 14000));
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    uint32 _rotation = 0;
};

struct npc_broken_shore_alliance : public SoldierAI
{
    using SoldierAI::SoldierAI;

    bool CanAIAttack(Unit const* target) const override
    {
        // The leaders hold Krosus at the water's edge. Keep the infantry
        // free to defend the bank against the sentries and felblazes.
        return target->GetEntry() != NPC_KROSUS || me->GetEntry() == NPC_VARIAN || me->GetEntry() == NPC_GENN ||
            me->GetEntry() == NPC_JAINA || me->GetEntry() == NPC_MEKKATORQUE;
    }

    void AttackStart(Unit* target) override
    {
        if (target && target->GetEntry() == NPC_KROSUS)
            AttackStartNoMove(target);
        else if (IsRanged())
            AttackStartCaster(target, 18.0f);
        else
            ScriptedAI::AttackStart(target);
    }

    void Reset() override
    {
        _events.Reset();
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        LimitSkirmishDamage(me, attacker, damage);
    }

    void EnterCombat(Unit* /*who*/) override
    {
        _events.Reset();
        switch (me->GetEntry())
        {
            case NPC_JAINA:
                DoCastSelf(SPELL_THREAT_5000, true);
                _events.ScheduleEvent(EVENT_ATTACK, 3000);
                break;
            case NPC_GENN:
                if (!me->HasAura(SPELL_WORGEN_FORM))
                    DoCastSelf(SPELL_WORGEN_FORM, true);
                DoCastSelf(SPELL_THREAT_5000, true);
                _events.ScheduleEvent(EVENT_ATTACK, 11000);
                _events.ScheduleEvent(EVENT_RALLY, 8000);
                break;
            case NPC_KIRIN_TOR_MAGE:
            case NPC_KIRIN_TOR_MAGE_2:
                _events.ScheduleEvent(EVENT_ATTACK, 1000);
                _events.ScheduleEvent(EVENT_FROSTFIRE_BOLT, 6000);
                break;
            case NPC_GILNEAN_GUARD:
            case NPC_GILNEAN_GUARD_2:
            case NPC_GILNEAN_GUARD_3:
            case NPC_GILNEAN_GUARD_4:
                _events.ScheduleEvent(EVENT_RUSH, 500);
                _events.ScheduleEvent(EVENT_ATTACK, 1500);
                break;
            case NPC_GNOMEREGAN_TINKERER:
            case NPC_GNOMEREGAN_TINKERER_2:
                _events.ScheduleEvent(EVENT_ATTACK, 2000);
                break;
            case NPC_VARIAN:
            case NPC_MEKKATORQUE:
            case NPC_STORMWIND_KNIGHT:
            case NPC_STORMWIND_KNIGHT_2:
                _events.ScheduleEvent(EVENT_ATTACK, urand(2500, 5000));
                break;
            default:
                break;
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
            case EVENT_RALLY:
                DoCastSelf(SPELL_FOR_THE_ALLIANCE);
                _events.ScheduleEvent(EVENT_RALLY, 30000);
                break;
            case EVENT_RUSH:
                DoCastVictim(SPELL_GILNEAN_RUSH);
                _events.ScheduleEvent(EVENT_RUSH, urand(10000, 20000));
                break;
            case EVENT_FROSTFIRE_BOLT:
                DoCastVictim(SPELL_FROSTFIRE_BOLT);
                _events.ScheduleEvent(EVENT_FROSTFIRE_BOLT, 8000);
                break;
            case EVENT_ATTACK:
                switch (me->GetEntry())
                {
                    case NPC_GENN:
                        DoCastVictim(SPELL_SWIPE);
                        _events.ScheduleEvent(EVENT_ATTACK, 11000);
                        break;
                    case NPC_JAINA:
                        DoCastVictim(SPELL_GLACIAL_SPIKE);
                        _events.ScheduleEvent(EVENT_ATTACK, 3000);
                        break;
                    case NPC_KIRIN_TOR_MAGE:
                    case NPC_KIRIN_TOR_MAGE_2:
                        DoCastVictim(SPELL_ARCANE_MISSILES);
                        _events.ScheduleEvent(EVENT_ATTACK, 8000);
                        break;
                    case NPC_GILNEAN_GUARD:
                    case NPC_GILNEAN_GUARD_2:
                    case NPC_GILNEAN_GUARD_3:
                    case NPC_GILNEAN_GUARD_4:
                        DoCastVictim(SPELL_SWIPE);
                        _events.ScheduleEvent(EVENT_ATTACK, urand(5000, 8000));
                        break;
                    case NPC_VARIAN:
                        DoCastSelf(SPELL_WHIRLWIND);
                        _events.ScheduleEvent(EVENT_ATTACK, 6000);
                        break;
                    case NPC_MEKKATORQUE:
                        DoCastAOE(SPELL_THUNDERCLAP);
                        _events.ScheduleEvent(EVENT_ATTACK, 6000);
                        break;
                    case NPC_GNOMEREGAN_TINKERER:
                    case NPC_GNOMEREGAN_TINKERER_2:
                        DoCastVictim(SPELL_ZAPMASTER);
                        _events.ScheduleEvent(EVENT_ATTACK, urand(2000, 3000));
                        break;
                    case NPC_STORMWIND_KNIGHT:
                    case NPC_STORMWIND_KNIGHT_2:
                        DoCastSelf(SPELL_SHIELD_BLOCK);
                        _events.ScheduleEvent(EVENT_ATTACK, 6000);
                        break;
                    default:
                        break;
                }
                break;
            default:
                break;
        }
        if (me->GetEntry() == NPC_IRONFORGE_CANNONEER)
            DoSpellAttackIfReady(SPELL_ALLIANCE_SHOOT);
        else if (!IsRanged())
            DoMeleeAttackIfReady();
    }

private:
    bool IsRanged() const
    {
        switch (me->GetEntry())
        {
            case NPC_KIRIN_TOR_MAGE:
            case NPC_KIRIN_TOR_MAGE_2:
            case NPC_IRONFORGE_CANNONEER:
            case NPC_GNOMEREGAN_TINKERER:
            case NPC_GNOMEREGAN_TINKERER_2:
                return true;
            default:
                return false;
        }
    }

    EventMap _events;
};

struct npc_broken_shore_arganoth : public ScriptedAI
{
    explicit npc_broken_shore_arganoth(Creature* creature) : ScriptedAI(creature), _summons(me)
    {
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->SetReactState(REACT_PASSIVE);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
    }

    enum Actions : uint32
    {
        EVENT_FLY = 1,
        POINT_PATROL,
        POINT_LAND,
        EVENT_CRACK,
        EVENT_INFERNALS,
        EVENT_TAUNT
    };

    void Reset() override
    {
        _events.Reset();
        _summons.DespawnAll();
        _wounded = false;
        if (!_descending)
            _events.ScheduleEvent(EVENT_FLY, 500);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_LAND || _descending)
            return;

        _descending = true;
        _events.Reset();
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveLand(POINT_LAND, ArganothLanding);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_PATROL && !_descending)
            _events.ScheduleEvent(EVENT_FLY, 1);
        else if (type == EFFECT_MOTION_TYPE && id == POINT_LAND)
        {
            me->SetHomePosition(ArganothLanding);
            me->SetCanFly(false);
            me->SetDisableGravity(false);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            me->SetReactState(REACT_AGGRESSIVE);
            me->GetInstanceScript()->SetData(DATA_STORY_DIALOGUE, CONVERSATION_LANDING);
        }
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
        if (Unit* victim = me->GetVictim())
            summon->AI()->AttackStart(victim);
    }

    void EnterCombat(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_CRACK, 8000);
        _events.ScheduleEvent(EVENT_TAUNT, 9000);
        _events.ScheduleEvent(EVENT_INFERNALS, 13000);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        LimitSkirmishDamage(me, attacker, damage);
        if (!_wounded && damage < me->GetHealth() && me->HealthBelowPctDamaged(25, damage))
        {
            _wounded = true;
            me->GetInstanceScript()->SetData(DATA_STORY_DIALOGUE, CONVERSATION_WOUNDED);
        }
    }

    void JustDied(Unit* /*who*/) override
    {
        _summons.DespawnAll();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_descending && !UpdateVictim())
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case EVENT_FLY:
                me->GetMotionMaster()->MovePoint(POINT_PATROL, FlightPath[_waypoint], false);
                _waypoint = (_waypoint + 1) % std::size(FlightPath);
                return;
            case EVENT_CRACK:
                DoCastAOE(SPELL_FEL_CRACK);
                _events.ScheduleEvent(EVENT_CRACK, 8000);
                break;
            case EVENT_TAUNT:
                me->GetInstanceScript()->SetData(DATA_STORY_DIALOGUE, CONVERSATION_INFERNALS);
                break;
            case EVENT_INFERNALS:
                DoCastSelf(SPELL_SUMMON_INFERNAL);
                _events.ScheduleEvent(EVENT_INFERNALS, 13000);
                break;
            default:
                break;
        }

        if (_descending)
            DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    SummonList _summons;
    bool _descending = false;
    bool _wounded = false;
    uint32 _waypoint = 0;
};

// Broken Shore - The city

namespace
{
    enum City : uint32
    {
        SPELL_CRUSADER_STRIKE = 171919,
        SPELL_HOLY_LIGHT      = 172818,
        SPELL_ANCIENT_KINGS   = 186515,
        SPELL_FEL_FURNACE     = 199402,
        ITEM_CHARRED_LOCKET   = 139389
    };
}

struct npc_broken_shore_prisoner : public FollowerAI
{
    explicit npc_broken_shore_prisoner(Creature* creature) : FollowerAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
        me->SetStandState(UNIT_STAND_STATE_KNEEL);
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_RESCUED && _rescued;
    }

    void SetGUID(ObjectGuid rescuer, int32 type) override
    {
        if (type != DATA_RESCUED || _rescued)
            return;

        if (me->GetEntry() == NPC_ARGENT_SCOUT || me->GetEntry() == NPC_ARGENT_CAPTIVE)
        {
            _rescued = true;
            me->SetStandState(UNIT_STAND_STATE_SIT);
            return;
        }

        Player* player = ObjectAccessor::GetPlayer(*me, rescuer);
        if (!player || !OnMission(player))
            return;

        _rescued = true;
        me->SetStandState(UNIT_STAND_STATE_STAND);
        DoCastSelf(SPELL_ANCIENT_KINGS, true);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
        me->SetReactState(REACT_DEFENSIVE);
        StartFollow(player);
    }

    void UpdateFollowerAI(uint32 diff) override
    {
        if (!HasFollowState(STATE_FOLLOW_INPROGRESS))
            return;

        if (me->GetInstanceScript()->GetData(DATA_STORY_STEP) != RAZE_THE_BLACK_CITY)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_assist <= diff)
        {
            _assist = 1000;
            if (Player* player = GetLeaderForFollower())
            {
                if (player->HealthBelowPct(70) && me->IsWithinDistInMap(player, 35.0f) && me->IsWithinLOSInMap(player))
                {
                    DoCast(player, SPELL_HOLY_LIGHT);
                    _assist = 6000;
                    return;
                }

                if (!me->GetVictim())
                    if (Unit* enemy = player->getAttackerForHelper())
                        if (me->IsValidAttackTarget(enemy) && me->IsWithinDistInMap(enemy, 30.0f))
                            AttackStart(enemy);
            }
        }
        else
            _assist -= diff;

        if (!UpdateVictim())
            return;

        if (_strike <= diff)
        {
            DoCastVictim(SPELL_CRUSADER_STRIKE);
            _strike = 5000;
        }
        else
            _strike -= diff;

        DoMeleeAttackIfReady();
    }

private:
    bool _rescued = false;
    uint32 _assist = 500;
    uint32 _strike = 1500;
};

struct go_broken_shore_cage : public GameObjectAI
{
    explicit go_broken_shore_cage(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool /*isUse*/) override
    {
        if (go->GetMapId() != MAP_BROKEN_SHORE)
            return false;

        InstanceScript* script = go->GetInstanceScript();
        return !script || script->GetData(DATA_STORY_STEP) != RAZE_THE_BLACK_CITY || _opened ||
            !player->IsAlive() || !OnMission(player);
    }

    void OnStateChanged(uint32 state, Unit* user) override
    {
        if (state == GO_ACTIVATED && user && user->IsPlayer())
            Rescue(user->GetGUID());
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_RESCUE && !_opened)
        {
            go->SetGoState(GO_STATE_ACTIVE);
            Rescue(ObjectGuid::Empty);
        }
    }

private:
    void Rescue(ObjectGuid rescuer)
    {
        if (_opened || go->GetMapId() != MAP_BROKEN_SHORE)
            return;

        InstanceScript* script = go->GetInstanceScript();
        if (!script || script->GetData(DATA_STORY_STEP) != RAZE_THE_BLACK_CITY)
            return;

        for (uint32 entry : { NPC_ARGENT_SCOUT, NPC_ARGENT_CAPTIVE, NPC_DAWNBRINGER, NPC_DAWNBRINGER_FEMALE })
            if (Creature* prisoner = go->FindNearestCreature(entry, 2.0f))
            {
                if (prisoner->AI()->GetData(DATA_RESCUED))
                    continue;

                prisoner->AI()->SetGUID(rescuer, DATA_RESCUED);
                if (!prisoner->AI()->GetData(DATA_RESCUED))
                    continue;

                _opened = true;
                go->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
                // The two wounded scouts on Varian's path are part of the
                // introduction. Only the prison camp counts toward the bar.
                if (go->GetEntry() == GO_LEGION_CAGE)
                    script->SetData(DATA_PRISONER_RESCUED, 1);
                break;
            }
    }

    bool _opened = false;
};

struct npc_broken_shore_cannon : public NullCreatureAI
{
    explicit npc_broken_shore_cannon(Creature* creature) : NullCreatureAI(creature) { }

    void PassengerBoarded(Unit* rider, int8 /*seat*/, bool apply) override
    {
        if (!apply || !rider->IsPlayer())
            return;

        if (!me->HasAura(SPELL_FEL_FURNACE))
            me->CastSpell(me, SPELL_FEL_FURNACE, true);
    }
};

// The ashes use personal treasure 67299. Do not despawn the chest or
// consume another participant's share when someone takes the locket.
struct go_broken_shore_ashes : public GameObjectAI
{
    explicit go_broken_shore_ashes(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool isUse) override
    {
        if (go->GetMapId() != MAP_BROKEN_SHORE)
            return false;

        if (isUse && OnMission(player) && player->IsAlive() && !_looted.count(player->GetGUID()) &&
            !player->HasItemCount(ITEM_CHARRED_LOCKET, 1, true) && player->AddItem(ITEM_CHARRED_LOCKET, 1))
            _looted.insert(player->GetGUID());

        return true;
    }

private:
    GuidUnorderedSet _looted;
};

class scene_broken_shore_city : public SceneScript
{
public:
    scene_broken_shore_city() : SceneScript("scene_broken_shore_city") { }

    void OnSceneTriggerEvent(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/, std::string const& trigger) override
    {
        if (trigger == "port")
            Arrive(player);
    }

    void OnSceneCancel(Player* player, uint32 sceneId, SceneTemplate const* scene) override
    {
        OnSceneComplete(player, sceneId, scene);
    }

    void OnSceneComplete(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/) override
    {
        Arrive(player);
        if (player->GetMapId() == MAP_BROKEN_SHORE && OnMission(player))
            player->CastSpell(player, SPELL_STAGE_THREE_DONE, true);
    }

private:
    static void Arrive(Player* player)
    {
        if (player->GetMapId() == MAP_BROKEN_SHORE && OnMission(player))
            if (InstanceScript* script = player->GetInstanceScript())
                script->SetGuidData(DATA_CITY_ARRIVAL, player->GetGUID());
    }
};

// Broken Shore - Krosus and the chasm

namespace
{
    enum ChasmSpells : uint32
    {
        SPELL_EMERGE          = 208495,
        SPELL_BAD_BREATH      = 184464,
        SPELL_TIRION_BURNING  = 208504,
        SPELL_TIRION_SCORCHED = 208505,
        SPELL_SUBMERGE        = 224051,
        SPELL_SLAM            = 183393,
        SPELL_FEL_BEAM        = 182375,
        SPELL_FEL_BEAM_HORDE  = 221090,
        SPELL_FEL_STORM       = 221080,
        SPELL_ORB             = 183498,
        SPELL_FIRE_ELEMENTALS = 225168,
        SPELL_FIRE_LORD       = 225172,
        SPELL_FIRE_ELEMENTAL  = 225170,
        SPELL_DARK_SHOT       = 224782,
        SPELL_LIGHTNING_BOLT  = 224721,
        SPELL_HORDE_SHOOT     = 224953,
        SPELL_VOLJIN_SHOOT    = 140592
    };

    enum Encounter : uint32
    {
        POINT_BANK = 1,
        EVENT_EMERGE,
        EVENT_SURFACE,
        EVENT_BREATH,
        EVENT_TIRION_FALLS,
        EVENT_FORDRING,
        EVENT_DESTROY_THEM,
        EVENT_APPROACH,
        EVENT_SWITCH_BANKS,
        EVENT_SLAM,
        EVENT_ORB,
        EVENT_FEL_STORM,
        EVENT_BEAM,
        EVENT_SUMMON
    };

    uint16 constexpr ANIM_KIT_SUBMERGED = 1455;

    Position const AllianceEdge = { 1494.57f, 1780.34f, 36.87f, 1.60f };
    Position const HordeEdge = { 1455.05f, 1748.94f, 36.87f, 3.14f };
    Position const AllianceCamp = { 1491.0f, 1814.0f, 37.36f };
    Position const HordeCamp = { 1421.0f, 1759.0f, 34.22f };
}

struct npc_broken_shore_horde : public SoldierAI
{
    using SoldierAI::SoldierAI;

    void AttackStart(Unit* target) override
    {
        if (target && target->GetEntry() == NPC_KROSUS)
            AttackStartNoMove(target);
        else
            ScriptedAI::AttackStart(target);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (attacker && !attacker->IsPlayer() && me->HealthBelowPctDamaged(15, damage))
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (_timer <= diff)
        {
            switch (me->GetEntry())
            {
                case NPC_SYLVANAS:
                    DoCastVictim(SPELL_DARK_SHOT);
                    break;
                case NPC_THRALL:
                case NPC_EARTHEN_RING_SHAMAN:
                    DoCastVictim(SPELL_LIGHTNING_BOLT);
                    break;
                case NPC_BAINE:
                    DoCastSelf(SPELL_THUNDERCLAP);
                    break;
                case NPC_DARK_RANGER:
                case NPC_DARKSPEAR_HEADHUNTER:
                    DoCastVictim(SPELL_HORDE_SHOOT);
                    break;
                case NPC_VOLJIN:
                    DoCastVictim(SPELL_VOLJIN_SHOOT);
                    break;
                default:
                    break;
            }
            _timer = urand(3000, 5000);
        }
        else
            _timer -= diff;
        DoMeleeAttackIfReady();
    }

private:
    uint32 _timer = 500;
};

struct npc_broken_shore_krosus : public ScriptedAI
{
    explicit npc_broken_shore_krosus(Creature* creature) : ScriptedAI(creature), _summons(me)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NOT_SELECTABLE);
        me->SetVisible(false);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        SetCombatMovement(false);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_TIRION || _started)
            return;

        _started = true;
        _events.ScheduleEvent(EVENT_EMERGE, 28000);
        _events.ScheduleEvent(EVENT_BREATH, 36000);
        _events.ScheduleEvent(EVENT_TIRION_FALLS, 43000);
        _events.ScheduleEvent(EVENT_FORDRING, 46000);
        _events.ScheduleEvent(EVENT_DESTROY_THEM, 55000);
        _events.ScheduleEvent(EVENT_APPROACH, 58000);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        // The fight carries on between the two armies during a release.
        // There is no target while Krosus moves through the lava.
        if (_fighting && !_moving)
            FaceArmy();
    }

    void JustSummoned(Creature* summon) override
    {
        // The missiles may still be in flight when Krosus switches
        // banks or dies. Send each elemental to the army where it landed.
        if (!me->IsAlive())
        {
            summon->DespawnOrUnsummon();
            return;
        }

        _summons.Summon(summon);
        bool alliance = summon->GetExactDist2d(AllianceCamp) < summon->GetExactDist2d(HordeCamp);
        if (Creature* leader = me->GetInstanceScript()->GetCreature(alliance ? NPC_VARIAN : NPC_SYLVANAS))
            summon->AI()->AttackStart(leader);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        _summons.DespawnAll();
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (!_fighting || _moving)
        {
            damage = 0;
            return;
        }

        // There are no Horde players in this instance. Their army must be
        // able to finish both of its turns while the Alliance fights adds
        // across the chasm. Match its damage to the encounter's health pool.
        if (_quarter % 2 && attacker && attacker->getFaction() == FACTION_ALLIED_FORCES && !attacker->IsControlledByPlayer())
            damage *= me->GetModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT) / InvaderHealthScale(1);

        if (_quarter == 3)
            return;

        // A large hit must not skip a side change. Start the move on the
        // next tick, after the damage has been applied.
        uint32 boundary = me->CountPctFromMaxHealth(75 - 25 * _quarter);
        if (damage >= me->GetHealth() || me->GetHealth() - damage <= boundary)
        {
            damage = me->GetHealth() > boundary ? me->GetHealth() - boundary : 0;
            ++_quarter;
            _moving = true;
            _events.Reset();
            _events.ScheduleEvent(EVENT_SWITCH_BANKS, 1);
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_BANK)
            return;

        me->RemoveAurasDueToSpell(SPELL_SUBMERGE);
        me->SetAIAnimKitId(0);
        me->SetHomePosition(me->GetPosition());
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NOT_SELECTABLE);
        me->SetReactState(REACT_AGGRESSIVE);
        _fighting = true;
        _moving = false;
        FaceArmy();
        _events.ScheduleEvent(EVENT_SUMMON, 2000);
        _events.ScheduleEvent(EVENT_SLAM, 14000);
        _events.ScheduleEvent(EVENT_FEL_STORM, 27000);
        _events.ScheduleEvent(EVENT_ORB, urand(20000, 29000));
        _events.ScheduleEvent(EVENT_BEAM, 8000);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_started)
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING) && !_moving)
            return;

        if (uint32 id = _events.ExecuteEvent())
            HandleEvent(id);

        if (_fighting && !_moving)
        {
            if (!me->GetVictim())
                FaceArmy();
            DoMeleeAttackIfReady();
        }
    }

private:
    void FaceArmy()
    {
        if (Creature* leader = me->GetInstanceScript()->GetCreature(_quarter % 2 ? NPC_SYLVANAS : NPC_VARIAN))
        {
            AttackStartNoMove(leader);
            me->SetFacingToObject(leader);
            for (uint32 entry : { NPC_VARIAN, NPC_GENN, NPC_MEKKATORQUE, NPC_JAINA, NPC_THRALL, NPC_SYLVANAS })
                if (Creature* ally = me->GetInstanceScript()->GetCreature(entry))
                    if ((entry == NPC_THRALL || entry == NPC_SYLVANAS) == bool(_quarter % 2))
                        ally->AI()->AttackStart(me);
        }
    }

    void ChangeBanks()
    {
        _moving = true;
        me->InterruptNonMeleeSpells(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->AttackStop();
        me->DeleteThreatList();
        if (_quarter)
        {
            me->SetAIAnimKitId(ANIM_KIT_SUBMERGED);
            DoCastSelf(SPELL_SUBMERGE, true);
        }
        me->DoNotReacquireTarget();
        me->GetMotionMaster()->MovePoint(POINT_BANK, _quarter % 2 ? HordeEdge : AllianceEdge, false);
    }

    bool CanCast(uint32 eventId, uint32 spellId)
    {
        if (me->GetSpellHistory()->IsReady(sSpellMgr->GetSpellInfo(spellId)))
            return true;

        _events.ScheduleEvent(eventId, 500);
        return false;
    }

    void HandleEvent(uint32 id)
    {
        InstanceScript* script = me->GetInstanceScript();
        switch (id)
        {
            case EVENT_EMERGE:
                me->SetAIAnimKitId(ANIM_KIT_SUBMERGED);
                me->SetVisible(true);
                DoCastSelf(SPELL_EMERGE, true);
                _events.ScheduleEvent(EVENT_SURFACE, 2000);
                break;
            case EVENT_SURFACE:
                me->SetAIAnimKitId(0);
                break;
            case EVENT_BREATH:
                if (Creature* guldan = script->GetCreature(NPC_GULDAN))
                    guldan->Yell(99239);
                if (Creature* tirion = script->GetCreature(NPC_TIRION))
                {
                    me->SetFacingToObject(tirion);
                    DoCastSelf(SPELL_BAD_BREATH, true);
                    tirion->CastSpell(tirion, SPELL_TIRION_BURNING, true);
                }
                break;
            case EVENT_TIRION_FALLS:
                me->RemoveAurasDueToSpell(SPELL_BAD_BREATH);
                if (Creature* tirion = script->GetCreature(NPC_TIRION))
                {
                    tirion->RemoveAurasDueToSpell(SPELL_FEL_CHAINS);
                    tirion->RemoveAurasDueToSpell(SPELL_TIRION_BURNING);
                    tirion->Yell(99240);
                    tirion->CastSpell(tirion, SPELL_TIRION_SCORCHED, true);
                    tirion->GetMotionMaster()->MovePoint(1, 1494.33f, 1752.15f, 9.25f, false);
                    tirion->DespawnOrUnsummon(5500);
                }
                break;
            case EVENT_FORDRING:
                script->SetData(DATA_STORY_DIALOGUE, CONVERSATION_FORDRING);
                break;
            case EVENT_DESTROY_THEM:
                if (Creature* guldan = script->GetCreature(NPC_GULDAN))
                {
                    guldan->Yell(99247);
                    guldan->GetMotionMaster()->MovePoint(1, 1660.13f, 1655.79f, 79.36f, false);
                    guldan->SetHomePosition(1660.13f, 1655.79f, 79.36f, 2.33f);
                }
                break;
            case EVENT_APPROACH:
                me->RemoveAurasDueToSpell(SPELL_EMERGE);
                me->Yell(99248);
                for (uint32 entry : { NPC_VARIAN, NPC_JAINA, NPC_GENN, NPC_MEKKATORQUE })
                    if (Creature* leader = script->GetCreature(entry))
                    {
                        // A runner interrupted on the march must rejoin the
                        // fight before Krosus chooses his first target.
                        if (!leader->IsWithinDist3d(&AllianceCamp, 45.0f))
                            leader->NearTeleportTo(leader->GetHomePosition());
                        leader->SetReactState(REACT_AGGRESSIVE);
                    }
                if (Creature* varian = script->GetCreature(NPC_VARIAN))
                    varian->Yell(99249);
                script->SetData(DATA_DEFEND_BANK, 1);
                ChangeBanks();
                break;
            case EVENT_SWITCH_BANKS:
                script->SetData(DATA_STORY_DIALOGUE, _quarter == 1 ? CONVERSATION_KROSUS_75 :
                    _quarter == 2 ? CONVERSATION_KROSUS_50 : CONVERSATION_KROSUS_25);
                ChangeBanks();
                break;
            case EVENT_SUMMON:
                DoCastSelf(SPELL_FIRE_ELEMENTALS, true);
                DoCastSelf(SPELL_FIRE_LORD, true);
                _events.ScheduleEvent(EVENT_SUMMON, 30000);
                break;
            case EVENT_BEAM:
                // Fel Beam targets a player, even when a leader has threat.
                if (Player* player = me->SelectNearestPlayer(50.0f))
                {
                    uint32 beam = _quarter % 2 ? SPELL_FEL_BEAM_HORDE : SPELL_FEL_BEAM;
                    if (!CanCast(id, beam))
                        break;
                    DoCast(player, beam);
                }
                _events.ScheduleEvent(EVENT_BEAM, 20000);
                break;
            case EVENT_SLAM:
                if (!CanCast(id, SPELL_SLAM))
                    break;
                DoCastAOE(SPELL_SLAM);
                _events.ScheduleEvent(EVENT_SLAM, 14000);
                break;
            case EVENT_ORB:
            {
                if (!CanCast(id, SPELL_ORB))
                    break;
                Unit* target = _quarter % 2 ? me->GetVictim() : me->SelectNearestPlayer(70.0f);
                if (!target)
                    target = me->GetVictim();
                if (target)
                    me->CastSpell(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), SPELL_ORB, false);
                _events.ScheduleEvent(EVENT_ORB, urand(20000, 29000));
                break;
            }
            case EVENT_FEL_STORM:
                if (!CanCast(id, SPELL_FEL_STORM))
                    break;
                DoCastSelf(SPELL_FEL_STORM);
                _events.ScheduleEvent(EVENT_FEL_STORM, 14000);
                break;
            default:
                break;
        }
    }

    EventMap _events;
    SummonList _summons;
    bool _started = false;
    bool _fighting = false;
    bool _moving = false;
    uint8 _quarter = 0;
};

// Fel Storm rains on the army fighting Krosus. The elementals emerge at
// the opposite bank. Random points around the caster would be in the lava.
class spell_broken_shore_fel_missile : public SpellScript
{
    PrepareSpellScript(spell_broken_shore_fel_missile);

    void SelectLanding(SpellDestination& destination)
    {
        Unit* caster = GetCaster();
        if (caster->GetMapId() != MAP_BROKEN_SHORE || caster->GetEntry() != NPC_KROSUS)
            return;

        bool alliance = caster->GetPositionX() > 1470.0f;
        if (GetSpellInfo()->Id == SPELL_FIRE_ELEMENTAL || GetSpellInfo()->Id == SPELL_FIRE_LORD)
            alliance = !alliance;

        Position const& camp = alliance ? AllianceCamp : HordeCamp;
        Position pos = camp;
        pos.m_positionX += frand(-10.0f, 10.0f);
        pos.m_positionY += frand(-10.0f, 10.0f);
        float height = caster->GetMap()->GetHeight(caster->GetPhaseShift(), pos.GetPositionX(), pos.GetPositionY(), camp.GetPositionZ() + 2.0f);
        if (std::abs(height - camp.GetPositionZ()) < 2.0f)
            pos.m_positionZ = height;
        else
            pos = camp;

        destination.Relocate(pos);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_broken_shore_fel_missile::SelectLanding, EFFECT_0, TARGET_DEST_DEST_RANDOM);
    }
};

// Broken Shore - Finale and extraction

namespace
{
    enum Finale : uint32
    {
        SPELL_DEMON_PORTAL  = 200312,
        MOVIE_VARIAN        = 487,
        SPELL_GENN_GREETING = 197872,

        EVENT_CHALLENGE     = 1,
        EVENT_ANSWER,
        EVENT_FINALE_ATTACK,
        EVENT_COUNTERATTACK,
        EVENT_CHECK_ATTACKERS,
        EVENT_ENTOURAGE,
        EVENT_BRUTALLUS,
        EVENT_TICHONDRIUS,
        EVENT_WE_RETURN,
        EVENT_CONQUER,
        EVENT_BURN,
        EVENT_SEALED,
        EVENT_FALL,
        EVENT_EXTRACT
    };

    struct Attacker
    {
        uint32 Entry;
        Position Spawn;
        ObjectGuid Guid;
    };
}

struct npc_broken_shore_guldan : public ScriptedAI
{
    explicit npc_broken_shore_guldan(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_CONFRONT_GULDAN || _started)
            return;

        _started = true;
        me->SetFacingTo(2.33f);
        _events.ScheduleEvent(EVENT_CHALLENGE, 6000);
        _events.ScheduleEvent(EVENT_ANSWER, 12000);
        _events.ScheduleEvent(EVENT_FINALE_ATTACK, 24000);
    }

    void SetGUID(ObjectGuid guid, int32 type) override
    {
        // Count deaths of actual members of the active wave. A despawn or
        // the death of an unrelated demon does not clear the encounter.
        if (type != DATA_DEMON_SLAIN || _attackers.empty())
            return;

        auto itr = std::find_if(_attackers.begin(), _attackers.end(), [guid](Attacker const& attacker) { return attacker.Guid == guid; });
        if (itr == _attackers.end())
            return;

        _attackers.erase(itr);
        if (!_attackers.empty())
            return;

        _events.CancelEvent(EVENT_CHECK_ATTACKERS);
        if (_wave == 1)
        {
            me->GetInstanceScript()->SetData(DATA_STORY_DIALOGUE, CONVERSATION_COMBINED_ARMIES);
            _events.ScheduleEvent(EVENT_COUNTERATTACK, 1);
        }
        else if (_wave == 2)
            _events.ScheduleEvent(EVENT_ENTOURAGE, 3000);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_started || !me->GetMap()->GetPlayersCountExceptGMs())
            return;

        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            InstanceScript* script = me->GetInstanceScript();
            Creature* varian = script->GetCreature(NPC_VARIAN);
            switch (eventId)
            {
                case EVENT_CHALLENGE:
                    if (varian)
                        varian->Yell(99283);
                    break;
                case EVENT_ANSWER:
                    me->Yell(99284);
                    break;
                case EVENT_FINALE_ATTACK:
                    if (varian)
                        varian->Yell(99285);
                    StartAttack(1);
                    break;
                case EVENT_COUNTERATTACK:
                    StartAttack(2);
                    break;
                case EVENT_CHECK_ATTACKERS:
                    RestoreAttackers();
                    break;
                case EVENT_ENTOURAGE:
                    if (varian)
                        varian->Yell(99300);
                    SummonChampions(3);
                    SummonChampions(4);
                    SummonChampions(5);
                    _events.ScheduleEvent(EVENT_BRUTALLUS, 3000);
                    _events.ScheduleEvent(EVENT_TICHONDRIUS, 6000);
                    _events.ScheduleEvent(EVENT_WE_RETURN, 8000);
                    _events.ScheduleEvent(EVENT_CONQUER, 14000);
                    _events.ScheduleEvent(EVENT_BURN, 20000);
                    _events.ScheduleEvent(EVENT_SEALED, 24000);
                    _events.ScheduleEvent(EVENT_FALL, 30000);
                    _events.ScheduleEvent(EVENT_EXTRACT, 33500);
                    break;
                case EVENT_BRUTALLUS:
                    SummonChampions(6);
                    break;
                case EVENT_TICHONDRIUS:
                    SummonChampions(7);
                    break;
                case EVENT_WE_RETURN:
                    if (Creature* jaraxxus = script->GetCreature(NPC_LORD_JARAXXUS))
                        jaraxxus->Yell(99303);
                    break;
                case EVENT_CONQUER:
                    if (Creature* brutallus = script->GetCreature(NPC_BRUTALLUS))
                        brutallus->Yell(99304);
                    break;
                case EVENT_BURN:
                    if (Creature* tichondrius = script->GetCreature(NPC_TICHONDRIUS))
                        tichondrius->Yell(99305);
                    break;
                case EVENT_SEALED:
                    me->Yell(121809);
                    break;
                case EVENT_FALL:
                    me->Yell(99301);
                    break;
                case EVENT_EXTRACT:
                    script->SetData(DATA_EXTRACT_SURVIVORS, 1);
                    break;
                default:
                    break;
            }
        }
    }

private:
    void StartAttack(uint8 group)
    {
        _wave = group;
        if (std::vector<TempSummonData> const* spawns = sObjectMgr->GetSummonGroup(me->GetMapId(), SUMMONER_TYPE_MAP, group))
            for (TempSummonData const& spawn : *spawns)
                _attackers.push_back({ spawn.entry, spawn.pos, {} });

        RestoreAttackers();
    }

    void RestoreAttackers()
    {
        // Keep each position until its occupant dies. A despawn must not
        // count as a kill or leave the party waiting for an absent demon.
        Map* map = me->GetMap();
        Creature* varian = me->GetInstanceScript()->GetCreature(NPC_VARIAN);
        for (Attacker& attacker : _attackers)
        {
            Creature* demon = map->GetCreature(attacker.Guid);
            if (!demon)
            {
                demon = map->SummonCreature(attacker.Entry, attacker.Spawn);
                if (!demon)
                    continue;

                attacker.Guid = demon->GetGUID();
                demon->CastSpell(demon, SPELL_DEMON_PORTAL, true);
            }

            // Varian can still be evading when the next wave arrives. Retry
            // idle attackers without pulling engaged demons off their targets.
            if (varian && !varian->IsInEvadeMode() && !demon->IsInCombat() && !demon->IsInEvadeMode())
                demon->AI()->AttackStart(varian);
        }

        if (!_attackers.empty())
            _events.ScheduleEvent(EVENT_CHECK_ATTACKERS, 2000);
    }

    void SummonChampions(uint8 group)
    {
        std::list<TempSummon*> demons;
        me->GetMap()->SummonCreatureGroup(group, &demons);
        for (TempSummon* demon : demons)
        {
            demon->CastSpell(demon, SPELL_DEMON_PORTAL, true);
            demon->SetReactState(REACT_PASSIVE);
            demon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NON_ATTACKABLE);
        }
    }

    std::vector<Attacker> _attackers;
    EventMap _events;
    bool _started = false;
    uint8 _wave = 0;
};

class player_broken_shore_extraction : public PlayerScript
{
public:
    player_broken_shore_extraction() : PlayerScript("player_broken_shore_extraction") { }

    void OnMovieComplete(Player* player, uint32 movieId) override
    {
        if (movieId == MOVIE_VARIAN)
            Extract(player);
    }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        // Boarding reapplies the voyage sky if the ship is still sailing.
        // Do not carry the saved screen effect onto the wreck or the pier.
        player->RemoveAurasDueToSpell(SPELL_INTRO_SKYBOX);

        // The other participants may have finished while this character
        // was offline. An incomplete assault still needs a new boarding.
        if (player->GetMapId() == MAP_BROKEN_SHORE && OnMission(player))
            if (InstanceScenario* scenario = player->GetMap()->ToInstanceMap()->GetInstanceScenario())
                if (scenario->IsComplete())
                {
                    player->TeleportTo(0, -8336.25f, 1376.66f, 9.12f, 3.14f);
                    return;
                }

        // A disconnect during the movie loses the client completion packet.
        Extract(player);
    }

    void OnMapChanged(Player* player) override
    {
        if (player->GetMapId() == 0 && AssaultComplete(player) && player->IsWithinDist3d(-8400.18f, 1383.11f, 135.12f, 10.0f))
            player->CastSpell(player, SPELL_GENN_GREETING, true);
    }

    void OnQuestStatusChange(Player* player, uint32 questId) override
    {
        if ((questId == QUEST_THE_BATTLE_FOR_BROKEN_SHORE || questId == QUEST_BROKEN_SHORE_BOOST) &&
            player->IsInWorld() && player->GetMapId() == MAP_BROKEN_SHORE &&
            player->GetTeam() == ALLIANCE && player->GetQuestStatus(questId) == QUEST_STATUS_NONE &&
            !OnMission(player) && !AssaultComplete(player))
            player->TeleportTo(0, -8336.25f, 1376.66f, 9.12f, 3.14f);
    }

private:
    static void Extract(Player* player)
    {
        if (player->GetMapId() != MAP_BROKEN_SHORE || player->IsBeingTeleported() || !AssaultComplete(player))
            return;

        player->RemoveAurasDueToSpell(SPELL_BROKEN_SHORE_END);
        player->CastSpell(player, SPELL_RETURN_TO_SKYFIRE, true);
    }
};

// The Battle for Broken Shore - Scenario progression

namespace
{
    enum BridgeVisuals : uint32
    {
        SPELL_VISUAL_ICE_BRIDGE   = 60487,
        SPELL_VISUAL_EARTH_BRIDGE = 60510
    };

    enum StoryEvents : uint32
    {
        EVENT_APPROACH_BEACH = 44127, // TaxiPath 5698, node 9
        CONVERSATION_INTRO   = 923,
        CONVERSATION_GUNS    = 924,
        CONVERSATION_IMPACT  = 925,
        EVENT_INCOMING_FIRE  = 1,
        EVENT_CHARGE_BEACH,
        EVENT_CLIMB,
        EVENT_CLIFF_SCENE,
        EVENT_DESCEND,
        EVENT_BOMBARDMENT,
        EVENT_REINFORCEMENTS,
        EVENT_TO_THE_CRUSADE,
        EVENT_RESCUE,
        EVENT_MEKKATORQUE,
        EVENT_FREEZE,
        EVENT_BRIDGE,
        EVENT_TO_TIRION,
        EVENT_SECOND_BRIDGE,
        EVENT_HORDE_CROSSING,
        EVENT_DEFEND_RIDGE,
        EVENT_CROSS_THE_CHASM,
        EVENT_RIDGE,
        EVENT_APPROACH_TOMB,
        EVENT_READY_TO_FIGHT
    };

    Position const Portal = { 1241.09f, 2442.19f, 44.02f, 3.002f };
    Position const King = { 1120.41f, 2484.16f, 38.64f, 5.737f };

    Position const UpTheHill[] =
    {
        { 500.000f, 2080.000f, 0.824f },
        { 512.000f, 2068.000f, 0.829f },
        { 545.882f, 2068.000f, 1.357f },
        { 576.000f, 2068.000f, 5.214f },
        { 604.000f, 2056.000f, 10.402f },
        { 621.895f, 2056.000f, 15.452f },
        { 639.789f, 2056.000f, 23.660f },
        { 672.000f, 2056.000f, 34.736f },
        { 692.000f, 2068.000f, 42.134f },
        { 737.333f, 2070.667f, 55.229f },
        { 760.000f, 2072.000f, 59.526f },
        { 774.000f, 2082.000f, 61.321f },
        { 780.000f, 2089.000f, 64.607f },
        { 786.000f, 2097.000f, 66.449f },
        { 793.000f, 2106.000f, 68.048f },
        { 802.000f, 2120.000f, 71.494f },
        { 807.000f, 2136.000f, 77.249f },
        { 811.000f, 2150.000f, 82.465f },
        { 816.000f, 2172.000f, 86.084f }
    };

    Position const DownToVarian[] =
    {
        { 816.000f, 2172.000f, 86.084f },
        { 833.231f, 2191.385f, 85.569f },
        { 848.000f, 2208.000f, 79.994f },
        { 856.000f, 2225.000f, 75.091f },
        { 868.000f, 2242.000f, 69.212f },
        { 878.000f, 2257.000f, 67.326f },
        { 885.000f, 2270.000f, 65.184f },
        { 892.000f, 2284.000f, 61.566f },
        { 898.000f, 2298.000f, 58.246f },
        { 908.000f, 2308.000f, 56.788f },
        { 908.000f, 2324.000f, 55.857f },
        { 924.000f, 2340.000f, 52.796f },
        { 924.000f, 2352.000f, 50.821f },
        { 960.000f, 2388.000f, 45.678f },
        { 996.000f, 2388.000f, 39.432f },
        { 1011.000f, 2399.667f, 35.639f },
        { 1032.000f, 2416.000f, 32.681f },
        { 1044.000f, 2416.000f, 30.598f },
        { 1058.400f, 2428.800f, 30.471f },
        { 1087.200f, 2454.400f, 35.693f },
        { 1098.720f, 2464.640f, 35.417f },
        { 1116.000f, 2480.000f, 38.116f }
    };

    Position const ToTheCrusade[] =
    {
        { 1116.000f, 2480.000f, 38.116f },
        { 1140.000f, 2461.000f, 34.408f },
        { 1153.000f, 2448.000f, 33.163f },
        { 1157.870f, 2416.565f, 32.591f },
        { 1155.000f, 2385.000f, 27.645f },
        { 1128.120f, 2353.080f, 20.971f },
        { 1107.000f, 2328.000f, 20.142f }
    };

    Position const ToTheHighlord[] =
    {
        { 1411.494f, 2138.072f, 21.879f },
        { 1413.248f, 2132.334f, 22.399f },
        { 1414.710f, 2127.552f, 22.999f },
        { 1416.464f, 2121.815f, 25.389f },
        { 1418.219f, 2116.077f, 28.809f },
        { 1419.973f, 2110.339f, 31.609f },
        { 1421.727f, 2104.601f, 33.509f },
        { 1424.358f, 2095.994f, 35.809f },
        { 1426.990f, 2087.388f, 37.209f },
        { 1428.744f, 2081.650f, 37.609f },
        { 1427.000f, 2074.000f, 37.132f },
        { 1426.000f, 2061.000f, 34.480f },
        { 1423.000f, 2048.000f, 30.396f },
        { 1422.000f, 2038.000f, 28.465f },
        { 1422.000f, 2024.000f, 26.966f },
        { 1423.000f, 2020.000f, 25.871f },
        { 1425.000f, 2000.000f, 26.076f },
        { 1431.000f, 1986.000f, 26.076f },
        { 1437.000f, 1975.000f, 26.217f },
        { 1440.000f, 1968.000f, 27.063f },
        { 1491.000f, 1917.000f, 35.472f },
        { 1503.000f, 1896.000f, 38.407f },
        { 1503.000f, 1887.000f, 39.031f },
        { 1494.000f, 1878.000f, 37.904f },
        { 1491.000f, 1821.000f, 37.398f },
        { 1487.000f, 1807.000f, 37.345f }
    };

    Position const AcrossTheChasm[] =
    {
        { 1486.000f, 1814.000f, 37.400f },
        { 1502.000f, 1809.000f, 37.380f },
        { 1522.076f, 1805.655f, 37.483f },
        { 1524.736f, 1800.277f, 38.003f },
        { 1526.952f, 1795.795f, 38.603f },
        { 1529.611f, 1790.416f, 40.993f },
        { 1532.271f, 1785.038f, 44.413f },
        { 1534.930f, 1779.659f, 47.213f },
        { 1537.590f, 1774.281f, 49.113f },
        { 1541.579f, 1766.213f, 51.413f },
        { 1545.568f, 1758.145f, 52.813f },
        { 1548.227f, 1752.767f, 53.213f }
    };

    Position const ToTheTomb[] =
    {
        { 1548.227f, 1752.767f, 52.564f },
        { 1557.000f, 1751.000f, 55.141f },
        { 1568.000f, 1749.000f, 60.684f },
        { 1577.000f, 1747.000f, 65.527f },
        { 1586.000f, 1744.000f, 70.723f },
        { 1594.000f, 1738.000f, 75.427f },
        { 1600.000f, 1728.000f, 77.375f },
        { 1612.035f, 1706.058f, 77.443f }
    };

    Position const HordeCrossing[] =
    {
        { 1427.270f, 1776.180f, 34.220f },
        { 1422.500f, 1746.800f, 34.220f },
        { 1432.336f, 1715.508f, 34.470f },
        { 1438.787f, 1709.233f, 35.600f },
        { 1447.389f, 1700.865f, 41.380f },
        { 1455.990f, 1692.498f, 46.150f },
        { 1464.592f, 1684.131f, 49.180f },
        { 1473.194f, 1675.764f, 51.940f },
        { 1475.000f, 1660.000f, 56.400f },
        { 1472.800f, 1611.700f, 71.200f },
        { 1469.800f, 1549.200f, 88.100f },
        { 1467.000f, 1497.000f, 105.200f },
        { 1476.400f, 1487.600f, 110.700f },
        { 1482.000f, 1482.000f, 112.300f },
        { 1503.000f, 1482.000f, 118.400f },
        { 1510.500f, 1489.500f, 123.100f },
        { 1518.000f, 1497.000f, 126.100f },
        { 1527.000f, 1536.000f, 132.300f },
        { 1554.000f, 1556.000f, 144.500f },
        { 1563.000f, 1563.000f, 145.900f }
    };

    ObjectData const BrokenShoreCreatureData[] =
    {
        { NPC_FEL_LORD_KURDUZ, NPC_FEL_LORD_KURDUZ },
        { NPC_FEL_LORD_RAKKAN, NPC_FEL_LORD_RAKKAN },
        { NPC_FEL_LORD_ZARDAK, NPC_FEL_LORD_ZARDAK },
        { NPC_ARGANOTH, NPC_ARGANOTH },
        { NPC_GENN, NPC_GENN },
        { NPC_JAINA, NPC_JAINA },
        { NPC_VARIAN, NPC_VARIAN },
        { NPC_MEKKATORQUE, NPC_MEKKATORQUE },
        { NPC_SYLVANAS, NPC_SYLVANAS },
        { NPC_THRALL, NPC_THRALL },
        { NPC_TIRION, NPC_TIRION },
        { NPC_KROSUS, NPC_KROSUS },
        { NPC_LORD_JARAXXUS, NPC_LORD_JARAXXUS },
        { NPC_BRUTALLUS, NPC_BRUTALLUS },
        { NPC_TICHONDRIUS, NPC_TICHONDRIUS },
        { NPC_GULDAN, NPC_GULDAN },
        { 0, 0 }
    };

    ObjectData const BrokenShoreGameObjectData[] =
    {
        { GO_WRECK, GO_WRECK },
        { 0, 0 }
    };
}

class instance_broken_shore : public InstanceMapScript
{
public:
    instance_broken_shore() : InstanceMapScript("instance_broken_shore", MAP_BROKEN_SHORE) { }

    bool GetScenarioExit(Player const* player, WorldLocation& location) const override
    {
        if (AssaultComplete(player))
            return ExitAtSpellTarget(location, SPELL_RETURN_TO_SKYFIRE);
        if (!OnMission(player))
            return false;

        location.WorldRelocate(0, -8336.25f, 1376.66f, 9.12f, 3.14f);
        return true;
    }

    void OnPlayerLeave(InstanceMap* /*map*/, Player* player) override
    {
        player->RemoveAurasDueToSpell(SPELL_INTRO_SKYBOX);
        player->GetSceneMgr().CancelSceneByPackageId(PACKAGE_TOMB_OF_SARGERAS);
        player->GetSceneMgr().CancelSceneByPackageId(PACKAGE_CANNONBALLS);
        player->GetSceneMgr().CancelSceneByPackageId(PACKAGE_CLIFF);
        player->GetSceneMgr().CancelSceneByPackageId(PACKAGE_BLACK_CITY);
        player->RemoveDynObject(SPELL_STAGE_TWO_SIGHT);
        player->RemoveAurasDueToSpell(SPELL_STAGE_TWO_SIGHT);
    }

    struct instance_broken_shore_InstanceMapScript : public StoryScenario
    {
        explicit instance_broken_shore_InstanceMapScript(InstanceMap* map) : StoryScenario(map)
        {
            LoadObjectData(BrokenShoreCreatureData, BrokenShoreGameObjectData);
        }

        void OnGameObjectCreate(GameObject* object) override
        {
            StoryScenario::OnGameObjectCreate(object);

            // Both bridges use the same invisible collision model. The client
            // builds the surface from the spell visual on the game object.
            if (object->GetEntry() == GO_ICE_BRIDGE)
                object->SetUInt32Value(GAMEOBJECT_SPELL_VISUAL_ID, SPELL_VISUAL_ICE_BRIDGE);
            else if (object->GetEntry() == GO_HORDE_BRIDGE)
                object->SetUInt32Value(GAMEOBJECT_SPELL_VISUAL_ID, SPELL_VISUAL_EARTH_BRIDGE);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            StoryScenario::OnCreatureCreate(creature);
            switch (creature->GetEntry())
            {
                case NPC_DREADHOUND:
                case NPC_LEGIONNAIRE_KURDUZ:
                case NPC_LEGIONNAIRE_RAKKAN:
                case NPC_LEGIONNAIRE_ZARDAK:
                    _beachDemons.insert(creature->GetGUID());
                    break;
                case NPC_KIRIN_TOR_MAGE:
                case NPC_KIRIN_TOR_MAGE_2:
                case NPC_IRONFORGE_CANNONEER:
                case NPC_GILNEAN_GUARD:
                case NPC_GILNEAN_GUARD_2:
                case NPC_GILNEAN_GUARD_3:
                case NPC_GILNEAN_GUARD_4:
                    creature->setActive(true);
                    _troops.insert(creature->GetGUID());
                    break;
                case NPC_GNOMEREGAN_TINKERER:
                case NPC_GNOMEREGAN_TINKERER_2:
                case NPC_STORMWIND_KNIGHT:
                case NPC_STORMWIND_KNIGHT_2:
                    creature->setActive(true);
                    _kingsGuard.insert(creature->GetGUID());
                    break;
                case NPC_ANCHOR_VEHICLE:
                case NPC_ARGANOTH:
                case NPC_GENN:
                case NPC_JAINA:
                case NPC_VARIAN:
                case NPC_MEKKATORQUE:
                case NPC_TIRION:
                case NPC_KROSUS:
                case NPC_GULDAN:
                    creature->setActive(true);
                    break;
                case NPC_SYLVANAS:
                case NPC_THRALL:
                case NPC_BAINE:
                case NPC_VOLJIN:
                case NPC_EARTHEN_RING_SHAMAN:
                case NPC_DARK_RANGER:
                case NPC_DARKSPEAR_HEADHUNTER:
                case NPC_THUNDER_BLUFF_BRAVE:
                    creature->setActive(true);
                    _horde.insert(creature->GetGUID());
                    break;
                case NPC_COMMAND_SHIP:
                    creature->SetReactState(REACT_PASSIVE);
                    if (creature->GetPositionY() > 2200.0f)
                    {
                        creature->setActive(true);
                        _commandShip = creature->GetGUID();
                    }
                    break;
                default:
                    break;
            }

            // The same event can start with a single hero or a full raid.
            // Scale the encounter pool separately from TDB's per-level scaling.
            if (creature->getFaction() == FACTION_LEGION_INVADERS)
            {
                float scale = InvaderHealthScale(instance->GetPlayersCountExceptGMs());
                creature->SetModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT, creature->GetModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT) * scale);
                creature->UpdateMaxHealth();
                creature->SetFullHealth();
                creature->ResetPlayerDamageReq();
            }
        }

        void OnUnitDeath(Unit* unit) override
        {
            if (!_started || !Participant())
                return;

            switch (Step())
            {
                case STORM_THE_BEACH:
                    switch (unit->GetEntry())
                    {
                        case NPC_DREADHOUND:
                        case NPC_LEGIONNAIRE_KURDUZ:
                        case NPC_LEGIONNAIRE_RAKKAN:
                        case NPC_LEGIONNAIRE_ZARDAK:
                            Credit(KILL_DEMON);
                            break;
                        case NPC_FEL_LORD_KURDUZ:
                        case NPC_FEL_LORD_RAKKAN:
                        case NPC_FEL_LORD_ZARDAK:
                            Credit(KILL_FEL_LORD);
                            break;
                        case NPC_ANCHORING_CRYSTAL:
                            BreakAnchor(unit);
                            break;
                        default:
                            break;
                    }
                    break;
                case DEFEAT_COMMANDER:
                    if (unit->GetEntry() == NPC_ARGANOTH)
                    {
                        // There are more demons on the beach than the 33
                        // required. Survivors cannot pursue the party through
                        // the camera pan while players have no control.
                        for (ObjectGuid guid : _beachDemons)
                            if (Creature* demon = instance->GetCreature(guid))
                                if (demon->IsAlive())
                                    demon->DespawnOrUnsummon();
                        _beachDemons.clear();
                        _story.Reset();
                        Dialogue(CONVERSATION_DEFEATED);
                        Credit(KILL_ARGANOTH);
                        _story.ScheduleEvent(EVENT_CLIMB, 23000);
                    }
                    break;
                case DESTROY_THE_PORTAL:
                    if (unit->GetEntry() == NPC_SHIELDED_ANCHOR && unit->IsWithinDist3d(&Portal, 60.0f))
                    {
                        Credit(SHATTER_ANCHOR);
                        if (Step() == RAZE_THE_BLACK_CITY)
                            CollapsePortal(unit);
                    }
                    break;
                case RAZE_THE_BLACK_CITY:
                    if (unit->GetPositionY() < 2380.0f)
                        RazeCity(unit);
                    break;
                case KROSUS:
                    if (unit->GetEntry() == NPC_KROSUS)
                    {
                        _story.Reset();
                        Credit(KILL_KROSUS);
                        Dialogue(CONVERSATION_KROSUS_DIES);
                        _story.ScheduleEvent(EVENT_HORDE_CROSSING, 3500);
                        _story.ScheduleEvent(EVENT_SECOND_BRIDGE, 11687);
                    }
                    break;
                case STOP_GULDAN:
                    if (Creature* guldan = GetCreature(NPC_GULDAN))
                        guldan->AI()->SetGUID(unit->GetGUID(), DATA_DEMON_SLAIN);
                    break;
                default:
                    break;
            }
        }

        void ChargeBeach()
        {
            // Parties can clear the spires in any order. Let the leaders
            // pick up the next surviving Fel Lord once their pack is dead.
            Creature* target = nullptr;
            if (Step() == STORM_THE_BEACH)
            {
                for (uint32 entry : { NPC_FEL_LORD_KURDUZ, NPC_FEL_LORD_RAKKAN, NPC_FEL_LORD_ZARDAK })
                    if (Creature* lord = GetCreature(entry))
                        if (lord->IsAlive())
                        {
                            target = lord;
                            break;
                        }
            }
            else if (Step() == DEFEAT_COMMANDER)
                target = GetCreature(NPC_ARGANOTH);
            else
                return;

            _story.ScheduleEvent(EVENT_CHARGE_BEACH, 2000);
            if (!target || target->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC))
                return;

            auto engage = [](Creature* ally, Creature* enemy)
            {
                if (ally && !ally->GetVictim() && !ally->IsInEvadeMode())
                {
                    ally->SetHomePosition(enemy->GetHomePosition());
                    ally->AI()->AttackStart(enemy);
                }
            };
            engage(GetCreature(NPC_GENN), target);
            engage(GetCreature(NPC_JAINA), target);

            // The leaders tank the Fel Lord while the troops take on the
            // demons around his spire. Don't pull the next pack downhill.
            std::vector<Creature*> defenders;
            if (Step() == STORM_THE_BEACH)
                for (ObjectGuid const& guid : _beachDemons)
                    if (Creature* demon = instance->GetCreature(guid))
                        if (demon->IsAlive() && demon->GetHomePosition().IsInDist(&target->GetHomePosition(), 28.0f))
                            defenders.push_back(demon);

            uint32 index = 0;
            for (ObjectGuid const& guid : _troops)
                engage(instance->GetCreature(guid), defenders.empty() ? target : defenders[index++ % defenders.size()]);
        }

        void BreakAnchor(Unit* unit)
        {
            // Death already unseats the passenger. A missing passenger alone
            // is not proof of a kill (e.g. while a vehicle is being installed).
            TempSummon* crystal = unit->ToTempSummon();
            Creature* anchor = crystal ? crystal->GetSummonerCreatureBase() : nullptr;
            if (!anchor || anchor->GetEntry() != NPC_ANCHOR_VEHICLE)
                return;

            GameObject* spire = FindAnchorObjective(anchor, Step());
            if (!spire || !spire->isSpawned())
                return;

            bool siegeCannon = spire->GetEntry() == GO_SIEGE_CANNON;
            // In the city each crystal counts. The beach requires a whole spire.
            if (siegeCannon)
                Credit(CITY_ONE);

            if (++_crystals[anchor->GetGUID()] != 3)
                return;

            spire->SetGoState(GO_STATE_ACTIVE);
            spire->SetRespawnTime(DAY);
            spire->UpdateObjectVisibility();
            anchor->DespawnOrUnsummon(1000);
            if (siegeCannon)
                return;

            switch (++_spires)
            {
                case 1:
                    Dialogue(CONVERSATION_FIRST_SPIRE);
                    _story.ScheduleEvent(CONVERSATION_ARGANOTH, 8000);
                    break;
                case 2:
                    Dialogue(CONVERSATION_NEXT_SPIRE);
                    _story.ScheduleEvent(CONVERSATION_SECOND_SPIRE, 3000);
                    break;
                case 3:
                    Dialogue(CONVERSATION_LAST_SPIRE);
                    break;
                default:
                    break;
            }
            Credit(DESTROY_SPIRE);
        }

        void OnPreparePlayerEnter(Player* player) override
        {
            if (Step() != THE_BROKEN_SHORE || !OnMission(player) || player->IsGameMaster() || player->GetTransport())
                return;

            if (!_started)
                StartVoyage();

            Transport* ship = instance->GetTransport(_ship);
            WorldSafeLocsEntry const* start = sWorldSafeLocsStore.LookupEntry(4981);
            if (!ship || !start)
                return;

            // The LFG entrance is relative to the moving deck. Relocate
            // before grid insertion so late arrivals start on the same ship.
            float x = start->Loc.X, y = start->Loc.Y, z = start->Loc.Z, o = start->Facing * float(M_PI) / 180.0f;
            player->m_movementInfo.transport.pos.Relocate(x, y, z, o);
            ship->AddPassenger(player);
            ship->CalculatePassengerPosition(x, y, z, &o);
            player->Relocate(x, y, z, o);
        }

        void OnPlayerEnter(Player* player) override
        {
            InstanceScenario* scenario = instance->GetInstanceScenario();
            if (!scenario || !OnMission(player) || player->IsGameMaster())
                return;

            player->CastSpell(player, SPELL_ENTER_SCENARIO, true);
            if (Step() == THE_BROKEN_SHORE)
            {
                if (!_started)
                {
                    _started = true;
                    scenario->OpenMatchmaking(player, 20, 20 * IN_MILLISECONDS);
                    scenario->SetCheckpoint(5021);
                }

                _boarding.insert(player->GetGUID());
            }
            else if (WorldSafeLocsEntry const* checkpoint = scenario->GetCheckpoint())
            {
                // The other players can pass a one-way scene while this
                // character is offline. Only move players left behind it.
                bool missedLanding = player->GetPositionX() < 400.0f;
                bool missedCliff = (Step() == DESTROY_THE_PORTAL || Step() == RAZE_THE_BLACK_CITY) &&
                    (!_cliffArrivals.count(player->GetGUID()) || player->GetPositionX() < 650.0f);
                bool missedChasm = (Step() == KROSUS || Step() == STOP_GULDAN) &&
                    (!_cityArrivals.count(player->GetGUID()) || player->GetPositionX() < 1300.0f);
                if (missedLanding || missedCliff || missedChasm)
                    player->TeleportTo(MAP_BROKEN_SHORE, checkpoint->Loc.X, checkpoint->Loc.Y, checkpoint->Loc.Z,
                        checkpoint->Facing * float(M_PI) / 180.0f);
            }
        }

        void StartVoyage()
        {
            // Transports are also looked up globally when a passenger relogs.
            // Concurrent runs must never share the same ship GUID.
            Transport* ship = sTransportMgr->CreateTransport(GO_BATTLESHIP, sObjectMgr->GetGenerator<HighGuid::Transport>().Generate(), instance);
            if (!ship)
            {
                _approachingBeach = true;
                return;
            }

            _ship = ship->GetGUID();
            ship->SummonPassenger(NPC_ANGELICA, { -3.0f, 1.2f, 5.3f, 3.15f }, TEMPSUMMON_MANUAL_DESPAWN);
            ship->SummonPassenger(NPC_TIDESONG, { -3.0f, -1.2f, 5.3f, 3.15f }, TEMPSUMMON_MANUAL_DESPAWN);

            _voyage.ScheduleEvent(CONVERSATION_INTRO, 5000);
            _voyage.ScheduleEvent(CONVERSATION_GUNS, 20000);
            _voyage.ScheduleEvent(CONVERSATION_IMPACT, 33100);
            // The scene shells land at (80, 2010), just before node 9.
            _voyage.ScheduleEvent(EVENT_INCOMING_FIRE, 70000);
        }

        void ProcessEvent(WorldObject* object, uint32 eventId) override
        {
            if (eventId == EVENT_APPROACH_BEACH && object && object->GetGUID() == _ship)
                _approachingBeach = true;
        }

        void PrepareWreck()
        {
            // At the first shell the wreck is still about 380 yards away.
            // Stream its collision before the movie and the teleport. If it
            // arrives on the teleport ACK the player can fall a deck below.
            instance->LoadGrid(441.2f, 2023.75f);
            if (GameObject* wreck = GetGameObject(GO_WRECK))
            {
                wreck->setActive(true);
                ForParticipants([wreck](Player* player) { player->UpdateVisibilityOf(wreck); });
            }
        }

        void Land()
        {
            _voyage.Reset();
            _boarding.clear();
            if (!GetGameObject(GO_WRECK))
                PrepareWreck();
            ForParticipants([](Player* player)
            {
                player->GetSceneMgr().CancelSceneByPackageId(PACKAGE_CANNONBALLS);
                player->RemoveAurasDueToSpell(SPELL_INTRO_SKYBOX);
                player->CastSpell(player, SPELL_SHIPWRECK, true);
                player->CastSpell(player, SPELL_STAGE_ONE_PORT, true);
            });

            if (Transport* ship = instance->GetTransport(_ship))
            {
                ship->CleanupsBeforeDelete();
                instance->RemoveFromMap(ship, true);
            }
            _ship.Clear();
            Credit(REACH_THE_SHORE);
        }

        void UpdateVoyage(uint32 diff)
        {
            Transport* ship = instance->GetTransport(_ship);
            if (!ship || _approachingBeach)
            {
                Land();
                return;
            }

            if (!_boarding.empty())
            {
                ForParticipants([this](Player* player)
                {
                    if (!player->IsBeingTeleported() && _boarding.erase(player->GetGUID()))
                    {
                        player->CastSpell(player, SPELL_INTRO_SKYBOX, true);
                        player->GetSceneMgr().PlayScene(SCENE_TOMB_OF_SARGERAS);
                    }
                });
            }

            _voyage.Update(diff);
            while (uint32 eventId = _voyage.ExecuteEvent())
            {
                if (eventId == EVENT_INCOMING_FIRE)
                {
                    PrepareWreck();
                    ForParticipants([](Player* player) { player->GetSceneMgr().PlayScene(SCENE_CANNONBALLS); });
                }
                else
                    Dialogue(eventId);
            }
        }

        static void Halt(Creature* leader)
        {
            leader->SetReactState(REACT_PASSIVE);
            leader->CombatStop(true);
            leader->DeleteThreatList();
            leader->GetMotionMaster()->Clear();
            // Cancelling a return home skips HomeMovementGenerator's arrival.
            leader->ClearUnitState(UNIT_STATE_EVADE);
            leader->SetCannotReachTarget(false);
            // A delayed restore of the caster's old facing starts a new,
            // stationary spline and would interrupt the march over the ice.
            leader->DoNotReacquireTarget();
        }

        template<std::size_t N>
        void March(Creature* actor, Position const (&route)[N], float column, float behind = 0.0f)
        {
            if (!actor)
                return;

            // Offset each file perpendicular to the march. A fixed offset
            // on the map would move the outer files off the sides of the ice.
            std::array<Position, N> path;
            for (std::size_t i = 0; i < N; ++i)
            {
                float angle = route[i ? i - 1 : i].GetAngle(route[i + 1 < N ? i + 1 : i]);
                path[i] = route[i];
                path[i].m_positionX -= column * std::sin(angle);
                path[i].m_positionY += column * std::cos(angle);
            }

            // Stop each row behind the leaders. If a rank falls on the
            // ramp, interpolate its height as well as its position.
            std::size_t end = N - 1;
            while (end > 1 && behind > 0.0f)
            {
                Position& to = path[end];
                Position const& from = path[end - 1];
                float distance = from.GetExactDist(to);
                if (distance > behind + 0.1f)
                {
                    float t = behind / distance;
                    to.m_positionX += t * (from.m_positionX - to.m_positionX);
                    to.m_positionY += t * (from.m_positionY - to.m_positionY);
                    to.m_positionZ += t * (from.m_positionZ - to.m_positionZ);
                    break;
                }
                behind = std::max(0.0f, behind - distance);
                --end;
            }

            Halt(actor);
            path[0] = actor->GetPosition();
            actor->SetHomePosition(path[end]);
            SoldierAI::ProtectMarch(actor, true);
            actor->GetMotionMaster()->MoveSmoothPath(SoldierAI::PointMarch, path.data(), end + 1);
        }

        template<std::size_t N>
        void MarchTroops(Position const (&route)[N])
        {
            uint32 index = 0;
            for (ObjectGuid const& guid : _troops)
                if (Creature* soldier = instance->GetCreature(guid))
                {
                    March(soldier, route, 1.5f * (index % 5) - 3.0f, 1.8f * (1 + index / 5));
                    ++index;
                }
        }

        static void Rally(Creature* soldier)
        {
            // Soldiers can still take hits on the march. Discard that
            // threat before they pick targets at their new position, or
            // the Mo'arg at the gateway can pull them back from the scouts.
            // Leave the last ranks' movement splines intact.
            if (soldier->HasReactState(REACT_PASSIVE) && soldier->IsInCombat())
            {
                soldier->CombatStop(true);
                soldier->DeleteThreatList();
            }
            soldier->SetReactState(REACT_AGGRESSIVE);
        }

        void RallyTroops()
        {
            for (ObjectGuid const& guid : _troops)
                if (Creature* soldier = instance->GetCreature(guid))
                    Rally(soldier);
        }

        void PresentCliff(Player* player)
        {
            if (!player->IsAlive() || !OnMission(player) || player->IsBeingTeleported())
                return;

            if (_cliffArrivals.count(player->GetGUID()))
            {
                if (player->GetPositionX() < 650.0f)
                    player->CastSpell(player, SPELL_STAGE_TWO_PORT, true);
            }
            else if (!player->GetSceneMgr().GetActiveSceneCount(PACKAGE_CLIFF))
            {
                player->CombatStopWithPets(true);
                player->CastSpell(player, SPELL_STAGE_TWO_SCENE, true);
            }
        }

        void SetGuidData(uint32 type, ObjectGuid guid) override
        {
            Player* player = ObjectAccessor::GetPlayer(instance, guid);
            if (!player || !player->IsAlive() || !OnMission(player))
                return;

            if (type == DATA_CITY_ARRIVAL && _showingCity && _cityArrivals.insert(guid).second)
            {
                player->CastSpell(player, SPELL_STAGE_THREE_PORT, true);
                if (!_atChasm)
                    ReachChasm();
                return;
            }

            // One player may have skipped the pan and reached Varian before
            // the others have received their scene's teleport trigger.
            if (type == DATA_CLIFF_ARRIVAL && (_showingCliff || _descending) && _cliffArrivals.insert(guid).second)
            {
                player->CastSpell(player, SPELL_STAGE_TWO_PORT, true);
                if (!_descending)
                {
                    _descending = true;
                    _story.ScheduleEvent(EVENT_DESCEND, 2000);
                }
            }
        }

        void ReachVarian(Player* player)
        {
            _story.Reset();
            _showingCliff = false;
            instance->GetInstanceScenario()->SetCheckpoint(5024);
            Credit(LOCATE_VARIAN, player);
            Dialogue(CONVERSATION_PORTAL);
            _story.ScheduleEvent(CONVERSATION_ANCHORS, 36000);
            _story.ScheduleEvent(EVENT_REINFORCEMENTS, 18000);

            _troops.insert(_kingsGuard.begin(), _kingsGuard.end());
            RallyTroops();
            for (uint32 entry : { NPC_JAINA, NPC_GENN, NPC_VARIAN, NPC_MEKKATORQUE })
                if (Creature* hero = GetCreature(entry))
                {
                    Rally(hero);
                    if (Creature* enemy = hero->FindNearestCreature(NPC_MOARG_PAINBRINGER, 60.0f))
                        hero->AI()->AttackStart(enemy);
                }
        }

        void SendReinforcement()
        {
            if (Step() != DESTROY_THE_PORTAL)
                return;

            Creature* moarg = instance->GetCreature(_reinforcement);
            if (!moarg || !moarg->IsAlive())
            {
                if (Creature* varian = GetCreature(NPC_VARIAN))
                    if (Creature* enemy = varian->SummonCreature(NPC_MOARG_PAINBRINGER, Portal, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5000))
                    {
                        _reinforcement = enemy->GetGUID();
                        enemy->AI()->AttackStart(varian);
                    }
            }
            _story.ScheduleEvent(EVENT_REINFORCEMENTS, 20000);
        }

        void CollapsePortal(Unit* lastAnchor)
        {
            _story.Reset();
            if (Creature* focus = lastAnchor->FindNearestCreature(NPC_PORTAL_FOCUS, 65.0f))
                focus->CastSpell(focus, SPELL_PORTAL_DESPAWN, true);

            if (GameObject* portal = lastAnchor->FindNearestGameObject(GO_LEGION_GATEWAY, 65.0f))
            {
                portal->SetRespawnTime(DAY);
                portal->UpdateObjectVisibility();
            }

            Dialogue(CONVERSATION_REGROUP);
            _story.ScheduleEvent(EVENT_TO_THE_CRUSADE, 39500);
            _story.ScheduleEvent(EVENT_RESCUE, 62000);
        }

        void SetData(uint32 type, uint32 value) override
        {
            if (type == DATA_PRISONER_RESCUED)
            {
                if (Step() == RAZE_THE_BLACK_CITY)
                    Credit(CITY_TWO);
            }
            else if (type == DATA_DEFEND_BANK && Step() == KROSUS)
                RallyTroops();
            else if (type == DATA_EXTRACT_SURVIVORS && Step() == STOP_GULDAN && _confronted)
            {
                Credit(CONFRONT_GULDAN);
                if (!instance->GetInstanceScenario()->IsComplete())
                    return;

                ForParticipants([](Player* player)
                {
                    // The spell shares credit with party members, but each
                    // viewer must get their own movie and transfer.
                    if (!OnMission(player) && !AssaultComplete(player))
                        return;

                    if (!player->IsAlive())
                    {
                        player->ResurrectPlayer(1.0f);
                        player->SpawnCorpseBones();
                    }
                    player->ExitVehicle();
                    player->CombatStopWithPets(true);
                    player->CastSpell(player, SPELL_BROKEN_SHORE_END, true);
                });
            }
            else
                StoryScenario::SetData(type, value);
        }

        void RazeCity(Unit* unit)
        {
            // CriteriaTreeXEffect links the targets to the four weighted
            // children of tree 42770 (42771, 49627, 49628 and 49629).
            switch (unit->GetEntry())
            {
                case NPC_ANCHORING_CRYSTAL:
                    BreakAnchor(unit);
                    break;
                case NPC_SHIELDED_ANCHOR:
                    for (uint32 entry : { GO_PORTAL_ONE, GO_PORTAL_TWO, GO_PORTAL_THREE, GO_PORTAL_FOUR })
                        if (GameObject* portal = unit->FindNearestGameObject(entry, 18.0f))
                        {
                            portal->SetGoState(GO_STATE_ACTIVE);
                            portal->SetRespawnTime(DAY);
                            portal->UpdateObjectVisibility();
                            break;
                        }
                    Credit(CITY_TWO);
                    break;
                case NPC_FELGUARD_INVADER:
                case NPC_FELFIRE_IMP:
                case NPC_WRATHGUARD_DREADBLADE:
                case NPC_BURNING_TERRORHOUND:
                case NPC_FELSLAG_IMP:
                case NPC_GRINNING_SHADOWSTALKER:
                case NPC_EREDAR_CHAOS_GUARD:
                    Credit(CITY_ONE);
                    break;
                case NPC_LIVING_FELBLAZE:
                case NPC_DARK_WORSHIPPER:
                case NPC_SHADOWSWORN_HARBINGER:
                case NPC_SOULBOUND_DESTRUCTOR:
                    Credit(CITY_TWO);
                    break;
                case NPC_ENSLAVED_DAWNBRINGER:
                case NPC_CITY_PAINBRINGER:
                case NPC_MOTHER_VIRILA:
                case NPC_BURNING_SENTRY:
                    Credit(CITY_FIVE);
                    break;
                case NPC_BAELINAR:
                case NPC_ANOSTRONOTH:
                case NPC_VARUDIS:
                case NPC_MALIFICUS:
                case NPC_FEL_LORD_ZARNOZ:
                case NPC_FEL_LORD_RAKAZ:
                case NPC_FEL_LORD_DUKAZ:
                case NPC_INFERNAL_SIEGEBREAKER:
                    Credit(CITY_TEN);
                    break;
                default:
                    break;
            }
        }

        void FreeScouts()
        {
            instance->GetInstanceScenario()->SetCheckpoint(5025);
            if (Creature* varian = GetCreature(NPC_VARIAN))
            {
                std::list<GameObject*> cages;
                varian->GetGameObjectListWithEntryInGrid(cages, GO_LEGION_CAGE_PATH, 50.0f);
                for (GameObject* cage : cages)
                    cage->AI()->DoAction(ACTION_RESCUE);
            }

            Dialogue(CONVERSATION_CRUSADE);
            RallyTroops();
            for (uint32 entry : { NPC_VARIAN, NPC_JAINA, NPC_GENN, NPC_MEKKATORQUE })
                if (Creature* leader = GetCreature(entry))
                    Rally(leader);
        }

        void PresentCity(Player* player)
        {
            if (!player->IsAlive() || !OnMission(player) || player->IsBeingTeleported() ||
                player->GetSceneMgr().GetActiveSceneCount(PACKAGE_BLACK_CITY))
                return;

            if (_cityArrivals.count(player->GetGUID()))
            {
                // A death before crossing the bridge still releases at 5025.
                if (player->IsWithinDist3d(1094.9f, 2350.73f, 19.96f, 5.0f))
                    player->CastSpell(player, SPELL_STAGE_THREE_PORT, true);
                return;
            }

            player->ExitVehicle();
            player->CombatStopWithPets(true);
            player->CastSpell(player, SPELL_STAGE_THREE_SCENE, true);
        }

        void ReachChasm()
        {
            _atChasm = true;
            instance->LoadGrid(1411.5f, 2138.0f);
            instance->LoadGrid(1494.6f, 1750.5f);
            instance->LoadGrid(1427.3f, 1776.2f);
            uint32 rank = 0;
            for (uint32 entry : { NPC_JAINA, NPC_MEKKATORQUE, NPC_VARIAN, NPC_GENN })
                if (Creature* leader = GetCreature(entry))
                {
                    Halt(leader);
                    Position start(1409.0f + rank * 2.0f, 2143.0f + rank, 21.8f, 5.0f);
                    leader->SetHomePosition(start);
                    leader->NearTeleportTo(start);
                    ++rank;
                }

            rank = 0;
            for (ObjectGuid const& guid : _troops)
                if (Creature* soldier = instance->GetCreature(guid))
                {
                    Halt(soldier);
                    Position start(1407.0f + (rank % 6) * 1.5f, 2148.0f + (rank / 6) * 1.5f, 21.8f, 5.0f);
                    soldier->SetHomePosition(start);
                    soldier->NearTeleportTo(start);
                    ++rank;
                }

            if (Creature* guldan = GetCreature(NPC_GULDAN))
                if (Creature* tirion = GetCreature(NPC_TIRION))
                    guldan->CastSpell(tirion, SPELL_FEL_CHAINS, true);

            _story.ScheduleEvent(EVENT_MEKKATORQUE, 3200);
            _story.ScheduleEvent(EVENT_FREEZE, 5200);
            _story.ScheduleEvent(EVENT_BRIDGE, 11200);
            _story.ScheduleEvent(EVENT_TO_TIRION, 14200);
        }

        void CreateBridge(Position const& location)
        {
            if (Creature* jaina = GetCreature(NPC_JAINA))
            {
                jaina->RemoveAurasDueToSpell(SPELL_SUMMON_ICE);
                jaina->SummonGameObject(GO_ICE_BRIDGE, location,
                    QuaternionData::fromEulerAnglesZYX(location.GetOrientation(), 0.0f, 0.0f), DAY);
            }
        }

        void FindTirion(Player* player)
        {
            if (!player->IsAlive() || !_cityArrivals.count(player->GetGUID()))
                return;

            if (player->GetPositionY() < 2078.0f && player->GetPositionZ() > 18.0f)
                instance->GetInstanceScenario()->SetCheckpoint(5026);

            if (!player->IsWithinDist3d(1485.0f, 1815.0f, 37.34f, 37.0f))
                return;

            if (Creature* krosus = GetCreature(NPC_KROSUS))
            {
                Credit(LOCATE_TIRION, player);
                Dialogue(CONVERSATION_THE_HIGHLORD);
                krosus->AI()->DoAction(ACTION_TIRION);
            }
        }

        void ApproachTomb()
        {
            March(GetCreature(NPC_VARIAN), ToTheTomb, 0.0f);
            March(GetCreature(NPC_JAINA), ToTheTomb, 1.5f);
            March(GetCreature(NPC_GENN), ToTheTomb, -1.5f);
            March(GetCreature(NPC_MEKKATORQUE), ToTheTomb, 3.0f);
            MarchTroops(ToTheTomb);
            _story.ScheduleEvent(EVENT_READY_TO_FIGHT, 13000);
        }

        void UpdateTomb(Player* player)
        {
            if (!player->IsAlive() || !OnMission(player))
                return;

            if (Creature* guldan = GetCreature(NPC_GULDAN))
            {
                // The portal remains lethal during both waves. Keep the
                // boundary inside the nearest attacker spawn (16.6 yards).
                if (player->IsInDist(guldan, 15.0f))
                {
                    player->CastSpell(player, SPELL_GAZE_OF_SARGERAS, true);
                    guldan->Whisper(123033, player, true);
                    return;
                }

                if (_confronted || !player->IsWithinDist3d(1612.04f, 1706.06f, 77.56f, 48.0f))
                    return;

                _confronted = true;
                RallyTroops();
                for (uint32 entry : { NPC_VARIAN, NPC_JAINA, NPC_GENN, NPC_MEKKATORQUE })
                    if (Creature* leader = GetCreature(entry))
                        Rally(leader);
                guldan->AI()->DoAction(ACTION_CONFRONT_GULDAN);
            }
        }

        void HandleStoryEvent(uint32 eventId)
        {
            switch (eventId)
            {
                case EVENT_CHARGE_BEACH:
                    ChargeBeach();
                    break;
                case EVENT_CLIMB:
                    March(GetCreature(NPC_GENN), UpTheHill, 0.0f);
                    March(GetCreature(NPC_JAINA), UpTheHill, 2.0f);
                    MarchTroops(UpTheHill);
                    _story.ScheduleEvent(CONVERSATION_CLIFF, 38000);
                    _story.ScheduleEvent(EVENT_CLIFF_SCENE, 67000);
                    break;
                case EVENT_CLIFF_SCENE:
                    _showingCliff = true;
                    instance->LoadGrid(1075.81f, 2291.56f); // Command ship above the descent
                    instance->LoadGrid(King.GetPositionX(), King.GetPositionY());
                    break;
                case EVENT_DESCEND:
                    Dialogue(CONVERSATION_ADVANCE);
                    March(GetCreature(NPC_GENN), DownToVarian, 0.0f);
                    March(GetCreature(NPC_JAINA), DownToVarian, 2.0f);
                    MarchTroops(DownToVarian);
                    _story.ScheduleEvent(EVENT_BOMBARDMENT, 3000);
                    break;
                case EVENT_BOMBARDMENT:
                    if (Creature* ship = instance->GetCreature(_commandShip))
                    {
                        // One shot per volley, even in a full raid. Snapshot the
                        // impact point so the player can run out of the blast.
                        Player* target = nullptr;
                        uint32 count = 0;
                        ForParticipants([&](Player* player)
                        {
                            if (player->IsAlive() && OnMission(player) && player->IsWithinDist3d(950.0f, 2325.0f, 45.0f, 140.0f))
                                if (urand(1, ++count) == 1)
                                    target = player;
                        });

                        Position const& impact = target ? target->GetPosition() : DownToVarian[urand(4, 16)];
                        ship->CastSpell(impact.GetPositionX(), impact.GetPositionY(), impact.GetPositionZ(), SPELL_FEL_ARTILLERY, true);
                    }

                    _story.ScheduleEvent(EVENT_BOMBARDMENT, 6000);
                    break;
                case EVENT_REINFORCEMENTS:
                    SendReinforcement();
                    break;
                case EVENT_TO_THE_CRUSADE:
                    March(GetCreature(NPC_VARIAN), ToTheCrusade, 0.0f);
                    March(GetCreature(NPC_JAINA), ToTheCrusade, 2.0f);
                    March(GetCreature(NPC_GENN), ToTheCrusade, -2.0f);
                    March(GetCreature(NPC_MEKKATORQUE), ToTheCrusade, 4.0f);
                    MarchTroops(ToTheCrusade);
                    break;
                case EVENT_RESCUE:
                    FreeScouts();
                    break;
                case EVENT_MEKKATORQUE:
                    if (Creature* mekkatorque = GetCreature(NPC_MEKKATORQUE))
                        mekkatorque->Say(99233);
                    break;
                case EVENT_FREEZE:
                    if (Creature* jaina = GetCreature(NPC_JAINA))
                    {
                        jaina->Say(99234);
                        jaina->CastSpell(jaina, SPELL_SUMMON_ICE, true);
                    }
                    break;
                case EVENT_BRIDGE:
                    CreateBridge({ 1420.85f, 2107.47f, 21.659f, 1.8675f });
                    break;
                case EVENT_TO_TIRION:
                    March(GetCreature(NPC_VARIAN), ToTheHighlord, 0.0f);
                    March(GetCreature(NPC_JAINA), ToTheHighlord, 1.5f);
                    March(GetCreature(NPC_GENN), ToTheHighlord, -1.5f);
                    March(GetCreature(NPC_MEKKATORQUE), ToTheHighlord, 3.0f);
                    MarchTroops(ToTheHighlord);
                    break;
                case EVENT_SECOND_BRIDGE:
                    if (Creature* jaina = GetCreature(NPC_JAINA))
                    {
                        jaina->SetFacingTo(5.17f);
                        jaina->CastSpell(jaina, SPELL_SUMMON_ICE, true);
                    }
                    _story.ScheduleEvent(EVENT_CROSS_THE_CHASM, 6000);
                    break;
                case EVENT_HORDE_CROSSING:
                {
                    if (Creature* thrall = GetCreature(NPC_THRALL))
                        thrall->SummonGameObject(GO_HORDE_BRIDGE, 1453.84f, 1694.59f, 34.25f, 2.37f,
                            QuaternionData::fromEulerAnglesZYX(2.37f, 0.0f, 0.0f), DAY);
                    uint32 index = 0;
                    for (ObjectGuid const& guid : _horde)
                    {
                        March(instance->GetCreature(guid), HordeCrossing, 1.5f * (index % 5) - 3.0f, 2.0f * (index / 5));
                        ++index;
                    }
                    _story.ScheduleEvent(EVENT_DEFEND_RIDGE, 67500);
                    break;
                }
                case EVENT_DEFEND_RIDGE:
                {
                    // The Horde is fighting on higher ground. These deaths
                    // must never count towards the Alliance's two waves.
                    for (ObjectGuid const& guid : _horde)
                        if (Creature* guard = instance->GetCreature(guid))
                            Rally(guard);
                    std::list<TempSummon*> flank;
                    instance->SummonCreatureGroup(8, &flank);
                    if (Creature* sylvanas = GetCreature(NPC_SYLVANAS))
                        for (TempSummon* demon : flank)
                            demon->AI()->AttackStart(sylvanas);
                    break;
                }
                case EVENT_CROSS_THE_CHASM:
                    CreateBridge({ 1536.26f, 1776.97f, 37.263f, 2.03f });
                    March(GetCreature(NPC_VARIAN), AcrossTheChasm, 0.0f);
                    March(GetCreature(NPC_JAINA), AcrossTheChasm, 1.5f);
                    March(GetCreature(NPC_GENN), AcrossTheChasm, -1.5f);
                    March(GetCreature(NPC_MEKKATORQUE), AcrossTheChasm, 3.0f);
                    MarchTroops(AcrossTheChasm);
                    _story.ScheduleEvent(EVENT_RIDGE, 20500);
                    break;
                case EVENT_RIDGE:
                    Dialogue(CONVERSATION_THE_RIDGE);
                    _story.ScheduleEvent(EVENT_APPROACH_TOMB, 13839);
                    break;
                case EVENT_APPROACH_TOMB:
                    ApproachTomb();
                    break;
                case EVENT_READY_TO_FIGHT:
                    _atTomb = true;
                    instance->GetInstanceScenario()->SetCheckpoint(5027);
                    break;
                default:
                    Dialogue(eventId);
                    break;
            }
        }

        void Update(uint32 diff) override
        {
            if (!_started || !Participant())
                return;

            if (Step() == THE_BROKEN_SHORE)
            {
                UpdateVoyage(diff);
                return;
            }

            _story.Update(diff);
            while (uint32 eventId = _story.ExecuteEvent())
                HandleStoryEvent(eventId);

            switch (Step())
            {
                case STORM_THE_BEACH:
                    if (!_explained && !Participant()->GetMovie())
                    {
                        _explained = true;
                        _story.ScheduleEvent(EVENT_CHARGE_BEACH, 8000);
                        _story.ScheduleEvent(CONVERSATION_CRYSTALS, 19000);
                    }
                    break;
                case DEFEAT_COMMANDER:
                    if (!_landing)
                        if (Creature* arganoth = GetCreature(NPC_ARGANOTH))
                        {
                            _landing = true;
                            arganoth->AI()->DoAction(ACTION_LAND);
                        }
                    break;
                case FIND_VARIAN:
                    if (_showingCliff)
                        ForParticipants([this](Player* player) { PresentCliff(player); });
                    if (_descending)
                        ForParticipants([this](Player* player)
                        {
                            if (Step() == FIND_VARIAN && player->IsAlive() && player->IsWithinDist3d(&King, 30.0f))
                                ReachVarian(player);
                        });
                    break;
                case THE_HIGHLORD:
                    if (!_showingCity)
                    {
                        _story.Reset();
                        _showingCity = true;
                        instance->GetInstanceScenario()->SetCheckpoint(5025);
                    }
                    ForParticipants([this](Player* player)
                    {
                        PresentCity(player);
                        if (_atChasm && Step() == THE_HIGHLORD)
                            FindTirion(player);
                    });
                    break;
                case STOP_GULDAN:
                    if (_atTomb)
                        ForParticipants([this](Player* player) { UpdateTomb(player); });
                    break;
                default:
                    break;
            }
        }

    private:
        bool _started = false;
        bool _approachingBeach = false;
        ObjectGuid _ship;
        GuidUnorderedSet _boarding;
        EventMap _voyage;
        EventMap _story;
        std::map<ObjectGuid, uint8> _crystals;
        uint8 _spires = 0;
        bool _explained = false;
        bool _landing = false;
        bool _showingCliff = false;
        bool _descending = false;
        GuidUnorderedSet _beachDemons;
        GuidSet _troops;
        GuidSet _kingsGuard;
        GuidUnorderedSet _horde;
        GuidUnorderedSet _cliffArrivals;
        bool _showingCity = false;
        bool _atChasm = false;
        bool _atTomb = false;
        bool _confronted = false;
        GuidUnorderedSet _cityArrivals;
        ObjectGuid _commandShip;
        ObjectGuid _reinforcement;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_broken_shore_InstanceMapScript(map);
    }
};

// The Fallen Lion

namespace
{
    enum Flight : uint32
    {
        NPC_GILNEAN_GRYPHON  = 100696,
        NPC_PLAYER_GRYPHON   = 101677,
        NPC_TESS_GRYPHON     = 101816,
        NPC_TESS             = 101820,
        NPC_LORNA            = 101822,
        SPELL_FLY_IN         = 200569,
        SPELL_RIDE           = 125684,
        SPELL_APPROACH_KEEP  = 220598,
        POINT_STORMWIND_KEEP = 1
    };

    enum Funeral : uint32
    {
        ITEM_LETTER_TO_ANDUIN   = 132251,
        NPC_FUNERAL_MURADIN     = 100454,
        SPELL_MOURNING          = 199400,
        SPELL_THE_FALLEN_LION   = 227899,
        SPELL_DELIVER_LETTER    = 197794,
        SPELL_LISTENING         = 202552,
        SPELL_HEARD_THE_COUNCIL = 198244,
        SPELL_JACE_ARRIVES      = 200891,
        CONVERSATION_COUNCIL    = 787,
        CONVERSATION_ILLIDARI   = 3053,
        GOSSIP_ANDUIN           = 19075
    };

    bool CanDeliverLetter(Player const* player)
    {
        return player->GetQuestStatus(QUEST_THE_FALLEN_LION) == QUEST_STATUS_INCOMPLETE &&
            !player->HasAura(SPELL_LISTENING) && player->IsAlive();
    }

    Position const FlightToKeep[] =
    {
        { -8386.34f, 1351.83f, 136.35f },
        { -8387.71f, 1331.25f, 136.949f },
        { -8388.00f, 1276.64f, 136.949f },
        { -8394.79f, 1234.05f, 136.949f },
        { -8422.32f, 1168.42f, 136.949f },
        { -8454.29f, 1049.01f, 136.949f },
        { -8507.18f, 983.802f, 136.949f },
        { -8544.52f, 931.611f, 142.362f },
        { -8573.88f, 895.201f, 136.949f },
        { -8601.33f, 858.684f, 136.949f },
        { -8630.59f, 817.844f, 136.949f },
        { -8634.53f, 789.677f, 136.949f },
        { -8653.88f, 752.198f, 140.626f },
        { -8689.17f, 716.826f, 142.876f },
        { -8697.11f, 660.427f, 136.949f },
        { -8696.37f, 587.007f, 136.949f },
        { -8640.24f, 551.757f, 136.949f },
        { -8583.79f, 509.368f, 123.235f },
        { -8541.48f, 459.236f, 108.580f }
    };
}

// Each cast produces three personal mounts. Only the centre one carries
// the player. Other players on deck can start their own escort immediately.
struct npc_fallen_lion_gryphon : public ScriptedAI
{
    explicit npc_fallen_lion_gryphon(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetDisableGravity(true);
        me->SetCanFly(true);
    }

    void OnCharmed(bool /*apply*/) override { }

    void IsSummonedBy(Unit* summoner) override
    {
        Player* player = summoner->ToPlayer();
        if (!player || player->GetQuestStatus(QUEST_THE_FALLEN_LION) != QUEST_STATUS_INCOMPLETE || !me->GetVehicleKit())
        {
            me->DespawnOrUnsummon(100);
            return;
        }

        me->setFaction(player->getFaction());
        if (me->GetEntry() == NPC_PLAYER_GRYPHON)
            player->CastSpell(me, SPELL_RIDE, true);
        else if (TempSummon* escort = player->SummonCreature(me->GetEntry() == NPC_TESS_GRYPHON ? NPC_TESS : NPC_LORNA,
            me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 90000, 0, true))
            escort->EnterVehicle(me);
    }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        if (!apply)
        {
            if (Player* player = passenger->ToPlayer())
                player->RemoveAurasDueToSpell(SPELL_FLY_IN);
            else if (Creature* escort = passenger->ToCreature())
                escort->DespawnOrUnsummon(500);
            me->DespawnOrUnsummon(1000);
            return;
        }

        if (Player* player = passenger->ToPlayer())
            player->KilledMonsterCredit(NPC_GILNEAN_GRYPHON);

        _takeOff = 700;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_takeOff)
        {
            if (_takeOff > diff)
            {
                _takeOff -= diff;
                return;
            }

            _takeOff = 0;
            if (!me->GetVehicleKit()->GetPassenger(0))
                return;

            float side = me->GetEntry() == NPC_PLAYER_GRYPHON ? 0.0f : me->GetEntry() == NPC_TESS_GRYPHON ? -4.0f : 4.0f;
            std::array<Position, std::size(FlightToKeep)> path;
            std::copy(std::begin(FlightToKeep), std::end(FlightToKeep), path.begin());
            for (Position& waypoint : path)
                waypoint.m_positionX += side;
            path.front() = me->GetPosition();
            me->SetSpeed(MOVE_FLIGHT, 28.0f);
            me->SetSpeed(MOVE_RUN, 28.0f);
            me->GetMotionMaster()->MoveSmoothPath(POINT_STORMWIND_KEEP, path.data(), path.size(), false, true);
            _approaching = me->GetEntry() == NPC_PLAYER_GRYPHON;
        }

        if (_approaching && me->IsWithinDist3d(std::end(FlightToKeep) - 1, 180.0f))
        {
            _approaching = false;
            if (Unit* passenger = me->GetVehicleKit()->GetPassenger(0))
                passenger->CastSpell(passenger, SPELL_APPROACH_KEEP, true);
        }
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == EFFECT_MOTION_TYPE && point == POINT_STORMWIND_KEEP)
            me->GetVehicleKit()->RemoveAllPassengers();
    }

private:
    uint32 _takeOff = 0;
    bool _approaching = false;
};

class npc_fallen_lion_anduin : public CreatureScript
{
public:
    npc_fallen_lion_anduin() : CreatureScript("npc_fallen_lion_anduin") { }

    struct npc_fallen_lion_anduinAI : public ScriptedAI
    {
        explicit npc_fallen_lion_anduinAI(Creature* creature) : ScriptedAI(creature) { }

        void MoveInLineOfSight(Unit* who) override
        {
            Player* player = who->ToPlayer();
            if (player && me->IsWithinDistInMap(player, 45.0f) && CanDeliverLetter(player) &&
                !player->GetReqKillOrCastCurrentCount(QUEST_THE_FALLEN_LION, NPC_FUNERAL_MURADIN))
                player->CastSpell(player, SPELL_MOURNING, true);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_fallen_lion_anduinAI(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        player->PrepareQuestMenu(creature->GetGUID());
        if (CanDeliverLetter(player))
            AddGossipItemFor(player, GOSSIP_ANDUIN, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, player->GetGossipTextId(creature), creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action != GOSSIP_ACTION_INFO_DEF || !CanDeliverLetter(player))
            return true;

        // The handover consumes the letter before Anduin speaks. Restore
        // the source item if a previous handover was interrupted.
        if (!player->HasItemCount(ITEM_LETTER_TO_ANDUIN) &&
            !player->GiveQuestSourceItem(sObjectMgr->GetQuestTemplate(QUEST_THE_FALLEN_LION)))
            return true;

        player->CastSpell(player, SPELL_DELIVER_LETTER, true);
        return true;
    }
};

// The listening aura belongs to the player. Walking away, abandoning the
// quest or disconnecting cannot advance another visitor's conversation.
class spell_fallen_lion_listening : public AuraScript
{
    PrepareAuraScript(spell_fallen_lion_listening);

    void OnApply(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player || !player->IsInWorld())
            return;

        Conversation* council = Conversation::CreateConversation(CONVERSATION_COUNCIL, player, player->GetPosition(), { player->GetGUID() });
        if (!council)
        {
            Remove();
            return;
        }

        SetMaxDuration(council->GetDuration());
        SetDuration(council->GetDuration());
        player->CastSpell(player, SPELL_THE_FALLEN_LION, true);
    }

    void OnRemove(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player || !player->IsInWorld())
            return;

        player->RemoveAurasDueToSpell(SPELL_THE_FALLEN_LION);
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE && player->IsAlive() &&
            player->GetMapId() == 0 && player->IsWithinDist3d(-8362.45f, 231.27f, 156.99f, 45.0f) &&
            player->GetQuestStatus(QUEST_THE_FALLEN_LION) == QUEST_STATUS_INCOMPLETE)
            player->CastSpell(player, SPELL_HEARD_THE_COUNCIL, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_fallen_lion_listening::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_fallen_lion_listening::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

struct npc_fallen_lion_jace : public ScriptedAI
{
    explicit npc_fallen_lion_jace(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (Player* player = summoner->ToPlayer())
        {
            Conversation::CreateConversation(CONVERSATION_ILLIDARI, player, player->GetPosition(), { player->GetGUID() });
            me->SetWalk(true);
            me->GetMotionMaster()->MovePoint(1, -8369.70f, 240.366f, 155.315f, false);
        }
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == POINT_MOTION_TYPE && point == 1)
            me->SetFacingTo(5.39821f);
    }
};

// The reward spell summons Jace walking in. Replace him with the persistent
// questgiver when the personal summon ends, including after a reconnect.
class spell_fallen_lion_jace : public AuraScript
{
    PrepareAuraScript(spell_fallen_lion_jace);

    void OnRemove(AuraEffect const* /*effect*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTarget()->IsInWorld())
            PhasingHandler::OnConditionChange(GetTarget());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_fallen_lion_jace::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class player_fallen_lion : public PlayerScript
{
public:
    player_fallen_lion() : PlayerScript("player_fallen_lion") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        player->RemoveAurasDueToSpell(SPELL_FLY_IN);
        player->RemoveAurasDueToSpell(SPELL_LISTENING);
        player->RemoveAurasDueToSpell(SPELL_THE_FALLEN_LION);
        player->RemoveAurasDueToSpell(SPELL_JACE_ARRIVES);
    }

    void OnQuestStatusChange(Player* player, uint32 id) override
    {
        if (id == QUEST_THE_FALLEN_LION && player->GetQuestStatus(id) == QUEST_STATUS_NONE)
            player->RemoveAurasDueToSpell(SPELL_LISTENING);
    }
};

// Demons Among Us and Illidari Allies

namespace
{
    enum StormwindAttack : uint32
    {
        NPC_ROYAL_GUARD              = 100449,
        NPC_MALFURION                = 100977,
        NPC_MOIRA                    = 100979,
        NPC_TYRANDE                  = 100980,
        NPC_VELEN                    = 100981,
        NPC_FELBLADE_ASSASSIN        = 100993,
        NPC_JACE                     = 101055,
        NPC_DEFENDER_MURADIN         = 102554,
        CREDIT_LEARN_ABOUT_DEMONS    = 111585,

        SPELL_DEMON_ATTACK           = 225500,
        SPELL_MOONFIRE               = 15798,
        SPELL_MIND_BLAST             = 84825,
        SPELL_DEFENDER_SHOOT         = 224681,
        SPELL_HOLY_SMITE             = 9734,
        SPELL_BLADE_DANCE            = 222938,
        SPELL_STORM_BOLT             = 84831,

        GOSSIP_JACE                  = 19134,
        SAY_REVEAL_THE_ENEMY         = 122115,
        SAY_YOUR_SOUL_WILL_BURN      = 101191,
        SAY_THIS_WORLD_WILL_PERISH   = 101192,
        SAY_WE_ARE_INFINITE          = 101193,
        CONVERSATION_ILLIDARI_ALLIES = 3256
    };

    bool CanRevealDemons(Player const* player)
    {
        return player->GetQuestStatus(QUEST_DEMONS_AMONG_US) == QUEST_STATUS_INCOMPLETE &&
            !player->GetReqKillOrCastCurrentCount(QUEST_DEMONS_AMONG_US, CREDIT_LEARN_ABOUT_DEMONS) &&
            !player->HasAura(SPELL_DEMON_ATTACK);
    }
}

class npc_demons_among_us_jace : public CreatureScript
{
public:
    npc_demons_among_us_jace() : CreatureScript("npc_demons_among_us_jace") { }

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_DEMONS_AMONG_US)
            creature->Say(SAY_REVEAL_THE_ENEMY, player);
        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        player->PrepareQuestMenu(creature->GetGUID());
        if (CanRevealDemons(player))
            AddGossipItemFor(player, GOSSIP_JACE, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, player->GetGossipTextId(creature), creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && CanRevealDemons(player))
            player->CastSpell(player, SPELL_DEMON_ATTACK, true);
        return true;
    }
};

class scene_demons_among_us : public SceneScript
{
public:
    scene_demons_among_us() : SceneScript("scene_demons_among_us") { }

    void OnSceneComplete(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/) override
    {
        Reveal(player);
    }

    void OnSceneCancel(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/) override
    {
        Reveal(player);
    }

private:
    static void Reveal(Player* player)
    {
        if (!CanRevealDemons(player) || !player->IsAlive() || player->GetMapId() != 0 ||
            !player->IsWithinDist3d(-8369.70f, 240.366f, 155.315f, 40.0f))
            return;

        // The scene runs on one client. Other party members must still
        // be able to speak to Jace and see the reveal themselves.
        player->KilledMonsterCredit(CREDIT_LEARN_ABOUT_DEMONS);
        PhasingHandler::OnConditionChange(player);
    }
};

struct npc_stormwind_felblade_assassin : public ScriptedAI
{
    explicit npc_stormwind_felblade_assassin(Creature* creature) : ScriptedAI(creature) { }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        // Keep an untapped assassin fighting the guards until a player
        // intervenes, even if the Keep has been loaded for some time.
        if (!attacker || !attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
        {
            if (me->HealthBelowPctDamaged(30, damage))
                damage = 0;
            return;
        }

        if (!me->GetVictim() || !me->GetVictim()->IsControlledByPlayer())
        {
            if (roll_chance_i(20))
                me->Say(SAY_YOUR_SOUL_WILL_BURN, attacker);
            AttackStart(attacker);
        }
    }

    void JustDied(Unit* killer) override
    {
        if (roll_chance_i(25))
            me->Say(urand(0, 1) ? SAY_THIS_WORLD_WILL_PERISH : SAY_WE_ARE_INFINITE, killer);
    }
};

struct npc_stormwind_keep_defender : public ScriptedAI
{
    explicit npc_stormwind_keep_defender(Creature* creature) : ScriptedAI(creature)
    {
        // The leaders hold their positions around Anduin.
        SetCombatMovement(me->GetEntry() == NPC_ROYAL_GUARD || me->GetEntry() == NPC_JACE);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!me->GetVictim() && who->GetEntry() == NPC_FELBLADE_ASSASSIN &&
            me->IsWithinDistInMap(who, 18.0f) && me->IsValidAttackTarget(who) && me->IsWithinLOSInMap(who))
            AttackStart(who);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (attacker && attacker->GetEntry() == NPC_FELBLADE_ASSASSIN && me->HealthBelowPctDamaged(20, damage))
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_cast <= diff)
        {
            switch (me->GetEntry())
            {
                case NPC_MALFURION:
                    DoCastVictim(SPELL_MOONFIRE);
                    break;
                case NPC_MOIRA:
                    DoCastVictim(SPELL_MIND_BLAST);
                    break;
                case NPC_TYRANDE:
                    DoCastVictim(SPELL_DEFENDER_SHOOT);
                    break;
                case NPC_VELEN:
                    DoCastVictim(SPELL_HOLY_SMITE);
                    break;
                case NPC_JACE:
                    DoCastSelf(SPELL_BLADE_DANCE);
                    break;
                case NPC_DEFENDER_MURADIN:
                    DoCastVictim(SPELL_STORM_BOLT);
                    break;
                default:
                    break;
            }
            _cast = urand(3500, 6500);
        }
        else
            _cast -= diff;

        DoMeleeAttackIfReady();
    }

private:
    uint32 _cast = 1000;
};

struct go_stormwind_legion_portal : public GameObjectAI
{
    explicit go_stormwind_legion_portal(GameObject* object) : GameObjectAI(object) { }

    void Reset() override
    {
        // GO_STATE_ACTIVE prevents the client from casting Destroy.
        // Animate the rift while leaving the portal ready for interaction.
        go->SetUInt32Value(GAMEOBJECT_STATE_ANIM_ID, ANIM_OPENED);
    }

    bool GossipHello(Player* player, bool isUse) override
    {
        if (!isUse)
            return true;

        // Each portal has its own objective phase. Do not change the
        // shared object's loot state or hide it for unrelated visitors.
        if (Group* group = player->GetGroup())
        {
            for (GroupReference const* ref = group->GetFirstMember(); ref; ref = ref->next())
                if (Player* member = ref->GetSource())
                    if (member->IsAtGroupRewardDistance(go))
                        ClosePortal(member);
        }
        else
            ClosePortal(player);
        return true;
    }

private:
    void ClosePortal(Player* player)
    {
        if (player->GetQuestStatus(QUEST_DEMONS_AMONG_US) != QUEST_STATUS_INCOMPLETE ||
            !player->GetReqKillOrCastCurrentCount(QUEST_DEMONS_AMONG_US, CREDIT_LEARN_ABOUT_DEMONS) ||
            player->GetReqKillOrCastCurrentCount(QUEST_DEMONS_AMONG_US, go->GetEntry()) || !player->IsInPhase(go))
            return;

        player->KillCreditGO(go->GetEntry(), go->GetGUID());
        PhasingHandler::OnConditionChange(player);
    }
};

class player_demons_among_us : public PlayerScript
{
public:
    player_demons_among_us() : PlayerScript("player_demons_among_us") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        // Scene instances are scoped to a session. Allow a player who
        // disconnected during the reveal to speak to Jace again.
        player->RemoveAurasDueToSpell(SPELL_DEMON_ATTACK);
    }

    void OnQuestStatusChange(Player* player, uint32 id) override
    {
        if (id == QUEST_DEMONS_AMONG_US && player->GetQuestStatus(id) == QUEST_STATUS_NONE)
            player->RemoveAurasDueToSpell(SPELL_DEMON_ATTACK);
        else if (id == QUEST_ILLIDARI_ALLIES && player->GetQuestStatus(id) == QUEST_STATUS_INCOMPLETE && player->GetAreaId() == 6292)
            Conversation::CreateConversation(CONVERSATION_ILLIDARI_ALLIES, player, player->GetPosition(), { player->GetGUID() });
    }
};

// Dalaran - Archivist Elysiana

namespace
{
    enum Archive : uint32
    {
        MENU_ARCHIVIST_ELYSIANA   = 20489,
        TEXT_ARCHIVIST_ELYSIANA   = 30675,
        SPELL_RECALL_BROKEN_SHORE = 181310,
        SPELL_WEEK_ONE            = 180823,
        SPELL_WEEK_TWO            = 180599,
        SPELL_WEEK_THREE          = 180679
    };

    uint32 NextChapterQuest(Player const* player, uint32 spell)
    {
        if (player->GetTeam() != ALLIANCE || player->getLevel() < 98 ||
            (!player->GetQuestRewardStatus(QUEST_IN_THE_BLINK_OF_AN_EYE) &&
             !player->GetQuestRewardStatus(QUEST_BLINK_PRE_LAUNCH)))
            return 0;

        // The archive is a one-time catch-up. A player who abandons a
        // chapter halfway through can ask for the missing quest again.
        if (spell == SPELL_WEEK_ONE)
        {
            if (!player->GetQuestRewardStatus(QUEST_BLINK_PRE_LAUNCH) || player->getClass() == CLASS_DEMON_HUNTER ||
                player->GetQuestStatus(QUEST_BROKEN_SHORE_BOOST) != QUEST_STATUS_NONE)
                return 0;

            for (uint32 id : { QUEST_THE_LEGION_RETURNS, QUEST_TO_BE_PREPARED, QUEST_THE_BATTLE_FOR_BROKEN_SHORE })
                if (!player->GetQuestRewardStatus(id))
                    return player->GetQuestStatus(id) == QUEST_STATUS_NONE ? id : 0;
        }
        else if (spell == SPELL_WEEK_TWO && (player->GetQuestRewardStatus(QUEST_ILLIDARI_ALLIES) ||
            player->GetQuestRewardStatus(QUEST_A_WEAPON_OF_THE_ALLIANCE)))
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
        if (NextChapterQuest(player, SPELL_WEEK_ONE))
            AddGossipItemFor(player, MENU_ARCHIVIST_ELYSIANA, 0, GOSSIP_SENDER_MAIN, SPELL_WEEK_ONE);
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
        if (uint32 id = NextChapterQuest(player, action))
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(id))
                if (player->CanAddQuest(quest, true))
                    player->CastSpell(player, action == SPELL_WEEK_ONE ? SPELL_RECALL_BROKEN_SHORE : action, true);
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

    void EndRecall()
    {
        // 181310 clears the skip marker and pulses the offer once a
        // second. Only the first pulse should open the quest dialog.
        GetCaster()->RemoveAurasDueToSpell(SPELL_RECALL_BROKEN_SHORE);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_elysiana_revisit_chapter::SelectQuest, EFFECT_ALL, SPELL_EFFECT_QUEST_START);
        if (m_scriptSpellId == SPELL_WEEK_ONE)
            AfterCast += SpellCastFn(spell_elysiana_revisit_chapter::EndRecall);
    }
};

// Calling of the Council

namespace
{
    // The Council also serves other chapters. Address just the player
    // whose quest triggered the line, in the player's own locale.
    void SpeakTo(Player* player, Creature* actor, uint32 text)
    {
        if (!actor || !player->IsWithinDistInMap(actor, 65.0f))
            return;

        Trinity::BroadcastTextBuilder builder(actor, CHAT_MSG_MONSTER_SAY, text, actor->getGender(), player);
        Trinity::LocalizedPacketDo<Trinity::BroadcastTextBuilder> send(builder);
        send(player);
    }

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

// The Diamond King

namespace
{
    enum Expedition : uint32
    {
        NPC_BRANN_ARRIVES    = 113847,
        NPC_DALARAN_BRANN    = 113655,
        NPC_DALARAN_KHADGAR  = 113637,
        NPC_MODERA           = 101452,
        NPC_VARGOTH          = 101453,
        CREDIT_TOLD_BRANN    = 113677,
        SPELL_SUMMON_BRANN   = 226782,
        SPELL_SPOKE_TO_BRANN = 226254,
        SPELL_ULDUAR         = 210240,
        SPELL_KARAZHAN       = 223838,
        MENU_BRANN           = 20420,
        TEXT_BRANN           = 30537,

        SAY_MAGNI_IS_BACK    = 122858,
        SAY_UNEXPECTED       = 123014,
        SAY_THE_WORD         = 122654,
        SAY_MIMIRON          = 122575,
        SAY_SECRETS          = 122660,
        SAY_LOOK_FORWARD     = 122574,
        SAY_MODERA_GOOD_LUCK = 122659,
        SAY_HEAD_INSIDE      = 122691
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
                SpeakTo(player, player->FindNearestCreature(NPC_DALARAN_KHADGAR, 50.0f), SAY_UNEXPECTED);
                break;
            case EVENT_OFFER:
                player->RemoveAurasDueToSpell(SPELL_SUMMON_BRANN);
                PhasingHandler::OnConditionChange(player);
                me->DespawnOrUnsummon();
                break;
            case EVENT_PAD:
                if (Creature* mage = player->SummonCreature(NPC_DALARAN_KHADGAR, -11115.0f, -1860.0f, 760.947f, 4.546f,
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
                SpeakTo(player, player->FindNearestCreature(NPC_MODERA, 50.0f), SAY_MODERA_GOOD_LUCK);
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
        player->SummonCreature(NPC_DALARAN_BRANN, creature->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 17500, 0, true);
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

// The Diamond King - Secrets of Ulduar

namespace
{
    enum ExpeditionSteps : uint32
    {
        STEP_FOLLOW_THE_CARETAKER = 2554,
        STEP_REMOVE_INFESTATION   = 2559,
        STEP_LOCATE_MAGNI         = 2667,
        STEP_BRING_DOWN_BARRIER   = 2918,
        STEP_DEFEAT_DEMONS        = 2676,
        STEP_ESCORT_MAGNI         = 2677,
        STEP_ENTER_PLANETARIUM    = 2919,
        STEP_DIAMOND_KING         = 2678
    };

    enum ExpeditionCriteria : uint32
    {
        CRITERIA_CARETAKER_FOLLOWED = 51542,
        CRITERIA_INVADERS_DEFEATED  = 51551,
        CRITERIA_MAGNI_LOCATED      = 52746,
        CRITERIA_BARRIER_REMOVED    = 54611,
        CRITERIA_MAGNI_RESCUED      = 52541,
        CRITERIA_AT_THE_DOOR        = 54631,
        CRITERIA_DOOR_OPENED        = 52789,
        CRITERIA_MESSAGE_HEARD      = 52542
    };

    enum ExpeditionActors : uint32
    {
        NPC_ULDUAR_BRANN    = 106691,
        NPC_ULDUAR_KHADGAR  = 107771,
        NPC_CARETAKER       = 106685,
        NPC_UNKNOWN_VOICE   = 108135,
        NPC_SARONITE_VAPORS = 109450,
        NPC_FACELESS_ECHO   = 109462,
        NPC_MAGNI           = 106697,
        NPC_HAZADUUM        = 109499,
        NPC_FELGUARD        = 109527,
        NPC_ECHO_OF_ALGALON = 109529,
        NPC_BEAMING_EYE     = 106053,
        GO_FEL_BARRIER      = 251599,
        GO_SIGIL_UPPER      = 194767,
        GO_SIGIL_LOWER      = 194911,
        GO_UNIVERSE_GLOBE   = 194148,
        GO_PORTAL_KARAZHAN  = 258721
    };

    enum ExpeditionSpells : uint32
    {
        SPELL_GLUTTONOUS_SHADOWS = 206922,
        SPELL_BRANN_SHOOT        = 184640,
        SPELL_ARCANE_BLAST       = 183077,
        SPELL_ULDUAR_CHANNEL     = 189654,
        SPELL_SHADOW_TORTURE     = 204125,
        SPELL_FEL_CLEAVE         = 215925,
        SPELL_BEAMING_EYE        = 210157,
        SPELL_BEAMING_GAZE       = 210161,
        SPELL_GAZE_HIT           = 210160,
        SPELL_MESSAGE_HEARD      = 218870
    };

    enum ExpeditionDialogue : uint32
    {
        CONVERSATION_WELCOME     = 2782,
        CONVERSATION_DEFENSES    = 2786,
        CONVERSATION_PRISONER    = 2835,
        CONVERSATION_BARRIER     = 2836,
        CONVERSATION_KILL_MAGE   = 2838,
        CONVERSATION_THE_SPEAKER = 2839,
        CONVERSATION_THE_PILLARS = 2840,
        WHISPER_UNSEEN_FORCES    = 30489,
        SAY_INCIDENT_REPORT      = 115430,
        SAY_MUCH_BETTER          = 117062,
        SAY_THE_LEGION           = 115541,
        MENU_DISPEL              = 20460,
        TEXT_DISPEL              = 30620,
        TEXT_SNAP                = 116032,
        SAY_REMEMBER             = 116304,
        MENU_ENTER               = 20462,
        TEXT_ENTER               = 30623,
        MENU_LEAVE               = 20461,
        TEXT_LEAVE               = 30622
    };

    enum ExpeditionEvents : uint32
    {
        EVENT_FOLLOW = 1,
        EVENT_WHISPER,
        EVENT_AMBUSH,
        EVENT_RESTORE_INVADERS,
        EVENT_ESCAPE,
        EVENT_DEFENSES,
        EVENT_HURRY,
        EVENT_PRISONER,
        EVENT_BARRIER,
        EVENT_GUIDE_LEAVES,
        EVENT_DISPEL,
        EVENT_ULDUAR_RESCUE,
        EVENT_REUNION,
        EVENT_ESCORT,
        EVENT_DOOR,
        EVENT_ULDUAR_DESCEND,
        EVENT_PLANETARIUM,
        EVENT_REMEMBER,
        EVENT_ALGALON,
        EVENT_ULDUAR_PILLARS,
        EVENT_ULDUAR_PORTAL,
        EVENT_KHADGAR_LEAVES,
        EVENT_FAREWELL
    };

    enum ExpeditionActions : uint32
    {
        DATA_DISPEL = 10,
        DATA_ENTER,
        DATA_LEAVE
    };

    ObjectData const UlduarCreatureData[] =
    {
        { NPC_ULDUAR_BRANN, NPC_ULDUAR_BRANN },
        { NPC_ULDUAR_KHADGAR, NPC_ULDUAR_KHADGAR },
        { NPC_CARETAKER, NPC_CARETAKER },
        { NPC_MAGNI, NPC_MAGNI },
        { NPC_HAZADUUM, NPC_HAZADUUM },
        { NPC_ECHO_OF_ALGALON, NPC_ECHO_OF_ALGALON },
        { 0, 0 }
    };

    ObjectData const UlduarGameObjectData[] =
    {
        { GO_FEL_BARRIER, GO_FEL_BARRIER },
        { GO_SIGIL_UPPER, GO_SIGIL_UPPER },
        { GO_SIGIL_LOWER, GO_SIGIL_LOWER },
        { GO_UNIVERSE_GLOBE, GO_UNIVERSE_GLOBE },
        { 0, 0 }
    };

    Position const Antechamber[] =
    {
        { 1511.0f, -24.4f, 421.00f },
        { 1557.8f, -24.4f, 421.00f },
        { 1563.7f, -24.4f, 421.50f },
        { 1575.4f, -24.4f, 421.50f },
        { 1584.1f, -24.4f, 419.90f },
        { 1596.0f, -24.4f, 419.90f }
    };

    Position const Stairs[] =
    {
        { 1605.3f, -24.4f, 420.10f },
        { 1610.7f, -24.4f, 421.40f },
        { 1618.7f, -24.4f, 426.20f },
        { 1621.3f, -24.4f, 427.40f },
        { 1625.0f, -24.4f, 427.35f }
    };

    Position const OuterWalkway[] =
    {
        { 1625.0f, -24.4f, 427.35f },
        { 1638.4f, -33.6f, 427.30f },
        { 1660.0f, -56.0f, 427.30f },
        { 1701.0f, -79.0f, 427.30f },
        { 1701.0f, -107.0f, 427.30f }
    };

    Position const ToMagni[] =
    {
        { 1701.0f, -114.0f, 427.27f },
        { 1699.0f, -125.0f, 427.24f },
        { 1695.0f, -132.0f, 427.31f }
    };

    Position const ToTheDoor[] =
    {
        { 1694.0f, -135.0f, 427.31f },
        { 1686.0f, -141.9f, 427.30f },
        { 1682.0f, -151.0f, 427.30f },
        { 1680.0f, -156.5f, 427.30f },
        { 1673.0f, -160.5f, 427.30f },
        { 1660.0f, -163.0f, 427.30f },
        { 1643.0f, -168.0f, 427.30f },
        { 1632.0f, -177.0f, 427.30f }
    };

    Position const PlanetariumRamp[] =
    {
        { 1632.0f, -189.6f, 427.40f },
        { 1632.0f, -192.0f, 427.10f },
        { 1632.0f, -213.3f, 418.70f },
        { 1632.0f, -215.5f, 418.40f },
        { 1632.0f, -226.3f, 418.40f },
        { 1632.0f, -231.9f, 417.33f },
        { 1632.0f, -285.0f, 417.32f },
        { 1632.0f, -307.6f, 417.32f }
    };

    Position const PortalPosition = { 1642.6f, -307.5f, 417.32f, 3.14f };
    Position const AlgalonPosition = { 1632.0f, -314.0f, 417.32f, 1.57f };

    struct Invader
    {
        uint32 Entry;
        Position Spawn;
        ObjectGuid Guid;
    };

    Invader const Echoes[] =
    {
        { NPC_FACELESS_ECHO, { 1599.2f, -30.5f, 419.95f, 2.1f }, {} },
        { NPC_FACELESS_ECHO, { 1599.2f, -18.3f, 419.95f, 4.2f }, {} }
    };

    Invader const Captors[] =
    {
        { NPC_HAZADUUM, { 1700.5f, -130.5f, 427.35f, 4.2f }, {} },
        { NPC_FELGUARD, { 1696.5f, -122.0f, 427.35f, 1.3f }, {} },
        { NPC_FELGUARD, { 1704.5f, -122.5f, 427.35f, 1.9f }, {} }
    };

    bool IsExplorer(Player const* player)
    {
        return player && player->IsAlive() && player->GetQuestStatus(QUEST_THE_DIAMOND_KING) == QUEST_STATUS_INCOMPLETE;
    }

    bool CanLeave(Player const* player)
    {
        return player->IsAlive() && !player->IsInCombat() && !player->IsBeingTeleported() &&
            (IsExplorer(player) || player->GetQuestStatus(QUEST_THE_DIAMOND_KING) == QUEST_STATUS_COMPLETE) &&
            player->GetReqKillOrCastCurrentCount(QUEST_THE_DIAMOND_KING, CREDIT_MAGNIS_MESSAGE);
    }
}

class instance_secrets_of_ulduar : public InstanceMapScript
{
public:
    instance_secrets_of_ulduar() : InstanceMapScript("instance_secrets_of_ulduar", MAP_ULDUAR) { }

    bool GetScenarioExit(Player const* player, WorldLocation& location) const override
    {
        QuestStatus status = player->GetQuestStatus(QUEST_THE_DIAMOND_KING);
        if (status == QUEST_STATUS_COMPLETE)
            return ExitAtSpellTarget(location, SPELL_TO_KARAZHAN, EFFECT_2);
        if (status != QUEST_STATUS_INCOMPLETE)
            return false;

        location.WorldRelocate(UlduarPad);
        return true;
    }

    struct instance_secrets_of_ulduar_InstanceMapScript : public StoryScenario
    {
        explicit instance_secrets_of_ulduar_InstanceMapScript(InstanceMap* map) : StoryScenario(map)
        {
            LoadObjectData(UlduarCreatureData, UlduarGameObjectData);
        }

        void OnPlayerEnter(Player* player) override
        {
            if (player->GetQuestStatus(QUEST_THE_DIAMOND_KING) == QUEST_STATUS_INCOMPLETE)
                if (InstanceScenario* scenario = instance->GetInstanceScenario())
                    scenario->SetCheckpoint(5481);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            StoryScenario::OnCreatureCreate(creature);
            switch (creature->GetEntry())
            {
                case NPC_CARETAKER:
                case NPC_ULDUAR_BRANN:
                case NPC_ULDUAR_KHADGAR:
                case NPC_MAGNI:
                    creature->setActive(true);
                    creature->SetReactState(REACT_PASSIVE);
                    if (creature->GetEntry() == NPC_MAGNI)
                        creature->SetStandState(UNIT_STAND_STATE_KNEEL);
                    break;
                default:
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* object) override
        {
            StoryScenario::OnGameObjectCreate(object);
            switch (object->GetEntry())
            {
                case GO_FEL_BARRIER:
                    if (_dispelled)
                        object->SetGoState(GO_STATE_ACTIVE);
                    break;
                case GO_SIGIL_UPPER:
                case GO_SIGIL_LOWER:
                    if (_doorOpen)
                        object->SetGoState(GO_STATE_ACTIVE);
                    break;
                default:
                    break;
            }
        }

        template <size_t N>
        void Travel(uint32 entry, Position const (&route)[N], float dx, float dy, bool walk = false)
        {
            if (Creature* unit = GetCreature(entry))
            {
                std::array<Position, N + 1> path;
                path[0] = unit->GetPosition();
                for (size_t i = 0; i < N; ++i)
                    path[i + 1].Relocate(route[i].GetPositionX() + dx, route[i].GetPositionY() + dy, route[i].GetPositionZ());

                // Avoid a duplicate first node for actors already at the junction.
                size_t skip = path[0].GetExactDist(&path[1]) < 0.5f ? 1 : 0;
                unit->GetMotionMaster()->MoveSmoothPath(1, path.data() + skip, path.size() - skip, walk);
            }
        }

        void Engage(Creature* enemy, Player* player)
        {
            enemy->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            enemy->SetReactState(REACT_AGGRESSIVE);
            if (player->IsWithinDistInMap(enemy, 35.0f))
                enemy->AI()->AttackStart(player);
        }

        // Only deaths remove a slot. A living summon lost to a despawn or
        // a grid unload must neither complete nor strand the encounter.
        void RestoreInvaders(Player* player)
        {
            for (Invader& slot : _invaders)
                if (!instance->GetCreature(slot.Guid))
                    if (TempSummon* invader = instance->SummonCreature(slot.Entry, slot.Spawn, nullptr, 5000))
                    {
                        invader->SetTempSummonType(TEMPSUMMON_CORPSE_TIMED_DESPAWN);
                        slot.Guid = invader->GetGUID();
                        if (Step() == STEP_BRING_DOWN_BARRIER)
                        {
                            invader->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                            invader->SetReactState(REACT_PASSIVE);
                            if (slot.Entry == NPC_HAZADUUM)
                                if (Creature* magni = GetCreature(NPC_MAGNI))
                                    invader->AddAura(SPELL_SHADOW_TORTURE, magni);
                        }
                        else
                            Engage(invader, player);
                    }

            if (!_invaders.empty())
                _events.ScheduleEvent(EVENT_RESTORE_INVADERS, 1500);
        }

        void Ambush(Player* player)
        {
            Credit(CRITERIA_CARETAKER_FOLLOWED, player);
            for (uint32 i = 0; i < 8; ++i)
            {
                float angle = float(M_PI) * i / 4.0f;
                Position pos(1595.0f + 9.0f * std::cos(angle), -24.4f + 9.0f * std::sin(angle), 420.0f, angle);
                if (TempSummon* vapor = instance->SummonCreature(NPC_SARONITE_VAPORS, pos, nullptr, 5500))
                    vapor->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
            }

            _invaders.assign(std::begin(Echoes), std::end(Echoes));
            RestoreInvaders(player);

            if (Creature* guide = GetCreature(NPC_CARETAKER))
                guide->Say(SAY_INCIDENT_REPORT, player);
            _events.ScheduleEvent(EVENT_ESCAPE, 1000);
        }

        void InquisitorDialogue(Player* player, uint32 conversationId)
        {
            if (Conversation* conversation = Conversation::CreateConversation(conversationId, player, player->GetPosition(), { player->GetGUID() }))
                if (Creature* inquisitor = GetCreature(NPC_HAZADUUM))
                    conversation->AddActor(inquisitor->GetGUID(), 0);
        }

        void SetGuidData(uint32 type, ObjectGuid guid) override
        {
            Player* player = ObjectAccessor::GetPlayer(instance, guid);
            if (!player || player->IsInCombat())
                return;

            if (type == DATA_LEAVE && CanLeave(player))
            {
                player->CastSpell(player, SPELL_TO_KARAZHAN, true);
                return;
            }
            if (!IsExplorer(player))
                return;

            if (type == DATA_DISPEL && Step() == STEP_BRING_DOWN_BARRIER)
                if (Creature* khadgar = GetCreature(NPC_ULDUAR_KHADGAR))
                    if (khadgar->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP) && player->IsWithinDistInMap(khadgar, INTERACTION_DISTANCE))
                    {
                        khadgar->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                        khadgar->SetFacingTo(4.71f);
                        khadgar->CastSpell(khadgar, SPELL_ULDUAR_CHANNEL, true);
                        _events.ScheduleEvent(EVENT_DISPEL, 3200);
                    }

            if (type == DATA_ENTER && Step() == STEP_ENTER_PLANETARIUM)
                if (Creature* magni = GetCreature(NPC_MAGNI))
                    if (magni->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP) && player->IsWithinDistInMap(magni, INTERACTION_DISTANCE))
                    {
                        magni->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                        magni->TextEmote(TEXT_SNAP, player);
                        _doorOpen = true;
                        for (uint32 door : { GO_SIGIL_UPPER, GO_SIGIL_LOWER })
                            if (GameObject* sigil = GetGameObject(door))
                                sigil->SetGoState(GO_STATE_ACTIVE);
                        Credit(CRITERIA_DOOR_OPENED, player);
                        // Both halves use display 8680. ANIM_OPEN takes 12 seconds.
                        _events.ScheduleEvent(EVENT_ULDUAR_DESCEND, 12000);
                    }
        }

        void OnUnitDeath(Unit* unit) override
        {
            auto itr = std::find_if(_invaders.begin(), _invaders.end(), [unit](Invader const& slot) { return slot.Guid == unit->GetGUID(); });
            if (itr == _invaders.end())
                return;

            _invaders.erase(itr);
            if (!_invaders.empty())
                return;

            _events.CancelEvent(EVENT_RESTORE_INVADERS);
            if (Step() == STEP_REMOVE_INFESTATION)
            {
                Credit(CRITERIA_INVADERS_DEFEATED);
                _events.ScheduleEvent(EVENT_DEFENSES, 1800);
            }
            else if (Step() == STEP_DEFEAT_DEMONS)
            {
                Credit(CRITERIA_MAGNI_RESCUED);
                if (Creature* magni = GetCreature(NPC_MAGNI))
                {
                    magni->RemoveAurasDueToSpell(SPELL_SHADOW_TORTURE);
                    magni->SetStandState(UNIT_STAND_STATE_STAND);
                    magni->Say(SAY_MUCH_BETTER);
                }
                _events.ScheduleEvent(EVENT_ULDUAR_RESCUE, 2200);
            }
        }

        void UpdatePlanetarium(uint32 eventId, Player* player)
        {
            Creature* magni = GetCreature(NPC_MAGNI);
            Creature* brann = GetCreature(NPC_ULDUAR_BRANN);
            Creature* khadgar = GetCreature(NPC_ULDUAR_KHADGAR);
            switch (eventId)
            {
                case EVENT_REUNION:
                    if (magni && brann)
                    {
                        magni->SetFacingToObject(brann);
                        brann->SetFacingToObject(magni);
                    }
                    Dialogue(CONVERSATION_THE_SPEAKER);
                    _events.ScheduleEvent(EVENT_ESCORT, 15400);
                    break;
                case EVENT_ESCORT:
                    Travel(NPC_MAGNI, ToTheDoor, 0.0f, 0.0f, true);
                    Travel(NPC_ULDUAR_BRANN, ToTheDoor, -1.6f, 1.5f, true);
                    Travel(NPC_ULDUAR_KHADGAR, ToTheDoor, 1.6f, 1.5f, true);
                    _events.ScheduleEvent(EVENT_DOOR, 36000);
                    break;
                case EVENT_DOOR:
                    _atDoor = true;
                    break;
                case EVENT_ULDUAR_DESCEND:
                    Travel(NPC_MAGNI, PlanetariumRamp, 0.0f, 0.0f, true);
                    Travel(NPC_ULDUAR_BRANN, PlanetariumRamp, -2.8f, 0.0f, true);
                    Travel(NPC_ULDUAR_KHADGAR, PlanetariumRamp, 2.8f, 0.0f, true);
                    _events.ScheduleEvent(EVENT_PLANETARIUM, 53200);
                    break;
                case EVENT_PLANETARIUM:
                    _inPlanetarium = true;
                    if (magni && brann)
                    {
                        magni->SetFacingToObject(brann);
                        brann->SetFacingToObject(magni);
                        if (khadgar)
                            khadgar->SetFacingToObject(magni);
                    }
                    break;
                case EVENT_REMEMBER:
                    if (Conversation* story = Conversation::CreateConversation(CONVERSATION_THE_PILLARS, player, player->GetPosition(), { player->GetGUID() }))
                    {
                        _conversation = story->GetGUID();
                        _events.ScheduleEvent(EVENT_ALGALON, 4150);
                        _events.ScheduleEvent(EVENT_ULDUAR_PILLARS, 29400);
                        _events.ScheduleEvent(EVENT_ULDUAR_PORTAL, 103100);
                    }
                    else
                        _inPlanetarium = true;
                    break;
                case EVENT_ALGALON:
                    if (TempSummon* echo = instance->SummonCreature(NPC_ECHO_OF_ALGALON, AlgalonPosition, nullptr, 25250))
                    {
                        echo->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
                        if (Conversation* story = instance->GetConversation(_conversation))
                            story->AddActor(echo->GetGUID(), 2);
                        if (brann)
                            brann->SetFacingToObject(echo);
                    }
                    break;
                case EVENT_ULDUAR_PILLARS:
                    if (GameObject* globe = GetGameObject(GO_UNIVERSE_GLOBE))
                        globe->SetGoState(GO_STATE_ACTIVE);
                    if (brann && magni)
                        brann->SetFacingToObject(magni);
                    break;
                case EVENT_ULDUAR_PORTAL:
                    // Khadgar leaves after hearing where to look for the
                    // Pillars. The brothers stay to finish their farewell.
                    if (!instance->GetConversation(_conversation) || !magni || !player->IsWithinDistInMap(magni, 50.0f))
                    {
                        _inPlanetarium = true;
                        break;
                    }
                    player->CastSpell(player, SPELL_MESSAGE_HEARD, true);
                    Credit(CRITERIA_MESSAGE_HEARD, player);
                    if (khadgar)
                        khadgar->GetMotionMaster()->MovePoint(1, 1641.6f, -307.5f, 417.32f, false);
                    _events.ScheduleEvent(EVENT_KHADGAR_LEAVES, 1600);
                    _events.ScheduleEvent(EVENT_FAREWELL, 3600);
                    break;
                case EVENT_KHADGAR_LEAVES:
                    if (khadgar)
                        khadgar->CastSpell(khadgar, SPELL_TELEPORT_VISUAL, true);
                    if (magni)
                        magni->SummonGameObject(GO_PORTAL_KARAZHAN, PortalPosition,
                            QuaternionData::fromEulerAnglesZYX(PortalPosition.GetOrientation(), 0.0f, 0.0f), DAY);
                    break;
                case EVENT_FAREWELL:
                    if (khadgar)
                        khadgar->SetVisible(false);
                    if (magni)
                    {
                        magni->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                        if (brann)
                            magni->SetFacingToObject(brann);
                    }
                    break;
                default:
                    break;
            }
        }

        void Update(uint32 diff) override
        {
            Player* player = Participant();
            if (!player || !player->IsAlive() || player->IsBeingTeleported())
                return;

            // There is no outdoor exit in this copy of Ulduar.
            if (player->GetQuestStatus(QUEST_THE_DIAMOND_KING) == QUEST_STATUS_NONE)
            {
                player->CastSpell(player, SPELL_RETURN_TO_ARCHIVE, true);
                return;
            }

            // A fresh instance after a disconnect has no summoned portal.
            // Preserve the normal farewell and portal in the original run.
            if (Step() == STEP_FOLLOW_THE_CARETAKER && CanLeave(player))
            {
                player->CastSpell(player, SPELL_TO_KARAZHAN, true);
                return;
            }

            if (!IsExplorer(player))
                return;

            _events.Update(diff);
            while (uint32 eventId = _events.ExecuteEvent())
                switch (eventId)
                {
                    case EVENT_FOLLOW:
                        Travel(NPC_CARETAKER, Antechamber, 2.0f, 0.0f, true);
                        Travel(NPC_ULDUAR_BRANN, Antechamber, -2.0f, -1.8f, true);
                        Travel(NPC_ULDUAR_KHADGAR, Antechamber, -2.0f, 1.8f, true);
                        _welcomed = true;
                        break;
                    case EVENT_WHISPER:
                        if (TempSummon* voice = instance->SummonCreature(NPC_UNKNOWN_VOICE, Antechamber[5], nullptr, 4500))
                        {
                            voice->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
                            voice->Whisper(WHISPER_UNSEEN_FORCES, player);
                        }
                        _events.ScheduleEvent(EVENT_AMBUSH, 2100);
                        break;
                    case EVENT_AMBUSH:
                        Ambush(player);
                        break;
                    case EVENT_RESTORE_INVADERS:
                        RestoreInvaders(player);
                        break;
                    case EVENT_ESCAPE:
                        Travel(NPC_CARETAKER, Stairs, 0.0f, 0.0f);
                        break;
                    case EVENT_DEFENSES:
                        Dialogue(CONVERSATION_DEFENSES);
                        Travel(NPC_ULDUAR_BRANN, Stairs, -2.0f, -1.8f);
                        Travel(NPC_ULDUAR_KHADGAR, Stairs, -2.0f, 1.8f);
                        _events.ScheduleEvent(EVENT_HURRY, 13000);
                        break;
                    case EVENT_HURRY:
                        Travel(NPC_CARETAKER, OuterWalkway, 0.0f, 0.0f);
                        Travel(NPC_ULDUAR_BRANN, OuterWalkway, -2.0f, 1.8f);
                        Travel(NPC_ULDUAR_KHADGAR, OuterWalkway, 2.0f, 1.8f);
                        _events.ScheduleEvent(EVENT_PRISONER, 15000);
                        break;
                    case EVENT_PRISONER:
                        _searching = true;
                        break;
                    case EVENT_BARRIER:
                        Dialogue(CONVERSATION_BARRIER);
                        _events.ScheduleEvent(EVENT_GUIDE_LEAVES, 10100);
                        break;
                    case EVENT_GUIDE_LEAVES:
                        if (Creature* guide = GetCreature(NPC_CARETAKER))
                        {
                            guide->GetMotionMaster()->MovePoint(1, 1700.0f, -78.0f, 427.35f, false);
                            guide->DespawnOrUnsummon(4100, Seconds(86400));
                        }
                        if (Creature* khadgar = GetCreature(NPC_ULDUAR_KHADGAR))
                            khadgar->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                        break;
                    case EVENT_DISPEL:
                        _dispelled = true;
                        if (Creature* khadgar = GetCreature(NPC_ULDUAR_KHADGAR))
                            khadgar->RemoveAurasDueToSpell(SPELL_ULDUAR_CHANNEL);
                        if (GameObject* barrier = GetGameObject(GO_FEL_BARRIER))
                            barrier->SetGoState(GO_STATE_ACTIVE);
                        Credit(CRITERIA_BARRIER_REMOVED, player);
                        InquisitorDialogue(player, CONVERSATION_KILL_MAGE);
                        for (Invader const& enemy : _invaders)
                            if (Creature* captor = instance->GetCreature(enemy.Guid))
                                Engage(captor, player);
                        break;
                    case EVENT_ULDUAR_RESCUE:
                        if (Creature* khadgar = GetCreature(NPC_ULDUAR_KHADGAR))
                            khadgar->Say(SAY_THE_LEGION);
                        Travel(NPC_ULDUAR_BRANN, ToMagni, -1.8f, 0.0f);
                        Travel(NPC_ULDUAR_KHADGAR, ToMagni, 1.8f, 0.0f);
                        _events.ScheduleEvent(EVENT_REUNION, 5500);
                        break;
                    default:
                        UpdatePlanetarium(eventId, player);
                        break;
                }

            if (Step() == STEP_FOLLOW_THE_CARETAKER)
            {
                if (!_greeted && player->IsWithinDist3d(1513.0f, -24.4f, 421.0f, 8.0f))
                {
                    _greeted = true;
                    Dialogue(CONVERSATION_WELCOME);
                    _events.ScheduleEvent(EVENT_FOLLOW, 3800);
                }
                if (_welcomed && player->IsWithinDist3d(1595.0f, -24.4f, 419.9f, 15.0f))
                    if (Creature* guide = GetCreature(NPC_CARETAKER))
                        if (guide->IsWithinDist3d(1598.0f, -24.4f, 419.9f, 1.0f))
                        {
                            _welcomed = false;
                            _events.ScheduleEvent(EVENT_WHISPER, 750);
                        }
            }
            else if (Step() == STEP_LOCATE_MAGNI && _searching && player->IsWithinDist3d(1701.0f, -107.0f, 427.3f, 19.0f))
            {
                _searching = false;
                Credit(CRITERIA_MAGNI_LOCATED, player);
                _invaders.assign(std::begin(Captors), std::end(Captors));
                RestoreInvaders(player);
                InquisitorDialogue(player, CONVERSATION_PRISONER);
                _events.ScheduleEvent(EVENT_BARRIER, 7700);
            }
            else if (Step() == STEP_ESCORT_MAGNI && _atDoor && player->IsWithinDist3d(1632.0f, -177.0f, 427.3f, 13.0f))
            {
                if (Creature* magni = GetCreature(NPC_MAGNI))
                {
                    magni->SetFacingToObject(player);
                    magni->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                    Credit(CRITERIA_AT_THE_DOOR, player);
                }
            }
            else if (Step() == STEP_DIAMOND_KING && _inPlanetarium && player->IsWithinDist3d(1632.0f, -307.6f, 417.32f, 21.0f))
            {
                _inPlanetarium = false;
                if (Creature* magni = GetCreature(NPC_MAGNI))
                    magni->Say(SAY_REMEMBER);
                _events.ScheduleEvent(EVENT_REMEMBER, 2600);
            }
        }

    private:
        EventMap _events;
        std::vector<Invader> _invaders;
        bool _greeted = false;
        bool _welcomed = false;
        bool _searching = false;
        bool _dispelled = false;
        bool _atDoor = false;
        bool _doorOpen = false;
        bool _inPlanetarium = false;
        ObjectGuid _conversation;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_secrets_of_ulduar_InstanceMapScript(map);
    }
};

// Brann and Khadgar fire from the formation. Chasing a fleeing target
// here would strand the guide on the wrong side of the stairwell.
struct npc_ulduar_companion_ai : public ScriptedAI
{
    explicit npc_ulduar_companion_ai(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
        _shot = 1000;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_shot > diff)
        {
            _shot -= diff;
            return;
        }

        _shot = 750;
        InstanceScript* story = me->GetInstanceScript();
        if (!story)
            return;

        uint32 step = story->GetData(DATA_STORY_STEP);
        if (step != STEP_REMOVE_INFESTATION && step != STEP_DEFEAT_DEMONS)
        {
            if (me->IsInCombat())
                me->CombatStop();
            return;
        }

        Player* player = me->SelectNearestPlayer(45.0f);
        if (!IsExplorer(player) || !player->IsInCombat())
        {
            if (me->IsInCombat())
                me->CombatStop(true);
            return;
        }

        Creature* target = me->FindNearestCreature(step == STEP_REMOVE_INFESTATION ? NPC_FACELESS_ECHO : NPC_FELGUARD, 32.0f);
        if (!target && step == STEP_DEFEAT_DEMONS)
            target = me->FindNearestCreature(NPC_HAZADUUM, 32.0f);
        if (target && target->IsInCombat() && !me->HasUnitState(UNIT_STATE_CASTING))
        {
            me->SetFacingToObject(target);
            DoCast(target, me->GetEntry() == NPC_ULDUAR_BRANN ? SPELL_BRANN_SHOOT : SPELL_ARCANE_BLAST);
            _shot = 3200;
        }
    }

private:
    uint32 _shot = 1000;
};

class npc_ulduar_companion : public CreatureScript
{
public:
    npc_ulduar_companion() : CreatureScript("npc_ulduar_companion") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->GetEntry() == NPC_MAGNI)
            return new NullCreatureAI(creature);

        return new npc_ulduar_companion_ai(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        InstanceScript* story = creature->GetInstanceScript();
        if (!story)
            return false;

        uint32 step = story->GetData(DATA_STORY_STEP);
        if (creature->GetEntry() == NPC_ULDUAR_KHADGAR && step == STEP_BRING_DOWN_BARRIER && IsExplorer(player))
        {
            AddGossipItemFor(player, MENU_DISPEL, 0, GOSSIP_SENDER_MAIN, DATA_DISPEL);
            SendGossipMenuFor(player, TEXT_DISPEL, creature);
        }
        else if (creature->GetEntry() == NPC_MAGNI && step == STEP_ENTER_PLANETARIUM && IsExplorer(player))
        {
            AddGossipItemFor(player, MENU_ENTER, 0, GOSSIP_SENDER_MAIN, DATA_ENTER);
            SendGossipMenuFor(player, TEXT_ENTER, creature);
        }
        else if (creature->GetEntry() == NPC_MAGNI && CanLeave(player))
        {
            AddGossipItemFor(player, MENU_LEAVE, 0, GOSSIP_SENDER_MAIN, DATA_LEAVE);
            SendGossipMenuFor(player, TEXT_LEAVE, creature);
        }
        else
            return false;

        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if ((creature->GetEntry() == NPC_ULDUAR_KHADGAR && action == DATA_DISPEL) ||
            (creature->GetEntry() == NPC_MAGNI && (action == DATA_ENTER || action == DATA_LEAVE)))
            if (InstanceScript* story = creature->GetInstanceScript())
                story->SetGuidData(action, player->GetGUID());
        return true;
    }
};

struct go_diamond_king_karazhan : public GameObjectAI
{
    explicit go_diamond_king_karazhan(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool isUse) override
    {
        if (isUse && CanLeave(player))
            player->CastSpell(player, SPELL_TO_KARAZHAN, true);
        return true;
    }
};

struct npc_ulduar_invader : public ScriptedAI
{
    explicit npc_ulduar_invader(Creature* creature) : ScriptedAI(creature), _eyes(creature) { }

    void Reset() override
    {
        _cast = urand(3200, 5800);
        _gaze = 2000;
        _eyes.DespawnAll();
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_BEAMING_EYE)
            _eyes.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _eyes.Despawn(summon);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _eyes.DespawnAll();
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (attacker && !attacker->GetCharmerOrOwnerPlayerOrPlayerItself() && me->HealthBelowPctDamaged(10, damage))
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (!IsExplorer(me->SelectNearestPlayer(55.0f)))
        {
            EnterEvadeMode(EVADE_REASON_NO_HOSTILES);
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (me->GetEntry() == NPC_HAZADUUM)
        {
            if (_gaze <= diff)
            {
                if (Player* target = me->SelectNearestPlayer(40.0f))
                    me->CastSpell(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), SPELL_BEAMING_EYE, true);
                _gaze = 11500;
            }
            else
                _gaze -= diff;
        }

        if (_cast <= diff)
        {
            switch (me->GetEntry())
            {
                case NPC_FACELESS_ECHO:
                    DoCastAOE(SPELL_GLUTTONOUS_SHADOWS);
                    _cast = urand(10500, 13700);
                    break;
                case NPC_FELGUARD:
                    DoCastAOE(SPELL_FEL_CLEAVE);
                    _cast = urand(9500, 12300);
                    break;
                case NPC_HAZADUUM:
                    DoCastVictim(SPELL_SHADOW_BOLT);
                    _cast = 3600;
                    break;
                default:
                    break;
            }
        }
        else
            _cast -= diff;

        DoMeleeAttackIfReady();
    }

private:
    SummonList _eyes;
    uint32 _cast = 0;
    uint32 _gaze = 0;
};

struct npc_ulduar_beaming_eye : public NullCreatureAI
{
    explicit npc_ulduar_beaming_eye(Creature* creature) : NullCreatureAI(creature) { }

    void IsSummonedBy(Unit* /*summoner*/) override
    {
        me->CastSpell(me, SPELL_BEAMING_GAZE, true);
        me->GetMotionMaster()->MoveRotate(10000, ROTATE_DIRECTION_LEFT);
    }
};

struct at_ulduar_beaming_gaze : public AreaTriggerAI
{
    explicit at_ulduar_beaming_gaze(AreaTrigger* trigger) : AreaTriggerAI(trigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (IsExplorer(unit->ToPlayer()))
            if (Unit* caster = at->GetCaster())
                caster->CastSpell(unit, SPELL_GAZE_HIT, true);
    }

    void OnUnitExit(Unit* unit) override
    {
        unit->RemoveAurasDueToSpell(SPELL_GAZE_HIT, at->GetCasterGuid());
    }
};

// Hiding in the Stacks - Guardian's Library

namespace
{
    enum LibrarySteps : uint32
    {
        STEP_BOOKKEEPING       = 2083,
        STEP_SUBDUE_GUARDIANS  = 2065,
        STEP_DEFEND_KARAZHAN   = 2081,
        STEP_KNOWLEDGE_IS_KEY  = 2824,
        STEP_WORDS_OF_THE_WISE = 2087
    };

    enum LibraryData : uint32
    {
        DATA_SUBDUE_GUARDIAN     = 20,
        DATA_REACTIVATE_GUARDIAN = 21,
        NPC_LIBRARY_KHADGAR      = 101628,
        GO_NOTABLE_ANTIQUITIES   = 253980
    };

    class KarazhanLibrary
    {
    public:
        explicit KarazhanLibrary(StoryScenario& story) : _story(story) { }

        void Enter();
        void OnDeath(Unit* unit);
        bool FoundTome() const { return _found; }
        void SetGuidData(uint32 type, ObjectGuid guid);
        void Update(uint32 diff, Player* player);

    private:
        void RestoreTomes();
        void RestoreGuardians();
        void ApproachEntrance(Creature* creature);
        void PrepareGuardian(Creature* creature);
        void HandleEvent(uint32 eventId, Player* player, Creature* khadgar);
        void SearchShelves(Creature* khadgar);
        void RevealTome();
        void OpenPortal(Creature* khadgar);

        StoryScenario& _story;
        EventMap _events;
        ObjectGuid _entrance;
        ObjectGuid _orb;
        ObjectGuid _portal;
        std::array<ObjectGuid, 6> _tomes;
        std::array<bool, 6> _destroyed = { };
        std::array<ObjectGuid, 3> _guardians;
        uint8 _awakened = 0;
        uint8 _subdued = 0;
        bool _calibrated = false;
        std::array<bool, 3> _reactivated = { };
        bool _found = false;
    };

    enum LibraryCriteria : uint32
    {
        CRITERIA_TOME_DESTROYED   = 54690,
        CRITERIA_GUARDIAN_SUBDUED = 54691,
        CRITERIA_GUARDIAN_ENABLED = 48313,
        CRITERIA_TOME_RECOVERED   = 53990,
        CRITERIA_INSTRUCTIONS     = 48316
    };

    enum LibraryActors : uint32
    {
        NPC_AGITATED_TOME        = 101633,
        NPC_ANCIENT_CURATOR      = 101363,
        NPC_SECOND_CURATOR       = 101792,
        NPC_ARCANE_KEEPER        = 101432,
        NPC_ARCANE_DOOR          = 101413,
        NPC_MYSTERIOUS_BOOK      = 101474,
        ITEM_NOTABLE_ANTIQUITIES = 140635,
        GO_PORTAL_TO_DALARAN     = 254004,
        GO_ARCANE_FIELD          = 231090
    };

    enum LibrarySpells : uint32
    {
        SPELL_PORTAL                   = 200886,
        SPELL_KARAZHAN_TELEPORT_VISUAL = 199584,
        SPELL_ENLIGHTEN                = 182756,
        SPELL_ARCANE_INFUSION          = 182754,
        SPELL_LIBRARY_CHANNEL          = 200698,
        SPELL_DEACTIVATION             = 200763,
        SPELL_ACTIVATION               = 200790,
        SPELL_REACTIVATION             = 201976,
        SPELL_ARCANE_BARRIER           = 189597,
        SPELL_ARCANE_IMPACT            = 224254,
        SPELL_CAMERA_SHAKE             = 220434,
        SPELL_SCRYING_ORB              = 199797,
        SPELL_ORB_ARCANE_BEAM          = 200635,
        SPELL_MYSTERIOUS_BOOK          = 200109,
        SPELL_TO_DALARAN               = 224317
    };

    enum LibraryDialogue : uint32
    {
        SAY_OUR_SIDE         = 103782,
        SAY_CALIBRATION      = 103775,
        SAY_REACTIVATE       = 103983,
        SAY_THREAT_DETECTED  = 104113,
        SAY_PROTECTION_MODE  = 104114,
        SAY_ACQUIRING        = 104115,
        CONVERSATION_TOWER   = 3498,
        CONVERSATION_PILLARS = 3499,
        CONVERSATION_SEARCH  = 3500,
        CONVERSATION_TOME    = 3502,
        CONVERSATION_THARZUL = 3479,
        CONVERSATION_MODERA  = 3501
    };

    enum LibraryEvents : uint32
    {
        EVENT_CHECK_TOMES = 1,
        EVENT_KHADGAR,
        EVENT_CLOSE_PORTAL,
        EVENT_CALIBRATION,
        EVENT_AWAKEN,
        EVENT_CHECK_GUARDS,
        EVENT_ADJUST,
        EVENT_REACTIVATE,
        EVENT_REINFORCE,
        EVENT_TOWER,
        EVENT_LIBRARY_PILLARS,
        EVENT_SEARCH,
        EVENT_HIGHLIGHT,
        EVENT_TAKE_BOOK,
        EVENT_INSTRUCTIONS,
        EVENT_LIBRARY_PORTAL,
        EVENT_FINISH
    };

    Position const TomePositions[] =
    {
        { 1616.12f, 2360.60f, 233.60f, 0.50f },
        { 1620.20f, 2347.94f, 233.40f, 1.00f },
        { 1631.33f, 2339.92f, 233.70f, 1.65f },
        { 1647.11f, 2345.51f, 233.20f, 2.50f },
        { 1652.33f, 2359.83f, 233.50f, 2.90f },
        { 1642.04f, 2371.55f, 233.00f, 3.80f }
    };

    struct LibraryGuardian
    {
        uint32 Entry;
        Position Spawn;
        uint32 Line;
    };

    LibraryGuardian const Guardians[] =
    {
        { NPC_ANCIENT_CURATOR, { 1622.0f, 2344.0f, 232.01f, 0.68f }, SAY_THREAT_DETECTED },
        { NPC_SECOND_CURATOR,  { 1647.0f, 2360.0f, 232.01f, 3.46f }, SAY_PROTECTION_MODE },
        { NPC_ARCANE_KEEPER,   { 1641.8f, 2339.0f, 232.01f, 1.92f }, SAY_ACQUIRING }
    };

    Position const Entrance = { 1618.12f, 2375.98f, 232.01f, 5.38f };
    Position const Center = { 1635.38f, 2355.60f, 232.01f, 2.28f };
    Position const ExitPortal = { 1644.89f, 2350.27f, 232.01f, 2.56f };

    Position const ScryingPath[] =
    {
        { 1635.38f, 2355.60f, 234.01f },
        { 1643.13f, 2369.72f, 234.83f },
        { 1631.19f, 2373.48f, 234.00f },
        { 1616.12f, 2360.60f, 235.30f },
        { 1620.20f, 2347.94f, 234.15f },
        { 1631.33f, 2339.92f, 235.10f },
        { 1640.51f, 2338.45f, 234.78f }
    };

    bool HasTome(Player* player)
    {
        return player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) == QUEST_STATUS_COMPLETE &&
            player->HasItemCount(ITEM_NOTABLE_ANTIQUITIES);
    }

    GameObject* SummonArcaneBarrier(Creature* caster, Position const& position, float scale)
    {
        // The arcane field is visual only. The rune door has its own invisible
        // collision model, and the reactivated sentries must reach the exit.
        GameObject* field = caster->SummonGameObject(GO_ARCANE_FIELD, position,
            QuaternionData::fromEulerAnglesZYX(position.GetOrientation(), 0.0f, 0.0f), DAY);
        if (field)
        {
            field->SetObjectScale(scale);
            field->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
            field->EnableCollision(false);
        }
        return field;
    }
}

void KarazhanLibrary::Enter()
{
    if (TempSummon* portal = _story.instance->SummonCreature(NPC_ARCANE_DOOR, Entrance))
    {
        _entrance = portal->GetGUID();
        portal->SetDisplayId(11686);
        portal->CastSpell(portal, SPELL_PORTAL, true);
    }

    RestoreTomes();
}

void KarazhanLibrary::RestoreTomes()
{
    static_assert(std::size(TomePositions) == std::tuple_size_v<decltype(_tomes)>);

    // A living book that vanishes is still part of the objective.
    for (size_t i = 0; i < _tomes.size(); ++i)
        if (!_destroyed[i] && !_story.instance->GetCreature(_tomes[i]))
            if (TempSummon* tome = _story.instance->SummonCreature(NPC_AGITATED_TOME, TomePositions[i], nullptr, 3500))
            {
                _tomes[i] = tome->GetGUID();
                tome->SetTempSummonType(TEMPSUMMON_CORPSE_TIMED_DESPAWN);
                tome->SetCanFly(true);
                tome->SetDisableGravity(true);
                tome->GetMotionMaster()->MoveRandom(3.0f);
            }

    _events.ScheduleEvent(EVENT_CHECK_TOMES, 2000);
}

void KarazhanLibrary::OnDeath(Unit* unit)
{
    if (_story.Step() != STEP_BOOKKEEPING || unit->GetEntry() != NPC_AGITATED_TOME)
        return;

    for (size_t i = 0; i < _tomes.size(); ++i)
        if (_tomes[i] == unit->GetGUID() && !_destroyed[i])
        {
            _destroyed[i] = true;
            _story.Credit(CRITERIA_TOME_DESTROYED);
            if (_story.Step() == STEP_SUBDUE_GUARDIANS)
            {
                _events.CancelEvent(EVENT_CHECK_TOMES);
                _events.ScheduleEvent(EVENT_KHADGAR, 1200);
            }
            break;
        }
}

void KarazhanLibrary::PrepareGuardian(Creature* creature)
{
    creature->SetReactState(REACT_PASSIVE);
    creature->CombatStop(true);
    creature->DeleteThreatList();
    creature->RemoveAllAuras();
    creature->SetFullHealth();
    creature->setFaction(35);
    creature->GetMotionMaster()->MoveIdle();
    creature->SetStandState(UNIT_STAND_STATE_KNEEL);
    creature->CastSpell(creature, SPELL_DEACTIVATION, true);
    if (_calibrated)
        creature->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
}

void KarazhanLibrary::RestoreGuardians()
{
    static_assert(std::size(Guardians) == std::tuple_size_v<decltype(_guardians)>);

    // Recreate each guardian in its last state. Defenders already sent
    // against the Legion should never reappear in the library.
    for (uint8 i = 0; i < _awakened; ++i)
    {
        if (_reactivated[i])
            continue;

        Creature* guardian = _story.instance->GetCreature(_guardians[i]);
        if (guardian && guardian->IsAlive())
            continue;

        if (TempSummon* guard = _story.instance->SummonCreature(Guardians[i].Entry, Guardians[i].Spawn))
        {
            _guardians[i] = guard->GetGUID();
            if (i < _subdued)
                PrepareGuardian(guard);
            else
            {
                guard->CastSpell(guard, SPELL_ARCANE_INFUSION, true);
                if (Player* player = _story.Participant())
                    guard->AI()->AttackStart(player);
            }
        }
    }
}

void KarazhanLibrary::ApproachEntrance(Creature* creature)
{
    creature->SetWalk(false);
    creature->GetMotionMaster()->MovePoint(1, Entrance);
}

void KarazhanLibrary::SetGuidData(uint32 type, ObjectGuid guid)
{
    Creature* guard = _story.instance->GetCreature(guid);
    if (!guard || !guard->IsAlive())
        return;

    if (type == DATA_SUBDUE_GUARDIAN && _story.Step() == STEP_SUBDUE_GUARDIANS &&
        _subdued < _awakened && _guardians[_subdued] == guid)
    {
        ++_subdued;
        PrepareGuardian(guard);
        _story.Credit(CRITERIA_GUARDIAN_SUBDUED);
        if (_subdued < _guardians.size())
            _events.ScheduleEvent(EVENT_AWAKEN, 2800);
        else
            _events.ScheduleEvent(EVENT_ADJUST, 1000);
    }
    else if (type == DATA_REACTIVATE_GUARDIAN && _calibrated && _story.Step() == STEP_DEFEND_KARAZHAN)
    {
        for (size_t i = 0; i < _guardians.size(); ++i)
            if (_guardians[i] == guid && !_reactivated[i])
            {
                _reactivated[i] = true;
                guard->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                guard->RemoveAurasDueToSpell(SPELL_DEACTIVATION);
                guard->SetStandState(UNIT_STAND_STATE_STAND);
                guard->CastSpell(guard, SPELL_ACTIVATION, true);
                guard->Say(Guardians[i].Line);
                ApproachEntrance(guard);
                _story.Credit(CRITERIA_GUARDIAN_ENABLED);
                if (_story.Step() == STEP_KNOWLEDGE_IS_KEY)
                {
                    _events.CancelEvent(EVENT_CHECK_GUARDS);
                    _events.ScheduleEvent(EVENT_TOWER, 5300);
                }
                break;
            }
    }
}

void KarazhanLibrary::Update(uint32 diff, Player* player)
{
    if (!player || !player->IsAlive())
        return;

    QuestStatus status = player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS);
    if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
        return;

    // The chest fires event 53990 when opened, before a player with full
    // bags can take its contents. Wait for the actual quest item.
    if (_found && _story.Step() == STEP_KNOWLEDGE_IS_KEY && HasTome(player))
    {
        _story.Credit(CRITERIA_TOME_RECOVERED, player);
        _story.Dialogue(CONVERSATION_THARZUL);
        _events.ScheduleEvent(EVENT_INSTRUCTIONS, 6300);
    }

    if (Creature* khadgar = _story.GetCreature(NPC_LIBRARY_KHADGAR))
    {
        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
            HandleEvent(eventId, player, khadgar);
    }
}

void KarazhanLibrary::SearchShelves(Creature* khadgar)
{
    _story.Dialogue(CONVERSATION_SEARCH);
    khadgar->CastSpell(khadgar, SPELL_LIBRARY_CHANNEL, true);
    if (TempSummon* orb = _story.instance->SummonCreature(NPC_MYSTERIOUS_BOOK, ScryingPath[0]))
    {
        _orb = orb->GetGUID();
        orb->SetDisplayId(11686);
        orb->SetCanFly(true);
        orb->SetDisableGravity(true);
        orb->CastSpell(orb, SPELL_SCRYING_ORB, true);
        orb->SetSpeed(MOVE_FLIGHT, 6.0f);
        orb->GetMotionMaster()->MoveSmoothPath(1, ScryingPath, std::size(ScryingPath), false, true);
    }
    _events.ScheduleEvent(EVENT_HIGHLIGHT, 14700);
}

void KarazhanLibrary::RevealTome()
{
    if (GameObject* book = _story.GetGameObject(GO_NOTABLE_ANTIQUITIES))
    {
        _found = true;
        book->RemoveFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
        if (TempSummon* focus = _story.instance->SummonCreature(NPC_MYSTERIOUS_BOOK, book->GetPosition(), nullptr, 30000))
        {
            focus->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
            focus->SetDisplayId(11686);
            focus->CastSpell(focus, SPELL_MYSTERIOUS_BOOK, true);
            if (Creature* orb = _story.instance->GetCreature(_orb))
            {
                orb->CastSpell(focus, SPELL_ORB_ARCANE_BEAM, true);
                orb->DespawnOrUnsummon(10000);
            }
        }
        _events.ScheduleEvent(EVENT_TAKE_BOOK, 4000);
    }
    else
        _events.ScheduleEvent(EVENT_HIGHLIGHT, 1000);
}

void KarazhanLibrary::OpenPortal(Creature* khadgar)
{
    if (GameObject* portal = khadgar->SummonGameObject(GO_PORTAL_TO_DALARAN, ExitPortal,
        QuaternionData::fromEulerAnglesZYX(ExitPortal.GetOrientation(), 0.0f, 0.0f), DAY))
    {
        _portal = portal->GetGUID();
        portal->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
    }
}

void KarazhanLibrary::HandleEvent(uint32 eventId, Player* player, Creature* khadgar)
{
    switch (eventId)
    {
        case EVENT_CHECK_TOMES:
            RestoreTomes();
            break;
        case EVENT_KHADGAR:
            khadgar->SetVisible(true);
            khadgar->CastSpell(khadgar, SPELL_KARAZHAN_TELEPORT_VISUAL, true);
            khadgar->GetMotionMaster()->MovePoint(2, Center);
            khadgar->Say(SAY_OUR_SIDE, player);
            _events.ScheduleEvent(EVENT_CLOSE_PORTAL, 3500);
            break;
        case EVENT_CLOSE_PORTAL:
            if (Creature* portal = _story.instance->GetCreature(_entrance))
            {
                khadgar->SetFacingToObject(portal);
                portal->CastSpell(portal, SPELL_ARCANE_IMPACT, true);
                portal->RemoveAurasDueToSpell(SPELL_PORTAL);
            }
            _events.ScheduleEvent(EVENT_CALIBRATION, 3100);
            break;
        case EVENT_CALIBRATION:
            khadgar->Say(SAY_CALIBRATION, player);
            _events.ScheduleEvent(EVENT_AWAKEN, 5800);
            break;
        case EVENT_AWAKEN:
            if (_awakened >= _guardians.size())
                break;
            if (!_awakened)
                _events.ScheduleEvent(EVENT_CHECK_GUARDS, 2000);
            ++_awakened;
            RestoreGuardians();
            break;
        case EVENT_CHECK_GUARDS:
            RestoreGuardians();
            _events.ScheduleEvent(EVENT_CHECK_GUARDS, 2000);
            break;
        case EVENT_ADJUST:
            khadgar->Say(SAY_REACTIVATE, player);
            khadgar->CastSpell(khadgar, SPELL_LIBRARY_CHANNEL, true);
            _events.ScheduleEvent(EVENT_REACTIVATE, 4300);
            break;
        case EVENT_REACTIVATE:
            _calibrated = true;
            khadgar->RemoveAurasDueToSpell(SPELL_LIBRARY_CHANNEL);
            for (ObjectGuid guid : _guardians)
                if (Creature* guard = _story.instance->GetCreature(guid))
                {
                    guard->CastSpell(guard, SPELL_ARCANE_IMPACT, true);
                    guard->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                }
            khadgar->SetWalk(true);
            khadgar->GetMotionMaster()->MovePoint(3, 1623.72f, 2369.13f, 232.01f);
            _events.ScheduleEvent(EVENT_REINFORCE, 7700);
            break;
        case EVENT_REINFORCE:
            khadgar->CastSpell(khadgar, SPELL_LIBRARY_CHANNEL, true);
            SummonArcaneBarrier(khadgar, Entrance, 0.16f);
            if (Creature* door = _story.instance->GetCreature(_entrance))
                door->CastSpell(door, SPELL_ARCANE_BARRIER, true);
            break;
        case EVENT_TOWER:
            player->CastSpell(player, SPELL_CAMERA_SHAKE, true);
            _story.Dialogue(CONVERSATION_TOWER);
            _events.ScheduleEvent(EVENT_LIBRARY_PILLARS, 7250);
            break;
        case EVENT_LIBRARY_PILLARS:
            khadgar->RemoveAurasDueToSpell(SPELL_LIBRARY_CHANNEL);
            khadgar->SetWalk(false);
            khadgar->GetMotionMaster()->MovePoint(4, Center);
            _story.Dialogue(CONVERSATION_PILLARS);
            _events.ScheduleEvent(EVENT_SEARCH, 12400);
            break;
        case EVENT_SEARCH:
            SearchShelves(khadgar);
            break;
        case EVENT_HIGHLIGHT:
            khadgar->RemoveAurasDueToSpell(SPELL_LIBRARY_CHANNEL);
            RevealTome();
            break;
        case EVENT_TAKE_BOOK:
            if (_story.Step() == STEP_KNOWLEDGE_IS_KEY)
                _story.Dialogue(CONVERSATION_TOME);
            break;
        case EVENT_INSTRUCTIONS:
            khadgar->SetFacingToObject(player);
            _story.Dialogue(CONVERSATION_MODERA);
            _events.ScheduleEvent(EVENT_LIBRARY_PORTAL, 14300);
            _events.ScheduleEvent(EVENT_FINISH, 22300);
            break;
        case EVENT_LIBRARY_PORTAL:
            OpenPortal(khadgar);
            break;
        case EVENT_FINISH:
            if (!_story.instance->GetGameObject(_portal))
                OpenPortal(khadgar);
            if (GameObject* portal = _story.instance->GetGameObject(_portal))
            {
                _story.Credit(CRITERIA_INSTRUCTIONS, player);
                portal->RemoveFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
            }
            else
                _events.ScheduleEvent(EVENT_FINISH, 1000);
            break;
        default:
            break;
    }
}

struct npc_karazhan_agitated_tome : public ScriptedAI
{
    explicit npc_karazhan_agitated_tome(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _enlighten = urand(2500, 5000);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_enlighten <= diff)
        {
            DoCastVictim(SPELL_ENLIGHTEN);
            _enlighten = urand(8000, 11000);
        }
        else
            _enlighten -= diff;

        DoMeleeAttackIfReady();
    }

private:
    uint32 _enlighten = 0;
};

struct npc_karazhan_library_guardian : public ScriptedAI
{
    explicit npc_karazhan_library_guardian(Creature* creature) : ScriptedAI(creature) { }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (me->GetReactState() == REACT_PASSIVE)
        {
            damage = 0;
            return;
        }

        if (!me->HealthBelowPctDamaged(10, damage))
            return;

        damage = 0;
        if (attacker && attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
            if (InstanceScript* story = me->GetInstanceScript())
                story->SetGuidData(DATA_SUBDUE_GUARDIAN, me->GetGUID());
    }

    bool CanActivate(Player* player) const
    {
        return player && player->IsAlive() && player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) == QUEST_STATUS_INCOMPLETE &&
            player->IsWithinDistInMap(me, INTERACTION_DISTANCE) && me->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        if (CanActivate(clicker->ToPlayer()))
        {
            clicker->CastSpell(me, SPELL_REACTIVATION, false);
            result = true;
        }
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_REACTIVATION && CanActivate(caster->ToPlayer()))
            if (InstanceScript* story = me->GetInstanceScript())
                story->SetGuidData(DATA_REACTIVATE_GUARDIAN, me->GetGUID());
    }

    void MovementInform(uint32 type, uint32 point) override
    {
        if (type == POINT_MOTION_TYPE && point == 1)
        {
            me->CastSpell(me, SPELL_KARAZHAN_TELEPORT_VISUAL, true);
            me->DespawnOrUnsummon(450);
        }
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (me->GetReactState() != REACT_PASSIVE && UpdateVictim())
            DoMeleeAttackIfReady();
    }
};

struct go_notable_antiquities : public GameObjectAI
{
    explicit go_notable_antiquities(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool /*isUse*/) override
    {
        InstanceScript* story = go->GetInstanceScript();
        return !story || story->GetData(DATA_STORY_STEP) != STEP_KNOWLEDGE_IS_KEY ||
            go->HasFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE) || !player->IsWithinDistInMap(go, INTERACTION_DISTANCE) ||
            player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) != QUEST_STATUS_INCOMPLETE;
    }
};

struct go_library_dalaran_portal : public GameObjectAI
{
    explicit go_library_dalaran_portal(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool isUse) override
    {
        if (isUse && !go->HasFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE) && player->IsAlive() &&
            !player->IsBeingTeleported() && !player->IsInCombat() && HasTome(player) &&
            player->IsWithinDistInMap(go, INTERACTION_DISTANCE))
            player->CastSpell(player, SPELL_TO_DALARAN, true);
        return true;
    }
};

// Hiding in the Stacks - The Quest for the Pillars

namespace
{
    enum KarazhanSteps : uint32
    {
        STEP_THE_ARCHMAGE     = 2043,
        STEP_VISIONS          = 2053,
        STEP_MEDIVHS_DEFENSES = 2812,
        STEP_NOT_ALONE        = 2056,
        STEP_BREAKING_IN      = 2054,
        STEP_WISPED_AWAY      = 2082
    };

    enum KarazhanCriteria : uint32
    {
        CRITERIA_MEET_KHADGAR      = 48024,
        CRITERIA_HEAR_STORY        = 48236,
        CRITERIA_DISABLE_PROTECTOR = 53924,
        CRITERIA_STAY_WITH_KHADGAR = 48256,
        CRITERIA_PROTECTIVE_RUNE   = 48114,
        CRITERIA_ESCAPE            = 48257
    };

    enum KarazhanActors : uint32
    {
        NPC_KARAZHAN_KHADGAR  = 101159,
        NPC_VISION_MOROES     = 101276,
        NPC_VISION_KHADGAR    = 101281,
        NPC_VISION_MEDIVH     = 101285,
        NPC_ECHO_OF_MEDIVH    = 102257,
        NPC_ARCANE_PROTECTOR  = 112525,
        NPC_THARZUL           = 102258,
        NPC_FELBLADE_SENTRY   = 103892,
        NPC_RAGING_BERSERKER  = 103905,
        NPC_MARK_KIRIN_TOR    = 101407,
        NPC_BALCONY_PROTECTOR = 101328,
        GO_ARCANE_BARRIER     = 249386,
        GO_GUARDIANS_ARCANUM  = 246020
    };

    enum KarazhanSpells : uint32
    {
        SPELL_GHOSTLY_VISIONS     = 199612,
        SPELL_ARCANE_CHANNELING   = 224243,
        SPELL_GOLEM_ACTIVATION    = 224256,
        SPELL_FIST_OF_STONE       = 29840,
        SPELL_FEL_FIRE            = 200090,
        SPELL_ARCANE_RUNE         = 199792,
        SPELL_KHADGAR_ARCANE_BEAM = 199802,
        SPELL_DEACTIVATE_RUNE     = 199838,
        SPELL_ACTIVATION_RUNE     = 199840,
        SPELL_TRAP_SENTRY         = 194124,
        SPELL_PORTAL_TELEPORT     = 224316,
        SPELL_ENTER_LIBRARY       = 202029,
        SPELL_TO_MODERA           = 224317
    };

    enum KarazhanDialogue : uint32
    {
        CONVERSATION_ARCHMAGE    = 936,
        CONVERSATION_ARRIVAL     = 939,
        CONVERSATION_STUDENTS    = 941,
        CONVERSATION_TRUST       = 948,
        CONVERSATION_SENTRIES    = 3487,
        CONVERSATION_LOOK_OUT    = 1010,
        MENU_LET_US_BEGIN        = 19155,
        TEXT_LET_US_BEGIN        = 28058,
        SAY_YOUNG_SPY            = 103639,
        SAY_SAFEGUARDS           = 103696,
        SAY_DEFENSE_MODE         = 13449,
        CONVERSATION_COMPROMISED = 1242,
        CONVERSATION_WAY_CLEAR   = 3489,
        SAY_HOLD_THEM            = 104827,
        SAY_SARGERAS             = 104008,
        SAY_THESE_RUNES          = 121289,
        YELL_WARDS               = 103683,
        YELL_THE_BOOK            = 103783,
        YELL_INTRUDER            = 103673
    };

    enum KarazhanEvents : uint32
    {
        EVENT_WALK_TO_STAIRS = 1,
        EVENT_WAIT_AT_STAIRS,
        EVENT_VISIONS,
        EVENT_KARAZHAN_CLIMB,
        EVENT_FADE_MOROES,
        EVENT_BALCONY,
        EVENT_LEAVE_BALCONY,
        EVENT_SAFEGUARDS,
        EVENT_ECHO,
        EVENT_KARAZHAN_ATTACK,
        EVENT_CHECK_PROTECTOR,
        EVENT_COMPROMISED,
        EVENT_TREMOR,
        EVENT_FIRE,
        EVENT_DEMONS,
        EVENT_SHIELD,
        EVENT_STAY_WITH_KHADGAR,
        EVENT_RETURN_TO_DOOR,
        EVENT_RUNES,
        EVENT_HELP,
        EVENT_UPSTAIRS,
        EVENT_WARDS,
        EVENT_PREPARE_BOOK,
        EVENT_READ_BOOK,
        EVENT_SENTRY,
        EVENT_TRAP_SENTRY
    };

    constexpr uint32 DATA_BEGIN = 10;

    ObjectData const KarazhanCreatureData[] =
    {
        { NPC_KARAZHAN_KHADGAR, NPC_KARAZHAN_KHADGAR },
        { NPC_VISION_MOROES, NPC_VISION_MOROES },
        { NPC_VISION_KHADGAR, NPC_VISION_KHADGAR },
        { NPC_VISION_MEDIVH, NPC_VISION_MEDIVH },
        { NPC_ECHO_OF_MEDIVH, NPC_ECHO_OF_MEDIVH },
        { NPC_ARCANE_PROTECTOR, NPC_ARCANE_PROTECTOR },
        { NPC_THARZUL, NPC_THARZUL },
        { NPC_BALCONY_PROTECTOR, NPC_BALCONY_PROTECTOR },
        { NPC_LIBRARY_KHADGAR, NPC_LIBRARY_KHADGAR },
        { 0, 0 }
    };

    ObjectData const KarazhanGameObjectData[] =
    {
        { GO_ARCANE_BARRIER, GO_ARCANE_BARRIER },
        { GO_GUARDIANS_ARCANUM, GO_GUARDIANS_ARCANUM },
        { GO_NOTABLE_ANTIQUITIES, GO_NOTABLE_ANTIQUITIES },
        { 0, 0 }
    };

    Position const Lobby[] =
    {
        { 1717.5f, 2280.7f, 49.9f },
        { 1724.9f, 2283.5f, 49.9f },
        { 1733.0f, 2287.1f, 52.3f },
        { 1734.9f, 2288.0f, 53.7f },
        { 1736.4f, 2289.6f, 53.1f },
        { 1742.2f, 2295.7f, 53.0f },
        { 1745.3f, 2298.4f, 53.7f },
        { 1755.3f, 2297.4f, 53.7f }
    };

    Position const GrandStaircase[] =
    {
        { 1755.3f, 2297.4f, 53.7f },
        { 1759.7f, 2296.9f, 53.7f },
        { 1780.0f, 2294.7f, 66.8f },
        { 1789.3f, 2293.8f, 66.8f },
        { 1808.9f, 2291.7f, 80.0f },
        { 1814.0f, 2291.1f, 80.0f },
        { 1833.4f, 2275.0f, 80.0f }
    };

    Position const ProtectorSpawn = { 1842.14f, 2246.86f, 79.98f, 1.95f };
    Position const RuneDoor = { 1855.6f, 2249.9f, 79.97f, 6.04f };
    Position const StairBarrier = { 1808.8f, 2291.7f, 79.98f, 3.04f };

    Position const ToBalcony[] =
    {
        { 1850.0f, 2254.6f, 79.98f },
        { 1852.4f, 2249.6f, 79.98f },
        { 1855.3f, 2248.6f, 79.98f },
        { 1862.4f, 2248.2f, 79.98f },
        { 1865.8f, 2246.9f, 79.98f },
        { 1864.9f, 2241.7f, 79.98f },
        { 1865.8f, 2240.0f, 81.50f },
        { 1869.9f, 2232.3f, 85.80f },
        { 1871.2f, 2232.8f, 87.90f },
        { 1872.3f, 2242.7f, 93.90f },
        { 1874.5f, 2261.3f, 93.90f },
        { 1874.8f, 2264.1f, 92.60f }
    };

    Position const OperaPortal = { 1888.09f, 2450.82f, 114.56f, 5.52f };
    Position const Library = { 1619.32f, 2374.25f, 232.01f, 5.38f };

    void ChannelBeam(Creature* khadgar, Creature* target)
    {
        // Arcane Beam has a chain effect but no casting animation. Casting
        // Arcane Channeling here would interrupt the beam.
        khadgar->SetFacingToObject(target);
        khadgar->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_SPELL_CHANNEL_DIRECTED);
        khadgar->CastSpell(target, SPELL_KHADGAR_ARCANE_BEAM, true);
    }

    bool HasMission(Player const* player)
    {
        return player && player->IsAlive() && player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) == QUEST_STATUS_INCOMPLETE;
    }
}

class instance_quest_for_the_pillars : public InstanceMapScript
{
public:
    instance_quest_for_the_pillars() : InstanceMapScript("instance_quest_for_the_pillars", MAP_KARAZHAN) { }

    bool GetScenarioExit(Player const* player, WorldLocation& location) const override
    {
        QuestStatus status = player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS);
        if (status == QUEST_STATUS_COMPLETE)
            return ExitAtSpellTarget(location, SPELL_TO_MODERA);
        if (status == QUEST_STATUS_INCOMPLETE)
            return ExitAtSpellTarget(location, SPELL_TO_KARAZHAN, EFFECT_2);
        return false;
    }

    struct instance_quest_for_the_pillars_InstanceMapScript : public StoryScenario
    {
        explicit instance_quest_for_the_pillars_InstanceMapScript(InstanceMap* map) : StoryScenario(map)
        {
            LoadObjectData(KarazhanCreatureData, KarazhanGameObjectData);
        }

        void OnPlayerEnter(Player* player) override
        {
            if (HasMission(player) || player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) == QUEST_STATUS_COMPLETE)
                if (InstanceScenario* scenario = instance->GetInstanceScenario())
                    scenario->SetCheckpoint(_checkpoint);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            StoryScenario::OnCreatureCreate(creature);
            switch (creature->GetEntry())
            {
                case NPC_KARAZHAN_KHADGAR:
                case NPC_VISION_MOROES:
                case NPC_VISION_KHADGAR:
                case NPC_VISION_MEDIVH:
                case NPC_ECHO_OF_MEDIVH:
                case NPC_THARZUL:
                case NPC_LIBRARY_KHADGAR:
                    creature->setActive(true);
                    creature->SetReactState(REACT_PASSIVE);
                    creature->SetVisible(false);
                    break;
                case NPC_MARK_KIRIN_TOR:
                    (creature->GetPositionY() > 2250.0f ? _leftMark : _rightMark) = creature->GetGUID();
                    creature->SetVisible(false);
                    break;
                case NPC_BALCONY_PROTECTOR:
                    creature->SetReactState(REACT_PASSIVE);
                    creature->SetStandState(UNIT_STAND_STATE_KNEEL);
                    break;
                default:
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* object) override
        {
            StoryScenario::OnGameObjectCreate(object);
            if (object->GetEntry() == GO_GUARDIANS_ARCANUM)
                object->ApplyModFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE, !_bookReady);
            else if (object->GetEntry() == GO_ARCANE_BARRIER && _open)
                object->SetGoState(GO_STATE_ACTIVE);
            else if (object->GetEntry() == GO_NOTABLE_ANTIQUITIES)
                object->ApplyModFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE, !_library || !_library->FoundTome());
        }

        void SetGuidData(uint32 type, ObjectGuid guid) override
        {
            if (_library)
            {
                _library->SetGuidData(type, guid);
                return;
            }

            Player* player = ObjectAccessor::GetPlayer(instance, guid);
            if (!HasMission(player))
                return;

            if (type == DATA_BEGIN && Step() == STEP_THE_ARCHMAGE)
                if (Creature* khadgar = GetCreature(NPC_KARAZHAN_KHADGAR))
                    if (khadgar->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP) && player->IsWithinDistInMap(khadgar, INTERACTION_DISTANCE))
                    {
                        khadgar->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                        Credit(CRITERIA_MEET_KHADGAR, player);
                        Dialogue(CONVERSATION_ARRIVAL);
                        _events.ScheduleEvent(EVENT_VISIONS, 18100);
                    }
        }

        void Appear(uint32 entry)
        {
            if (Creature* actor = GetCreature(entry))
            {
                actor->SetVisible(true);
                if (entry != NPC_KARAZHAN_KHADGAR)
                    actor->CastSpell(actor, SPELL_GHOSTLY_VISIONS, true);

                actor->CastSpell(actor, SPELL_KARAZHAN_TELEPORT_VISUAL, true);
            }
        }

        void Ascend(uint32 entry, float offset, bool stopAtLanding)
        {
            if (Creature* actor = GetCreature(entry))
            {
                std::array<Position, std::size(GrandStaircase)> path;
                for (size_t i = 0; i < path.size(); ++i)
                    path[i].Relocate(GrandStaircase[i].GetPositionX(), GrandStaircase[i].GetPositionY() + offset, GrandStaircase[i].GetPositionZ());

                actor->GetMotionMaster()->MoveSmoothPath(1, path.data(), path.size() - (stopAtLanding ? 1 : 0), true);
            }
        }

        void OnUnitDeath(Unit* unit) override
        {
            if (_library)
                _library->OnDeath(unit);
            else if (Step() == STEP_MEDIVHS_DEFENSES && unit->GetGUID() == GetGuidData(NPC_ARCANE_PROTECTOR))
            {
                _events.CancelEvent(EVENT_CHECK_PROTECTOR);
                Credit(CRITERIA_DISABLE_PROTECTOR);
                _events.ScheduleEvent(EVENT_COMPROMISED, 1100);
            }
        }

        void ProcessEvent(WorldObject* object, uint32 eventId) override
        {
            Player* player = Participant();
            if (!HasMission(player))
                return;

            if (eventId == CRITERIA_PROTECTIVE_RUNE && Step() == STEP_BREAKING_IN)
            {
                // The channel has one periodic tick at eight seconds. Stopping
                // the spell before that tick must leave both runes intact.
                Creature* mark = instance->GetCreature(_rightMark);
                if (!mark || !mark->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) ||
                    !player->IsWithinDistInMap(mark, INTERACTION_DISTANCE) || !player->HasAura(SPELL_DEACTIVATE_RUNE))
                    return;

                mark->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                if (Creature* khadgar = GetCreature(NPC_KARAZHAN_KHADGAR))
                {
                    khadgar->InterruptNonMeleeSpells(false, SPELL_KHADGAR_ARCANE_BEAM);
                    khadgar->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_ONESHOT_NONE);
                }
                mark->SetVisible(false);
                if (Creature* left = instance->GetCreature(_leftMark))
                    left->SetVisible(false);
                if (GameObject* door = GetGameObject(GO_ARCANE_BARRIER))
                    door->SetGoState(GO_STATE_ACTIVE);
                if (GameObject* field = instance->GetGameObject(_ward))
                    field->Delete();

                _open = true;
                Credit(eventId, player);
                _events.ScheduleEvent(EVENT_UPSTAIRS, 600);
            }
            else if (eventId == CRITERIA_ESCAPE && Step() == STEP_WISPED_AWAY && object == player &&
                player->IsWithinDist3d(&Library, 12.0f))
            {
                Credit(eventId, player);
                if (Step() != STEP_BOOKKEEPING)
                    return;

                _checkpoint = 5667;
                instance->GetInstanceScenario()->SetCheckpoint(_checkpoint);
                _library.emplace(*this).Enter();
            }
        }

        void CheckFlight(Player* player)
        {
            if (!_bookReady || player->IsBeingTeleported() || player->IsInFlight())
                return;

            // Flight 5913 ends in midair above the Opera Hall. The taxi node
            // itself points at the far side of the portal (also used by
            // instant taxis), in the Guardian's Library.
            if (player->IsWithinDist3d(&OperaPortal, 15.0f))
            {
                player->CleanupAfterTaxiFlight();
                player->CastSpell(player, SPELL_PORTAL_TELEPORT, true);
                player->NearTeleportTo(Library);
            }
            else if (player->IsWithinDist3d(&Library, 12.0f))
                player->CastSpell(player, SPELL_ENTER_LIBRARY, true);
        }

        void Update(uint32 diff) override
        {
            Player* player = Participant();
            if (!player || player->IsBeingTeleported())
                return;

            // A player who abandons in the tower cannot use the raid exit.
            // Finish an active flight before returning them to the archive.
            if (player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) == QUEST_STATUS_NONE)
            {
                if (!player->IsInFlight() && player->IsAlive())
                    player->CastSpell(player, SPELL_RETURN_TO_ARCHIVE, true);
                return;
            }

            // On a fresh instance after logout the final portal is gone, but
            // the tome in the player's bag still belongs to Modera.
            if (!_library && player->GetQuestStatus(QUEST_HIDING_IN_THE_STACKS) == QUEST_STATUS_COMPLETE)
            {
                player->CastSpell(player, SPELL_TO_MODERA, true);
                return;
            }

            if (_library)
            {
                _library->Update(diff, player);
                return;
            }

            if (!HasMission(player))
                return;

            if (Step() == STEP_WISPED_AWAY)
                CheckFlight(player);

            Creature* khadgar = GetCreature(NPC_KARAZHAN_KHADGAR);
            if (!khadgar)
                return;

            if (!_started && player->GetPositionX() > 1710.0f)
            {
                _started = true;
                Appear(NPC_KARAZHAN_KHADGAR);
                if (GameObject* field = SummonArcaneBarrier(khadgar, RuneDoor, 0.19f))
                    _ward = field->GetGUID();
                khadgar->SetFacingToObject(player);
                Dialogue(CONVERSATION_ARCHMAGE);
                _events.ScheduleEvent(EVENT_WALK_TO_STAIRS, 2750);
            }

            _events.Update(diff);
            while (uint32 eventId = _events.ExecuteEvent())
                if (eventId >= EVENT_COMPROMISED)
                    HandleInvasion(eventId, player, khadgar);
                else
                    HandleEvent(eventId, player, khadgar);
        }

        void HandleEvent(uint32 eventId, Player* player, Creature* khadgar)
        {
            switch (eventId)
            {
                case EVENT_WALK_TO_STAIRS:
                    khadgar->GetMotionMaster()->MoveSmoothPath(1, Lobby, std::size(Lobby), true);
                    _events.ScheduleEvent(EVENT_WAIT_AT_STAIRS, 17500);
                    break;
                case EVENT_WAIT_AT_STAIRS:
                    if (khadgar->isMoving())
                    {
                        _events.ScheduleEvent(EVENT_WAIT_AT_STAIRS, 250);
                        break;
                    }
                    khadgar->SetFacingToObject(player);
                    khadgar->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                    break;
                case EVENT_VISIONS:
                    Appear(NPC_VISION_MOROES);
                    Appear(NPC_VISION_KHADGAR);
                    Dialogue(CONVERSATION_STUDENTS);
                    Ascend(NPC_VISION_MOROES, -1.2f, true);
                    Ascend(NPC_VISION_KHADGAR, 1.2f, false);
                    _events.ScheduleEvent(EVENT_KARAZHAN_CLIMB, 2300);
                    _events.ScheduleEvent(EVENT_FADE_MOROES, 24000);
                    _events.ScheduleEvent(EVENT_BALCONY, 35500);
                    break;
                case EVENT_KARAZHAN_CLIMB:
                    Ascend(NPC_KARAZHAN_KHADGAR, -1.0f, false);
                    break;
                case EVENT_FADE_MOROES:
                    if (Creature* moroes = GetCreature(NPC_VISION_MOROES))
                        moroes->DespawnOrUnsummon(0, Seconds(86400));
                    break;
                case EVENT_BALCONY:
                    if (!player->IsWithinDistInMap(khadgar, 35.0f) || player->GetPositionZ() < 77.0f)
                    {
                        _events.ScheduleEvent(EVENT_BALCONY, 500);
                        break;
                    }
                    _checkpoint = 5668;
                    instance->GetInstanceScenario()->SetCheckpoint(_checkpoint);
                    Appear(NPC_VISION_MEDIVH);
                    if (Creature* medivh = GetCreature(NPC_VISION_MEDIVH))
                    {
                        medivh->Say(SAY_YOUNG_SPY, player);
                        khadgar->SetFacingToObject(medivh);
                        if (Creature* student = GetCreature(NPC_VISION_KHADGAR))
                            student->SetFacingToObject(medivh);
                    }
                    _events.ScheduleEvent(EVENT_LEAVE_BALCONY, 4500);
                    break;
                case EVENT_LEAVE_BALCONY:
                    if (Creature* medivh = GetCreature(NPC_VISION_MEDIVH))
                    {
                        medivh->SetWalk(true);
                        medivh->GetMotionMaster()->MovePoint(2, 1864.0f, 2286.0f, 93.8f, false);
                        medivh->DespawnOrUnsummon(3500, Seconds(86400));
                    }
                    if (Creature* student = GetCreature(NPC_VISION_KHADGAR))
                    {
                        student->SetWalk(true);
                        student->GetMotionMaster()->MovePoint(2, 1853.4f, 2250.8f, 79.98f, false);
                        student->DespawnOrUnsummon(11800, Seconds(86400));
                    }
                    khadgar->SetWalk(true);
                    khadgar->GetMotionMaster()->MovePoint(2, 1849.6f, 2252.1f, 79.98f, false);
                    Dialogue(CONVERSATION_TRUST);
                    _events.ScheduleEvent(EVENT_SAFEGUARDS, 28950);
                    break;
                case EVENT_SAFEGUARDS:
                    khadgar->Say(SAY_SAFEGUARDS, player);
                    khadgar->CastSpell(khadgar, SPELL_ARCANE_CHANNELING, true);
                    _events.ScheduleEvent(EVENT_ECHO, 6350);
                    break;
                case EVENT_ECHO:
                    Appear(NPC_ECHO_OF_MEDIVH);
                    Dialogue(CONVERSATION_SENTRIES);
                    _events.ScheduleEvent(EVENT_KARAZHAN_ATTACK, 7300);
                    break;
                case EVENT_KARAZHAN_ATTACK:
                    if (!player->IsWithinDistInMap(khadgar, 35.0f))
                    {
                        _events.ScheduleEvent(EVENT_KARAZHAN_ATTACK, 500);
                        break;
                    }
                    if (Creature* echo = GetCreature(NPC_ECHO_OF_MEDIVH))
                        echo->DespawnOrUnsummon(0, Seconds(86400));
                    khadgar->RemoveAurasDueToSpell(SPELL_ARCANE_CHANNELING);
                    Credit(CRITERIA_HEAR_STORY, player);
                    Dialogue(CONVERSATION_LOOK_OUT);
                    _events.ScheduleEvent(EVENT_CHECK_PROTECTOR, 500);
                    break;
                case EVENT_CHECK_PROTECTOR:
                    // A missing sentry must be replaced. Only its death disables it.
                    if (Step() == STEP_MEDIVHS_DEFENSES)
                    {
                        if (!GetCreature(NPC_ARCANE_PROTECTOR))
                            if (TempSummon* sentry = instance->SummonCreature(NPC_ARCANE_PROTECTOR, ProtectorSpawn, nullptr, 6000))
                            {
                                sentry->SetTempSummonType(TEMPSUMMON_CORPSE_TIMED_DESPAWN);
                                sentry->CastSpell(sentry, SPELL_GOLEM_ACTIVATION, true);
                                if (player->IsWithinDistInMap(sentry, 35.0f))
                                    sentry->AI()->AttackStart(player);
                            }
                        _events.ScheduleEvent(EVENT_CHECK_PROTECTOR, 1500);
                    }
                    break;
                default:
                    break;
            }
        }

        void Visual(Position const& position, uint32 spell, uint32 duration = 0)
        {
            if (TempSummon* focus = instance->SummonCreature(NPC_ARCANE_DOOR, position, nullptr, duration))
            {
                focus->SetTempSummonType(duration ? TEMPSUMMON_TIMED_DESPAWN : TEMPSUMMON_MANUAL_DESPAWN);
                focus->SetDisplayId(11686);
                focus->SetDisableGravity(true);
                focus->CastSpell(focus, spell, true);
            }
        }

        void StormTheStairs()
        {
            if (Creature* demon = GetCreature(NPC_THARZUL))
                demon->SetVisible(true);
            Dialogue(CONVERSATION_WAY_CLEAR);

            // Keep the files between the pillars on the first landing,
            // then fan out below Khadgar's shield.
            for (uint32 row = 0; row < 5; ++row)
                for (uint32 column = 0; column < 4; ++column)
                {
                    float file = float(column) - 1.5f;
                    Position start(1788.7f - 1.8f * row, 2293.8f + 0.18f * row + 0.75f * file, 66.8f, 6.18f);
                    uint32 entry = (row + column) % 2 ? NPC_FELBLADE_SENTRY : NPC_RAGING_BERSERKER;
                    if (TempSummon* demon = instance->SummonCreature(entry, start, nullptr))
                    {
                        demon->SetReactState(REACT_PASSIVE);
                        Position const rush[] =
                        {
                            start,
                            { 1789.6f, 2293.8f + 0.75f * file, 66.8f },
                            { 1806.0f - row * 1.8f, 2292.0f + 2.6f * file + row * 0.18f, 78.0f - row * 1.2f }
                        };
                        demon->GetMotionMaster()->MoveSmoothPath(1, rush, std::size(rush), false);
                        demon->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_READY2H);
                    }
                }
        }

        void HandleInvasion(uint32 eventId, Player* player, Creature* khadgar)
        {
            switch (eventId)
            {
                case EVENT_COMPROMISED:
                    Dialogue(CONVERSATION_COMPROMISED);
                    _events.ScheduleEvent(EVENT_TREMOR, 9700);
                    break;
                case EVENT_TREMOR:
                    player->CastSpell(player, SPELL_CAMERA_SHAKE, true);
                    khadgar->SetWalk(false);
                    khadgar->GetMotionMaster()->MovePoint(3, 1825.6f, 2284.0f, 79.98f, false);
                    _events.ScheduleEvent(EVENT_FIRE, 5050);
                    break;
                case EVENT_FIRE:
                    if (!player->IsWithinDist3d(1814.0f, 2291.0f, 80.0f, 28.0f))
                    {
                        _events.ScheduleEvent(EVENT_FIRE, 500);
                        break;
                    }
                    player->CastSpell(player, SPELL_CAMERA_SHAKE, true);
                    for (int i = -2; i <= 2; ++i)
                        Visual({ 1808.0f, 2291.7f + i * 2.2f, 79.30f }, SPELL_FEL_FIRE, 6000);
                    _events.ScheduleEvent(EVENT_DEMONS, 1600);
                    break;
                case EVENT_DEMONS:
                    StormTheStairs();
                    khadgar->GetMotionMaster()->MovePoint(4, 1814.0f, 2291.1f, 79.98f, false);
                    _events.ScheduleEvent(EVENT_SHIELD, 2200);
                    break;
                case EVENT_SHIELD:
                    khadgar->CastSpell(khadgar, SPELL_ARCANE_CHANNELING, true);
                    SummonArcaneBarrier(khadgar, StairBarrier, 0.18f);
                    Visual(StairBarrier, SPELL_ARCANE_BARRIER);
                    _events.ScheduleEvent(EVENT_STAY_WITH_KHADGAR, 4500);
                    break;
                case EVENT_STAY_WITH_KHADGAR:
                    if (!player->IsWithinDistInMap(khadgar, 18.0f))
                    {
                        _events.ScheduleEvent(EVENT_STAY_WITH_KHADGAR, 500);
                        break;
                    }
                    khadgar->RemoveAurasDueToSpell(SPELL_ARCANE_CHANNELING);
                    khadgar->Say(SAY_HOLD_THEM, player);
                    Credit(CRITERIA_STAY_WITH_KHADGAR, player);
                    _events.ScheduleEvent(EVENT_RETURN_TO_DOOR, 1500);
                    break;
                case EVENT_RETURN_TO_DOOR:
                    khadgar->GetMotionMaster()->MovePoint(5, 1850.0f, 2254.6f, 79.98f, false);
                    _events.ScheduleEvent(EVENT_RUNES, 7700);
                    break;
                case EVENT_RUNES:
                    for (ObjectGuid guid : { _leftMark, _rightMark })
                        if (Creature* mark = instance->GetCreature(guid))
                        {
                            mark->SetVisible(true);
                            mark->CastSpell(mark, SPELL_ARCANE_RUNE, true);
                        }
                    khadgar->Say(SAY_SARGERAS, player);
                    _events.ScheduleEvent(EVENT_HELP, 7100);
                    break;
                case EVENT_HELP:
                    khadgar->Say(SAY_THESE_RUNES, player);
                    if (Creature* left = instance->GetCreature(_leftMark))
                        ChannelBeam(khadgar, left);
                    if (Creature* right = instance->GetCreature(_rightMark))
                    {
                        right->CastSpell(right, SPELL_ACTIVATION_RUNE, true);
                        right->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                    }
                    break;
                case EVENT_UPSTAIRS:
                    khadgar->GetMotionMaster()->MoveSmoothPath(6, ToBalcony, std::size(ToBalcony), false);
                    _events.ScheduleEvent(EVENT_WARDS, 9400);
                    break;
                case EVENT_WARDS:
                    if (!player->IsWithinDistInMap(khadgar, 24.0f) || player->GetPositionZ() < 90.0f)
                    {
                        _events.ScheduleEvent(EVENT_WARDS, 500);
                        break;
                    }
                    khadgar->Yell(YELL_WARDS, player);
                    khadgar->GetMotionMaster()->MovePoint(7, 1871.7f, 2267.4f, 92.18f, false);
                    _events.ScheduleEvent(EVENT_PREPARE_BOOK, 2700);
                    break;
                case EVENT_PREPARE_BOOK:
                    if (GameObject* book = GetGameObject(GO_GUARDIANS_ARCANUM))
                        khadgar->SetFacingToObject(book);
                    khadgar->CastSpell(khadgar, SPELL_ARCANE_CHANNELING, true);
                    _events.ScheduleEvent(EVENT_READ_BOOK, 4500);
                    break;
                case EVENT_READ_BOOK:
                    khadgar->Yell(YELL_THE_BOOK, player);
                    khadgar->RemoveAurasDueToSpell(SPELL_ARCANE_CHANNELING);
                    if (GameObject* book = GetGameObject(GO_GUARDIANS_ARCANUM))
                    {
                        book->RemoveFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
                        Visual(book->GetPosition(), SPELL_ACTIVATION_RUNE);
                    }
                    Visual(OperaPortal, SPELL_PORTAL);
                    _bookReady = true;
                    _events.ScheduleEvent(EVENT_SENTRY, 1900);
                    break;
                case EVENT_SENTRY:
                    if (Creature* guard = GetCreature(NPC_BALCONY_PROTECTOR))
                    {
                        guard->SetStandState(UNIT_STAND_STATE_STAND);
                        guard->CastSpell(guard, SPELL_GOLEM_ACTIVATION, true);
                        guard->Yell(YELL_INTRUDER, player);
                        guard->GetMotionMaster()->MovePoint(1, 1875.2f, 2272.4f, 92.18f, false);
                    }
                    _events.ScheduleEvent(EVENT_TRAP_SENTRY, 2000);
                    break;
                case EVENT_TRAP_SENTRY:
                    if (Creature* guard = GetCreature(NPC_BALCONY_PROTECTOR))
                    {
                        ChannelBeam(khadgar, guard);
                        guard->CastSpell(guard, SPELL_TRAP_SENTRY, true);
                    }
                    break;
                default:
                    break;
            }
        }

    private:
        std::optional<KarazhanLibrary> _library;
        EventMap _events;
        ObjectGuid _leftMark;
        ObjectGuid _rightMark;
        ObjectGuid _ward;
        uint32 _checkpoint = 5280;
        bool _started = false;
        bool _open = false;
        bool _bookReady = false;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_quest_for_the_pillars_InstanceMapScript(map);
    }
};

class npc_karazhan_scenario_khadgar : public CreatureScript
{
public:
    npc_karazhan_scenario_khadgar() : CreatureScript("npc_karazhan_scenario_khadgar") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (HasMission(player))
            if (InstanceScript* story = creature->GetInstanceScript())
                if (story->GetData(DATA_STORY_STEP) == STEP_THE_ARCHMAGE)
                {
                    AddGossipItemFor(player, MENU_LET_US_BEGIN, 0, GOSSIP_SENDER_MAIN, DATA_BEGIN);
                    SendGossipMenuFor(player, TEXT_LET_US_BEGIN, creature);
                    return true;
                }

        return false;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == DATA_BEGIN)
            if (InstanceScript* story = creature->GetInstanceScript())
                story->SetGuidData(DATA_BEGIN, player->GetGUID());
        return true;
    }
};

struct npc_karazhan_scenario_protector : public ScriptedAI
{
    explicit npc_karazhan_scenario_protector(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _fistTimer = 5500;
    }

    void JustReachedHome() override
    {
        me->Say(SAY_DEFENSE_MODE);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_fistTimer <= diff)
        {
            DoCast(me, SPELL_FIST_OF_STONE);
            _fistTimer = 21000;
        }
        else
            _fistTimer -= diff;

        DoMeleeAttackIfReady();
    }

private:
    uint32 _fistTimer = 0;
};

struct npc_mark_of_the_kirin_tor : public PassiveAI
{
    explicit npc_mark_of_the_kirin_tor(Creature* creature) : PassiveAI(creature) { }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        if (!HasMission(player) || player->IsInCombat() || !player->IsWithinDistInMap(me, INTERACTION_DISTANCE) ||
            !me->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) || player->HasAura(SPELL_DEACTIVATE_RUNE))
            return;

        if (InstanceScript* story = me->GetInstanceScript())
            if (story->GetData(DATA_STORY_STEP) == STEP_BREAKING_IN)
            {
                player->CastSpell(player, SPELL_DEACTIVATE_RUNE, false);
                result = true;
            }
    }
};

struct go_guardians_arcanum : public GameObjectAI
{
    explicit go_guardians_arcanum(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool /*isUse*/) override
    {
        InstanceScript* story = go->GetInstanceScript();
        return !story || story->GetData(DATA_STORY_STEP) != STEP_WISPED_AWAY || !HasMission(player) ||
            player->IsInCombat() || player->IsInFlight() || go->HasFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE) ||
            !player->IsWithinDistInMap(go, INTERACTION_DISTANCE);
    }
};

// City Under Siege

namespace
{
    enum Defenders : uint32
    {
        NPC_FROST_GUARDIAN            = 113528,
        NPC_SUNREAVER_MAGE            = 113530,
        NPC_SILVER_COVENANT_MAGE      = 113531,
        NPC_VIOLET_HOLD_GUARD         = 113558,
        NPC_FIRE_GUARDIAN             = 114325,
        NPC_ARCANE_GUARDIAN           = 114326,

        SPELL_FIREBALL                = 171764,
        SPELL_FROSTBOLT               = 183081,
        SPELL_CONE_OF_COLD            = 79571,
        SPELL_GUARDIAN_FIREBALL       = 79854,
        SPELL_BLAST_WAVE              = 79857,
        SPELL_DALARAN_ARCANE_MISSILES = 183075,
        SPELL_ARCANE_BARRAGE          = 224564,
        SPELL_ARCANE_EXPLOSION        = 32614
    };

    enum Invaders : uint32
    {
        NPC_DOOMGUARD_DESTROYER           = 114398,
        NPC_DOOMBRINGER                   = 114400,
        NPC_DOOMGUARD_FIREBRAND           = 114401,
        NPC_DALARAN_FELFIRE_IMP           = 114403,
        NPC_BLAZING_IMP                   = 114404,
        NPC_SHADOWFLAME_IMP               = 114405,
        NPC_SPELLFIEND_DEVOURER           = 114406,
        NPC_SPELLSTALKER                  = 114407,
        NPC_ABYSSAL_RIFTBREAKER           = 114409,
        NPC_HELLFIRE_INFERNAL             = 114410,
        NPC_DALARAN_INFERNAL_SIEGEBREAKER = 114411,

        SPELL_FIRE_BOLT                   = 203368,
        SPELL_SHADOWFLAME_BOLT            = 182172,
        SPELL_DALARAN_SHADOW_BOLT         = 204682,
        SPELL_SHADOW_BOLT_VOLLEY          = 204686,
        SPELL_CRIPPLE                     = 185493,
        SPELL_WAR_STOMP                   = 185492,
        SPELL_SPELL_LOCK                  = 204884,
        SPELL_DRAIN_LIFE                  = 204896,
        SPELL_DEVOUR_MAGIC                = 204885,
        SPELL_ABYSSAL_SMASH               = 185764,
        SPELL_BLAZING_HELLFIRE            = 205259,
        SPELL_INFERNAL_HELLFIRE           = 218625,
        SPELL_FELFLAME_SHIELD             = 205826
    };
}

struct npc_dalaran_legion_ship : public NullCreatureAI
{
    explicit npc_dalaran_legion_ship(Creature* creature) : NullCreatureAI(creature)
    {
        me->SetPvP(false);
        me->SetDisableGravity(true);
        me->SetCanFly(true);
        me->setActive(true);
    }
};

struct npc_siege_of_dalaran_guardian : public ScriptedAI
{
    explicit npc_siege_of_dalaran_guardian(Creature* creature) : ScriptedAI(creature)
    {
        SetCombatMovement(false);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (me->GetVictim() || who->getFaction() != FACTION_LEGION_INVADERS || who->IsControlledByPlayer())
            return;

        if (me->IsWithinDistInMap(who, me->GetEntry() == NPC_VIOLET_HOLD_GUARD ? 5.0f : 26.0f) &&
            me->IsValidAttackTarget(who) && me->IsWithinLOSInMap(who))
            AttackStart(who);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (attacker && !attacker->GetCharmerOrOwnerPlayerOrPlayerItself() && me->HealthBelowPctDamaged(20, damage))
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        // The combatants are already at their posts when the grid loads.
        // Neither side has to move through the other's sight radius.
        if (!me->IsInCombat())
        {
            if (_lookout <= diff)
            {
                if (Unit* target = me->SelectNearestTarget(26.0f))
                    MoveInLineOfSight(target);
                _lookout = urand(2500, 4500);
            }
            else
                _lookout -= diff;
        }

        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_cast <= diff)
        {
            bool close = me->IsWithinMeleeRange(me->GetVictim()) && roll_chance_i(35);
            switch (me->GetEntry())
            {
                case NPC_FROST_GUARDIAN:
                    DoCastVictim(close ? SPELL_CONE_OF_COLD : SPELL_FROSTBOLT);
                    break;
                case NPC_SUNREAVER_MAGE:
                case NPC_SILVER_COVENANT_MAGE:
                    DoCastVictim(SPELL_FIREBALL);
                    break;
                case NPC_FIRE_GUARDIAN:
                    if (close)
                        DoCastAOE(SPELL_BLAST_WAVE);
                    else
                        DoCastVictim(SPELL_GUARDIAN_FIREBALL);
                    break;
                case NPC_ARCANE_GUARDIAN:
                    if (close)
                        DoCastAOE(SPELL_ARCANE_EXPLOSION);
                    else
                        DoCastVictim(urand(0, 1) ? SPELL_DALARAN_ARCANE_MISSILES : SPELL_ARCANE_BARRAGE);
                    break;
                default:
                    break;
            }
            _cast = urand(2400, 4500);
        }
        else
            _cast -= diff;

        DoMeleeAttackIfReady();
    }

private:
    uint32 _lookout = 1000;
    uint32 _cast = 500;
};

struct npc_siege_of_dalaran_demon : public ScriptedAI
{
    explicit npc_siege_of_dalaran_demon(Creature* creature) : ScriptedAI(creature)
    {
        me->SetPvP(false);

        // The imps fire from the edge of the raised platforms. A melee
        // approach across the gaps would put them in the Underbelly.
        switch (me->GetEntry())
        {
            case NPC_DALARAN_FELFIRE_IMP:
            case NPC_BLAZING_IMP:
            case NPC_SHADOWFLAME_IMP:
            case NPC_DOOMGUARD_DESTROYER:
                SetCombatMovement(false);
                break;
            default:
                break;
        }

        if (me->GetEntry() == NPC_DOOMGUARD_DESTROYER)
        {
            me->SetDisableGravity(true);
            me->SetCanFly(true);
        }
    }

    void Reset() override
    {
        _cast = urand(1000, 2200);
        _alternate = false;
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        // A skirmish cannot clear the street before the player arrives.
        if (!attacker || !attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
        {
            if (me->HealthBelowPctDamaged(20, damage))
                damage = 0;
        }
        else if (!me->GetVictim() || !me->GetVictim()->IsControlledByPlayer())
            AttackStart(attacker);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_cast > diff)
            _cast -= diff;
        else
        {
            _cast = urand(6800, 10400);
            switch (me->GetEntry())
            {
                case NPC_DALARAN_FELFIRE_IMP:
                case NPC_BLAZING_IMP:
                case NPC_SHADOWFLAME_IMP:
                    DoCastVictim(me->GetEntry() == NPC_DALARAN_FELFIRE_IMP ? SPELL_FELFIRE_BOLT :
                        (me->GetEntry() == NPC_BLAZING_IMP ? SPELL_FIRE_BOLT : SPELL_SHADOWFLAME_BOLT));
                    _cast = urand(2300, 3500);
                    break;
                case NPC_DOOMGUARD_DESTROYER:
                case NPC_DOOMGUARD_FIREBRAND:
                    DoCastVictim(_alternate ? SPELL_CRIPPLE : SPELL_DALARAN_SHADOW_BOLT);
                    break;
                case NPC_DOOMBRINGER:
                    DoCastAOE(_alternate ? SPELL_WAR_STOMP : SPELL_SHADOW_BOLT_VOLLEY);
                    break;
                case NPC_SPELLFIEND_DEVOURER:
                case NPC_SPELLSTALKER:
                    if (me->GetVictim()->HasUnitState(UNIT_STATE_CASTING))
                        DoCastVictim(SPELL_SPELL_LOCK);
                    else
                        DoCastVictim(me->GetEntry() == NPC_SPELLFIEND_DEVOURER ? SPELL_DRAIN_LIFE : SPELL_DEVOUR_MAGIC);
                    break;
                case NPC_ABYSSAL_RIFTBREAKER:
                    me->CastSpell(me->GetVictim()->GetPositionX(), me->GetVictim()->GetPositionY(),
                        me->GetVictim()->GetPositionZ(), SPELL_ABYSSAL_SMASH, false);
                    break;
                case NPC_HELLFIRE_INFERNAL:
                    DoCastSelf(SPELL_BLAZING_HELLFIRE);
                    break;
                case NPC_DALARAN_INFERNAL_SIEGEBREAKER:
                    DoCastSelf(_alternate ? SPELL_INFERNAL_HELLFIRE : SPELL_FELFLAME_SHIELD);
                    break;
                default:
                    break;
            }
            _alternate = !_alternate;
        }

        DoMeleeAttackIfReady();
    }

private:
    uint32 _cast = 0;
    bool _alternate = false;
};

// Author! Author! - Summoning Alodi

namespace
{
    enum Ritual : uint32
    {
        NPC_ARCHMAGE_MODERA = 114099,
        NPC_ALODI           = 114204,
        CREDIT_ALODI        = 114097,
        SPELL_ALODI_RITUAL  = 227871,
        SPELL_SUMMON_ALODI  = 227167,
        SAY_FIRST_GUARDIAN  = 122960,
        CONVERSATION_ALODI  = 3780,
        SAY_GATHER_STRENGTH = 123010
    };

    Position const ModeraHome = { -11110.75f, -2015.321f, 747.456f, 5.184176f };
    Position const ModeraPlace = { -11109.60f, -2022.00f, 747.456f, 5.21f };
    Position const AlodiSpawn = { -11102.40f, -2031.45f, 747.131f, 2.55f };
    Position const AlodiPlace = { -11106.80f, -2028.32f, 747.237f, 2.55f };

    void StartAlodiRitual(Player* player, Creature* khadgar)
    {
        player->Dismount();
        player->CastSpell(player, SPELL_ALODI_RITUAL, true);
        Aura* aura = player->GetAura(SPELL_ALODI_RITUAL);
        if (!aura)
            return;

        // Restore the public actors even if the private grid unloads.
        aura->SetMaxDuration(96000);
        aura->SetDuration(96000);
        PhasingHandler::OnConditionChange(player);
        if (!player->SummonCreature(khadgar->GetEntry(), khadgar->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 95000, 0, true))
        {
            aura->Remove();
            PhasingHandler::OnConditionChange(player);
        }
    }
}

// Khadgar looks to his right, beyond the ring of mages. Keep the
// original summon spell's personal visibility, cast visual and duration.
class spell_dalaran_summon_alodi : public SpellScript
{
    PrepareSpellScript(spell_dalaran_summon_alodi);

    void SetDestination(SpellDestination& dest)
    {
        dest.Relocate(AlodiSpawn);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_dalaran_summon_alodi::SetDestination, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
    }
};

struct npc_khadgar_ritual : public PassiveAI
{
    explicit npc_khadgar_ritual(Creature* creature) : PassiveAI(creature) { }

    enum Events
    {
        EVENT_ARRIVAL = 1,
        EVENT_QUESTION,
        EVENT_LEAVE,
        EVENT_RETURN
    };

    void IsSummonedBy(Unit* summoner) override
    {
        me->SetUInt32Value(UNIT_NPC_FLAGS, 0);
        Player* player = summoner->ToPlayer();
        Aura* aura = summoner->GetAura(SPELL_ALODI_RITUAL);
        if (!player || !aura)
        {
            me->DespawnOrUnsummon();
            return;
        }

        _cast = aura->GetCastGUID();
        TempSummon* modera = player->SummonCreature(NPC_ARCHMAGE_MODERA, ModeraHome, TEMPSUMMON_TIMED_DESPAWN, 95000, 0, true);
        if (!modera)
        {
            Finish(player);
            return;
        }

        _modera = modera->GetGUID();
        modera->SetWalk(true);
        modera->GetMotionMaster()->MovePoint(1, ModeraPlace, false);
        me->SetFacingTo(me->GetAngle(&AlodiSpawn));
        SpeakTo(player, me, SAY_FIRST_GUARDIAN);
        me->CastSpell(nullptr, SPELL_SUMMON_ALODI, false, nullptr, nullptr, player->GetGUID());
        _events.ScheduleEvent(EVENT_ARRIVAL, 3500);
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, me->ToTempSummon()->GetSummonerGUID());
        Aura* aura = player ? player->GetAura(SPELL_ALODI_RITUAL) : nullptr;
        Creature* modera = ObjectAccessor::GetCreature(*me, _modera);
        if (!aura || aura->GetCastGUID() != _cast || !modera || !player->IsAlive() ||
            !player->IsWithinDistInMap(me, 35.0f) || player->GetQuestStatus(QUEST_AUTHOR_AUTHOR) != QUEST_STATUS_INCOMPLETE)
        {
            Finish(player);
            return;
        }

        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case EVENT_ARRIVAL:
            {
                // Other players may be performing the ritual at the same time.
                std::list<Creature*> spirits;
                me->GetCreatureListWithEntryInGrid(spirits, NPC_ALODI, 20.0f);
                for (Creature* spirit : spirits)
                    if (spirit->IsSummon() && spirit->ToTempSummon()->GetSummonerGUID() == player->GetGUID())
                    {
                        _alodi = spirit->GetGUID();
                        spirit->SetWalk(true);
                        spirit->GetMotionMaster()->MovePoint(1, AlodiPlace, false);
                        _events.ScheduleEvent(EVENT_QUESTION, 3400);
                        return;
                    }

                Finish(player);
                break;
            }
            case EVENT_QUESTION:
            {
                Creature* spirit = ObjectAccessor::GetCreature(*me, _alodi);
                if (!spirit)
                {
                    Finish(player);
                    break;
                }

                modera->SetFacingToObject(spirit);
                spirit->SetFacingToObject(me);
                Conversation* dialogue = Conversation::CreateConversation(CONVERSATION_ALODI, player, me->GetPosition(), { player->GetGUID() });
                if (!dialogue)
                {
                    Finish(player);
                    break;
                }

                _dialogue = dialogue->GetGUID();
                dialogue->AddActor(me->GetGUID(), 0);
                dialogue->AddActor(_alodi, 1);
                dialogue->AddActor(_modera, 2);
                _events.ScheduleEvent(EVENT_LEAVE, dialogue->GetDuration());
                break;
            }
            case EVENT_LEAVE:
                if (Creature* spirit = ObjectAccessor::GetCreature(*me, _alodi))
                {
                    spirit->DespawnOrUnsummon();
                    modera->GetMotionMaster()->MovePoint(2, ModeraHome, false);
                    _events.ScheduleEvent(EVENT_RETURN, 3300);
                }
                else
                    Finish(player);
                break;
            case EVENT_RETURN:
                SpeakTo(player, me, SAY_GATHER_STRENGTH);
                player->KilledMonsterCredit(CREDIT_ALODI);
                Finish(player);
                break;
            default:
                break;
        }
    }

private:
    void Finish(Player* player)
    {
        if (Conversation* dialogue = ObjectAccessor::GetConversation(*me, _dialogue))
            dialogue->Remove();
        if (Creature* spirit = ObjectAccessor::GetCreature(*me, _alodi))
            spirit->DespawnOrUnsummon();
        if (Creature* modera = ObjectAccessor::GetCreature(*me, _modera))
            modera->DespawnOrUnsummon();

        if (player)
        {
            if (Aura* aura = player->GetAura(SPELL_ALODI_RITUAL))
                if (aura->GetCastGUID() == _cast)
                    aura->Remove();

            PhasingHandler::OnConditionChange(player);
        }
        me->DespawnOrUnsummon();
    }

    EventMap _events;
    ObjectGuid _cast;
    ObjectGuid _modera;
    ObjectGuid _alodi;
    ObjectGuid _dialogue;
};

// Dalaran above Karazhan - Anomalous Anomalies and In the Blink of an Eye

namespace
{
    enum Dalaran : uint32
    {
        ZONE_DEADWIND_PASS              = 41,
        GO_DALARAN                      = 246854,
        PHASE_SIEGE                     = 7714,
        NPC_EMISSARY_AULDBRIDGE         = 111109,
        NPC_ANOMALOUS_ENERGY            = 113919,
        ITEM_DALARAN_HEARTHSTONE        = 140192,
        ITEM_ANOMALY_CRYSTAL            = 141411,

        SPELL_PORTAL_TO_DEADWIND        = 228327,
        SPELL_PORTAL_TO_ISLES           = 225203,
        SPELL_TELEPORT_DALARAN          = 225925,
        SPELL_TELEPORT_VIEWED           = 227857,
        SPELL_RECALL_COUNCIL            = 232603,
        SPELL_RECALL_SIEGE              = 232604,
        SPELL_DALARAN_RETURN_TO_ARCHIVE = 228594,
        SCENE_TELEPORT_DALARAN          = 1728,

        MENU_KHADGAR                    = 20457,
        TEXT_BEGIN_SUMMONING            = 30616,
        TEXT_BEGIN_TELEPORT             = 30756,
        TEXT_PREPARATIONS               = 30619,
        CONVERSATION_CITY_UNDER_SIEGE   = 3827,
        CONVERSATION_AULDBRIDGE         = 3784,
        SAY_KARAZHAN                    = 122906,
        SAY_EXAMINE_TOME                = 122907,
        SAY_AN_IDEA                     = 122908,
        SAY_WHEN_READY                  = 122980,
        SAY_AULDBRIDGE_GOOD_LUCK        = 123009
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

    bool CanSummonAlodi(Player const* player)
    {
        return player->GetQuestStatus(QUEST_AUTHOR_AUTHOR) == QUEST_STATUS_INCOMPLETE &&
            player->GetMapId() == 0 && player->IsAlive() && !player->IsInCombat() &&
            !player->IsBeingTeleported() && !player->HasAura(SPELL_ALODI_RITUAL);
    }

    void LoadCity(Map* map)
    {
        // Krasus' Landing and the origin of the WMO occupy different grids.
        map->LoadGrid(CityCenter.GetPositionX(), CityCenter.GetPositionY());
    }

    bool PrepareLanding(Player* player)
    {
        Map* map = player->GetMap();
        LoadCity(map);

        // The portal is a same-map teleport. Normal visibility waits for
        // the client's teleport acknowledgement, by which time the player
        // can already be falling through Krasus' Landing. Send the city
        // first and let the usual visibility pass handle the other objects.
        CellCoord cell = Trinity::ComputeCellCoord(CityCenter.GetPositionX(), CityCenter.GetPositionY());
        auto const& objects = map->GetGameObjectBySpawnIdStore();
        for (ObjectGuid::LowType spawn : sObjectMgr->GetCellObjectGuids(map->GetId(), map->GetDifficultyID(), cell.GetId()).gameobjects)
        {
            auto itr = objects.find(spawn);
            if (itr == objects.end() || itr->second->GetEntry() != GO_DALARAN || !itr->second->isSpawned())
                continue;

            GameObject* city = itr->second;
            if (!player->HaveAtClient(city))
            {
                city->SendUpdateToPlayer(player);
                player->m_clientGUIDs.insert(city->GetGUID());
            }
            return true;
        }

        return false;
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
        return IsMovingDalaran(player) ||
            (player->GetQuestStatus(QUEST_CALLING_OF_THE_COUNCIL) != QUEST_STATUS_NONE &&
                !player->GetQuestRewardStatus(QUEST_HIDING_IN_THE_STACKS)) ||
            (player->GetQuestStatus(QUEST_CITY_UNDER_SIEGE) != QUEST_STATUS_NONE &&
                !player->GetQuestRewardStatus(QUEST_AUTHOR_AUTHOR));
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

        // Guards and demons can start chasing as soon as their grid loads.
        // Share the floor before either side calculates its first path.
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
            if (PrepareLanding(player))
                player->CastSpell(player, SPELL_PORTAL_TO_DEADWIND, true);
            else
            {
                TC_LOG_ERROR("scripts", "Stormwind portal could not find Dalaran (%u) above Deadwind Pass", GO_DALARAN);
                player->SendTransferAborted(player->GetMapId(), TRANSFER_ABORT_ERROR);
            }
        }
        else if (player->GetQuestStatus(QUEST_IN_THE_BLINK_OF_AN_EYE) == QUEST_STATUS_COMPLETE ||
            player->GetQuestRewardStatus(QUEST_IN_THE_BLINK_OF_AN_EYE) ||
            player->GetQuestRewardStatus(QUEST_BLINK_PRE_LAUNCH))
            player->CastSpell(player, SPELL_PORTAL_TO_ISLES, true);
        return true;
    }
};

class q_dalaran_under_siege : public QuestScript
{
public:
    q_dalaran_under_siege() : QuestScript("q_dalaran_under_siege") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus oldStatus, QuestStatus newStatus) override
    {
        if (quest->GetQuestId() != QUEST_CITY_UNDER_SIEGE)
            return;

        if (oldStatus == QUEST_STATUS_NONE && newStatus == QUEST_STATUS_INCOMPLETE)
            Conversation::CreateConversation(CONVERSATION_CITY_UNDER_SIEGE, player, player->GetPosition(), { player->GetGUID() });
    }
};

// 227039 - The small, stable orbs use a separate creature entry. Only
// the larger, unstable energies can be neutralized with the quest item.
class spell_neutralize_anomalous_energies : public SpellScript
{
    PrepareSpellScript(spell_neutralize_anomalous_energies);

    bool CanNeutralize(Unit* target)
    {
        Player* player = GetCaster()->ToPlayer();
        return player && GetCastItem() && GetCastItem()->GetEntry() == ITEM_ANOMALY_CRYSTAL &&
            player->GetQuestStatus(QUEST_ANOMALOUS_ANOMALIES) == QUEST_STATUS_INCOMPLETE &&
            target && target->IsCreature() && target->GetEntry() == NPC_ANOMALOUS_ENERGY &&
            target->IsAlive() && target->IsInWorld() && player->IsInPhase(target);
    }

    SpellCastResult CheckTarget()
    {
        return CanNeutralize(GetExplTargetUnit()) ? SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Neutralize(SpellEffIndex /*effect*/)
    {
        Creature* orb = GetHitCreature();
        if (!CanNeutralize(orb))
            return;

        GetCaster()->ToPlayer()->KilledMonsterCredit(NPC_ANOMALOUS_ENERGY, orb->GetGUID());
        orb->DespawnOrUnsummon(0, Seconds(30));
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_neutralize_anomalous_energies::CheckTarget);
        OnEffectHitTarget += SpellEffectFn(spell_neutralize_anomalous_energies::Neutralize, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

struct npc_dalaran_khadgar_ai : public PassiveAI
{
    explicit npc_dalaran_khadgar_ai(Creature* creature) : PassiveAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        if (Player* player = who->ToPlayer())
        {
            ObjectGuid guid = player->GetGUID();
            if (player->GetQuestStatus(QUEST_CITY_UNDER_SIEGE) == QUEST_STATUS_COMPLETE &&
                me->IsWithinDistInMap(player, 15.0f) && _greeted.insert(guid).second)
            {
                SpeakTo(player, me, SAY_KARAZHAN);
                _scheduler.Schedule(Minutes(5), [this, guid](TaskContext) { _greeted.erase(guid); });
            }
        }
    }

    void sQuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_ANOMALOUS_ANOMALIES)
        {
            SpeakTo(player, me, SAY_EXAMINE_TOME);
            _scheduler.Schedule(Seconds(7), [this, guid = player->GetGUID()](TaskContext)
            {
                if (Player* owner = ObjectAccessor::GetPlayer(*me, guid))
                    if (owner->GetQuestStatus(QUEST_ANOMALOUS_ANOMALIES) == QUEST_STATUS_INCOMPLETE)
                        SpeakTo(owner, me, SAY_AN_IDEA);
            });
        }
        else if (quest->GetQuestId() == QUEST_AUTHOR_AUTHOR)
            SpeakTo(player, me, SAY_WHEN_READY);
    }

    void UpdateAI(uint32 diff) override { _scheduler.Update(diff); }

private:
    TaskScheduler _scheduler;
    GuidUnorderedSet _greeted;
};

class npc_dalaran_khadgar : public CreatureScript
{
public:
    npc_dalaran_khadgar() : CreatureScript("npc_dalaran_khadgar") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        if (creature->IsSummon())
            return new npc_khadgar_ritual(creature);

        return new npc_dalaran_khadgar_ai(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        player->PrepareQuestMenu(creature->GetGUID());
        uint32 text = TEXT_PREPARATIONS;
        if (CanSummonAlodi(player))
        {
            text = TEXT_BEGIN_SUMMONING;
            AddGossipItemFor(player, MENU_KHADGAR, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        }
        else if (CanMoveDalaran(player))
        {
            text = TEXT_BEGIN_TELEPORT;
            AddGossipItemFor(player, MENU_KHADGAR, 1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        }
        SendGossipMenuFor(player, text, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && CanMoveDalaran(player))
        {
            player->Dismount();
            player->CastSpell(player, SPELL_TELEPORT_DALARAN, true);
        }
        else if (action == GOSSIP_ACTION_INFO_DEF + 1 && CanSummonAlodi(player))
            StartAlodiRitual(player, creature);

        return true;
    }

    bool OnQuestReward(Player* player, Creature* /*creature*/, Quest const* quest, uint32 /*opt*/) override
    {
        // The archive returns to Elysiana. Don't auto-accept a second
        // copy of the teleport quest during the return trip.
        return quest->GetQuestId() == QUEST_AUTHOR_AUTHOR && (player->GetQuestRewardStatus(QUEST_IN_THE_BLINK_OF_AN_EYE) ||
            player->GetQuestRewardStatus(QUEST_BLINK_PRE_LAUNCH));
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
                me->Say(SAY_AULDBRIDGE_GOOD_LUCK, owner);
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
        else if (player->HasAura(SPELL_ALODI_RITUAL))
            player->RemoveAurasDueToSpell(SPELL_ALODI_RITUAL);
    }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        // A saved Ulduar run can expire between Magni's message and the
        // portal. The real exit spell also credits the trip to Karazhan.
        if (player->GetMapId() == UlduarPad.GetMapId() && player->IsWithinDist3d(&UlduarPad, 3.0f) &&
            player->GetQuestStatus(QUEST_THE_DIAMOND_KING) == QUEST_STATUS_INCOMPLETE &&
            player->GetReqKillOrCastCurrentCount(QUEST_THE_DIAMOND_KING, CREDIT_MAGNIS_MESSAGE))
            player->CastSpell(player, SPELL_TO_KARAZHAN, true);

        if (player->HasAura(SPELL_TELEPORT_DALARAN) || player->HasAura(SPELL_ALODI_RITUAL))
        {
            player->RemoveAurasDueToSpell(SPELL_ALODI_RITUAL);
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
        if ((id == QUEST_CALLING_OF_THE_COUNCIL || id == QUEST_CITY_UNDER_SIEGE) &&
            player->GetQuestStatus(id) == QUEST_STATUS_NONE)
        {
            player->RemoveAurasDueToSpell(id == QUEST_CALLING_OF_THE_COUNCIL ? SPELL_RECALL_COUNCIL : SPELL_RECALL_SIEGE);

            // Abandoning the first quest of a recollection phases out
            // the entire city, including the ground under the player.
            if (player->IsInWorld() && player->GetMapId() == 0 && player->GetZoneId() == ZONE_DEADWIND_PASS &&
                player->GetPositionZ() > 700.0f && !player->IsBeingTeleported() && !player->IsInFlight())
                player->CastSpell(player, SPELL_DALARAN_RETURN_TO_ARCHIVE, true);
        }

        if (id == QUEST_AUTHOR_AUTHOR && player->GetQuestStatus(id) == QUEST_STATUS_NONE)
            player->RemoveAurasDueToSpell(SPELL_ALODI_RITUAL);

        if ((id == QUEST_IN_THE_BLINK_OF_AN_EYE || id == QUEST_BLINK_PRE_LAUNCH) &&
            player->GetQuestStatus(id) == QUEST_STATUS_NONE)
            player->RemoveAurasDueToSpell(SPELL_TELEPORT_DALARAN);
    }
};

void AddSC_zone_broken_shore()
{
    new player_legion_call_to_arms();
    RegisterCreatureAI(npc_legion_harbor_recruit);
    new npc_legion_harbor_duelist();

    new npc_legion_recruiter_lee();
    RegisterSpellScript(spell_legion_skip_introduction);
    new player_legion_skip_introduction();

    new scene_broken_shore_cliff();
    new npc_legion_captain_angelica();
    new scene_legion_leave_stormwind();

    RegisterCreatureAI(npc_broken_shore_crew);
    RegisterCreatureAI(npc_broken_shore_casualty);
    RegisterCreatureAI(npc_broken_shore_crystal);
    RegisterCreatureAI(npc_broken_shore_spire);
    RegisterCreatureAI(npc_broken_shore_shielded_anchor);
    RegisterCreatureAI(npc_broken_shore_demon);
    RegisterCreatureAI(npc_broken_shore_alliance);
    RegisterCreatureAI(npc_broken_shore_arganoth);

    RegisterCreatureAI(npc_broken_shore_prisoner);
    RegisterCreatureAI(npc_broken_shore_cannon);
    RegisterGameObjectAI(go_broken_shore_cage);
    RegisterGameObjectAI(go_broken_shore_ashes);
    new scene_broken_shore_city();

    RegisterCreatureAI(npc_broken_shore_krosus);
    RegisterCreatureAI(npc_broken_shore_horde);
    RegisterSpellScript(spell_broken_shore_fel_missile);

    RegisterCreatureAI(npc_broken_shore_guldan);
    new player_broken_shore_extraction();

    new instance_broken_shore();

    RegisterCreatureAI(npc_fallen_lion_gryphon);
    new npc_fallen_lion_anduin();
    RegisterCreatureAI(npc_fallen_lion_jace);
    RegisterAuraScript(spell_fallen_lion_listening);
    RegisterAuraScript(spell_fallen_lion_jace);
    new player_fallen_lion();

    new npc_demons_among_us_jace();
    new scene_demons_among_us();
    RegisterCreatureAI(npc_stormwind_felblade_assassin);
    RegisterCreatureAI(npc_stormwind_keep_defender);
    RegisterGameObjectAI(go_stormwind_legion_portal);
    new player_demons_among_us();

    RegisterGameObjectAI(go_dalaran_above_karazhan);
    RegisterGameObjectAI(go_stormwind_portal_to_dalaran);
    new q_dalaran_under_siege();
    RegisterSpellScript(spell_neutralize_anomalous_energies);
    new npc_dalaran_khadgar();
    new scene_dalaran_teleport();
    new npc_dalaran_auldbridge();
    new player_dalaran_karazhan();

    RegisterSpellScript(spell_dalaran_summon_alodi);

    RegisterCreatureAI(npc_dalaran_legion_ship);
    RegisterCreatureAI(npc_siege_of_dalaran_guardian);
    RegisterCreatureAI(npc_siege_of_dalaran_demon);

    new npc_archivist_elysiana();
    RegisterSpellScript(spell_elysiana_revisit_chapter);

    new conversation_khadgar_stairs();
    new npc_council_khadgar();
    RegisterCreatureAI(npc_council_jaina);
    RegisterAuraScript(spell_calling_of_the_council);
    new player_calling_of_the_council();

    new npc_diamond_king_brann();
    RegisterGameObjectAI(go_ulduar_teleportation_pad);
    new npc_khadgar_at_karazhan();
    new at_karazhan_hiding_in_the_stacks();

    new instance_secrets_of_ulduar();
    new npc_ulduar_companion();
    RegisterGameObjectAI(go_diamond_king_karazhan);
    RegisterCreatureAI(npc_ulduar_invader);
    RegisterCreatureAI(npc_ulduar_beaming_eye);
    RegisterAreaTriggerAI(at_ulduar_beaming_gaze);

    new instance_quest_for_the_pillars();
    new npc_karazhan_scenario_khadgar();
    RegisterCreatureAI(npc_karazhan_scenario_protector);
    RegisterCreatureAI(npc_mark_of_the_kirin_tor);
    RegisterGameObjectAI(go_guardians_arcanum);

    RegisterCreatureAI(npc_karazhan_agitated_tome);
    RegisterCreatureAI(npc_karazhan_library_guardian);
    RegisterGameObjectAI(go_notable_antiquities);
    RegisterGameObjectAI(go_library_dalaran_portal);
}
