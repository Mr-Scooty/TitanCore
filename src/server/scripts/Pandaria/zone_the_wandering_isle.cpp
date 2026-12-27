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

// Adapted for build 26972 from Lopfest's GPL TrinityCore WanderingIsle branch
// (3cfb73d76d286a27b3ce58bf2dd5f511d4356d93).
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "ChatTextBuilder.h"
#include "GridNotifiersImpl.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include "WorldSession.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GridNotifiers.h"
#include "Map.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include <cmath>
#include <set>

enum CaveOfMeditation
{
    SPELL_MEDITATION_TIMER_BAR  = 116421,
    QUEST_THE_WAY_OF_THE_TUSHUI = 29414
};

class at_cave_of_meditation : public AreaTriggerScript
{
public:
    at_cave_of_meditation() : AreaTriggerScript("at_cave_of_meditation") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/, bool entered) override
    {
        if (player->IsAlive() && player->GetQuestStatus(QUEST_THE_WAY_OF_THE_TUSHUI) == QUEST_STATUS_INCOMPLETE)
        {
            if (entered)
            {
                if (!player->HasAura(SPELL_MEDITATION_TIMER_BAR))
                    player->CastSpell(player, SPELL_MEDITATION_TIMER_BAR, true);
            }
            else
                player->RemoveAura(SPELL_MEDITATION_TIMER_BAR);

            return true;
        }
        return false;
    }
};

class spell_summon_troublemaker : public SpellScript
{
    PrepareSpellScript(spell_summon_troublemaker);

    void HandleSummon(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        uint32 entry = GetSpellInfo()->GetEffect(effIndex)->MiscValue;
        SummonPropertiesEntry const* properties = sSummonPropertiesStore.LookupEntry(GetSpellInfo()->GetEffect(effIndex)->MiscValueB);
        int32 duration = GetSpellInfo()->GetDuration();

        if (!entry || !properties || !duration)
            return;

        Position pos = { 1181.75f, 3444.5f, 102.9385f, 3.285759f };
        int32 radius = urand(0, 4) == 0 ? 0 : urand(1, 7);
        float angle = M_PI + M_PI * (urand(0, 7) / 7.0f);
        pos.RelocateOffset({ radius * std::sin(angle), radius * std::cos(angle), 0.0f, 0.0f });

        if (TempSummon* summon = GetCaster()->GetMap()->SummonCreature(entry, pos, properties, duration, GetCaster()))
            summon->SetTempSummonType(TEMPSUMMON_CORPSE_TIMED_DESPAWN);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_summon_troublemaker::HandleSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

enum MeditationTimerSpells
{
    SPELL_CAVE_OF_SCROLLS_CREDIT            = 102447,
    SPELL_CAVE_OF_SCROLLS_COMP_TIMER_AURA   = 128598
};

class spell_meditation_timer_bar : public AuraScript
{
    PrepareAuraScript(spell_meditation_timer_bar);

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        if (Unit* target = GetTarget())
        {
            target->ModifyPower(POWER_ALTERNATE_POWER, 1);

            if (target->GetMaxPower(POWER_ALTERNATE_POWER) && target->GetPower(POWER_ALTERNATE_POWER) >= target->GetMaxPower(POWER_ALTERNATE_POWER))
            {
                target->CastSpell(GetTarget(), SPELL_CAVE_OF_SCROLLS_CREDIT, true);
                target->CastSpell(GetTarget(), SPELL_CAVE_OF_SCROLLS_COMP_TIMER_AURA, true);
                target->RemoveAura(GetId());
            }
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_meditation_timer_bar::HandleEffectPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

enum CaveOfScrollsCompTimerAura
{
    NPC_AYSA_CLOUDSINGER_IN_CAVE    = 54567,
    TEXT_SPEAK_TO_MASTER            = 1
};

class spell_cave_of_scrolls_comp_timer_aura : public AuraScript
{
    PrepareAuraScript(spell_cave_of_scrolls_comp_timer_aura);

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* target = GetTarget())
            if (Creature* creature = target->FindNearestCreature(NPC_AYSA_CLOUDSINGER_IN_CAVE, target->GetVisibilityRange(), true))
                creature->AI()->Talk(TEXT_SPEAK_TO_MASTER, target);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_cave_of_scrolls_comp_timer_aura::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 108936 teleports Li Fei behind the opponent. The second effect delivers the kick.
class spell_li_fei_flying_shadow_kick : public SpellScript
{
    PrepareSpellScript(spell_li_fei_flying_shadow_kick);

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ spellInfo->GetEffect(EFFECT_0)->TriggerSpell });
    }

    void HandleKick(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, GetSpellInfo()->GetEffect(EFFECT_0)->TriggerSpell, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_li_fei_flying_shadow_kick::HandleKick, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class q_the_way_of_the_tushui : public QuestScript
{
public:
    q_the_way_of_the_tushui() : QuestScript("q_the_way_of_the_tushui") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        if (newStatus == QUEST_STATUS_NONE)
        {
            player->RemoveAura(SPELL_MEDITATION_TIMER_BAR);
            PhasingHandler::OnConditionChange(player);
        }
    }
};

class spell_summon_living_air : public SpellScript
{
    PrepareSpellScript(spell_summon_living_air);

    void HandleSummon(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        uint32 entry = GetSpellInfo()->GetEffect(effIndex)->MiscValue;
        SummonPropertiesEntry const* properties = sSummonPropertiesStore.LookupEntry(GetSpellInfo()->GetEffect(effIndex)->MiscValueB);
        int32 duration = GetSpellInfo()->GetDuration();

        if (!entry || !properties || !duration)
            return;

        Position const spawnPosition[6] =
        {
            { 1237.073f, 3697.739f, 93.62743f },
            { 1230.608f, 3701.063f, 93.94895f },
            { 1229.429f, 3732.776f, 92.22045f },
            { 1223.438f, 3700.607f, 93.93437f },
            { 1239.606f, 3732.907f, 94.10403f },
            { 1224.92f, 3727.201f, 92.4472f }
        };

        if (TempSummon* summon = GetCaster()->GetMap()->SummonCreature(entry, spawnPosition[urand(0, 5)], properties, duration, GetCaster()))
            summon->SetTempSummonType(TEMPSUMMON_DEAD_DESPAWN);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_summon_living_air::HandleSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

enum QuestOnlyTheWorthyShallPassSpells
{
    SPELL_CANCEL_FIRE_CRASH_PHASE   = 108153
};

class q_only_the_worthy_shall_pass : public QuestScript
{
public:
    q_only_the_worthy_shall_pass() : QuestScript("q_only_the_worthy_shall_pass") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        if (newStatus == QUEST_STATUS_NONE)
        {
            player->CastSpell(player, SPELL_CANCEL_FIRE_CRASH_PHASE, true);
            PhasingHandler::OnConditionChange(player);
        }
    }
};

enum FanTheFlamesSpells
{
    SPELL_THROW_WOOD        = 109090,
    SPELL_BLOW_AIR          = 109095,
    SPELL_BLOW_AIR_BIG      = 109105,
    SPELL_BLOW_AIR_BIGGER   = 109109
};

enum FanTheFlamesNPCs
{
    NPC_HUO                 = 57779
};

class spell_fan_the_flames : public AuraScript
{
    PrepareAuraScript(spell_fan_the_flames);

    uint32 counter = 0;

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        ++counter;

        if (Unit* target = GetTarget()->FindNearestCreature(NPC_HUO, GetSpellInfo()->GetMaxRange(), true))
        {
            if (counter == 1 || counter == 4 || counter == 6)
                caster->CastSpell(target, SPELL_THROW_WOOD, true);
            if (counter == 8 || counter == 10 || counter == 13 || counter == 15)
                caster->CastSpell(target, SPELL_BLOW_AIR, true);
            if (counter == 12 || counter == 14)
                caster->CastSpell(target, SPELL_BLOW_AIR_BIG, true);
            if (counter == 16)
                caster->CastSpell(target, SPELL_BLOW_AIR_BIGGER, true);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_fan_the_flames::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

enum QuestPassionOfShenZinSuSpells
{
    SPELL_DESPAWN_FIRE_SPIRIT               = 109178,
    SPELL_SUMMON_FIRE_SPIRIT                = 128700,
    SPELL_SUMMON_FIRE_SPIRIT_AFTER_RELOG    = 102632
};

class q_passion_of_shenzin_su : public QuestScript
{
public:
    q_passion_of_shenzin_su() : QuestScript("q_passion_of_shenzin_su") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        if (newStatus == QUEST_STATUS_NONE)
        {
            player->CastSpell(player, SPELL_DESPAWN_FIRE_SPIRIT, true);
            player->RemoveAura(SPELL_SUMMON_FIRE_SPIRIT);
            player->RemoveAura(SPELL_SUMMON_FIRE_SPIRIT_AFTER_RELOG);
            PhasingHandler::OnConditionChange(player);
        }
    }
};

enum SingingPoolsATSpells
{
    SPELL_CURSE_OF_THE_FROG             = 102938,
    SPELL_CURSE_OF_THE_SKUNK            = 102939,
    SPELL_CURSE_OF_THE_TURTLE           = 102940,
    SPELL_CURSE_OF_THE_CRANE            = 102941,
    SPELL_CURSE_OF_THE_CROCODILE        = 102942,
    SPELL_RIDE_VEHICLE_POLE             = 102717,
    SPELL_TRAINING_BELL_EXCLUSION_AURA  = 133381
};

enum SingingPoolsATs
{
    AT_FROG_POOL_1                      = 6986,
    AT_FROG_POOL_2                      = 6987,
    AT_SKUNK_POOL_1                     = 6988,
    AT_SKUNK_POOL_2                     = 6989,
    AT_CROCODILE_POOL                   = 6990,
    AT_CRANE_POOL_1                     = 6991,
    AT_CRANE_POOL_2                     = 6992,
    AT_TURTLE_POOL_1                    = 7011,
    AT_TURTLE_POOL_2                    = 7012
};

namespace
{
    // Several pools use two overlapping trigger volumes. Leaving the first
    // volume must not cancel the transformation while still in the second.
    struct SingingPool
    {
        uint32 Trigger;
        uint32 Overlap;
        uint32 Curse;

        bool Contains(Player const* player) const
        {
            return player->IsInAreaTriggerRadius(sAreaTriggerStore.LookupEntry(Trigger)) ||
                (Overlap && player->IsInAreaTriggerRadius(sAreaTriggerStore.LookupEntry(Overlap)));
        }
    };

    constexpr SingingPool SingingPools[] =
    {
        { AT_FROG_POOL_1, AT_FROG_POOL_2, SPELL_CURSE_OF_THE_FROG },
        { AT_SKUNK_POOL_1, AT_SKUNK_POOL_2, SPELL_CURSE_OF_THE_SKUNK },
        { AT_CROCODILE_POOL, 0, SPELL_CURSE_OF_THE_CROCODILE },
        { AT_CRANE_POOL_1, AT_CRANE_POOL_2, SPELL_CURSE_OF_THE_CRANE },
        { AT_TURTLE_POOL_1, AT_TURTLE_POOL_2, SPELL_CURSE_OF_THE_TURTLE }
    };

    void UpdatePoolCurse(Player* player, SingingPool const& pool)
    {
        if (!player->IsAlive() || player->GetVehicle() || !pool.Contains(player))
        {
            player->RemoveAurasDueToSpell(pool.Curse);
            return;
        }

        if (pool.Curse == SPELL_CURSE_OF_THE_FROG)
            player->RemoveAurasDueToSpell(SPELL_TRAINING_BELL_EXCLUSION_AURA);

        if (!player->HasAura(pool.Curse))
            player->CastSpell(player, pool.Curse, true);
    }
}

class at_singing_pools_transform : public AreaTriggerScript
{
public:
    at_singing_pools_transform() : AreaTriggerScript("at_singing_pools_transform") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* trigger, bool /*entered*/) override
    {
        for (SingingPool const& pool : SingingPools)
            if (trigger->ID == pool.Trigger || trigger->ID == pool.Overlap)
            {
                UpdatePoolCurse(player, pool);
                return true;
            }

        return false;
    }
};

enum BalancePoleNPCs
{
    NPC_BALANCE_POLE_1             = 54993,
    NPC_BALANCE_POLE_2             = 57431,
    NPC_TRAINING_BELL_BALANCE_POLE = 55083
};

enum BalancePoleSpells
{
    SPELL_MONK_RIDE_POLE                       = 103030,
    SPELL_TRAINING_BELL_FORCECAST_RIDE_VEHICLE = 107050
};

struct npc_balance_pole : public ScriptedAI
{
    explicit npc_balance_pole(Creature* creature) : ScriptedAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!passenger->IsPlayer())
            return;

        if (apply)
        {
            for (SingingPool const& pool : SingingPools)
                passenger->RemoveAurasDueToSpell(pool.Curse);

            if (me->GetEntry() == NPC_TRAINING_BELL_BALANCE_POLE)
                DoCast(passenger, SPELL_TRAINING_BELL_FORCECAST_RIDE_VEHICLE, true);
            return;
        }

        // Give the player time to land on the next pole. Each rider has an
        // independent callback, including when a second player boards at once.
        _scheduler.Schedule(Seconds(1), [this, guid = passenger->GetGUID()](TaskContext)
        {
            if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                if (!player->GetVehicle())
                    for (SingingPool const& pool : SingingPools)
                        UpdatePoolCurse(player, pool);
        });
    }

    void UpdateAI(uint32 diff) override { _scheduler.Update(diff); }

private:
    TaskScheduler _scheduler;
};

enum TushuiMonkOnPoleEvents
{
    EVENT_THROW_ROCK                = 1,
    EVENT_SWITCH_POLE               = 2,
    EVENT_DESPAWN                   = 3
};

enum TushuiMonkOnPoleNPCs
{
    NPC_TUSHUI_MONK_CREDIT = 55019
};

enum TushuiMonkOnPoleSpells
{
    SPELL_FORCECAST_RIDE_POLE       = 103031,
    SPELL_THROW_ROCK                = 109308
};

class npc_tushui_monk_on_pole : public CreatureScript
{
public:
    npc_tushui_monk_on_pole() : CreatureScript("npc_tushui_monk_on_pole") { }

