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

#ifndef JADE_FOREST_REPORTS_H
#define JADE_FOREST_REPORTS_H

#include "jade_forest.h"
#include "MotionMaster.h"
#include "ScriptedCreature.h"
#include "Vehicle.h"

namespace JadeReports
{
    enum Quests
    {
        LOST_IN_THE_WOODS = 29733,
        FIRE_FROM_THE_SKY = 29725,
        LITTLE_LU_REPORT  = 29726,
        TAKE_NO_PRISONERS = 29727,
        RIKO_REPORT       = 29730,
        ON_THE_RIGHT_TRACK = 29731,
        FRIEND_OF_MY_ENEMY = 29823,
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

    Report const* Lookup(uint32 quest);
    Player* Listener(Creature* actor, uint32 quest);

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
}

#endif
