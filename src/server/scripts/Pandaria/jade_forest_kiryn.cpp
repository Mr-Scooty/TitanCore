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
#include "MotionMaster.h"
#include "SpellScript.h"

using namespace JadeForest;
using namespace JadeReports;

namespace
{
    enum KirynReport
    {
        NPC_RIKO         = 55678,
        NPC_SHOKIA       = 55679,
        NPC_KIRYN        = 55680,
        NPC_SOLDIER      = 55770,
        NPC_RACCOON      = 55771,
        NPC_TIGER        = 55550,
        SPELL_MARK_PREY  = 104677
    };

    enum Events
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
        Spawn(player, NPC_RIKO, { 798.0f, -1565.0f, 62.74f, 0.9f });
        Spawn(player, NPC_SHOKIA, Overlook[0]);
        Narrate(player, 54365);
        Speak(player, NPC_SHOKIA, 54376, 2200);
        Speak(player, NPC_SHOKIA, 54377, 3700);
        Speak(player, NPC_SHOKIA, 54378, 4900);
        Speak(player, NPC_KIRYN, 54379, 10100);
        Speak(player, NPC_RIKO, 54380, 13100);
        Speak(player, NPC_SHOKIA, 54381, 16800);
        Speak(player, NPC_RIKO, 54382, 20400);
        Speak(player, NPC_SHOKIA, 54383, 22700);
        Speak(player, NPC_SHOKIA, 54384, 24800);
        Speak(player, NPC_SHOKIA, 54385, 29600);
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
                if (Creature* riko = Get(NPC_RIKO))
                {
                    riko->GetMotionMaster()->MovePoint(1, 784.0f, -1570.0f, 61.23f);
                    riko->DespawnOrUnsummon(4500);
                }
                break;
            case EVENT_COVER:
                if (Creature* shokia = Get(NPC_SHOKIA))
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
                if (Creature* soldier = Get(NPC_SOLDIER))
                {
                    me->SetFacingToObject(soldier);
                    soldier->HandleEmoteCommand(EMOTE_ONESHOT_TALK);
                    Speak(player, NPC_SOLDIER, 54388);
                    Speak(player, NPC_KIRYN, 54389, 1800);
                }
                break;
            case EVENT_QUARRY:
                Narrate(player, 54371);
                break;
            case EVENT_LEAVE_CAMP:
                if (Get(NPC_SOLDIER) && me->IsWithinDist3d(&Campfire, 24.0f))
                    player->KilledMonsterCredit(NPC_SOLDIER);
                Return(player);
                break;
        }
    }

private:
    void Confront(Player* player)
    {
        Creature* soldier = Spawn(player, NPC_SOLDIER, { 853.0f, -1950.0f, 61.3f, 2.0f });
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
        Speak(player, NPC_KIRYN, 54386, 2000);
        Speak(player, NPC_SOLDIER, 54387, 4800);
        Speak(player, NPC_KIRYN, 58609, 8600);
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

void AddSC_jade_forest_kiryn()
{
    RegisterCreatureAI(npc_jade_kiryn_report);
    RegisterSpellScript(spell_jade_kiryn_smoke_bomb);
}
