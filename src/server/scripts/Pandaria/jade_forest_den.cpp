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
#include "GameObject.h"
#include "MotionMaster.h"
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellScript.h"

using namespace JadeForest;

namespace
{
    enum DenOfSorrow
    {
        QUEST_SACRED_WATERS  = 29898,
        NPC_TORTURED_SPIRIT  = 56444,
        NPC_FREED_SPIRIT     = 56463,
        NPC_LING             = 56441,
        NPC_FREED_LING       = 56442,
        NPC_ANDUIN           = 56461,
        NPC_CORRUPTION       = 60286,

        SPELL_SUMMON_ANDUIN  = 106077,
        SPELL_SOOTHE         = 106084,
        SPELL_PURIFY         = 106102,
        SPELL_ANGUISH        = 116293,
        SPELL_DEEP_CORRUPTION = 116319,
        SPELL_CORRUPTION     = 116318,
        SPELL_SHADOW_NOVA    = 116471
    };

    struct SacredWater
    {
        uint32 Bowl;
        uint32 Credit;
    };

    SacredWater const Waters[] =
    {
        { 209885, 56457 }, // Body
        { 209888, 56458 }, // Mind
        { 209889, 56459 }, // Spirit
        { 209890, 56460 }  // Heart
    };

    void FreeSpirit(Player* player, Creature* prince, Position const& position)
    {
        prince->CastSpell(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), SPELL_SOOTHE, true);
        Talk(player, prince, RAND(55100, 55101, 55102, 55103));
        if (Creature* spirit = Actor(player, NPC_FREED_SPIRIT, position, 7500))
        {
            spirit->SetFacingToObject(prince);
            Line(player, spirit, RAND(55104, 55106, 55109, 55110, 55114), 1500);
        }
    }

    void FreeLing(Player* player, Creature* prince, Position const& position)
    {
        prince->CastSpell(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), SPELL_PURIFY, true);
        Creature* ling = Actor(player, NPC_FREED_LING, position, 63000);
        if (!ling)
            return;

        ling->SetFacingToObject(prince);
        Line(player, prince, 55135);
        Line(player, ling, 55127, 4500);
        Line(player, prince, 55133, 10900);
        Line(player, ling, 55128, 13600);
        Line(player, ling, 55129, 19400);
        Line(player, ling, 55130, 25100);
        Line(player, ling, 55131, 31900);
        Line(player, prince, 55134, 38700);
        Line(player, ling, 55132, 42300);
        Line(player, ling, 58191, 49500);
        Line(player, prince, 58192, 56100);
    }
}

// Spell 106077 is an area aura. Its original summon point is at the
// Whitepaws' camp, even when the player logs back in inside the cave.
class spell_jade_summon_anduin : public SpellScript
{
    PrepareSpellScript(spell_jade_summon_anduin);

    void SetDestination(SpellDestination& destination)
    {
        Unit* player = GetCaster();
        if (player->GetExactDist(destination._position) > 20.0f)
            destination.Relocate(player->GetNearPosition(1.5f, 2.2f));
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_jade_summon_anduin::SetDestination, EFFECT_0, TARGET_DEST_DB);
    }
};

struct npc_jade_anduin_follower : public PassiveAI
{
    npc_jade_anduin_follower(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* player) override
    {
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->setActive(true);
        me->GetMotionMaster()->MoveFollow(player, 2.0f, 2.3f);
    }

    void UpdateAI(uint32 diff) override
    {
        if (TempSummon* prince = me->ToTempSummon())
        {
            Unit* owner = prince->GetSummoner();
            if (!owner || !owner->IsAlive() || !owner->HasAura(SPELL_SUMMON_ANDUIN))
            {
                prince->UnSummon();
                return;
            }

            // A follow point can land on the far side of a cave wall. Give
            // Anduin time to round the bend before bringing him to the player.
            if (me->GetExactDist(owner) <= 12.0f || owner->IsFalling())
                _behind = 0;
            else if ((_behind += diff) >= 4500 || me->GetExactDist(owner) > 40.0f)
            {
                _behind = 0;
                me->NearTeleportTo(owner->GetFirstCollisionPosition(2.0f, 2.3f));
                me->GetMotionMaster()->MoveFollow(owner, 2.0f, 2.3f);
            }
        }
    }

private:
    uint32 _behind = 0;
};