    struct npc_tushui_monk_on_poleAI : public ScriptedAI
    {
        npc_tushui_monk_on_poleAI(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {
            _events.Reset();
            _defeated = false;
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
            _events.ScheduleEvent(EVENT_SWITCH_POLE, 0);
            me->RestoreFaction();
            me->SetReactState(REACT_DEFENSIVE);
        }

        void SpellHit(Unit* caster, SpellInfo const* spell) override
        {
            if (spell->Id == SPELL_FORCECAST_RIDE_POLE)
                DoCast(caster, SPELL_MONK_RIDE_POLE, true);
        }

        void EnterCombat(Unit* /*who*/) override
        {
            _events.ScheduleEvent(EVENT_THROW_ROCK, 0);
        }

        void DamageTaken(Unit* attacker, uint32& damage) override
        {
            if (_defeated)
            {
                damage = 0;
                return;
            }

            if (damage >= me->GetHealth())
            {
                _defeated = true;
                damage = me->GetHealth() - 1;
                _events.Reset();
                me->RemoveAllAuras();
                me->setFaction(35);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_UNK_15 | UNIT_FLAG_IMMUNE_TO_PC);
                me->SetReactState(REACT_PASSIVE);
                me->CombatStop(true);
                me->DeleteThreatList();
                if (attacker)
                {
                    // Both 55019 and 65468 count as 55019. Passing the creature GUID
                    // would make KilledMonsterCredit use its actual entry instead.
                    if (Player* player = attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
                        player->RewardPlayerAndGroupAtEvent(NPC_TUSHUI_MONK_CREDIT, player);
                }
                me->ExitVehicle();
                _events.ScheduleEvent(EVENT_DESPAWN, 1000);
            }
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_THROW_ROCK:
                        if (me->GetVictim() && !me->IsWithinMeleeRange(me->GetVictim()))
                            DoCastVictim(SPELL_THROW_ROCK);
                        _events.ScheduleEvent(EVENT_THROW_ROCK, 2500);
                        break;
                    case EVENT_SWITCH_POLE:
                        if (!me->IsInCombat())
                        {
                            SwitchPole();
                            _events.ScheduleEvent(EVENT_SWITCH_POLE, urand(15000, 30000));
                        }
                        break;
                    case EVENT_DESPAWN:
                        if (me->GetPositionZ() > 116.0f)
                            DoCastSelf(SPELL_CURSE_OF_THE_FROG, true);
                        me->SetWalk(true);
                        MoveForward(10.0f);
                        me->DespawnOrUnsummon(3000);
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }

    private:
        EventMap _events;
        bool _defeated = false;

        void SwitchPole()
        {
            std::list<Creature*> poles;
            me->GetCreatureListWithEntryInGrid(poles, NPC_BALANCE_POLE_1, 6.0f);
            me->GetCreatureListWithEntryInGrid(poles, NPC_BALANCE_POLE_2, 6.0f);
            poles.remove_if([this](Creature* pole)
            {
                return me->GetExactDist2d(pole) > 6.0f || !pole->GetVehicleKit() ||
                    !pole->GetVehicleKit()->HasEmptySeat(0) || pole->HasAura(SPELL_MONK_RIDE_POLE) ||
                    pole->HasAura(SPELL_RIDE_VEHICLE_POLE);
            });

            if (!poles.empty())
                Trinity::Containers::SelectRandomContainerElement(poles)->CastSpell(me, SPELL_FORCECAST_RIDE_POLE, true);
        }

        void MoveForward(float distance)
        {
            Position movePos;
            float ori = me->GetOrientation();
            float x = me->GetPositionX() + distance * cos(ori);
            float y = me->GetPositionY() + distance * sin(ori);
            float z = me->GetPositionZ();
            me->UpdateGroundPositionZ(x, y, z);
            movePos = { x, y, z };
            me->GetMotionMaster()->MovePoint(1, movePos);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_tushui_monk_on_poleAI(creature);
    }
};

class at_singing_pools_training_bell : public AreaTriggerScript
{
public:
    at_singing_pools_training_bell() : AreaTriggerScript("at_singing_pools_training_bell") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/, bool entered) override
    {
        if (player->IsAlive())
        {
            if (entered)
                player->AddAura(SPELL_TRAINING_BELL_EXCLUSION_AURA, player);
            else
                player->RemoveAura(SPELL_TRAINING_BELL_EXCLUSION_AURA);

            return true;
        }
        return false;
    }
};

enum RockJumpAGOs
{
    GO_ROCK_JUMP_B  = 209576
};

class spell_rock_jump_a : public SpellScript
{
    PrepareSpellScript(spell_rock_jump_a);

    void HandleJumpDest(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        if (Unit* caster = GetCaster())
        {
            if (caster->GetPositionZ() < 92.0f)
            {
                if (GameObject* go = caster->FindNearestGameObject(GO_ROCK_JUMP_B, 8.0f))
                    caster->GetMotionMaster()->MoveJump(go->GetPosition(), GetSpellInfo()->GetEffect(effIndex)->MiscValue, 10);
            }
            else
            {
                Position const jumpPos = { 1077.019f, 2844.103f, 95.27103f };
                caster->GetMotionMaster()->MoveJump(jumpPos, GetSpellInfo()->GetEffect(effIndex)->MiscValue, 10);
            }
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_rock_jump_a::HandleJumpDest, EFFECT_0, SPELL_EFFECT_JUMP_DEST);
    }
};

enum ShuSpells
{
    SPELL_JUMP_FRONT_RIGHT      = 117033,
    SPELL_JUMP_FRONT_LEFT       = 117034,
    SPELL_JUMP_BACK_RIGHT       = 117035,
    SPELL_JUMP_BACK_LEFT        = 117036,
    SPELL_SUMMON_WATER_SPOUT    = 116810,
    SPELL_WATER_SPOUT           = 117063
};

enum ShuJumpPositions
{
    JUMP_POSITION_1             = 0,
    JUMP_POSITION_2             = 1,
    JUMP_POSITION_3             = 2,
    JUMP_POSITION_4             = 3
};

enum ShuEvents
{
    EVENT_JUMP_SPELL            = 1,
    EVENT_SET_ORIENTATION       = 2,
    EVENT_SUMMON                = 3
};

enum ShuData
{
    DATA_JUMP_POSITION          = 1
};

class npc_shu_playing : public CreatureScript
{
public:
    npc_shu_playing() : CreatureScript("npc_shu_playing") { }

    struct npc_shu_playingAI : public ScriptedAI
    {
        npc_shu_playingAI(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {
            _events.Reset();
            _jumpPosition = _positionBefore = JUMP_POSITION_2;
            _events.ScheduleEvent(EVENT_JUMP_SPELL, 1000);
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (type == EFFECT_MOTION_TYPE && id == EVENT_JUMP)
                _events.ScheduleEvent(EVENT_SET_ORIENTATION, 500);
        }

        uint32 GetData(uint32 id) const override
        {
            if (id == DATA_JUMP_POSITION)
                return _jumpPosition;

            return 0;
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_JUMP_SPELL:
                        _jumpPosition = urand(JUMP_POSITION_1, JUMP_POSITION_4);

                        if (_jumpPosition == _positionBefore)
                            _events.ScheduleEvent(EVENT_SUMMON, 1500);
                        else
                        {
                            DoCast(_jumpSpells[_jumpPosition]);
                            _positionBefore = _jumpPosition;
                        }
                        break;
                    case EVENT_SET_ORIENTATION:
                        switch (_jumpPosition)
                        {
                            case JUMP_POSITION_1:
                                me->SetFacingTo(1.32645f);
                                break;
                            case JUMP_POSITION_2:
                                me->SetFacingTo(5.654867f);
                                break;
                            case JUMP_POSITION_3:
                                me->SetFacingTo(2.338741f);
                                break;
                            case JUMP_POSITION_4:
                                me->SetFacingTo(4.34587f);
                                break;
                        }
                        _events.ScheduleEvent(EVENT_SUMMON, 1500);
                        break;
                    case EVENT_SUMMON:
                        DoCast(SPELL_SUMMON_WATER_SPOUT);
                        DoCast(SPELL_WATER_SPOUT);
                        _events.ScheduleEvent(EVENT_JUMP_SPELL, 6000);
                        break;
                }
            }
        }

