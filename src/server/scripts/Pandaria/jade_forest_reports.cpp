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
#include "jade_forest_reports.h"
#include "ScriptedGossip.h"
#include "SpellMgr.h"

using namespace JadeForest;
using namespace JadeReports;

namespace JadeReports
{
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

void AddSC_jade_forest_reports()
{
    new npc_jade_report_teller();
    new quest_jade_report();
}
