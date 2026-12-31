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
#include "GameObject.h"
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

using namespace JadeForest;

namespace
{
    enum GrookinHill
    {
        QUEST_INSTANT_MESSAGING = 29936,
        QUEST_BEYOND_HORIZON    = 29941,
        GO_SIGNAL_POINT         = 209872,
        NPC_CAMERA              = 56412,
        NPC_SIGNAL_FLARE        = 56413,
        NPC_IMAGE               = 56405,
        SPELL_INITIALIZE        = 105960,
        SPELL_SUMMON_CAMERA     = 105971,
        SPELL_FLARE             = 105993,
        SPELL_CLONE             = 45204,
        SPELL_SIGNAL_CREDIT     = 106033,
        SPELL_RETURN_TO_CAMP    = 106009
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

    struct Scout
    {
        uint32 Entry;
        uint32 Menu;
        uint32 Greeting;
        uint32 Reply;
    };

    Scout const Scouts[] =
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
        player->RemoveAurasDueToSpell(SPELL_INITIALIZE);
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
        for (Scout const& scout : Scouts)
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
            for (Scout const& scout : Scouts)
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

void AddSC_jade_forest_grookin()
{
    RegisterAuraScript(spell_jade_instant_messaging);
    RegisterAuraScript(spell_jade_signal_camera);
    RegisterCreatureAI(npc_jade_signal_camera);
    new quest_jade_instant_messaging();
    new npc_jade_away_team();
}