    private:
        EventMap _events;
        uint32 _jumpSpells[4] = { SPELL_JUMP_FRONT_RIGHT, SPELL_JUMP_FRONT_LEFT, SPELL_JUMP_BACK_RIGHT, SPELL_JUMP_BACK_LEFT };
        uint8 _jumpPosition = JUMP_POSITION_2;
        uint8 _positionBefore = JUMP_POSITION_2;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_shu_playingAI(creature);
    }
};

class spell_shu_jump_to_rock : public SpellScript
{
    PrepareSpellScript(spell_shu_jump_to_rock);

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
        {
            Position jumpPos;

            switch (GetSpellInfo()->Id)
            {
                case SPELL_JUMP_FRONT_RIGHT:
                    jumpPos = { 1111.13f, 2850.21f, 94.6873f };
                    break;
                case SPELL_JUMP_FRONT_LEFT:
                    jumpPos = { 1100.83f, 2881.36f, 94.0386f };
                    break;
                case SPELL_JUMP_BACK_RIGHT:
                    jumpPos = { 1127.26f, 2859.8f, 97.2817f };
                    break;
                case SPELL_JUMP_BACK_LEFT:
                    jumpPos = { 1120.16f, 2882.66f, 96.345f };
                    break;
            }

            caster->GetMotionMaster()->MoveJump(jumpPos, 12, 15);
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_shu_jump_to_rock::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

class spell_summon_water_spout : public SpellScript
{
    PrepareSpellScript(spell_summon_water_spout);

    void HandleSummon(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        uint32 entry = GetSpellInfo()->GetEffect(effIndex)->MiscValue;
        SummonPropertiesEntry const* properties = sSummonPropertiesStore.LookupEntry(GetSpellInfo()->GetEffect(effIndex)->MiscValueB);
        int32 duration = GetSpellInfo()->GetDuration();

        if (!entry || !properties || !duration)
            return;

        Position const spawnPosition[4][7] =
        {
            {
                { 1117.516f, 2848.437f, 92.14017f },
                { 1105.92f, 2853.432f, 92.14017f },
                { 1105.231f, 2847.766f, 92.14017f },
                { 1114.819f, 2844.094f, 92.14017f },
                { 1110.618f, 2856.7f, 92.14017f },
                { 1109.559f, 2843.255f, 92.14017f },
                { 1116.04f, 2854.104f, 92.14017f }
            },
            {
                { 1106.743f, 2879.544f, 92.14017f },
                { 1105.793f, 2885.37f, 92.14017f },
                { 1098.16f, 2874.628f, 92.14017f },
                { 1104.28f, 2875.759f, 92.14017f },
                { 1095.38f, 2885.097f, 92.14017f },
                { 1100.078f, 2888.365f, 92.14017f },
                { 1094.693f, 2879.431f, 92.14017f }
            },
            {
                { 1132.911f, 2864.381f, 92.14017f },
                { 1125.672f, 2851.84f, 92.14017f },
                { 1121.057f, 2856.08f, 92.14017f },
                { 1134.373f, 2858.654f, 92.14017f },
                { 1126.556f, 2867.097f, 92.14017f },
                { 1120.064f, 2863.003f, 92.14017f },
                { 1131.856f, 2852.781f, 92.14017f }
            },
            {
                { 1118.22f, 2875.427f, 92.14017f },
                { 1113.274f, 2879.232f, 92.14017f },
                { 1125.439f, 2887.632f, 92.14017f },
                { 1118.766f, 2890.419f, 92.14017f },
                { 1113.783f, 2886.404f, 92.14017f },
                { 1123.7f, 2876.575f, 92.14017f },
                { 1126.358f, 2881.005f, 92.14017f }
            }
        };

        Creature* shu = GetCaster()->ToCreature();
        if (!shu || !shu->IsAIEnabled)
            return;

        uint32 stone = shu->AI()->GetData(DATA_JUMP_POSITION);
        if (stone <= JUMP_POSITION_4)
            shu->GetMap()->SummonCreature(entry, spawnPosition[stone][urand(0, 6)], properties, duration, shu);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_summon_water_spout::HandleSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

enum WaterSpoutQuestCredit
{
    SPELL_AYSA_CONGRATS_TIMER       = 128589,
    SPELL_SUMMON_SPIRIT_OF_WATER    = 103538,
    QUEST_A_NEW_FRIEND              = 29679
};

class spell_water_spout_quest_credit : public SpellScript
{
    PrepareSpellScript(spell_water_spout_quest_credit);

    void HandleScript()
    {
        if (Player* target = GetHitPlayer())
        {
            if (target->GetQuestStatus(QUEST_A_NEW_FRIEND) == QUEST_STATUS_COMPLETE)
            {
                target->AddAura(SPELL_AYSA_CONGRATS_TIMER, target);
                target->CastSpell(target, SPELL_SUMMON_SPIRIT_OF_WATER, true);
            }
        }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_water_spout_quest_credit::HandleScript);
    }
};

enum AysaCongratsTimer
{
    NPC_AYSA_CLOUDSINGER_NEAR_LAKE  = 54975,
    TEXT_THAT_LOOKED_FUN            = 0,
    TEXT_NEW_FRIEND                 = 1
};

class spell_aysa_congrats_timer : public AuraScript
{
    PrepareAuraScript(spell_aysa_congrats_timer);

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* target = GetTarget())
            if (Creature* creature = target->FindNearestCreature(NPC_AYSA_CLOUDSINGER_NEAR_LAKE, target->GetVisibilityRange(), true))
                creature->AI()->Talk(TEXT_THAT_LOOKED_FUN, target);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_aysa_congrats_timer::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_aysa_congrats_trigger_aura : public AuraScript
{
    PrepareAuraScript(spell_aysa_congrats_trigger_aura);

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* target = GetTarget())
            if (Creature* creature = target->FindNearestCreature(NPC_AYSA_CLOUDSINGER_NEAR_LAKE, target->GetVisibilityRange(), true))
                creature->AI()->Talk(TEXT_NEW_FRIEND, target);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_aysa_congrats_trigger_aura::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

enum TempleOfFiveDawnsNPCs
{
    QUEST_MORNING_BREEZE_VILLAGE = 29776,
    NPC_ZHAOREN = 64554
};

class at_temple_of_five_dawns_summon_zhaoren : public AreaTriggerScript
{
public:
    at_temple_of_five_dawns_summon_zhaoren() : AreaTriggerScript("at_temple_of_five_dawns_summon_zhaoren") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/, bool entered) override
    {
        if (!entered || !player->IsAlive() || player->GetQuestStatus(QUEST_MORNING_BREEZE_VILLAGE) != QUEST_STATUS_COMPLETE)
            return false;

        Position const pos = { 750.5781f, 4262.676f, 323.0713f, 5.042483f };
        player->SummonCreature(NPC_ZHAOREN, pos, TEMPSUMMON_TIMED_DESPAWN, 90000, 0, true);
        return true;
    }
};

enum MonkeyWisdomTexts
{
    TEXT_MONKEY_WISDOM      = 54073,
    TEXT_MONKEY_WISDOM_2    = 54074,
    TEXT_MONKEY_WISDOM_3    = 54075,
    TEXT_MONKEY_WISDOM_4    = 54076,
    TEXT_MONKEY_WISDOM_5    = 54077,
    TEXT_MONKEY_WISDOM_6    = 54078,
    TEXT_MONKEY_WISDOM_7    = 54079,
    TEXT_MONKEY_WISDOM_8    = 54080
};

class spell_monkey_wisdom_text : public SpellScript
{
    PrepareSpellScript(spell_monkey_wisdom_text);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        if (!sBroadcastTextStore.LookupEntry(TEXT_MONKEY_WISDOM) || !sBroadcastTextStore.LookupEntry(TEXT_MONKEY_WISDOM_2) ||
            !sBroadcastTextStore.LookupEntry(TEXT_MONKEY_WISDOM_3) || !sBroadcastTextStore.LookupEntry(TEXT_MONKEY_WISDOM_4) ||
            !sBroadcastTextStore.LookupEntry(TEXT_MONKEY_WISDOM_5) || !sBroadcastTextStore.LookupEntry(TEXT_MONKEY_WISDOM_6) ||
            !sBroadcastTextStore.LookupEntry(TEXT_MONKEY_WISDOM_7) || !sBroadcastTextStore.LookupEntry(TEXT_MONKEY_WISDOM_8))
            return false;
        return true;
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        uint32 randomText = urand(0, 7);

        GetCaster()->Talk(TEXT_MONKEY_WISDOM + randomText, CHAT_MSG_RAID_BOSS_WHISPER, 0.0f, GetHitPlayer());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monkey_wisdom_text::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

enum SummonJiYuanNPCs
{
    NPC_JI_YUAN = 65558
};

class spell_summon_ji_yuan : public AuraScript
{
    PrepareAuraScript(spell_summon_ji_yuan);

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAllMinionsByEntry(NPC_JI_YUAN);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_summon_ji_yuan::OnRemove, EFFECT_2, SPELL_AURA_PROC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

enum RukRukOoksplosions
{
    SPELL_OOKSPLOSIONS_TRIGGERED    = 125885
};

class spell_ruk_ruk_ooksplosions : public AuraScript
{
    PrepareAuraScript(spell_ruk_ruk_ooksplosions);

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        float x, y, z;
        caster->GetClosePoint(x, y, z, caster->GetObjectSize() / 2, frand(0, 3), frand(0, 2 * float(M_PI)));
        caster->CastSpell(x, y, z, SPELL_OOKSPLOSIONS_TRIGGERED, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_ruk_ruk_ooksplosions::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

enum RukRukEvents
{
    EVENT_AIM           = 1,
    EVENT_OOKSPLOSIONS  = 2
};

enum RukRukSpells
{
    SPELL_AIM           = 125609,
    SPELL_OOKSPLOSIONS  = 125699,
    SPELL_AIM_VISUAL    = 26079
};

enum RukRukYuanTexts
{
    TEXT_RUKRUK_AGGRO   = 2,
    TEXT_RUKRUK_TAUNT   = 3,
    TEXT_RUKRUK_LOW_HP  = 4,
    TEXT_RUKRUK_DEATH   = 5
};

class npc_ruk_ruk : public CreatureScript
{
public:
    npc_ruk_ruk() : CreatureScript("npc_ruk_ruk") { }

    struct npc_ruk_rukAI : public ScriptedAI
    {
        npc_ruk_rukAI(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {
            _events.Reset();
            _rukrukTaunt = false;
            _rukrukLowHp = false;
        }

        void EnterCombat(Unit* /*who*/) override
        {
            _events.ScheduleEvent(EVENT_AIM, 10000);
            _events.ScheduleEvent(EVENT_OOKSPLOSIONS, 30000);

            if (Creature* jiYuan = me->FindNearestCreature(NPC_JI_YUAN, me->GetVisibilityRange(), true))
                jiYuan->AI()->Talk(TEXT_RUKRUK_AGGRO, jiYuan->GetOwner());
        }

        void DamageTaken(Unit* /*attacker*/, uint32& damage) override
        {
            if (damage >= me->GetHealth())
            {
                std::list<Creature*> jiYuans = GetJiYuans();
                for (std::list<Creature*>::iterator itr = jiYuans.begin(); itr != jiYuans.end(); ++itr)
                    (*itr)->AI()->Talk(TEXT_RUKRUK_DEATH, (*itr)->GetOwner());
            }
        }

        Position GetRocketTargetPos() const
        {
            return _pos;
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
                return;

            _events.Update(diff);

            if (!_rukrukTaunt && HealthBelowPct(70))
            {
                _rukrukTaunt = true;
                std::list<Creature*> jiYuans = GetJiYuans();
                for (std::list<Creature*>::iterator itr = jiYuans.begin(); itr != jiYuans.end(); ++itr)
                    (*itr)->AI()->Talk(TEXT_RUKRUK_TAUNT, (*itr)->GetOwner());
            }

            if (!_rukrukLowHp && HealthBelowPct(25))
            {
                _rukrukLowHp = true;
                std::list<Creature*> jiYuans = GetJiYuans();
                for (std::list<Creature*>::iterator itr = jiYuans.begin(); itr != jiYuans.end(); ++itr)
                    (*itr)->AI()->Talk(TEXT_RUKRUK_LOW_HP, (*itr)->GetOwner());
            }

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_AIM:
                        if (me->HasUnitState(UNIT_STATE_CASTING))
                        {
                            _events.RescheduleEvent(EVENT_AIM, 1000);
                            break;
                        }
                        if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM))
                        {
                            me->SetFacingToObject(target);
                            CalculateSpellVisual(target);
                            DoCast(target, SPELL_AIM);
                            _events.ScheduleEvent(EVENT_AIM, urand(15000, 25000));
                        }
                        break;
                    case EVENT_OOKSPLOSIONS:
                        if (me->HasUnitState(UNIT_STATE_CASTING))
                        {
                            _events.RescheduleEvent(EVENT_OOKSPLOSIONS, 1000);
                            break;
                        }
                        DoCast(SPELL_OOKSPLOSIONS);
                        _events.ScheduleEvent(EVENT_OOKSPLOSIONS, urand(25000, 35000));
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }

    private:
        EventMap _events;
        Position _pos;
        bool _rukrukTaunt;
        bool _rukrukLowHp;

        void CalculateSpellVisual(Unit* target)
        {
            float ori = me->GetOrientation();
            float z = me->GetPositionZ();
            float targetDist = target->GetExactDist(me->GetPosition());

            for (int radius = 1; radius <= ceilf(targetDist); radius++)
            {
                float x = me->GetPositionX() + radius * cos(ori);
                float y = me->GetPositionY() + radius * sin(ori);
                me->UpdateGroundPositionZ(x, y, z);
                _pos = { x, y, z };
                me->SendPlaySpellVisual(_pos, 0.0f, SPELL_AIM_VISUAL, 0, 0, 2.0f);
            }
        }

        std::list<Creature*> GetJiYuans()
        {
            std::list<Creature*> jiYuans;
            for (HostileReference* reference : me->getThreatManager().getThreatList())
                if (Unit* unit = reference->getTarget())
                    if (unit->GetEntry() == NPC_JI_YUAN && unit->IsCreature())
                        jiYuans.push_back(unit->ToCreature());

            return jiYuans;
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_ruk_rukAI(creature);
    }
};

typedef npc_ruk_ruk::npc_ruk_rukAI RukRukAI;

enum RukRukRocketEvents
{
    EVENT_FIRE              = 1
};

enum RukRukRocketSpells
{
    SPELL_EXPLOSION_VISUAL = 125612,
    SPELL_EXPLOSION_DAMAGE = 125619
};

class npc_ruk_ruk_rocket : public CreatureScript
{
public:
    npc_ruk_ruk_rocket() : CreatureScript("npc_ruk_ruk_rocket") { }

    struct npc_ruk_ruk_rocketAI : public ScriptedAI
    {
        npc_ruk_ruk_rocketAI(Creature* creature) : ScriptedAI(creature) { }

        void Reset() override
        {
            me->SetDisplayId(me->GetCreatureTemplate()->GetFirstInvisibleModel());
            _events.ScheduleEvent(EVENT_FIRE, 500);
        }

        void IsSummonedBy(Unit* owner) override
        {
            if (!owner || !owner->IsAIEnabled)
                return;

            if (RukRukAI* rukRukAI = CAST_AI(RukRukAI, owner->GetAI()))
            {
                _rocketTargetPos = rukRukAI->GetRocketTargetPos();

                if (me->GetExactDist2d(_rocketTargetPos) > 30.0f)
                    RecalculateTargetPos();
            }
        }

        void MovementInform(uint32 /*type*/, uint32 id) override
        {
            if (id == 1)
            {
                DoCast(SPELL_EXPLOSION_VISUAL);
                DoCast(SPELL_EXPLOSION_DAMAGE);
                me->DespawnOrUnsummon(1000);
            }
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_FIRE:
                        me->GetMotionMaster()->MovePoint(1, _rocketTargetPos);
                        break;
                }
            }
        }

    private:
        EventMap _events;
        Position _rocketTargetPos;

        void RecalculateTargetPos()
        {
            float ori = me->GetOrientation();
            float x = me->GetPositionX() + 30 * cos(ori);
            float y = me->GetPositionY() + 30 * sin(ori);
            float z = me->GetPositionZ();
            me->UpdateGroundPositionZ(x, y, z);
            _rocketTargetPos = { x, y, z };
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_ruk_ruk_rocketAI(creature);
    }
};

enum ZhaorenEvents
{
    EVENT_LIGHTNING                 = 1,
    EVENT_MOVE_CENTER               = 2,
    EVENT_STUN                      = 3,
    EVENT_SWEEP                     = 4,
    EVENT_RESUME_WP                 = 5
};

enum ZhaorenSpells
{
    SPELL_LIGHTNING_POOL            = 126006,
    SPELL_STUNNED_BY_FIREWORKS      = 125992,
    SPELL_SERPENT_SWEEP             = 125990,
    SPELL_SUMMON_SHANG              = 126040,
    SPELL_OVERPACKED_FIREWORK       = 104855,
    SPELL_FIREWORK_INACTIVE         = 125964
};

enum ZhaorenPhases
{
    PHASE_FLYING                    = 1,
    PHASE_GROUNDED                  = 2,
    PHASE_STAY_IN_CENTER            = 3
};

enum ZhaorenData
{
    DATA_1                          = 1,
    DATA_COMBAT                     = 2,
    DATA_AYSA_TALK_3                = 3,
    DATA_PHASE_OOC                  = 4,
    DATA_ZHAOREN_DEATH              = 5,
    DATA_EVADE                      = 6
};

enum ZhaorenNPCs
{
    NPC_JI_FIREPAW                  = 64505,
    NPC_AYSA_CLOUDSINGER            = 64506,
    NPC_DAFENG                      = 64532,
    NPC_FIREWORK                    = 64507
};

enum ZhaorenMisc
{
    QUEST_BATTLE_FOR_THE_SKIES      = 29786,
    ZHAOREN_PATH                    = 4514730
};

// Threat references are cleared before JustDied. Keep the players' GUIDs
// across the killing blow, including the owner of a pet landing the first hit.
static GuidSet GetEncounterParticipants(Creature* boss, Unit* attacker)
{
    GuidSet players;
    auto addPlayer = [&players](Unit* unit)
    {
        if (unit)
            if (Player* player = unit->GetCharmerOrOwnerPlayerOrPlayerItself())
                players.insert(player->GetGUID());
    };

    addPlayer(attacker);
    for (HostileReference* reference : boss->getThreatManager().getThreatList())
        addPlayer(reference->getTarget());

    return players;
}

class npc_zhaoren : public CreatureScript
{
public:
    npc_zhaoren() : CreatureScript("npc_zhaoren") { }

    struct npc_zhaorenAI : public ScriptedAI
    {
        npc_zhaorenAI(Creature* creature) : ScriptedAI(creature) {
            Initialize();
        }

        Position const pos = { 723.163f, 4163.8f, 204.999f };

        void Initialize()
        {
            _phase = 0;
            _sweepScheduled = false;
            _participants.clear();
        }

        void Reset() override
        {
            _events.Reset();
            me->SetReactState(REACT_PASSIVE);
            Initialize();

            // The first launcher can only fire when Zhao-Ren is already overhead.
            me->GetMotionMaster()->MovePath(ZHAOREN_PATH, true);

            if (Creature* creature = me->FindNearestCreature(NPC_JI_FIREPAW, me->GetVisibilityRange(), true))
                creature->AI()->SetData(DATA_EVADE, DATA_EVADE);

            std::list<Creature*> fireworks;
            me->GetCreatureListWithEntryInGrid(fireworks, NPC_FIREWORK, me->GetVisibilityRange());
            for (std::list<Creature*>::iterator itr = fireworks.begin(); itr != fireworks.end(); ++itr)
            {
                (*itr)->RemoveAura(SPELL_FIREWORK_INACTIVE);
                (*itr)->AI()->SetData(DATA_1, DATA_1);
            }
        }

        void EnterCombat(Unit* /*who*/) override
        {
            _events.SetPhase(PHASE_FLYING);
            _events.ScheduleEvent(EVENT_LIGHTNING, 5000);
        }

        void SpellHit(Unit* caster, SpellInfo const* spell) override
        {
            if (spell->Id == SPELL_OVERPACKED_FIREWORK)
            {
                if (!me->IsInCombat())
                    me->CombatStart(caster);
            }
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (type == POINT_MOTION_TYPE && id == EVENT_MOVE_CENTER)
                _events.ScheduleEvent(EVENT_STUN, 0);
        }

        void KilledUnit(Unit* who) override
        {
            if (who->GetTypeId() == TYPEID_PLAYER)
            {
                if (me->getThreatManager().getThreatList().empty())
                    me->DespawnOrUnsummon(0, Seconds(10));
            }
        }

        void DamageTaken(Unit* attacker, uint32& damage) override
        {
            if (damage >= me->GetHealth())
                _participants = GetEncounterParticipants(me, attacker);
        }

        void JustDied(Unit* /*killer*/) override
        {
            for (ObjectGuid guid : _participants)
                if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                    if (player->IsAtGroupRewardDistance(me))
                    {
                        if (player->GetQuestStatus(QUEST_BATTLE_FOR_THE_SKIES) == QUEST_STATUS_INCOMPLETE)
                            player->KilledMonsterCredit(me->GetEntry());

                        if (player->GetQuestStatus(QUEST_BATTLE_FOR_THE_SKIES) == QUEST_STATUS_COMPLETE)
                            player->CastSpell(player, SPELL_SUMMON_SHANG, true);
                    }

            if (Creature* creature = me->FindNearestCreature(NPC_JI_FIREPAW, me->GetVisibilityRange(), true))
                creature->AI()->SetData(DATA_ZHAOREN_DEATH, DATA_ZHAOREN_DEATH);
            if (Creature* creature = me->FindNearestCreature(NPC_AYSA_CLOUDSINGER, me->GetVisibilityRange(), true))
                creature->AI()->SetData(DATA_ZHAOREN_DEATH, DATA_ZHAOREN_DEATH);
            if (Creature* creature = me->FindNearestCreature(NPC_DAFENG, me->GetVisibilityRange(), true))
                creature->AI()->SetData(DATA_ZHAOREN_DEATH, DATA_ZHAOREN_DEATH);

            me->DespawnOrUnsummon(10000, Seconds(10));
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            if (_phase == 0 && HealthBelowPct(85))
            {
                _phase++;
                if (Creature* creature = me->FindNearestCreature(NPC_AYSA_CLOUDSINGER, me->GetVisibilityRange(), true))
                    creature->AI()->SetData(DATA_1, DATA_1);
            }

            if (_phase == 1 && HealthBelowPct(75))
            {
                _phase++;
                _events.SetPhase(PHASE_GROUNDED);
                _events.CancelEvent(EVENT_LIGHTNING);
                _events.ScheduleEvent(EVENT_MOVE_CENTER, 0);
            }

            if (_phase == 2 && HealthBelowPct(25))
            {
                _phase++;
                _events.SetPhase(PHASE_STAY_IN_CENTER);
                _events.CancelEvent(EVENT_LIGHTNING);
                _events.ScheduleEvent(EVENT_MOVE_CENTER, 0);
            }

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_LIGHTNING:
                        if (!me->getThreatManager().getThreatList().empty())
                        {
                            for (ObjectGuid guid : GetEncounterParticipants(me, nullptr))
                                if (Player* target = ObjectAccessor::GetPlayer(*me, guid))
                                    DoCast(target, SPELL_LIGHTNING_POOL);

                            _events.ScheduleEvent(EVENT_LIGHTNING, 5000, 0, PHASE_FLYING);
                            _events.ScheduleEvent(EVENT_LIGHTNING, 3500, 0, PHASE_STAY_IN_CENTER);
                            if (!_sweepScheduled && _events.IsInPhase(PHASE_STAY_IN_CENTER))
                            {
                                _events.ScheduleEvent(EVENT_SWEEP, 15000, 0, PHASE_STAY_IN_CENTER);
                                _sweepScheduled = true;
                            }
                        }
                        else
                            me->DespawnOrUnsummon(0, Seconds(10));
                        break;
                    case EVENT_MOVE_CENTER:
                        me->GetMotionMaster()->MoveIdle();
                        me->GetMotionMaster()->MovePoint(EVENT_MOVE_CENTER, pos);
                        break;
                    case EVENT_STUN:
                        DoCast(SPELL_STUNNED_BY_FIREWORKS);
                        _events.ScheduleEvent(EVENT_SWEEP, 12000);
                        if (Creature* creature = me->FindNearestCreature(NPC_AYSA_CLOUDSINGER, me->GetVisibilityRange(), true))
                        {
                            if (_phase == 2)
                                creature->AI()->SetData(DATA_COMBAT, DATA_COMBAT);
                            else if (_phase == 3)
                                creature->AI()->SetData(DATA_AYSA_TALK_3, DATA_AYSA_TALK_3);
                        }
                        if (Creature* creature = me->FindNearestCreature(NPC_JI_FIREPAW, me->GetVisibilityRange(), true))
                            creature->AI()->SetData(DATA_COMBAT, DATA_COMBAT);
                        break;
                    case EVENT_SWEEP:
                        _events.CancelEvent(EVENT_LIGHTNING);
                        DoCast(SPELL_SERPENT_SWEEP);
                        _sweepScheduled = false;
                        _events.ScheduleEvent(EVENT_LIGHTNING, 3500, 0, PHASE_STAY_IN_CENTER);
                        _events.ScheduleEvent(EVENT_RESUME_WP, 5000, 0, PHASE_GROUNDED);
                        if (_events.IsInPhase(PHASE_GROUNDED))
                            if (Creature* creature = me->FindNearestCreature(NPC_JI_FIREPAW, me->GetVisibilityRange(), true))
                                creature->AI()->SetData(DATA_PHASE_OOC, DATA_PHASE_OOC);
                        break;
                    case EVENT_RESUME_WP:
                        me->GetMotionMaster()->MovePath(ZHAOREN_PATH, true);
                        _events.SetPhase(PHASE_FLYING);
                        _events.ScheduleEvent(EVENT_LIGHTNING, 5000);
                        break;
                }
            }
        }

    private:
        EventMap _events;
        uint8 _phase;
        bool _sweepScheduled;
        GuidSet _participants;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_zhaorenAI(creature);
    }
};

enum MasterShangFinalEscort
{
    NPC_MASTER_SHANG_ESCORT = 56159,
    NPC_MASTER_SHANG        = 55672,
    SPELL_MASTER_SHANG_ESCORT = 105333,
    TEXT_HELP_WITH_TASKS    = 0
};

class q_worthy_of_passing : public QuestScript
{
public:
    q_worthy_of_passing() : QuestScript("q_worthy_of_passing") { }

    void OnQuestStatusChange(Player* player, Quest const*, QuestStatus, QuestStatus status) override
    {
        if (status != QUEST_STATUS_COMPLETE && status != QUEST_STATUS_NONE)
            return;

        // The guardian is shared, but each student has a private escort.
        // Only advance the one belonging to the player who received credit.
        std::list<Creature*> escorts;
        player->GetCreatureListWithEntryInGrid(escorts, NPC_MASTER_SHANG_ESCORT, player->GetVisibilityRange());
        for (Creature* escort : escorts)
        {
            if (!escort->IsSummon() || escort->ToTempSummon()->GetSummonerGUID() != player->GetGUID())
                continue;

            if (status == QUEST_STATUS_COMPLETE && escort->IsAlive() && escort->IsAIEnabled &&
                player->IsWithinDistInMap(escort, 50.0f))
            {
                escort->AI()->SetData(1, 1);
                return;
            }

            escort->DespawnOrUnsummon();
        }

        // A student who reached the guardian alone can meet Shang in the wood.
        player->RemoveAura(SPELL_MASTER_SHANG_ESCORT);
        PhasingHandler::OnConditionChange(player);
    }
};

class spell_master_shang_final_escort_say : public AuraScript
{
    PrepareAuraScript(spell_master_shang_final_escort_say);

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* target = GetTarget())
            if (Creature* creature = target->FindNearestCreature(NPC_MASTER_SHANG, target->GetVisibilityRange(), true))
                creature->AI()->Talk(TEXT_HELP_WITH_TASKS, target);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_master_shang_final_escort_say::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_injured_sailor_feign_death : public AuraScript
{
    PrepareAuraScript(spell_injured_sailor_feign_death);

    void HandleEffectApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* target = GetTarget())
        {
            target->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_UNK_29);
            target->SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH);
            target->SetHealth(target->CountPctFromMaxHealth(25));
        }
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_injured_sailor_feign_death::HandleEffectApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

enum RescueInjuredSailor
{
    SPELL_RESCUE_SAILOR_MALE_CAST   = 105520,
    SPELL_RESCUE_SAILOR_FEMALE_CAST = 129340,
    NPC_RESCUED_SAILOR              = 56236
};

class spell_rescue_injured_sailor : public SpellScript
{
    PrepareSpellScript(spell_rescue_injured_sailor);

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void HandleDummy(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        if (Player* player = GetCaster()->ToPlayer())
        {
            if (player->getGender() == GENDER_MALE)
                player->CastSpell(player, SPELL_RESCUE_SAILOR_MALE_CAST, true);
            else
                player->CastSpell(player, SPELL_RESCUE_SAILOR_FEMALE_CAST, true);
        }
    }

