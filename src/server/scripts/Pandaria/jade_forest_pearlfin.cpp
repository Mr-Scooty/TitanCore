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
#include "ScriptedGossip.h"
#include "Vehicle.h"
#include "WorldSession.h"

using namespace JadeForest;

namespace
{
    enum Quests
    {
        QUEST_PEARLFIN_SITUATION = 29883,
        QUEST_ROAD_RATIONS       = 29885,
        QUEST_FAMILY_HEIRLOOMS   = 29762,
        QUEST_ELDERS_INSTRUMENTS = 29887,
        QUEST_SPIRITS_OF_WATER   = 29894
    };

    enum Creatures
    {
        NPC_FUJIN          = 59058,
        NPC_OT_TEMMDO      = 56693,
        NPC_SHARPFIN       = 56690,
        NPC_LUSSHAN        = 54960,
        NPC_KARASSHI       = 56222,
        NPC_RELL           = 66949,
        NPC_RELL_SCOUT     = 56364,
        NPC_SULLY_SCOUT    = 56365,
        NPC_LITTLE_LU      = 56363,
        NPC_TAYLOR         = 66379,
        NPC_ROGERS         = 66369,
        NPC_GYROCOPTER     = 66370,
        NPC_SKYFIRE        = 66642,
        NPC_VILLAGER       = 59348,
        NPC_WATERSPEAKER   = 56398,
        NPC_STAFF          = 56271,
        NPC_RASSHAROM      = 54894,
        NPC_JINYU_WARRIOR  = 56399,
        NPC_HOZEN_WARRIOR  = 55511,
        NPC_VISION_PLAYER  = 59174,
        NPC_ALLIANCE_FLAG  = 59176
    };

    enum Spells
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
        SPELL_CLONE           = 45204,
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
        if (agent->GetEntry() == NPC_LITTLE_LU)
            Talk(player, agent, 55003);
    }

    void SendScouts(Player* player)
    {
        // These are private copies. The questgivers at the shore remain
        // available to other players still delivering the two requests.
        Creature* karasshi = player->FindNearestCreature(NPC_KARASSHI, 45.0f);
        Creature* rell = Actor(player, NPC_RELL_SCOUT, { -161.36f, -2662.83f, 1.12f, 0.21f }, 99000);
        Creature* sully = Actor(player, NPC_SULLY_SCOUT, { -157.1f, -2649.7f, 0.2f, 4.5f }, 99500);
        Creature* lu = Actor(player, NPC_LITTLE_LU, { -151.6f, -2666.5f, 1.46f, 2.17f }, 103000);
        Creature* taylor = Actor(player, NPC_TAYLOR, { -153.9f, -2662.66f, 1.04f, 3.06f }, 106000);
        Creature* ship = Actor(player, NPC_SKYFIRE, { -205.29f, -2627.22f, 87.48f, 0.0f }, 64000);
        Creature* gyro = Actor(player, NPC_GYROCOPTER, { -174.49f, -2585.53f, 39.28f, 4.6f }, 54000, 2458);
        Creature* rogers = Actor(player, NPC_ROGERS, { -174.49f, -2585.53f, 39.28f, 4.6f }, 53000);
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
            if (Creature* aircraft = FindCompanion(owner, NPC_GYROCOPTER))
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

    void EndVision(Player* player)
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
                EndVision(owner);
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
                    EndVision(owner);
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
            EndVision(player);

        if (status != QUEST_STATUS_REWARDED)
            return;

        switch (quest->GetQuestId())
        {
            case QUEST_PEARLFIN_SITUATION:
            case QUEST_ROAD_RATIONS:
                if (quest->GetQuestId() == QUEST_PEARLFIN_SITUATION)
                    Talk(player, player->FindNearestCreature(NPC_RELL, 30.0f), 61160);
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

void AddSC_jade_forest_pearlfin()
{
    RegisterCreatureAI(npc_jade_rell_pearlfin);
    RegisterCreatureAI(npc_jade_waterspeaker);
    RegisterCreatureAI(npc_jade_fallen_villager);
    new npc_jade_pearlfin_village();
    new quest_jade_pearlfin();
}
