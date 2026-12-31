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
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"

using namespace JadeForest;

namespace
{
    enum Training
    {
        QUEST_PERFECT_MATCH = 29903,
        QUEST_BIGGER_FISH   = 29904,
        NPC_EQUIPPED        = 56601,
        NPC_WILDLIFE        = 56655,
        SPELL_TRAINING      = 106565,
        SPELL_DEPLOYMENT    = 106783,
        SPELL_LEVEL         = 47292,
        MENU_EQUIPMENT      = 53024
    };

    enum Role
    {
        WAVEGUARD,
        MISTWEAVER,
        WATERSHAPER,
        TIDESTRIKER
    };

    // The four responses correspond to the shield, prayer book, staff
    // and daggers respectively. The two staves have different textures.
    struct Aqualyte
    {
        uint32 Entry;
        uint32 Responses[4];
        uint32 MainHand;
        uint32 OffHand;
    };

    Aqualyte const Students[] =
    {
        { 54959, { 55422, 55426, 55427, 55428 }, 21573, 21572 },
        { 56585, { 55445, 55438, 55448, 55450 }, 37120, 77595 },
        { 56591, { 55464, 55463, 55460, 55465 }, 43014,     0 },
        { 56592, { 55471, 55470, 55472, 55466 }, 21551, 21551 }
    };

    struct Apprentice
    {
        uint32 Entry;
        uint32 Summon;
        Role Class;
    };

    Apprentice const Adepts[] =
    {
        { 56672, 106574, MISTWEAVER },
        { 56674, 106576, TIDESTRIKER },
        { 56673, 106573, WAVEGUARD },
        { 56670, 106575, WATERSHAPER }
    };

    Apprentice const StrikeTeam[] =
    {
        { 56725, 106781, WATERSHAPER },
        { 56726, 106780, MISTWEAVER },
        { 56727, 106782, TIDESTRIKER },
        { 56728, 106779, WAVEGUARD }
    };

    TempSummon* FindAdept(Player* player, uint32 entry)
    {
        std::list<TempSummon*> summons;
        player->GetAllMinionsByEntry(summons, entry);
        for (TempSummon* summon : summons)
            if (summon->IsAlive() && summon->IsInWorld())
                return summon;
        return nullptr;
    }

    float FollowAngle(Role role)
    {
        return 1.8f + 0.9f * role;
    }

    TempSummon* SummonAdept(Player* player, Apprentice const& adept)
    {
        player->CastSpell(player, adept.Summon, true);
        TempSummon* pupil = FindAdept(player, adept.Entry);
        if (!pupil)
            return nullptr;

        // All four summons target the player. Move them out of the
        // player's hitbox and retain their individual slots after combat.
        float angle = FollowAngle(adept.Class);
        if (pupil->HasUnitTypeMask(UNIT_MASK_MINION))
            static_cast<Minion*>(pupil)->SetFollowAngle(angle);
        pupil->GetMotionMaster()->MovePoint(1, player->GetFirstCollisionPosition(3.5f, angle));
        return pupil;
    }

    bool Following(Player* player, Apprentice const& adept)
    {
        TempSummon* pupil = FindAdept(player, adept.Entry);
        if (!pupil)
            return false;

        if (!pupil->IsWithinDistInMap(player, 60.0f))
        {
            // A long flight or teleport can strand a summon on another
            // grid. Let it leave the control list before the next tick.
            pupil->UnSummon();
            player->RemoveAurasDueToSpell(adept.Summon);
        }
        return true;
    }

    void Train(Player* player)
    {
        if (!player || !player->IsAlive() || !Needs(player, QUEST_BIGGER_FISH))
            return;

        uint32 progress = player->GetReqKillOrCastCurrentCount(QUEST_BIGGER_FISH, NPC_WILDLIFE);
        if (progress >= 24)
            return;

        // The objective is saved by the core. Use its count for both the
        // current pupil and their level, including on relog or re-entry.
        uint32 index = progress / 6;
        Apprentice const& adept = Adepts[index];
        if (Following(player, adept))
            return;

        if (TempSummon* pupil = SummonAdept(player, adept))
        {
            pupil->SetLevel(82 + (progress % 6) / 2);
            Line(player, pupil, 61238 + index, 500);
        }
    }
}

class npc_jade_aqualyte : public CreatureScript
{
public:
    npc_jade_aqualyte() : CreatureScript("npc_jade_aqualyte") { }

    bool OnGossipHello(Player* player, Creature* student) override
    {
        if (!Needs(player, QUEST_PERFECT_MATCH))
            return false;

        for (uint32 role = 0; role < 4; ++role)
            if (student->GetEntry() == Students[role].Entry)
            {
                for (uint32 choice = 0; choice < 4; ++choice)
                    AddGossipItemFor(player, MENU_EQUIPMENT, choice, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + choice);
                SendGossipMenuFor(player, 870050 + 4 * role + urand(0, 3), student);
                return true;
            }
        return false;
    }

    bool OnGossipSelect(Player* player, Creature* student, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        uint32 choice = action - GOSSIP_ACTION_INFO_DEF;
        if (choice >= 4 || !Needs(player, QUEST_PERFECT_MATCH) || !student->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP))
            return false;

        for (uint32 role = 0; role < 4; ++role)
        {
            Aqualyte const& setup = Students[role];
            if (student->GetEntry() != setup.Entry)
                continue;

            Talk(player, student, setup.Responses[choice]);
            if (role == choice)
            {
                student->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                student->SetVirtualItem(0, setup.MainHand);
                student->SetVirtualItem(1, setup.OffHand);
                player->KilledMonsterCredit(NPC_EQUIPPED);
                student->DespawnOrUnsummon(3000);
            }
            return true;
        }
        return false;
    }
};

