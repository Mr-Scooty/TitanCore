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
#include "SceneMgr.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "Vehicle.h"

using namespace JadeForest;

namespace
{
    enum Quests
    {
        QUEST_SMOKE_BEFORE_FIRE = 31743,
        QUEST_UNFAIR_TRADE      = 31744,
        QUEST_FALL_OF_GATRUL    = 30070,
        QUEST_ONWARD_AND_INWARD = 31745
    };

    enum Creatures
    {
        NPC_CAPTIVE_CUB      = 66366,
        NPC_RELL             = 66581,
        NPC_TARAN_ZHU        = 66582,
        NPC_GYROCOPTER       = 67068,
        NPC_XHUDAGGAB        = 67069,
        NPC_VILLAGE_CREDIT   = 67070,
        NPC_ADMIRAL_ROGERS   = 66292,
        NPC_TARAN_ZHU_TOWN   = 66583
    };

    enum Spells
    {
        SPELL_GAZE            = 130489,
        SPELL_FEL_BLAST       = 130900,
        SPELL_METEORS         = 130848,
        SPELL_SHA_EFFECT      = 130458,
        SPELL_SHA_TRANSFORM   = 130461,
        SPELL_REJECTION       = 130925,
        SPELL_NAGGING_DOUBT   = 130906,
        SPELL_EYE_BEAM        = 131867,
        SPELL_WRECKAGE        = 130894,
        SPELL_PARACHUTE_PACK  = 131129,
        SPELL_PARACHUTE       = 131372
    };

    struct BombSite
    {
        uint32 Credit;
        uint32 Scene;
        Position Center;
    };

    // Impact points from the four Twinspire scenes. The four demolishers
    // form one objective, which can be targeted at any of the four engines.
    BombSite const AirstrikeSites[] =
    {
        { 66301, 81, { -132.014f, -1565.36f, 72.8402f } },
        { 66302, 82, { -145.791f, -1348.14f, 79.1000f } },
        { 66303, 83, { -184.932f, -1403.29f, 73.4859f } },
        { 66304, 84, { -144.386f, -1465.83f, 83.3739f } },
        { 66304, 84, { -144.793f, -1451.82f, 83.3739f } },
        { 66304, 84, { -144.989f, -1438.81f, 83.3739f } },
        { 66304, 84, { -143.881f, -1423.36f, 83.3739f } }
    };
}

class spell_jade_call_airstrike : public SpellScript
{
    PrepareSpellScript(spell_jade_call_airstrike);

    SpellCastResult CheckTarget()
    {
        Player* player = GetCaster()->ToPlayer();
        WorldLocation const* dest = GetExplTargetDest();
        if (!dest || !Needs(player, QUEST_SMOKE_BEFORE_FIRE) || player->GetMapId() != 870)
            return SPELL_FAILED_BAD_TARGETS;

        for (BombSite const& site : AirstrikeSites)
        {
            if (site.Center.GetExactDist2d(dest) <= 7.0f && std::abs(dest->GetPositionZ() - site.Center.GetPositionZ()) < 10.0f &&
                !player->GetReqKillOrCastCurrentCount(QUEST_SMOKE_BEFORE_FIRE, site.Credit))
            {
                _site = &site;
                return SPELL_CAST_OK;
            }
        }
        return SPELL_FAILED_NOT_HERE;
    }

    void Strike()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!_site || !Needs(player, QUEST_SMOKE_BEFORE_FIRE))
            return;

        player->GetSceneMgr().PlayScene(_site->Scene);
        After(player, 6000, [credit = _site->Credit](Player* spotter)
        {
            if (Needs(spotter, QUEST_SMOKE_BEFORE_FIRE) && !spotter->GetReqKillOrCastCurrentCount(QUEST_SMOKE_BEFORE_FIRE, credit))
            {
                spotter->KilledMonsterCredit(credit);
                PhasingHandler::OnConditionChange(spotter);
            }
        });
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_call_airstrike::CheckTarget);
        AfterCast += SpellCastFn(spell_jade_call_airstrike::Strike);
    }

    BombSite const* _site = nullptr;
};

struct npc_jade_eye_of_gatrul : public ScriptedAI
{
    explicit npc_jade_eye_of_gatrul(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _gaze = 600;
    }