    void HandleSummon(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        GetCaster()->GetMap()->SummonCreature(NPC_RESCUED_SAILOR, GetCaster()->GetPosition(), 0, 240000, GetCaster());
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_rescue_injured_sailor::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectHit += SpellEffectFn(spell_rescue_injured_sailor::HandleSummon, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

enum WreckOfTheSkyseeker
{
    SPELL_CANCEL_RESCUE_AURA    = 117987,
    QUEST_NONE_LEFT_BEHIND      = 29794
};

class at_wreck_of_the_skyseeker_injured_sailor : public AreaTriggerScript
{
public:
    at_wreck_of_the_skyseeker_injured_sailor() : AreaTriggerScript("at_wreck_of_the_skyseeker_injured_sailor") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/, bool entered) override
    {
        if (!entered || !player->IsAlive() || player->GetQuestStatus(QUEST_NONE_LEFT_BEHIND) != QUEST_STATUS_INCOMPLETE)
            return false;

        // Other players can deliver a sailor at the same time. Only release
        // the passenger on this player's back.
        if (Vehicle* vehicle = player->GetVehicleKit())
            for (auto const& seat : vehicle->Seats)
                if (Unit* sailor = vehicle->GetPassenger(seat.first))
                    if (sailor->GetEntry() == NPC_RESCUED_SAILOR)
                    {
                        sailor->CastSpell(player, SPELL_CANCEL_RESCUE_AURA, true);
                        return true;
                    }

        return false;
    }
};

enum AysaVordrakaFightEvents
{
    EVENT_TEMPERED_FURY         = 1,
    EVENT_COMBAT_ROLL           = 2
};

enum AysaVordrakaFightSpells
{
    SPELL_TEMPERED_FURY         = 117275,
    SPELL_COMBAT_ROLL           = 117312,
    SPELL_FORCECAST_SUMMON_AYSA = 117499,
    SPELL_DEEP_SEA_SMASH        = 117287
};

enum AysaVordrakaFightData
{
    DATA_VORDRAKA_DEATH         = 1
};

enum AysaVordrakaFightTexts
{
    TEXT_INTRO                  = 0,
    TEXT_SMASH                  = 1,
    TEXT_REINFORCEMENTS         = 2,
    TEXT_VORDRAKA_LOW_HP        = 3,
    TEXT_VORDRAKA_DEATH         = 4
};

enum AysaVordrakaFightMisc
{
    QUEST_AN_ANCIENT_EVIL       = 29798,
    QUEST_RISKING_IT_ALL        = 30767,
    NPC_VORDRAKA                = 56009,
    DB_PHASE_FIGHT              = 543
};

class npc_aysa_vordraka_fight : public CreatureScript
{
public:
    npc_aysa_vordraka_fight() : CreatureScript("npc_aysa_vordraka_fight") { }

    struct npc_aysa_vordraka_fightAI : public ScriptedAI
    {
        npc_aysa_vordraka_fightAI(Creature* creature) : ScriptedAI(creature)
        {
            if (me->GetPhaseShift().HasPhase(DB_PHASE_FIGHT))
                me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
            me->SetReactState(REACT_DEFENSIVE);
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (!me->IsInCombat() && me->GetPhaseShift().HasPhase(DB_PHASE_FIGHT) && who->IsPlayer() &&
                who->ToPlayer()->GetQuestStatus(QUEST_AN_ANCIENT_EVIL) == QUEST_STATUS_INCOMPLETE)
                if (Creature* creature = me->FindNearestCreature(NPC_VORDRAKA, me->GetVisibilityRange(), true))
                    AttackStart(creature);
        }

        void EnterCombat(Unit* who) override
        {
            if (who->IsCreature() && who->IsAIEnabled)
                who->GetAI()->AttackStart(me);
            _events.ScheduleEvent(EVENT_TEMPERED_FURY, urand(2000, 4000));
        }

        void DamageTaken(Unit* /*attacker*/, uint32& damage) override
        {
            if (HealthAbovePct(85))
                damage = urand(1, 2);
            else
                damage = 0;
        }

        void SpellHit(Unit* /*caster*/, SpellInfo const* spell) override
        {
            if (spell->Id == SPELL_DEEP_SEA_SMASH)
            {
                _events.CancelEvent(EVENT_TEMPERED_FURY);
                _events.ScheduleEvent(EVENT_COMBAT_ROLL, 1000);
            }
        }

        void Reset() override
        {
            _events.Reset();
        }

        void DoAction(int32 action) override
        {
            if (action == DATA_VORDRAKA_DEATH)
            {
                Talk(TEXT_VORDRAKA_DEATH);
                EnterEvadeMode();
            }
        }

        void sQuestAccept(Player* player, Quest const* quest) override
        {
            if (quest->GetQuestId() == QUEST_RISKING_IT_ALL)
                DoCast(player, SPELL_FORCECAST_SUMMON_AYSA, true);
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_TEMPERED_FURY:
                        DoCastVictim(SPELL_TEMPERED_FURY);
                        _events.ScheduleEvent(EVENT_TEMPERED_FURY, urand(2000, 4000));
                        break;
                    case EVENT_COMBAT_ROLL:
                        if (Unit* victim = me->GetVictim())
                            if (victim->IsWithinDistInMap(me, 15.0f) && me->IsWithinLOSInMap(victim))
                                DoCast(victim, SPELL_COMBAT_ROLL);
                        _events.ScheduleEvent(EVENT_TEMPERED_FURY, urand(5000, 7000));
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }

    private:
        EventMap _events;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_aysa_vordraka_fightAI(creature);
    }
};

class spell_tempered_fury : public SpellScript
{
    PrepareSpellScript(spell_tempered_fury);

    void HandleJumpDest(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (WorldLocation const* dest = GetHitDest())
            GetCaster()->GetMotionMaster()->MoveJump(dest->GetPosition(), 20, 0);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_tempered_fury::HandleJumpDest, EFFECT_0, SPELL_EFFECT_JUMP_DEST);
    }
};

enum VordrakaEvents
{
    EVENT_SMASH                     = 1,
    EVENT_RUPTURE                   = 2,
    EVENT_SUMMON_AGGRESSOR          = 3
};

enum VordrakaSpells
{
    SPELL_DEEP_SEA_RUPTURE          = 117456,
    SPELL_FORCECAST_AGGRESSOR       = 117403,
    SPELL_DEATH_INVIS               = 117555,
    SPELL_SEE_DEATH_INVIS           = 117491
};

enum VordrakaNPCs
{
    NPC_AYSA_CLOUDSINGER_VORDRAKA   = 56416,
    NPC_DEEPSCALE_AGGRESSOR         = 60685
};

class npc_vordraka : public CreatureScript
{
public:
    npc_vordraka() : CreatureScript("npc_vordraka") { }