class go_jade_sacred_waters : public GameObjectScript
{
public:
    go_jade_sacred_waters() : GameObjectScript("go_jade_sacred_waters") { }

    bool OnGossipHello(Player* player, GameObject* bowl) override
    {
        if (Needs(player, QUEST_SACRED_WATERS))
            for (SacredWater const& water : Waters)
                if (bowl->GetEntry() == water.Bowl && !player->GetReqKillOrCastCurrentCount(QUEST_SACRED_WATERS, water.Credit))
                {
                    player->KilledMonsterCredit(water.Credit);
                    break;
                }
        return true;
    }
};

struct npc_jade_deep_corruption : public PassiveAI
{
    npc_jade_deep_corruption(Creature* creature) : PassiveAI(creature) { }

    void Reset() override
    {
        me->CastSpell(me, SPELL_CORRUPTION, true);
    }
};

struct npc_jade_spirit_guardian : public ScriptedAI
{
    npc_jade_spirit_guardian(Creature* creature) : ScriptedAI(creature), _pools(me) { }

    void Reset() override
    {
        _pools.DespawnAll();
        _events.Reset();
    }

    void EnterCombat(Unit* /*who*/) override
    {
        if (me->GetEntry() == NPC_LING)
        {
            me->Yell(55118);
            _events.ScheduleEvent(EVENT_CORRUPTION, urand(6000, 12000));
            _events.ScheduleEvent(EVENT_NOVA, 13500);
        }
        else
            _events.ScheduleEvent(EVENT_ANGUISH, urand(2000, 5000));
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_CORRUPTION)
            _pools.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _pools.Despawn(summon);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _pools.DespawnAll();
        std::list<Player*> players;
        me->GetPlayerListInGrid(players, 70.0f);
        for (Player* player : players)
            if (me->isTappedBy(player) && player->HasAura(SPELL_SUMMON_ANDUIN))
                if (Creature* anduin = FindCompanion(player, NPC_ANDUIN))
                {
                    if (me->GetEntry() == NPC_TORTURED_SPIRIT)
                        FreeSpirit(player, anduin, *me);
                    else
                        FreeLing(player, anduin, *me);
                }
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
            case EVENT_ANGUISH:
                DoCastVictim(SPELL_ANGUISH);
                _events.ScheduleEvent(EVENT_ANGUISH, urand(12000, 20000));
                break;
            case EVENT_CORRUPTION:
                if (Unit* victim = SelectTarget(SELECT_TARGET_RANDOM, 0, 30.0f, true))
                    DoCast(victim, SPELL_DEEP_CORRUPTION);
                _events.ScheduleEvent(EVENT_CORRUPTION, urand(8000, 14000));
                break;
            case EVENT_NOVA:
                DoCast(me, SPELL_SHADOW_NOVA);
                _events.ScheduleEvent(EVENT_NOVA, 15500);
                break;
        }
        DoMeleeAttackIfReady();
    }

private:
    enum Events
    {
        EVENT_ANGUISH = 1,
        EVENT_CORRUPTION,
        EVENT_NOVA
    };

    EventMap _events;
    SummonList _pools;
};

void AddSC_jade_forest_den()
{
    RegisterSpellScript(spell_jade_summon_anduin);
    RegisterCreatureAI(npc_jade_anduin_follower);
    RegisterCreatureAI(npc_jade_deep_corruption);
    RegisterCreatureAI(npc_jade_spirit_guardian);
    new go_jade_sacred_waters();
}
