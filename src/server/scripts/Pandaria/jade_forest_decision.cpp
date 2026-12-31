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
#include "ScriptedGossip.h"
#include <algorithm>

using namespace JadeForest;

namespace
{
    enum Decision
    {
        QUEST_DECISION         = 29901,
        NPC_PRINCE             = 56485,
        NPC_REN                = 56486,
        NPC_LINA               = 56487,
        NPC_SULLY              = 56488,
        NPC_AMBER              = 54620,
        NPC_ADMIRAL            = 60970,

        SPELL_SUMMON_PRINCE    = 106176,
        SPELL_SUMMON_SCOUTS    = 106179,
        SPELL_CONTROL          = 106185,
        SPELL_CONTROLLED       = 106186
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
        auto& path = scout->GetEntry() == NPC_SULLY ? sully : amber;
        if (leave)
            std::reverse(std::begin(path), std::end(path));

        scout->SetWalk(false);
        scout->GetMotionMaster()->MoveSmoothPath(leave ? 2 : 1, path, std::size(path));
    }

    void Scouts(Player* player)
    {
        Creature* prince = FindCompanion(player, NPC_PRINCE);
        Creature* sully = FindCompanion(player, NPC_SULLY);
        Creature* amber = FindCompanion(player, NPC_AMBER);
        if (!prince || !sully || !amber)
            return;

        Prepare(sully, 52400);
        Prepare(amber, 51700);
        MoveScout(sully, false);
        MoveScout(amber, false);
        Perform(player, prince, 3600, [](Player* listener, Creature* anduin)
        {
            if (Creature* scout = FindCompanion(listener, NPC_SULLY))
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
            if (Creature* scout = FindCompanion(listener, NPC_SULLY))
                scout->CastSpell(scout, SPELL_CONTROLLED, true);

            if (Creature* spy = FindCompanion(listener, NPC_AMBER))
                if (Creature* dwarf = FindCompanion(listener, NPC_SULLY))
                    spy->SetFacingToObject(dwarf);
        });
        Line(player, sully, 55164, 16300);
        Perform(player, prince, 21700, [](Player*, Creature* anduin) { anduin->RemoveAurasDueToSpell(SPELL_CONTROL); });
        Line(player, prince, 55165, 22300);
        Line(player, amber, 55166, 25300);
        Perform(player, sully, 27600, [](Player* listener, Creature* scout)
        {
            scout->RemoveAurasDueToSpell(SPELL_CONTROLLED);
            if (Creature* spy = FindCompanion(listener, NPC_AMBER))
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
            for (uint32 entry : { NPC_PRINCE, NPC_REN, NPC_LINA, NPC_SULLY, NPC_AMBER })
                if (TempSummon* actor = FindCompanion(player, entry))
                    actor->UnSummon();
        }
        else if (status == QUEST_STATUS_REWARDED)
            Line(player, player->FindNearestCreature(NPC_ADMIRAL, 12.0f), 61205, 800);
    }
};

void AddSC_jade_forest_decision()
{
    new npc_jade_anduins_decision();
    new quest_jade_anduins_decision();
}
