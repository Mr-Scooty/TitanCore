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
#include "ScriptedCreature.h"
#include "SpellScript.h"

using namespace JadeForest;

namespace
{
    enum GukgutEvents
    {
        EVENT_PIERCING_JAB = 1,
        EVENT_TANTRUM,
        EVENT_BARRAGE,
        EVENT_SLAP_SLAP
    };

    enum Battle
    {
        QUEST_LET_THEM_BURN = 29905,
        QUEST_CARP_DIEM     = 29906,
        NPC_LUSSHAN         = 54960,
        NPC_WAVEGUARD       = 56728,
        NPC_GUKGUT          = 54868,

        SPELL_PIERCING_JAB  = 31551,
        SPELL_TANTRUM       = 114140,
        SPELL_BARRAGE       = 114143,
        SPELL_BANANA        = 114145,
        SPELL_SLAP_SLAP     = 114149
    };
}

struct npc_jade_chief_gukgut : public ScriptedAI
{
    explicit npc_jade_chief_gukgut(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
    }

    void EnterCombat(Unit*) override
    {
        _events.ScheduleEvent(EVENT_PIERCING_JAB, 3000);
        _events.ScheduleEvent(EVENT_SLAP_SLAP, 7500);
        _events.ScheduleEvent(EVENT_BARRAGE, 9200);
        _events.ScheduleEvent(EVENT_TANTRUM, 24000);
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
            case EVENT_PIERCING_JAB:
                DoCastVictim(SPELL_PIERCING_JAB);
                _events.ScheduleEvent(EVENT_PIERCING_JAB, 15000);
                break;
            case EVENT_SLAP_SLAP:
                DoCast(me, SPELL_SLAP_SLAP);
                _events.ScheduleEvent(EVENT_SLAP_SLAP, 30000);
                break;
            case EVENT_BARRAGE:
                DoCast(me, SPELL_BARRAGE);
                _events.ScheduleEvent(EVENT_BARRAGE, 30000);
                break;
            case EVENT_TANTRUM:
                if (Player* player = me->GetVictim()->GetCharmerOrOwnerPlayerOrPlayerItself())
                    JadeForest::Talk(player, FindCompanion(player, NPC_WAVEGUARD), RAND(58357, 58358, 58360));
                DoCast(me, SPELL_TANTRUM);
                _events.ScheduleEvent(EVENT_TANTRUM, 30000);
                break;
            default:
                break;
        }

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

// Banana Barrage's periodic dummy launches the missile, which triggers
// the ground damage at the impact point instead of tracking the victim.
class spell_jade_banana_barrage : public AuraScript
{
    PrepareAuraScript(spell_jade_banana_barrage);

    void Throw(AuraEffect const*)
    {
        Unit* chief = GetTarget();
        if (chief->GetEntry() == NPC_GUKGUT)
            if (Unit* victim = chief->GetVictim())
                chief->CastSpell(victim, SPELL_BANANA, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_jade_banana_barrage::Throw, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

class quest_jade_slingtail_assault : public QuestScript
{
public:
    quest_jade_slingtail_assault() : QuestScript("quest_jade_slingtail_assault") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus, QuestStatus status) override
    {
        if (status == QUEST_STATUS_REWARDED && player->GetQuestRewardStatus(
            quest->GetQuestId() == QUEST_CARP_DIEM ? QUEST_LET_THEM_BURN : QUEST_CARP_DIEM))
            Line(player, player->FindNearestCreature(NPC_LUSSHAN, 25.0f), 58231, 400);
    }
};

void AddSC_jade_forest_gukgut()
{
    RegisterCreatureAI(npc_jade_chief_gukgut);
    RegisterAuraScript(spell_jade_banana_barrage);
    new quest_jade_slingtail_assault();
}