class quest_jade_training : public QuestScript
{
public:
    quest_jade_training() : QuestScript("quest_jade_training") { }

    void OnQuestObjectiveChange(Player* player, Quest const* /*quest*/, QuestObjective const& objective, int32 oldCount, int32 count) override
    {
        if (objective.ObjectID != NPC_WILDLIFE || count <= oldCount || count > 24 || count % 2)
            return;

        uint32 index = (count - 1) / 6;
        if (TempSummon* pupil = FindAdept(player, Adepts[index].Entry))
        {
            pupil->SetLevel(83 + ((count - 1) % 6) / 2);
            pupil->CastSpell(pupil, SPELL_LEVEL, true);
            if (count % 6)
                Talk(player, pupil, RAND(55611, 55612, 55613, 55614, 55642));
            else
            {
                Talk(player, pupil, 61234 + index);
                pupil->DespawnOrUnsummon(1500);
                player->RemoveAurasDueToSpell(Adepts[index].Summon);
            }
        }
    }
};

// 106565 - Bigger Fish to Fry: Guardian Aura
// 106783 - Carpe Diem: Guardian Aura
class spell_jade_training : public AuraScript
{
    PrepareAuraScript(spell_jade_training);

    void MakePeriodic(AuraEffect const*, bool& periodic, int32& period)
    {
        periodic = true;
        period = 2000;
    }

    void Update(AuraEffect const*)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player || !player->IsAlive())
            return;

        if (GetId() == SPELL_TRAINING)
        {
            Train(player);
            return;
        }

        uint32 const lines[] = { 61257, 61254, 61255, 61256 };
        for (uint32 i = 0; i < 4; ++i)
        {
            Apprentice const& member = StrikeTeam[i];
            if (Following(player, member))
                continue;

            Line(player, SummonAdept(player, member), lines[i], 300 + 1400 * i);
        }
    }

    void Leave(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            Apprentice const* team = GetId() == SPELL_TRAINING ? Adepts : StrikeTeam;
            for (uint32 i = 0; i < 4; ++i)
            {
                player->RemoveAllMinionsByEntry(team[i].Entry);
                player->RemoveAurasDueToSpell(team[i].Summon);
            }
        }
    }

    void Register() override
    {
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_jade_training::MakePeriodic, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_jade_training::Update, EFFECT_0, SPELL_AURA_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_training::Leave, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

struct npc_jade_adept : public ScriptedAI
{
    npc_jade_adept(Creature* creature) : ScriptedAI(creature)
    {
        for (Apprentice const& adept : Adepts)
            if (adept.Entry == me->GetEntry())
                _role = adept.Class;

        for (Apprentice const& ally : StrikeTeam)
            if (ally.Entry == me->GetEntry())
            {
                _role = ally.Class;
                _aura = SPELL_DEPLOYMENT;
            }
    }

    void MoveInLineOfSight(Unit*) override { }

    void AttackStart(Unit* target) override
    {
        if (_role == MISTWEAVER || _role == WATERSHAPER)
            AttackStartCaster(target, 12.0f);
        else
            ScriptedAI::AttackStart(target);
    }

    void EnterCombat(Unit*) override
    {
        if (_aura == SPELL_TRAINING)
            if (Player* player = me->GetCharmerOrOwnerPlayerOrPlayerItself())
                JadeForest::Talk(player, me, RAND(55631, 55634, 55635, 55637));

        if (_role == WAVEGUARD)
            DoCast(me, 106563, true); // Bubble Shield
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = me->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!player || !player->IsAlive() || !player->HasAura(_aura))
        {
            me->DespawnOrUnsummon();
            return;
        }

        // A nearby prowler can engage the group before the player attacks.
        // Let the player direct the trainees to their chosen target.
        if (player->IsInCombat())
            if (Unit* enemy = player->getAttackerForHelper())
                if (enemy != me->GetVictim() && enemy->GetTypeId() == TYPEID_UNIT &&
                    me->IsValidAttackTarget(enemy) && enemy->IsWithinDistInMap(me, 40.0f))
                    AttackStart(enemy);

        if (!UpdateVictim())
        {
            if (!me->HasUnitState(UNIT_STATE_FOLLOW) && me->GetMotionMaster()->GetCurrentMovementGeneratorType() != POINT_MOTION_TYPE)
                me->GetMotionMaster()->MoveFollow(player, 2.0f, FollowAngle(_role));
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_ability <= diff)
        {
            switch (_role)
            {
                case WAVEGUARD:
                    if (_bash)
                        DoCastVictim(106739); // Wave Bash
                    else
                        DoCast(me, 114111); // Challenging Shout
                    _bash = !_bash;
                    break;
                case MISTWEAVER:
                    if (player->HealthBelowPct(85))
                        DoCast(player, 119575); // Healing Wave
                    else
                        DoCastVictim(32011); // Water Bolt
                    break;
                case WATERSHAPER:
                    DoCastVictim(106740); // Ice Lance
                    break;
                case TIDESTRIKER:
                    DoCastVictim(22416); // Backstab
                    break;
            }
            _ability = _role == WAVEGUARD ? 10500 : (_role == WATERSHAPER ? 2600 : 5500);
        }
        else
            _ability -= diff;

        DoMeleeAttackIfReady();
    }

private:
    uint32 _aura = SPELL_TRAINING;
    Role _role = WAVEGUARD;
    uint32 _ability = 800;
    bool _bash = false;
};

void AddSC_jade_forest_training()
{
    new npc_jade_aqualyte();
    new quest_jade_training();
    RegisterAuraScript(spell_jade_training);
    RegisterCreatureAI(npc_jade_adept);
}