    void UpdateAI(uint32 diff) override
    {
        if (UpdateVictim())
        {
            DoMeleeAttackIfReady();
            return;
        }

        if (_gaze <= diff)
        {
            DoCastSelf(SPELL_GAZE);
            _gaze = 10000;
        }
        else
            _gaze -= diff;
    }

    void JustDied(Unit* killer) override
    {
        Player* player = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        if (!player)
            return;

        Creature* cub = me->FindNearestCreature(NPC_CAPTIVE_CUB, 8.0f, true);
        if (!cub || cub->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE))
            return;

        cub->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        cub->RemoveAurasDueToSpell(SPELL_GAZE);
        cub->SetUInt32Value(UNIT_NPC_EMOTESTATE, 0);
        player->RewardPlayerAndGroupAtEvent(NPC_CAPTIVE_CUB, cub);
        JadeForest::Talk(player, cub, urand(67545, 67551));
        cub->SetWalk(false);
        cub->GetMotionMaster()->MovePoint(1, cub->GetFirstCollisionPosition(22.0f, M_PI - cub->GetOrientation()));
        cub->DespawnOrUnsummon(4000);
    }

private:
    uint32 _gaze = 0;
};

struct npc_jade_gatrul : public ScriptedAI
{
    explicit npc_jade_gatrul(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _sha = false;
        _transforming = false;
        me->RemoveAurasDueToSpell(SPELL_METEORS);
        me->RemoveAurasDueToSpell(SPELL_SHA_TRANSFORM);
        me->RemoveAurasDueToSpell(SPELL_SHA_EFFECT);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void EnterCombat(Unit* who) override
    {
        if (Player* player = who->GetCharmerOrOwnerPlayerOrPlayerItself())
            JadeForest::Talk(player, me, 67494);
        _events.ScheduleEvent(EVENT_BLAST, 1000);
        _events.ScheduleEvent(EVENT_METEORS, 6000);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (_sha || !me->HealthBelowPctDamaged(50, damage) || damage >= me->GetHealth())
            return;

        _sha = true;
        _transforming = true;
        _events.Reset();
        me->InterruptNonMeleeSpells(true);
        me->StopMoving();
        me->RemoveAurasDueToSpell(SPELL_METEORS);
        DoCastSelf(SPELL_SHA_EFFECT, true);
        if (Player* player = attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr)
        {
            JadeForest::Talk(player, me, 67495);
            Line(player, me, 67496, 3200);
            Line(player, me, 67497, 7900);
            Line(player, me, 67498, 11700);
        }
        _events.ScheduleEvent(EVENT_TRANSFORM, 6500);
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
            case EVENT_BLAST:
                DoCastVictim(SPELL_FEL_BLAST);
                _events.ScheduleEvent(EVENT_BLAST, 4200);
                break;
            case EVENT_METEORS:
                DoCastSelf(SPELL_METEORS);
                _events.ScheduleEvent(EVENT_STOP_METEORS, 7500);
                _events.ScheduleEvent(EVENT_METEORS, 18000);
                break;
            case EVENT_STOP_METEORS:
                me->RemoveAurasDueToSpell(SPELL_METEORS);
                break;
            case EVENT_TRANSFORM:
                DoCastSelf(SPELL_SHA_TRANSFORM, true);
                _transforming = false;
                _events.ScheduleEvent(EVENT_REJECTION, 1200);
                _events.ScheduleEvent(EVENT_DOUBT, 6000);
                break;
            case EVENT_REJECTION:
                DoCastSelf(SPELL_REJECTION);
                _events.ScheduleEvent(EVENT_REJECTION, 5000);
                break;
            case EVENT_DOUBT:
                me->SetFacingToObject(me->GetVictim());
                DoCastSelf(SPELL_NAGGING_DOUBT);
                _events.ScheduleEvent(EVENT_DOUBT, 13000);
                break;
        }

        if (!_transforming)
            DoMeleeAttackIfReady();
    }

private:
    enum Events
    {
        EVENT_BLAST = 1,
        EVENT_METEORS,
        EVENT_STOP_METEORS,
        EVENT_TRANSFORM,
        EVENT_REJECTION,
        EVENT_DOUBT
    };

    bool _sha = false;
    bool _transforming = false;
    EventMap _events;
};

struct npc_jade_rell_gyrocopter : public PassiveAI
{
    explicit npc_jade_rell_gyrocopter(Creature* creature) : PassiveAI(creature) { }