    struct npc_vordrakaAI : public ScriptedAI
    {
        npc_vordrakaAI(Creature* creature) : ScriptedAI(creature) {
            Initialize();
        }

        void Initialize()
        {
            _participants.clear();
            _playerParticipating = false;
            _secondSmash = false;
            _smashAnnounced = false;
            _vordrakaLowHp = false;
            _aggressorSummoned = 0;
        }

        void Reset() override
        {
            _events.Reset();
            Initialize();
            me->SetReactState(REACT_PASSIVE);
        }

        void EnterCombat(Unit* /*who*/) override
        {
            _events.ScheduleEvent(EVENT_SMASH, 8000);
            _events.ScheduleEvent(EVENT_RUPTURE, urand(12000, 16000));
        }

        void DamageTaken(Unit* attacker, uint32& damage) override
        {
            if (attacker && attacker->GetEntry() == NPC_AYSA_CLOUDSINGER_VORDRAKA)
            {
                damage = HealthAbovePct(85) ? urand(1, 2) : 0;
                return;
            }

            if (!_playerParticipating && attacker && attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
            {
                if (Creature* creature = me->FindNearestCreature(NPC_AYSA_CLOUDSINGER_VORDRAKA, me->GetVisibilityRange(), true))
                {
                    creature->AI()->Talk(TEXT_INTRO);
                    _playerParticipating = true;
                }
            }

            if (HealthBelowPct(20) && !_vordrakaLowHp)
            {
                if (Creature* creature = me->FindNearestCreature(NPC_AYSA_CLOUDSINGER_VORDRAKA, me->GetVisibilityRange(), true))
                {
                    creature->AI()->Talk(TEXT_VORDRAKA_LOW_HP);
                    _vordrakaLowHp = true;
                }
            }

            if (damage >= me->GetHealth())
                _participants = GetEncounterParticipants(me, attacker);
        }

        void JustDied(Unit* /*killer*/) override
        {
            std::list<Creature*> summonedAggressors;
            me->GetCreatureListWithEntryInGrid(summonedAggressors, NPC_DEEPSCALE_AGGRESSOR, me->GetVisibilityRange());
            for (Creature* aggressor : summonedAggressors)
                aggressor->DespawnOrUnsummon();

            if (Creature* creature = me->FindNearestCreature(NPC_AYSA_CLOUDSINGER_VORDRAKA, me->GetVisibilityRange(), true))
                creature->AI()->DoAction(DATA_VORDRAKA_DEATH);

            for (ObjectGuid guid : _participants)
                if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
                    if (player->IsAtGroupRewardDistance(me))
                    {
                        if (player->GetQuestStatus(QUEST_AN_ANCIENT_EVIL) == QUEST_STATUS_INCOMPLETE)
                            player->KilledMonsterCredit(me->GetEntry());

                        if (player->GetQuestStatus(QUEST_AN_ANCIENT_EVIL) == QUEST_STATUS_COMPLETE)
                            player->CastSpell(player, SPELL_SEE_DEATH_INVIS, true);
                    }

            DoCastSelf(SPELL_DEATH_INVIS, true);
            me->DespawnOrUnsummon(20000, Seconds(1));
        }

        void UpdateAI(uint32 diff) override
        {
            _events.Update(diff);

            if (!UpdateVictim())
                return;

            if (_aggressorSummoned == 0 && HealthBelowPct(60))
            {
                _events.ScheduleEvent(EVENT_SUMMON_AGGRESSOR, 0);
                _events.ScheduleEvent(EVENT_SUMMON_AGGRESSOR, 0);
            }

            if (_aggressorSummoned == 2 && HealthBelowPct(30))
            {
                _events.ScheduleEvent(EVENT_SUMMON_AGGRESSOR, 0);
                _events.ScheduleEvent(EVENT_SUMMON_AGGRESSOR, urand(1000, 5000));
            }

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_SMASH:
                        DoCastVictim(SPELL_DEEP_SEA_SMASH);
                        _events.ScheduleEvent(EVENT_SMASH, 12000);
                        if (_playerParticipating && !_smashAnnounced)
                        {
                            if (_secondSmash)
                            {
                                if (Creature* creature = me->FindNearestCreature(NPC_AYSA_CLOUDSINGER_VORDRAKA, me->GetVisibilityRange(), true))
                                {
                                    creature->AI()->Talk(TEXT_SMASH);
                                    _smashAnnounced = true;
                                }
                            }
                            _secondSmash = true;
                        }
                        break;
                    case EVENT_RUPTURE:
                        if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                            DoCast(target, SPELL_DEEP_SEA_RUPTURE);
                        _events.ScheduleEvent(EVENT_RUPTURE, urand(12000, 16000));
                        break;
                    case EVENT_SUMMON_AGGRESSOR:
                        DoCast(me, SPELL_FORCECAST_AGGRESSOR, true);
                        if (_aggressorSummoned == 0)
                            if (Creature* creature = me->FindNearestCreature(NPC_AYSA_CLOUDSINGER_VORDRAKA, me->GetVisibilityRange(), true))
                                creature->AI()->Talk(TEXT_REINFORCEMENTS);
                        _aggressorSummoned++;
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }

    private:
        EventMap _events;
        GuidSet _participants;
        bool _playerParticipating;
        bool _secondSmash;
        bool _smashAnnounced;
        bool _vordrakaLowHp;
        uint8 _aggressorSummoned;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_vordrakaAI(creature);
    }
};

class spell_summon_deep_sea_aggressor : public SpellScript
{
    PrepareSpellScript(spell_summon_deep_sea_aggressor);

