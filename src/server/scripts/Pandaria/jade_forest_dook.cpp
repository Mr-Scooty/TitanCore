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
#include "DB2Stores.h"
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "ReputationMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"

using namespace JadeForest;

namespace
{
    enum LayOfTheLand
    {
        QUEST_LAY_OF_THE_LAND = 29822,
        QUEST_OOKED_THE_DOOKER = 31195,
        QUEST_SWALLOWED_WHOLE = 29879,
        NPC_SUN               = 63058,
        NPC_DOOK              = 55622,
        NPC_GUTRIPPER         = 63513,
        NPC_GROUNDPOUNDER     = 63514,
        NPC_CHO               = 63515,
        SPELL_SUN             = 123190,
        SPELL_MOON            = 123191,
        SPELL_BANANARANG      = 116845,
        SPELL_BARREL_TOSS     = 116886,
        SPELL_HOZEN_FACTION   = 123984,
        SPELL_HOZEN_SLAYER    = 124013,
        SPELL_SUMMON_CHO      = 123932
    };

    void Spectator(Creature* dook, uint32 entry, uint8 line)
    {
        if (Creature* hozen = dook->FindNearestCreature(entry, 28.0f))
            hozen->AI()->Talk(line);
    }
}

struct npc_jade_lay_of_the_land : public ScriptedAI
{
    npc_jade_lay_of_the_land(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!Needs(player, QUEST_LAY_OF_THE_LAND) || !player->IsAlive() || player->IsInFlight() ||
            !me->IsWithinDistInMap(player, 12.0f) || player->GetReqKillOrCastCurrentCount(QUEST_LAY_OF_THE_LAND, me->GetEntry()))
            return;

        player->CastSpell(player, me->GetEntry() == NPC_SUN ? SPELL_SUN : SPELL_MOON, true);
    }
};

struct npc_jade_dook_ookem : public ScriptedAI
{
    npc_jade_dook_ookem(Creature* creature) : ScriptedAI(creature) { }

    enum Events
    {
        EVENT_BANANARANG = 1,
        EVENT_BARREL,
        EVENT_CHEER
    };

    void Reset() override
    {
        _events.Reset();
    }

    void EnterCombat(Unit*) override
    {
        Talk(0);
        Spectator(me, NPC_GROUNDPOUNDER, 0);
        _events.ScheduleEvent(EVENT_CHEER, 3000);
        _events.ScheduleEvent(EVENT_BANANARANG, urand(2000, 5000));
        _events.ScheduleEvent(EVENT_BARREL, urand(8000, 10000));
    }

    void JustDied(Unit*) override
    {
        Spectator(me, NPC_GUTRIPPER, 2);
        Spectator(me, NPC_GROUNDPOUNDER, 1);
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
            case EVENT_CHEER:
                Spectator(me, NPC_GUTRIPPER, urand(0, 1));
                _events.ScheduleEvent(EVENT_CHEER, 14000);
                break;
            case EVENT_BANANARANG:
                DoCastVictim(SPELL_BANANARANG);
                _events.ScheduleEvent(EVENT_BANANARANG, urand(12000, 20000));
                break;
            case EVENT_BARREL:
                DoCastVictim(SPELL_BARREL_TOSS);
                _events.ScheduleEvent(EVENT_BARREL, urand(20000, 25000));
                break;
            default:
                break;
        }
        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
};

// Effects 0 and 1 supply the faction and absolute standing. Effect 3 is
// the original tracking quest. Never take away standing on a repeat kill.
class spell_jade_forest_hozen : public SpellScript
{
    PrepareSpellScript(spell_jade_forest_hozen);

    void SetStanding(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player || player->GetTeam() != HORDE || player->GetQuestRewardStatus(QUEST_OOKED_THE_DOOKER))
            return;

        if (FactionEntry const* faction = sFactionStore.LookupEntry(GetEffectValue()))
        {
            int32 standing = GetSpellInfo()->GetEffect(EFFECT_1)->BasePoints;
            if (player->GetReputationMgr().GetReputation(faction) < standing)
                player->GetReputationMgr().SetReputation(faction, standing);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_forest_hozen::SetStanding, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_jade_hozen_slayer : public SpellScript
{
    PrepareSpellScript(spell_jade_hozen_slayer);

    void Scare(SpellEffIndex /*effIndex*/)
    {
        Creature* hozen = GetHitCreature();
        if (!hozen || !hozen->IsAlive() || hozen->GetVehicle() || hozen->HasUnitState(UNIT_STATE_FLEEING) ||
            !GetCaster()->HasAura(SPELL_HOZEN_SLAYER))
            return;

        hozen->AttackStop();
        hozen->GetMotionMaster()->MoveFleeing(GetCaster(), 4500);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_hozen_slayer::Scare, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class quest_jade_lay_of_the_land : public QuestScript
{
public:
    quest_jade_lay_of_the_land() : QuestScript("quest_jade_lay_of_the_land") { }

    void OnQuestObjectiveChange(Player* player, Quest const*, QuestObjective const& objective, int32 oldCount, int32 count) override
    {
        if (objective.ObjectID != NPC_DOOK || count <= oldCount || player->GetTeam() != HORDE)
            return;

        player->CastSpell(player, SPELL_HOZEN_FACTION, true);
        if (!player->GetQuestRewardStatus(QUEST_SWALLOWED_WHOLE))
            player->CastSpell(player, SPELL_HOZEN_SLAYER, true);
        if (!FindCompanion(player, NPC_CHO))
            player->CastSpell(player, SPELL_SUMMON_CHO, true);
    }
};

struct npc_jade_cho_dook : public PassiveAI
{
    npc_jade_cho_dook(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* who) override
    {
        if (Player* player = who->ToPlayer())
        {
            me->SetFacingToObject(player);
            Line(player, me, player->getRace() == RACE_TROLL ? 63361 : 63360, 1200);
            Line(player, me, 63363, 8200);
            Line(player, me, 63364, 16500);
            me->DespawnOrUnsummon(24000);
        }
    }
};

struct npc_jade_cave_of_words : public ScriptedAI
{
    npc_jade_cave_of_words(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (player && player->GetQuestStatus(QUEST_LAY_OF_THE_LAND) == QUEST_STATUS_COMPLETE &&
            me->IsWithinDistInMap(player, 12.0f) && _greeted.insert(player->GetGUID()).second)
            JadeForest::Talk(player, me, 62621);
    }

private:
    GuidSet _greeted;
};

void AddSC_jade_forest_dook()
{
    RegisterCreatureAI(npc_jade_lay_of_the_land);
    RegisterCreatureAI(npc_jade_dook_ookem);
    RegisterCreatureAI(npc_jade_cho_dook);
    RegisterCreatureAI(npc_jade_cave_of_words);
    RegisterSpellScript(spell_jade_forest_hozen);
    RegisterSpellScript(spell_jade_hozen_slayer);
    new quest_jade_lay_of_the_land();
}