    void Reset() override
    {
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

    void OnSpellClick(Unit* clicker, bool& result) override
    {
        Player* player = clicker->ToPlayer();
        if (!Needs(player, QUEST_ONWARD_AND_INWARD) || player->GetVehicle() || player->IsInCombat() || !player->IsAlive())
            return;

        player->RemoveAurasByType(SPELL_AURA_MOUNTED);
        if (TempSummon* ride = player->SummonCreature(NPC_GYROCOPTER, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 90000, 2458, true))
        {
            player->EnterVehicle(ride, 0);
            result = true;
        }
    }
};

struct npc_jade_return_flight : public PassiveAI
{
    explicit npc_jade_return_flight(Creature* creature) : PassiveAI(creature)
    {
        me->SetCanFly(true);
        me->SetDisableGravity(true);
    }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        if (apply)
        {
            _start = 600;
            return;
        }

        passenger->RemoveAurasDueToSpell(SPELL_PARACHUTE);
        passenger->RemoveAurasDueToSpell(SPELL_PARACHUTE_PACK);
        if (!_landed)
            passenger->CastSpell(passenger, 45472, true);
        me->DespawnOrUnsummon(500);
    }

    void MovementInform(uint32 /*type*/, uint32 id) override
    {
        if (id == POINT_ATTACK)
        {
            if (Player* pilot = Pilot())
                if (TempSummon* eye = pilot->SummonCreature(NPC_XHUDAGGAB, { -208.8f, -1494.8f, 151.0f, 4.64f },
                    TEMPSUMMON_TIMED_DESPAWN, 9000, 0, true))
                {
                    eye->SetDisableGravity(true);
                    eye->SetFacingToObject(me);
                    JadeForest::Talk(pilot, eye, 68518);
                    // The beam hits only this aircraft. Its unfiltered area
                    // would also hit the passenger and other flights.
                    if (Aura* beam = eye->AddAura(SPELL_EYE_BEAM, me))
                        beam->SetDuration(3000);
                }
            _stage = POINT_BAIL_OUT;
            _start = 600;
        }
        else if (id == POINT_BAIL_OUT)
        {
            _stage = POINT_LAND;
            _start = 200;
        }
        else if (id == POINT_LAND)
        {
            _landed = true;
            if (Player* pilot = Pilot())
            {
                if (Needs(pilot, QUEST_ONWARD_AND_INWARD))
                    pilot->KilledMonsterCredit(NPC_VILLAGE_CREDIT);
                pilot->ExitVehicle();
            }
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_start)
            return;
        if (_start > diff)
        {
            _start -= diff;
            return;
        }

        _start = 0;
        Player* player = Pilot();
        if (!player)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (_stage == POINT_ATTACK)
        {
            me->SetWalk(false);
            me->SetSpeedRate(MOVE_RUN, 4.0f);
            me->SetSpeedRate(MOVE_FLIGHT, 4.0f);
            Position const path[] =
            {
                me->GetPosition(), { -81.4f, -1433.0f, 151.0f }, { -128.3f, -1409.0f, 166.0f },
                { -162.9f, -1452.4f, 174.0f }, { -195.7f, -1544.2f, 174.8f }
            };
            me->GetMotionMaster()->MoveSmoothPath(POINT_ATTACK, path, std::size(path), false, true);
        }
        else if (_stage == POINT_BAIL_OUT)
        {
            Position const path[] = { me->GetPosition(), { -226.1f, -1613.5f, 153.2f }, { -269.2f, -1711.9f, 133.8f } };
            me->GetMotionMaster()->MoveSmoothPath(POINT_BAIL_OUT, path, std::size(path), false, true);
        }
        else
        {
            // Keep the passenger on the same transport through the transition.
            me->CastSpell(me, SPELL_WRECKAGE, true);
            me->SetDisplayId(11686);
            player->CastSpell(player, SPELL_PARACHUTE_PACK, true);
            player->CastSpell(player, SPELL_PARACHUTE, true);
            me->SetSpeedRate(MOVE_RUN, 1.65f);
            me->SetSpeedRate(MOVE_FLIGHT, 1.65f);
            Position const path[] =
            {
                me->GetPosition(), { -285.8f, -1743.8f, 115.1f }, { -300.0f, -1762.6f, 93.0f },
                { -299.3f, -1775.0f, 61.75f }
            };
            me->GetMotionMaster()->MoveSmoothPath(POINT_LAND, path, std::size(path), false, true);
        }
    }

private:
    enum Points { POINT_ATTACK = 1, POINT_BAIL_OUT, POINT_LAND };