    void HandleSummon(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        uint32 entry = GetSpellInfo()->GetEffect(effIndex)->MiscValue;
        SummonPropertiesEntry const* properties = sSummonPropertiesStore.LookupEntry(GetSpellInfo()->GetEffect(effIndex)->MiscValueB);
        int32 duration = GetSpellInfo()->GetDuration();

        if (!entry || !properties || !duration)
            return;

        Position const spawnPosition[15] =
        {
            { 313.9983f, 3973.418f, 86.55342f },
            { 249.4063f, 3972.389f, 75.72471f },
            { 316.1406f, 3979.06f, 85.13287f },
            { 252.6632f, 4008.125f, 78.23856f },
            { 266.5712f, 4014.581f, 79.36336f },
            { 269.8854f, 4017.54f, 79.76926f },
            { 271.9392f, 4018.929f, 79.99733f },
            { 309.474f, 3964.438f, 87.50405f },
            { 247.1337f, 3968.642f, 75.44573f },
            { 292.3837f, 3925.203f, 87.69834f },
            { 254.1892f, 3982.678f, 71.8816f },
            { 276.5608f, 4034.241f, 75.90926f },
            { 287.4236f, 3935.447f, 85.55875f },
            { 256.0226f, 3963.012f, 74.87388f },
            { 301.6267f, 3923.195f, 87.80573f }
        };

        if (TempSummon* summon = GetCaster()->GetMap()->SummonCreature(entry, spawnPosition[urand(0, 14)], properties, duration, GetCaster()))
            summon->SetTempSummonType(TEMPSUMMON_CORPSE_TIMED_DESPAWN);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_summon_deep_sea_aggressor::HandleSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

enum HealingSphereData
{
    DATA_RESET_ORIENTATION  = 1
};

class areatrigger_healing_sphere : public AreaTriggerEntityScript
{
public:
    areatrigger_healing_sphere() : AreaTriggerEntityScript("areatrigger_healing_sphere") { }

    struct areatrigger_healing_sphereAI : AreaTriggerAI
    {
        areatrigger_healing_sphereAI(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

        void OnUnitEnter(Unit* unit) override
        {
            at->SetDuration(0);

            if (Unit* caster = at->GetCaster())
            {
                caster->SetFacingToObject(unit);
                if (caster->IsAIEnabled)
                    caster->GetAI()->SetData(DATA_RESET_ORIENTATION, DATA_RESET_ORIENTATION);
            }
        }
    };

    AreaTriggerAI* GetAI(AreaTrigger* areatrigger) const override
    {
        return new areatrigger_healing_sphereAI(areatrigger);
    }
};

enum HealingShenzinSu
{
    SPELL_ALLIANCE_PRIEST_HEAL     = 117784,
    SPELL_HORDE_DRUID_HEAL         = 117932,
    SPELL_HEALING_SHENZIN_SU_CREDIT = 108898,
    WORLD_STATE_HEALERS_ACTIVE      = 6488,
    WORLD_STATE_SHOW_HEALERS        = 6489
};

class spell_healing_shenzin_su : public AuraScript
{
    PrepareAuraScript(spell_healing_shenzin_su);

    int32 _lastHealers = -1;

    void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
    {
        Player* player = GetTarget()->ToPlayer();
        if (!player)
            return;

        // The rescue is shared. Count current channels, including those begun
        // before this player arrived, without retaining state across grid unloads.
        int32 healers = 0;
        auto countHealer = [&healers](Creature* healer)
        {
            if (healer->IsAlive() && (healer->HasAura(SPELL_ALLIANCE_PRIEST_HEAL) || healer->HasAura(SPELL_HORDE_DRUID_HEAL)))
                ++healers;
        };
        Trinity::CreatureWorker<decltype(countHealer)> worker(player, countHealer);
        Cell::VisitGridObjects(player, worker, 300.0f);

        if (_lastHealers < 0)
            player->SendUpdateWorldState(WORLD_STATE_SHOW_HEALERS, 1);
        if (_lastHealers != healers)
        {
            _lastHealers = healers;
            player->SendUpdateWorldState(WORLD_STATE_HEALERS_ACTIVE, healers);
        }

        player->ModifyPower(POWER_ALTERNATE_POWER, healers);
        if (player->GetMaxPower(POWER_ALTERNATE_POWER) && player->GetPower(POWER_ALTERNATE_POWER) >= player->GetMaxPower(POWER_ALTERNATE_POWER))
        {
            player->CastSpell(player, SPELL_HEALING_SHENZIN_SU_CREDIT, true);
            Remove();
        }
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            player->SendUpdateWorldState(WORLD_STATE_SHOW_HEALERS, 0);
            player->SendUpdateWorldState(WORLD_STATE_HEALERS_ACTIVE, 0);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_healing_shenzin_su::HandleEffectPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_healing_shenzin_su::OnRemove, EFFECT_0, SPELL_AURA_ENABLE_ALT_POWER, AURA_EFFECT_HANDLE_REAL);
    }
};

enum TurtleHealedPhaseTimerSpells
{
    QUEST_NEW_ALLIES                = 29800,
    SPELL_TURTLE_HEALED_PHASE_UPDATE    = 118232
};

class spell_turtle_healed_phase_timer : public AuraScript
{
    PrepareAuraScript(spell_turtle_healed_phase_timer);

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // A player who has already spoken to Ji may be on the return cart.
        // Teleporting them back to him here would eject them mid-ride.
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            if (Player* player = GetTarget()->ToPlayer())
                if (player->GetMapId() == 860 && player->GetQuestStatus(QUEST_NEW_ALLIES) == QUEST_STATUS_NONE)
                    player->CastSpell(player, SPELL_TURTLE_HEALED_PHASE_UPDATE, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_turtle_healed_phase_timer::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

enum AllyHordeArgument
{
    NPC_KORGA_STRONGMANE    = 60888,
    NPC_DELORA_LIONHEART    = 60889,
    TEXT_HORDE_QUARREL      = 0,
    TEXT_ALLIANCE_QUARREL   = 0
};

class spell_ally_horde_argument : public AuraScript
{
    PrepareAuraScript(spell_ally_horde_argument);

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* target = GetTarget())
            if (Creature* creature = target->FindNearestCreature(NPC_KORGA_STRONGMANE, target->GetVisibilityRange(), true))
                creature->AI()->Talk(TEXT_HORDE_QUARREL, target);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* target = GetTarget())
            if (Creature* creature = target->FindNearestCreature(NPC_DELORA_LIONHEART, target->GetVisibilityRange(), true))
                creature->AI()->Talk(TEXT_ALLIANCE_QUARREL, target);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_ally_horde_argument::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_ally_horde_argument::OnRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_pandaren_faction_choice : public SpellScript
{
    PrepareSpellScript(spell_pandaren_faction_choice);

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
            if (caster->IsPlayer())
                caster->ToPlayer()->GetSession()->ShowNeutralPlayerFactionSelectUI();
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_pandaren_faction_choice::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

enum WanderingIsleDeparture
{
    MAP_WANDERING_ISLE        = 860,
    QUEST_DAFENG              = 29785,
    QUEST_WORTHY_OF_PASSING   = 29787,
    QUEST_PASSING_WISDOM      = 29790,
    QUEST_BIDDEN_TO_GREATNESS = 29792,
    QUEST_A_NEW_FATE          = 31450,
    QUEST_JOINING_ALLIANCE    = 30987,
    QUEST_JOINING_HORDE       = 31012,
    QUEST_THE_HORDE_WAY       = 31013,
    NPC_AYSA_STORMWIND        = 61792,
    NPC_JOJO_STORMWIND        = 61793,
    NPC_JI_ORGRIMMAR          = 62081,
    NPC_GARROSH_ESCORT        = 62087,
    NPC_FACTION_CHOICE        = 64592,
    NPC_AYSA_WIND_CHAMBER     = 55744,
    NPC_SHANG_WISDOM          = 56686,
    NPC_AYSA_GATE             = 59986,
    NPC_JI_GATE               = 59988,
    NPC_JOJO_GATE             = 59989,
    NPC_AYSA_SHIP             = 60729,
    NPC_JI_SHIP               = 60741,
    NPC_GARROSH_IN_HOLD       = 39605,
    SPELL_AYSA_WIND_CHAMBER   = 104571,
    SPELL_AYSA_WIND_MIDDLE    = 104612,
    SPELL_AYSA_WIND_REAR      = 104615,
    SPELL_SUMMON_SHANG_WISDOM = 106623,
    SPELL_SUMMON_AYSA_SHIP    = 117497,
    SPELL_SUMMON_GARROSH      = 120753,
    SPELL_FACTION_LEAD_IN     = 126162,
    SPELL_SUMMON_JI_ORGRIMMAR = 120749,
    SPELL_CHOOSE_ALLIANCE     = 113244,
    SPELL_CHOOSE_HORDE        = 113245,
    SPELL_ALLIANCE_ARRIVAL    = 116957,
    SPELL_HORDE_ARRIVAL       = 116962,
    SPELL_ALLIANCE_MOVIE      = 130422,
    SPELL_HORDE_MOVIE         = 132211,
    SPELL_BALLOON_EXIT_MOVIE  = 132212
};

// Personal summons use the player's summoner GUID, but are not necessarily
// controlled minions. Do not dismiss another student's copy in a busy city.
static void DismissIsleSummons(Player* player, uint32 entry)
{
    std::list<Creature*> summons;
    player->GetCreatureListWithEntryInGrid(summons, entry, player->GetVisibilityRange());
    for (Creature* summon : summons)
        if (summon->IsSummon() && summon->ToTempSummon()->GetSummonerGUID() == player->GetGUID())
            summon->DespawnOrUnsummon();
}

// Each of the three entrances can resume the scene if the player has
// outrun the party. Keep nearby actors on their current waypoint scripts.
// Only the player's own actors can satisfy this check.
class spell_isle_gate_companion : public SpellScript
{
    PrepareSpellScript(spell_isle_gate_companion);

    void HandleSummon(SpellEffIndex effIndex)
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        std::list<Creature*> companions;
        player->GetCreatureListWithEntryInGrid(companions, GetSpellInfo()->GetEffect(effIndex)->MiscValue);
        for (Creature* actor : companions)
        {
            if (!actor->IsSummon() || actor->ToTempSummon()->GetSummonerGUID() != player->GetGUID())
                continue;

            if (actor->IsAlive() && player->IsWithinDistInMap(actor, 50.0f))
                PreventHitDefaultEffect(effIndex);
            else
                actor->DespawnOrUnsummon();
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_isle_gate_companion::HandleSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

static void DismissGateCompanions(Player* player)
{
    for (uint32 entry : { NPC_AYSA_GATE, NPC_JI_GATE, NPC_JOJO_GATE })
        DismissIsleSummons(player, entry);
}

enum IsleBalloon
{
    QUEST_SUFFERING_OF_SHEN_ZIN_SU = 29791,
    OBJECTIVE_BOARD_BALLOON        = 263980,
    NPC_FLYING_BALLOON             = 55649,
    NPC_AYSA_ON_BALLOON            = 56661,
    SPELL_ISLE_BALLOON_RIDE        = 105002,
    AREA_OVER_THE_SEA              = 5941
};

static void RecoverIsleBalloon(Player* player, bool login)
{
    if (!player->IsInWorld() || player->GetMapId() != MAP_WANDERING_ISLE || player->IsBeingTeleported() ||
        player->GetVehicle() || player->GetSession()->PlayerLogout())
        return;

    QuestStatus status = player->GetQuestStatus(QUEST_SUFFERING_OF_SHEN_ZIN_SU);
    if (status == QUEST_STATUS_INCOMPLETE || (!login && status == QUEST_STATUS_NONE))
    {
        // The first objective hides the launch site. The old balloon must
        // not be able to grant the second objective without its passenger.
        if (status == QUEST_STATUS_INCOMPLETE)
        {
            QuestObjective const* boarding = sObjectMgr->GetQuestObjective(OBJECTIVE_BOARD_BALLOON);
            if (!boarding || (!player->IsQuestObjectiveComplete(*boarding) && !player->HasAura(SPELL_ISLE_BALLOON_RIDE)))
                return;

            player->SetQuestObjectiveData(*boarding, 0);
        }
        DismissIsleSummons(player, NPC_FLYING_BALLOON);
        DismissIsleSummons(player, NPC_AYSA_ON_BALLOON);
        player->RemoveAura(SPELL_ISLE_BALLOON_RIDE);
        PhasingHandler::OnConditionChange(player);
        if (player->IsAlive())
            player->NearTeleportTo({ 911.72f, 4558.0f, 231.05f, 0.96f });
    }
    else if (status == QUEST_STATUS_COMPLETE && player->IsAlive())
    {
        // The turtle speaks over the sea, several waypoints before landing.
        // Preserve that credit and land at the temple if the ride is lost.
        if (login && !player->HasAura(SPELL_ISLE_BALLOON_RIDE) && player->GetAreaId() != AREA_OVER_THE_SEA)
            return;

        player->RemoveAura(SPELL_ISLE_BALLOON_RIDE);
        if (!player->IsWithinDist2d(745.19f, 3664.53f, 12.0f))
        {
            DismissIsleSummons(player, NPC_FLYING_BALLOON);
            DismissIsleSummons(player, NPC_AYSA_ON_BALLOON);
            player->NearTeleportTo({ 745.19f, 3664.53f, 194.05f, 6.0f });
        }
    }
}

class spell_isle_balloon_ride : public AuraScript
{
    PrepareAuraScript(spell_isle_balloon_ride);

    // PassengerRemoved runs inside Unit::_ExitVehicle, before the exit
    // spline is installed. Defer relocation until the player has detached.
    class CheckLanding : public BasicEvent
    {
    public:
        explicit CheckLanding(Player* player) : _player(player) { }

        bool Execute(uint64 /*time*/, uint32 /*diff*/) override
        {
            RecoverIsleBalloon(_player, false);
            return true;
        }

    private:
        Player* _player;
    };

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
            if (player->IsInWorld() && !player->GetSession()->PlayerLogout())
                player->m_Events.AddEvent(new CheckLanding(player), player->m_Events.CalculateTime(250));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_isle_balloon_ride::OnRemove, EFFECT_1, SPELL_AURA_MOD_INVISIBILITY, AURA_EFFECT_HANDLE_REAL);
    }
};

class q_wandering_isle_escort : public QuestScript
{
public:
    q_wandering_isle_escort() : QuestScript("q_wandering_isle_escort") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus /*oldStatus*/, QuestStatus status) override
    {
        if (status != QUEST_STATUS_NONE && status != QUEST_STATUS_COMPLETE)
            return;

        switch (quest->GetQuestId())
        {
            case QUEST_DAFENG:
                DismissIsleSummons(player, NPC_AYSA_WIND_CHAMBER);
                player->RemoveAura(SPELL_AYSA_WIND_CHAMBER);
                player->RemoveAura(SPELL_AYSA_WIND_MIDDLE);
                player->RemoveAura(SPELL_AYSA_WIND_REAR);
                break;
            case QUEST_PASSING_WISDOM:
                if (status == QUEST_STATUS_NONE)
                    DismissIsleSummons(player, NPC_SHANG_WISDOM);
                player->RemoveAura(SPELL_SUMMON_SHANG_WISDOM);
                break;
            case QUEST_SUFFERING_OF_SHEN_ZIN_SU:
                if (status == QUEST_STATUS_NONE && player->GetVehicleBase() && player->GetVehicleBase()->GetEntry() == NPC_FLYING_BALLOON)
                    player->ExitVehicle();
                break;
            case QUEST_BIDDEN_TO_GREATNESS:
                if (status == QUEST_STATUS_NONE)
                    DismissGateCompanions(player);
                break;
            case QUEST_RISKING_IT_ALL:
                if (status == QUEST_STATUS_NONE)
                {
                    DismissIsleSummons(player, NPC_AYSA_SHIP);
                    DismissIsleSummons(player, NPC_JI_SHIP);
                    // Summoning Aysa removes See Quest Invis 11. Restore the
                    // area's aura so the quest giver can be seen again.
                    player->UpdateAreaDependentAuras(player->GetAreaId());
                }
                break;
        }
    }
};

class q_wandering_isle_departure : public QuestScript
{
public:
    q_wandering_isle_departure() : QuestScript("q_wandering_isle_departure") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus /*oldStatus*/, QuestStatus status) override
    {
        if (status != QUEST_STATUS_NONE && status != QUEST_STATUS_REWARDED)
            return;

        switch (quest->GetQuestId())
        {
            case QUEST_A_NEW_FATE:
                DismissIsleSummons(player, NPC_FACTION_CHOICE);
                player->RemoveAura(SPELL_FACTION_LEAD_IN);
                player->RemoveAura(SPELL_ALLIANCE_ARRIVAL);
                player->RemoveAura(SPELL_HORDE_ARRIVAL);
                break;
            case QUEST_JOINING_ALLIANCE:
                DismissIsleSummons(player, NPC_AYSA_STORMWIND);
                DismissIsleSummons(player, NPC_JOJO_STORMWIND);
                break;
            case QUEST_THE_HORDE_WAY:
                DismissIsleSummons(player, NPC_GARROSH_ESCORT);
                [[fallthrough]];
            case QUEST_JOINING_HORDE:
                DismissIsleSummons(player, NPC_JI_ORGRIMMAR);
                player->RemoveAura(SPELL_SUMMON_JI_ORGRIMMAR);
                break;
        }
    }
};

struct npc_tushui_companion : public ScriptedAI
{
    enum Stormwind
    {
        ZONE_STORMWIND        = 1519,
        NPC_CITY_GUARD        = 68,
        NPC_GENERAL_CLAY      = 65153,
        NPC_MARTY             = 61895,
        NPC_JOSIE             = 61896,
        NPC_MONI              = 61836,
        NPC_ALYN              = 61834,
        NPC_GAVIN             = 61838,
        NPC_LERIA             = 61837,
        NPC_BRUNN             = 61841,
        NPC_LUCAS             = 61839,
        NPC_NAANAE            = 61840,
        GO_HEROS_CALL_BOARD   = 206111
    };

    explicit npc_tushui_companion(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* summoner) override
    {
        if (!summoner || !summoner->IsPlayer())
            return;

        _owner = summoner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->MoveFollow(summoner, 2.0f, me->GetEntry() == NPC_AYSA_STORMWIND ? 2.4f : 3.9f);
        if (me->GetEntry() == NPC_AYSA_STORMWIND && !summoner->ToPlayer()->GetSession()->PlayerLoading())
            SayAfter(1, me, 61421);

        _scheduler.Schedule(Seconds(1), [this](TaskContext context)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _owner);
            if (!player || player->GetQuestStatus(QUEST_JOINING_ALLIANCE) != QUEST_STATUS_COMPLETE)
            {
                me->DespawnOrUnsummon();
                return;
            }

            if (me->GetEntry() == NPC_AYSA_STORMWIND && player->GetZoneId() == ZONE_STORMWIND)
                CheckDialogue(player);
            context.Repeat();
        });
    }

