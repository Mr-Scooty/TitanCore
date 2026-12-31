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
#include "MotionMaster.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

using namespace LegionIntro;

namespace
{
    enum Flight : uint32
    {
        NPC_GILNEAN_GRYPHON    = 100696,
        NPC_PLAYER_GRYPHON     = 101677,
        NPC_TESS_GRYPHON       = 101816,
        NPC_TESS               = 101820,
        NPC_LORNA              = 101822,
        SPELL_FLY_IN           = 200569,
        SPELL_RIDE             = 125684,
        SPELL_APPROACH_KEEP    = 220598,
        POINT_STORMWIND_KEEP   = 1
    };

    enum Funeral : uint32
    {
        ITEM_LETTER_TO_ANDUIN      = 132251,
        NPC_MURADIN                = 100454,
        SPELL_MOURNING             = 199400,
        SPELL_THE_FALLEN_LION      = 227899,
        SPELL_DELIVER_LETTER       = 197794,
        SPELL_LISTENING            = 202552,
        SPELL_HEARD_THE_COUNCIL    = 198244,
        SPELL_JACE_ARRIVES         = 200891,
        CONVERSATION_COUNCIL       = 787,
        CONVERSATION_ILLIDARI      = 3053,
        GOSSIP_ANDUIN              = 19075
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
                !player->GetReqKillOrCastCurrentCount(QUEST_THE_FALLEN_LION, NPC_MURADIN))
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

void AddSC_the_fallen_lion()
{
    RegisterCreatureAI(npc_fallen_lion_gryphon);
    new npc_fallen_lion_anduin();
    RegisterCreatureAI(npc_fallen_lion_jace);
    RegisterAuraScript(spell_fallen_lion_listening);
    RegisterAuraScript(spell_fallen_lion_jace);
    new player_fallen_lion();
}