    Player* Pilot() const
    {
        if (Vehicle* kit = me->GetVehicleKit())
            if (Unit* passenger = kit->GetPassenger(0))
                return passenger->ToPlayer();
        return nullptr;
    }

    uint32 _start = 0;
    uint32 _stage = POINT_ATTACK;
    bool _landed = false;
};

struct npc_jade_rogers_village : public ScriptedAI
{
    explicit npc_jade_rogers_village(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (Needs(player, QUEST_ONWARD_AND_INWARD) && player->IsAlive() && me->IsWithinDistInMap(player, 12.0f))
            player->KilledMonsterCredit(NPC_VILLAGE_CREDIT);
    }
};

class player_jade_twinspire : public PlayerScript
{
public:
    player_jade_twinspire() : PlayerScript("player_jade_twinspire") { }

    void OnQuestStatusChange(Player* player, uint32 quest) override
    {
        if (!player->IsInWorld() || player->GetMapId() != 870)
            return;

        if (quest == QUEST_FALL_OF_GATRUL && player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE)
            After(player, 800, &AfterBattle);
        else if (quest == QUEST_ONWARD_AND_INWARD && player->GetQuestRewardStatus(quest))
            After(player, 500, &Audience);
    }

private:
    static void AfterBattle(Player* player)
    {
        Creature* rell = player->FindNearestCreature(NPC_RELL, 95.0f);
        if (!rell)
            return;
        TempSummon* zhu = player->SummonCreature(NPC_TARAN_ZHU, { -36.9f, -1443.5f, 138.5f, 0.0f },
            TEMPSUMMON_TIMED_DESPAWN, 72000, 0, true);
        if (!zhu)
            return;
        zhu->GetMotionMaster()->MovePoint(1, -31.0f, -1446.0f, 138.5f);
        Line(player, rell, 67705, 1500);
        Line(player, zhu, 67706, 5700);
        Line(player, zhu, 68486, 14200);
        Line(player, rell, 67707, 19800);
        Line(player, rell, 68485, 23200);
        Line(player, zhu, 67708, 28000);
        Line(player, rell, 67709, 34500);
        Line(player, zhu, 67710, 40800);
        Line(player, zhu, 67817, 47600);
        Line(player, zhu, 67818, 53000);
        After(player, 61000, [guid = zhu->GetGUID()](Player* visitor)
        {
            if (Creature* actor = ObjectAccessor::GetCreature(*visitor, guid))
                actor->GetMotionMaster()->MovePoint(2, -76.0f, -1447.0f, 128.1f);
        });
    }

    static void Audience(Player* player)
    {
        Creature* rogers = player->FindNearestCreature(NPC_ADMIRAL_ROGERS, 20.0f);
        if (!rogers)
            return;

        TempSummon* zhu = FindCompanion(player, NPC_TARAN_ZHU_TOWN);
        if (!zhu)
            zhu = player->SummonCreature(NPC_TARAN_ZHU_TOWN, { -461.6f, -1900.1f, 53.4f, 1.35f },
                TEMPSUMMON_TIMED_DESPAWN, 45000, 0, true);

        if (zhu)
        {
            Line(player, rogers, 67711, 500);
            Line(player, zhu, 67712, 6200);
            Line(player, zhu, 67713, 13800);
            Line(player, zhu, 67714, 22300);
            After(player, 29200, [guid = zhu->GetGUID()](Player* visitor)
            {
                if (Creature* actor = ObjectAccessor::GetCreature(*visitor, guid))
                {
                    actor->SetCanFly(true);
                    actor->SetDisableGravity(true);
                    actor->GetMotionMaster()->MovePoint(2, -150.0f, -1880.0f, 174.0f, false);
                    actor->DespawnOrUnsummon(13000);
                }
            });
        }
    }
};

void AddSC_jade_forest_twinspire()
{
    RegisterSpellScript(spell_jade_call_airstrike);
    RegisterCreatureAI(npc_jade_eye_of_gatrul);
    RegisterCreatureAI(npc_jade_gatrul);
    RegisterCreatureAI(npc_jade_rell_gyrocopter);
    RegisterCreatureAI(npc_jade_return_flight);
    RegisterCreatureAI(npc_jade_rogers_village);
    new player_jade_twinspire();
}
