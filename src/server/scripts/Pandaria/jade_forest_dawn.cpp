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
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "WorldSession.h"

using namespace JadeForest;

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

void AddSC_jade_forest_dawn()
{
    new npc_jade_kitemaster();
    RegisterCreatureAI(npc_jade_cho_welcome);
    RegisterCreatureAI(npc_jade_curious_cub);
    RegisterCreatureAI(npc_jade_cho_departure);
    new quest_jade_dawns_blossom();
}
