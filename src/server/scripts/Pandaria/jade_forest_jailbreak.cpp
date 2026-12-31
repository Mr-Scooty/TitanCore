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
#include "PhasingHandler.h"

using namespace JadeForest;

namespace
{
    enum Creatures
    {
        NPC_KARASSHI_ESCAPE    = 55387,
        NPC_TAYLOR_ESCAPE      = 59043,
        NPC_KARASSHI_VILLAGE   = 59067,
        NPC_RELL               = 59068,
        NPC_SULLY              = 59069,
        NPC_MISHKA             = 59070,
        NPC_POOLWATCHER        = 55793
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
                    Talk(owner, owner->FindNearestCreature(NPC_POOLWATCHER, 45.0f), 58035);
            });
        });
    }

    void Disarm(Player* player)
    {
        for (uint32 entry : { NPC_KARASSHI_VILLAGE, NPC_RELL, NPC_SULLY, NPC_MISHKA })
            if (TempSummon* actor = FindCompanion(player, entry))
                actor->SetSheath(SHEATH_STATE_UNARMED);
    }

    void Standoff(Player* player)
    {
        // The 7.3.5 reward spell 113087 already summons all four actors for
        // this player. Hide their questgiver counterparts during the exchange.
        TempSummon* karasshi = FindCompanion(player, NPC_KARASSHI_VILLAGE);
        TempSummon* rell = FindCompanion(player, NPC_RELL);
        TempSummon* sully = FindCompanion(player, NPC_SULLY);
        TempSummon* mishka = FindCompanion(player, NPC_MISHKA);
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
            for (uint32 entry : { NPC_RELL, NPC_SULLY, NPC_MISHKA })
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

void AddSC_jade_forest_jailbreak()
{
    RegisterCreatureAI(npc_jade_escapee);
    new quest_jade_jailbreak();
}