    void UpdateAI(uint32 diff) override { _scheduler.Update(diff); }

private:
    // The city residents are shared with the rest of Stormwind. Localize
    // the scene for this player without making every nearby player hear it.
    void SayAfter(uint32 delay, Creature* speaker, uint32 text, ChatMsg type = CHAT_MSG_MONSTER_SAY)
    {
        if (!speaker || !_lines.insert(text).second)
            return;

        _scheduler.Schedule(Seconds(delay), [this, guid = speaker->GetGUID(), text, type](TaskContext)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _owner);
            Creature* actor = ObjectAccessor::GetCreature(*me, guid);
            if (!actor || !player || !player->CanSeeOrDetect(actor) || !player->IsWithinDistInMap(actor, player->GetVisibilityRange()))
                return;

            Trinity::BroadcastTextBuilder builder(actor, type, text, actor->getGender(), player);
            Trinity::LocalizedPacketDo<Trinity::BroadcastTextBuilder> send(builder);
            send(player);
        });
    }

    // TDB 735 has the templates for these speakers but no capital spawns.
    static Creature* SummonSpeaker(Player* player, uint32 entry, Position const& position)
    {
        Creature* actor = player->SummonCreature(entry, position, TEMPSUMMON_TIMED_DESPAWN, 30000, 0, true);
        if (actor)
        {
            actor->SetReactState(REACT_PASSIVE);
            actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            actor->SetUInt32Value(UNIT_NPC_FLAGS, 0);
            actor->SetFacingToObject(player);
        }
        return actor;
    }

