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
#include "SpellScript.h"

using namespace JadeForest;

namespace
{
    enum Quests
    {
        QUEST_CHOPPERTUNITY   = 31777,
        QUEST_UNRELIABLE      = 31778
    };

    enum Creatures
    {
        NPC_GYROCOPTER        = 65843,
        NPC_COGSWING          = 65882,
        NPC_LAVENDERP         = 65883,
        NPC_MECHANIC_CREDIT   = 65901,
        NPC_VOLUNTEER         = 65974,
        NPC_CHILD             = 67090
    };
}

struct npc_jade_strongarm_mechanic : public ScriptedAI
{
    explicit npc_jade_strongarm_mechanic(Creature* creature) : ScriptedAI(creature) { }

    void EnterCombat(Unit* victim) override
    {
        if (Creature* partner = FindPartner())
            if (!partner->IsInCombat())
                partner->AI()->AttackStart(victim);
        _primary = 3000;
        _secondary = me->GetEntry() == NPC_COGSWING ? 10000 : 6000;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        bool engineer = me->GetEntry() == NPC_COGSWING;
        if (_primary <= diff)
        {
            if (engineer)
                DoCastSelf(131074); // Gyrocopter Attack
            else
                DoCastVictim(131642); // Electric Shock
            _primary = engineer ? 12000 : 5000;
        }
        else
            _primary -= diff;
        if (_secondary <= diff)
        {
            DoCastVictim(engineer ? 7978 : 131643); // Throw Dynamite / Super Shrink Ray
            _secondary = engineer ? 10000 : 5000;
        }
        else
            _secondary -= diff;
        DoMeleeAttackIfReady();
    }

    void JustDied(Unit* killer) override
    {
        // Both engineers share one objective in the Legion quest log.
        if (FindPartner())
            return;

        Player* player = me->GetLootRecipient();
        if (!player && killer)
            player = killer->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (player)
            player->RewardPlayerAndGroupAtEvent(NPC_MECHANIC_CREDIT, player);
    }

private:
    Creature* FindPartner() const
    {
        return me->FindNearestCreature(me->GetEntry() == NPC_COGSWING ? NPC_LAVENDERP : NPC_COGSWING, 100.0f);
    }

    uint32 _primary = 0;
    uint32 _secondary = 0;
};

class npc_jade_volunteer : public CreatureScript
{
public:
    npc_jade_volunteer() : CreatureScript("npc_jade_volunteer") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        bool child = creature->GetEntry() == NPC_CHILD;
        if (Needs(player, QUEST_UNRELIABLE))
            AddGossipItemFor(player, child ? 53002 : 53001, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, child ? 21637 : 21636, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action != GOSSIP_ACTION_INFO_DEF || !Needs(player, QUEST_UNRELIABLE) || !creature->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP))
            return true;

        static uint32 const Responses[] = { 68653, 68654, 68655, 68657, 68658, 68659, 68660, 68661 };
        creature->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        creature->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_NONE);
        Talk(player, creature, creature->GetEntry() == NPC_CHILD ? urand(67201, 67208) : Responses[urand(0, 7)]);
        creature->SetWalk(false);
        // Workers along the airstrip often face a crate or wall.
        float away = creature->GetRelativeAngle(player) + float(M_PI);
        Position exit = creature->GetFirstCollisionPosition(16.0f, away);
        for (float offset : { float(M_PI_2), -float(M_PI_2) })
        {
            if (creature->GetExactDist2d(exit) >= 8.0f)
                break;

            Position side = creature->GetFirstCollisionPosition(16.0f, away + offset);
            if (creature->GetExactDist2d(side) > creature->GetExactDist2d(exit))
                exit = side;
        }
        creature->GetMotionMaster()->MovePoint(1, exit);
        creature->DespawnOrUnsummon(4000);
        player->KilledMonsterCredit(NPC_VOLUNTEER);
        return true;
    }
};

struct npc_jade_strongarm_gyrocopter : public PassiveAI
{
    explicit npc_jade_strongarm_gyrocopter(Creature* creature) : PassiveAI(creature) { }

    void Reset() override
    {
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetReactState(REACT_PASSIVE);
        _move = urand(100, 1700);
    }

    void MovementInform(uint32 type, uint32 /*id*/) override
    {
        if (type == POINT_MOTION_TYPE)
            _move = 100;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_move > diff)
        {
            _move -= diff;
            return;
        }

        Position home = me->GetHomePosition();
        float distance = _outbound ? 24.0f : -24.0f;
        home.m_positionX += distance * std::cos(home.GetOrientation());
        home.m_positionY += distance * std::sin(home.GetOrientation());
        me->GetMotionMaster()->MovePoint(1, home, false);
        _move = 16000;
        _outbound = !_outbound;
    }

private:
    uint32 _move = 100;
    bool _outbound = true;
};

class spell_jade_fireworks_launcher : public SpellScript
{
    PrepareSpellScript(spell_jade_fireworks_launcher);

    SpellCastResult CheckTarget()
    {
        Unit* target = GetExplTargetUnit();
        if (!target || target->GetEntry() != NPC_GYROCOPTER || !target->IsAlive() || !Needs(GetCaster()->ToPlayer(), QUEST_CHOPPERTUNITY))
            return SPELL_FAILED_BAD_TARGETS;
        return SPELL_CAST_OK;
    }

    void ShootDown(SpellEffIndex /*index*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* target = GetHitCreature();
        if (!Needs(player, QUEST_CHOPPERTUNITY) || !target || target->GetEntry() != NPC_GYROCOPTER || !target->IsAlive())
            return;

        target->CastSpell(target, 130423, true); // Explosion
        player->DealDamage(target, target->GetHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_fireworks_launcher::CheckTarget);
        OnEffectHitTarget += SpellEffectFn(spell_jade_fireworks_launcher::ShootDown, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

void AddSC_jade_forest_strongarm()
{
    RegisterCreatureAI(npc_jade_strongarm_mechanic);
    new npc_jade_volunteer();
    RegisterCreatureAI(npc_jade_strongarm_gyrocopter);
    RegisterSpellScript(spell_jade_fireworks_launcher);
}