    static Creature* FindJojo(Player* player)
    {
        std::list<Creature*> companions;
        player->GetCreatureListWithEntryInGrid(companions, NPC_JOJO_STORMWIND, 60.0f);
        for (Creature* companion : companions)
            if (companion->IsSummon() && companion->ToTempSummon()->GetSummonerGUID() == player->GetGUID())
                return companion;
        return nullptr;
    }

    void CheckDialogue(Player* player)
    {
        if (!_lines.count(61418))
            SayAfter(0, player->FindNearestCreature(NPC_CITY_GUARD, 14.0f), 61418);

        if (!_lines.count(61397) && player->IsWithinDist2d(-8973.0f, 512.0f, 25.0f))
        {
            Creature* general = SummonSpeaker(player, NPC_GENERAL_CLAY, { -8973.0f, 512.0f, 96.48f, 0.0f });
            SayAfter(1, general, 61397);
            SayAfter(4, me, 61417);
            SayAfter(7, general, 61398);
            SayAfter(9, general, 61399, CHAT_MSG_MONSTER_EMOTE);
            SayAfter(11, general, 61400);
        }

        if (!_lines.count(61401) && player->IsWithinDist2d(-8898.0f, 560.0f, 18.0f))
        {
            Creature* marty = SummonSpeaker(player, NPC_MARTY, { -8898.0f, 560.0f, 93.9f, 0.0f });
            Creature* josie = SummonSpeaker(player, NPC_JOSIE, { -8897.0f, 558.5f, 93.98f, 0.0f });
            SayAfter(1, marty, 61401);
            SayAfter(3, josie, 61402);
            SayAfter(5, josie, 61403);
        }

        if (!_lines.count(61422) && player->FindNearestGameObject(GO_HEROS_CALL_BOARD, 15.0f))
        {
            SayAfter(0, me, 61422, CHAT_MSG_MONSTER_YELL);
            SayAfter(3, me, 61423);
        }

        if (!_lines.count(61404))
            if (Creature* moni = player->FindNearestCreature(NPC_MONI, 15.0f))
            {
                SayAfter(0, moni, 61404);
                SayAfter(2, moni->FindNearestCreature(NPC_ALYN, 10.0f), 61405);
                SayAfter(4, moni, 61406);
            }

        if (!_lines.count(61407))
            if (Creature* gavin = player->FindNearestCreature(NPC_GAVIN, 15.0f))
            {
                SayAfter(0, gavin, 61407);
                SayAfter(3, gavin, 61408);
                SayAfter(6, FindJojo(player), 61409);
            }

        if (!_lines.count(61410))
            SayAfter(0, player->FindNearestCreature(NPC_LERIA, 15.0f), 61410);
        if (!_lines.count(61411))
            SayAfter(0, player->FindNearestCreature(NPC_BRUNN, 15.0f), 61411);

        if (!_lines.count(61412) && player->IsWithinDist2d(-8489.0f, 392.0f, 20.0f))
        {
            Creature* lucas = SummonSpeaker(player, NPC_LUCAS, { -8489.0f, 392.0f, 115.82f, 0.0f });
            Creature* naanae = SummonSpeaker(player, NPC_NAANAE, { -8488.0f, 393.5f, 115.82f, 0.0f });
            SayAfter(1, lucas, 61412);
            SayAfter(3, naanae, 61413);
            SayAfter(5, naanae, 61414);
            SayAfter(8, me, 61415);
            SayAfter(10, FindJojo(player), 61416);
        }
    }

    ObjectGuid _owner;
    TaskScheduler _scheduler;
    std::set<uint32> _lines;
};

static void FinishWanderingIsleDeparture(Player* player)
{
    if (player->GetMapId() != MAP_WANDERING_ISLE || player->IsBeingTeleported() ||
        player->GetQuestStatus(QUEST_A_NEW_FATE) != QUEST_STATUS_COMPLETE)
        return;

    if (player->getRace() == RACE_PANDAREN_ALLIANCE)
        player->CastSpell(player, SPELL_ALLIANCE_ARRIVAL, true);
    else if (player->getRace() == RACE_PANDAREN_HORDE)
        player->CastSpell(player, SPELL_HORDE_ARRIVAL, true);
}

class player_wandering_isle : public PlayerScript
{
public:
    player_wandering_isle() : PlayerScript("player_wandering_isle") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        if (player->getRace() == RACE_PANDAREN_HORDE && player->GetQuestStatus(QUEST_THE_HORDE_WAY) == QUEST_STATUS_INCOMPLETE &&
            player->FindNearestCreature(NPC_GARROSH_IN_HOLD, 100.0f))
            player->CastSpell(player, SPELL_SUMMON_GARROSH, true);

        if (player->GetMapId() != MAP_WANDERING_ISLE)
            return;

        RecoverIsleBalloon(player, true);

        // The scene actors are temporary. Start an interrupted scene at
        // its original location and keep any already earned credit.
        if (player->GetQuestStatus(QUEST_DAFENG) == QUEST_STATUS_INCOMPLETE)
        {
            player->RemoveAura(SPELL_AYSA_WIND_CHAMBER);
            player->RemoveAura(SPELL_AYSA_WIND_MIDDLE);
            player->RemoveAura(SPELL_AYSA_WIND_REAR);
        }
        if (player->GetQuestStatus(QUEST_WORTHY_OF_PASSING) == QUEST_STATUS_INCOMPLETE)
            player->CastSpell(player, SPELL_MASTER_SHANG_ESCORT, true);
        else if (player->HasAura(SPELL_MASTER_SHANG_ESCORT))
        {
            player->RemoveAura(SPELL_MASTER_SHANG_ESCORT);
            PhasingHandler::OnConditionChange(player);
        }
        if (player->GetQuestStatus(QUEST_PASSING_WISDOM) == QUEST_STATUS_INCOMPLETE)
            player->CastSpell(player, SPELL_SUMMON_SHANG_WISDOM, true);
        if (player->GetQuestStatus(QUEST_RISKING_IT_ALL) == QUEST_STATUS_INCOMPLETE &&
            player->FindNearestCreature(NPC_AYSA_CLOUDSINGER_VORDRAKA, 100.0f))
            player->CastSpell(player, SPELL_SUMMON_AYSA_SHIP, true);

        // A disconnect between the saved choice and the end of the movie
        // can leave a faction character on the island without an exit.
        if (player->GetQuestStatus(QUEST_A_NEW_FATE) == QUEST_STATUS_COMPLETE)
        {
            player->RemoveAura(SPELL_CHOOSE_ALLIANCE);
            player->RemoveAura(SPELL_CHOOSE_HORDE);
            player->RemoveAura(SPELL_ALLIANCE_MOVIE);
            player->RemoveAura(SPELL_HORDE_MOVIE);
            FinishWanderingIsleDeparture(player);
        }
    }

    void OnLogout(Player* player) override
    {
        if (!player->IsInWorld())
            return;

        if (player->GetMapId() == MAP_WANDERING_ISLE)
        {
            if (player->HasAura(SPELL_AYSA_WIND_CHAMBER))
                DismissIsleSummons(player, NPC_AYSA_WIND_CHAMBER);
            if (player->HasAura(SPELL_MASTER_SHANG_ESCORT))
                DismissIsleSummons(player, NPC_MASTER_SHANG_ESCORT);
            if (player->HasAura(SPELL_SUMMON_SHANG_WISDOM))
                DismissIsleSummons(player, NPC_SHANG_WISDOM);
            if (player->FindQuestSlot(QUEST_BIDDEN_TO_GREATNESS) < MAX_QUEST_LOG_SIZE)
                DismissGateCompanions(player);
            if (player->GetQuestStatus(QUEST_RISKING_IT_ALL) == QUEST_STATUS_INCOMPLETE)
            {
                DismissIsleSummons(player, NPC_AYSA_SHIP);
                DismissIsleSummons(player, NPC_JI_SHIP);
            }
        }
        else if (player->getRace() == RACE_PANDAREN_HORDE && player->HasAura(SPELL_SUMMON_JI_ORGRIMMAR))
        {
            DismissIsleSummons(player, NPC_JI_ORGRIMMAR);
            DismissIsleSummons(player, NPC_GARROSH_ESCORT);
        }
        else if (player->getRace() == RACE_PANDAREN_ALLIANCE && player->GetQuestStatus(QUEST_JOINING_ALLIANCE) == QUEST_STATUS_COMPLETE)
        {
            DismissIsleSummons(player, NPC_AYSA_STORMWIND);
            DismissIsleSummons(player, NPC_JOJO_STORMWIND);
        }
    }
};

class spell_faction_choice_trigger : public AuraScript
{
    PrepareAuraScript(spell_faction_choice_trigger);

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            if (Player* player = GetTarget()->ToPlayer())
                FinishWanderingIsleDeparture(player);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_faction_choice_trigger::OnRemove, EFFECT_0, SPELL_AURA_SCREEN_EFFECT, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_balloon_exit_timer : public AuraScript
{
    PrepareAuraScript(spell_balloon_exit_timer);

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE && GetTarget()->IsPlayer())
            GetTarget()->CastSpell(GetTarget(), SPELL_BALLOON_EXIT_MOVIE, true);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_balloon_exit_timer::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_the_wandering_isle()
{
    new q_wandering_isle_escort();
    new q_wandering_isle_departure();
    RegisterCreatureAI(npc_tushui_companion);
    RegisterSpellScript(spell_isle_gate_companion);
    new player_wandering_isle();
    new at_cave_of_meditation();
    RegisterSpellScript(spell_summon_troublemaker);
    RegisterAuraScript(spell_meditation_timer_bar);
    RegisterAuraScript(spell_cave_of_scrolls_comp_timer_aura);
    RegisterSpellScript(spell_li_fei_flying_shadow_kick);
    new q_the_way_of_the_tushui();
    RegisterSpellScript(spell_summon_living_air);
    new q_only_the_worthy_shall_pass();
    RegisterAuraScript(spell_fan_the_flames);
    new q_passion_of_shenzin_su();
    new at_singing_pools_transform();
    RegisterCreatureAI(npc_balance_pole);
    new npc_tushui_monk_on_pole();
    new at_singing_pools_training_bell();
    RegisterSpellScript(spell_rock_jump_a);
    new npc_shu_playing();
    RegisterSpellScript(spell_shu_jump_to_rock);
    RegisterSpellScript(spell_summon_water_spout);
    RegisterSpellScript(spell_water_spout_quest_credit);
    RegisterAuraScript(spell_aysa_congrats_timer);
    RegisterAuraScript(spell_aysa_congrats_trigger_aura);
    new at_temple_of_five_dawns_summon_zhaoren();
    RegisterSpellScript(spell_monkey_wisdom_text);
    RegisterAuraScript(spell_summon_ji_yuan);
    RegisterAuraScript(spell_ruk_ruk_ooksplosions);
    new npc_ruk_ruk();
    new npc_ruk_ruk_rocket();
    new npc_zhaoren();
    new q_worthy_of_passing();
    RegisterAuraScript(spell_master_shang_final_escort_say);
    RegisterAuraScript(spell_injured_sailor_feign_death);
    RegisterSpellScript(spell_rescue_injured_sailor);
    new at_wreck_of_the_skyseeker_injured_sailor();
    new npc_aysa_vordraka_fight();
    RegisterSpellScript(spell_tempered_fury);
    new npc_vordraka();
    RegisterSpellScript(spell_summon_deep_sea_aggressor);
    new areatrigger_healing_sphere();
    RegisterAuraScript(spell_healing_shenzin_su);
    RegisterAuraScript(spell_turtle_healed_phase_timer);
    RegisterAuraScript(spell_ally_horde_argument);
    RegisterSpellScript(spell_pandaren_faction_choice);
    RegisterAuraScript(spell_faction_choice_trigger);
    RegisterAuraScript(spell_balloon_exit_timer);
    RegisterAuraScript(spell_isle_balloon_ride);
}
