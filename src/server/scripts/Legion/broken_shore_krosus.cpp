/*
 * Copyright (C) 2008-2018 TrinityCore <https://www.trinitycore.org/>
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


#include "broken_shore.h"
#include "legion_scenario.h"
#include "Creature.h"
#include "MotionMaster.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

using namespace BrokenShore;
using namespace LegionIntro;

namespace
{
    enum ChasmSpells : uint32
    {
        SPELL_EMERGE            = 208495,
        SPELL_BAD_BREATH        = 184464,
        SPELL_TIRION_BURNING    = 208504,
        SPELL_TIRION_SCORCHED   = 208505,
        SPELL_SUBMERGE          = 224051,
        SPELL_SLAM              = 183393,
        SPELL_FEL_BEAM          = 182375,
        SPELL_FEL_BEAM_HORDE    = 221090,
        SPELL_FEL_STORM         = 221080,
        SPELL_ORB               = 183498,
        SPELL_FIRE_ELEMENTALS   = 225168,
        SPELL_FIRE_LORD         = 225172,
        SPELL_FIRE_ELEMENTAL    = 225170,
        SPELL_DARK_SHOT         = 224782,
        SPELL_LIGHTNING_BOLT    = 224721,
        SPELL_THUNDERCLAP       = 84622,
        SPELL_SHOOT             = 224953,
        SPELL_VOLJIN_SHOOT      = 140592
    };

    enum Encounter : uint32
    {
        POINT_BANK = 1,
        EVENT_EMERGE,
        EVENT_SURFACE,
        EVENT_BREATH,
        EVENT_TIRION_FALLS,
        EVENT_FORDRING,
        EVENT_DESTROY_THEM,
        EVENT_APPROACH,
        EVENT_SWITCH_BANKS,
        EVENT_SLAM,
        EVENT_ORB,
        EVENT_FEL_STORM,
        EVENT_BEAM,
        EVENT_SUMMON
    };

    uint16 constexpr ANIM_KIT_SUBMERGED = 1455;

    Position const AllianceEdge = { 1494.57f, 1780.34f, 36.87f, 1.60f };
    Position const HordeEdge = { 1455.05f, 1748.94f, 36.87f, 3.14f };
    Position const AllianceCamp = { 1491.0f, 1814.0f, 37.36f };
    Position const HordeCamp = { 1421.0f, 1759.0f, 34.22f };
}

struct npc_broken_shore_horde : public SoldierAI
{
    using SoldierAI::SoldierAI;

    void AttackStart(Unit* target) override
    {
        if (target && target->GetEntry() == NPC_KROSUS)
            AttackStartNoMove(target);
        else
            ScriptedAI::AttackStart(target);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (attacker && !attacker->IsPlayer() && me->HealthBelowPctDamaged(15, damage))
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        if (_timer <= diff)
        {
            switch (me->GetEntry())
            {
                case NPC_SYLVANAS:
                    DoCastVictim(SPELL_DARK_SHOT);
                    break;
                case NPC_THRALL:
                case NPC_EARTHEN_RING_SHAMAN:
                    DoCastVictim(SPELL_LIGHTNING_BOLT);
                    break;
                case NPC_BAINE:
                    DoCastSelf(SPELL_THUNDERCLAP);
                    break;
                case NPC_DARK_RANGER:
                case NPC_DARKSPEAR_HEADHUNTER:
                    DoCastVictim(SPELL_SHOOT);
                    break;
                case NPC_VOLJIN:
                    DoCastVictim(SPELL_VOLJIN_SHOOT);
                    break;
                default:
                    break;
            }
            _timer = urand(3000, 5000);
        }
        else
            _timer -= diff;
        DoMeleeAttackIfReady();
    }

private:
    uint32 _timer = 500;
};

struct npc_broken_shore_krosus : public ScriptedAI
{
    explicit npc_broken_shore_krosus(Creature* creature) : ScriptedAI(creature), _summons(me)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NOT_SELECTABLE);
        me->SetVisible(false);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        SetCombatMovement(false);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_TIRION || _started)
            return;

        _started = true;
        _events.ScheduleEvent(EVENT_EMERGE, 28000);
        _events.ScheduleEvent(EVENT_BREATH, 36000);
        _events.ScheduleEvent(EVENT_TIRION_FALLS, 43000);
        _events.ScheduleEvent(EVENT_FORDRING, 46000);
        _events.ScheduleEvent(EVENT_DESTROY_THEM, 55000);
        _events.ScheduleEvent(EVENT_APPROACH, 58000);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        // The fight carries on between the two armies during a release.
        // There is no target while Krosus moves through the lava.
        if (_fighting && !_moving)
            FaceArmy();
    }

    void JustSummoned(Creature* summon) override
    {
        // The missiles may still be in flight when Krosus switches
        // banks or dies. Send each elemental to the army where it landed.
        if (!me->IsAlive())
        {
            summon->DespawnOrUnsummon();
            return;
        }

        _summons.Summon(summon);
        bool alliance = summon->GetExactDist2d(AllianceCamp) < summon->GetExactDist2d(HordeCamp);
        if (Creature* leader = me->GetInstanceScript()->GetCreature(alliance ? NPC_VARIAN : NPC_SYLVANAS))
            summon->AI()->AttackStart(leader);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _events.Reset();
        _summons.DespawnAll();
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (!_fighting || _moving)
        {
            damage = 0;
            return;
        }

        // There are no Horde players in this instance. Their army must be
        // able to finish both of its turns while the Alliance fights adds
        // across the chasm. Match its damage to the encounter's health pool.
        if (_quarter % 2 && attacker && attacker->getFaction() == FACTION_ALLIED_FORCES && !attacker->IsControlledByPlayer())
            damage *= me->GetModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT) / InvaderHealthScale(1);

        if (_quarter == 3)
            return;

        // A large hit must not skip a side change. Start the move on the
        // next tick, after the damage has been applied.
        uint32 boundary = me->CountPctFromMaxHealth(75 - 25 * _quarter);
        if (damage >= me->GetHealth() || me->GetHealth() - damage <= boundary)
        {
            damage = me->GetHealth() > boundary ? me->GetHealth() - boundary : 0;
            ++_quarter;
            _moving = true;
            _events.Reset();
            _events.ScheduleEvent(EVENT_SWITCH_BANKS, 1);
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_BANK)
            return;

        me->RemoveAurasDueToSpell(SPELL_SUBMERGE);
        me->SetAIAnimKitId(0);
        me->SetHomePosition(me->GetPosition());
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_NOT_SELECTABLE);
        me->SetReactState(REACT_AGGRESSIVE);
        _fighting = true;
        _moving = false;
        FaceArmy();
        _events.ScheduleEvent(EVENT_SUMMON, 2000);
        _events.ScheduleEvent(EVENT_SLAM, 14000);
        _events.ScheduleEvent(EVENT_FEL_STORM, 27000);
        _events.ScheduleEvent(EVENT_ORB, urand(20000, 29000));
        _events.ScheduleEvent(EVENT_BEAM, 8000);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_started)
            return;

        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING) && !_moving)
            return;

        if (uint32 id = _events.ExecuteEvent())
            HandleEvent(id);

        if (_fighting && !_moving)
        {
            if (!me->GetVictim())
                FaceArmy();
            DoMeleeAttackIfReady();
        }
    }

private:
    void FaceArmy()
    {
        if (Creature* leader = me->GetInstanceScript()->GetCreature(_quarter % 2 ? NPC_SYLVANAS : NPC_VARIAN))
        {
            AttackStartNoMove(leader);
            me->SetFacingToObject(leader);
            for (uint32 entry : { NPC_VARIAN, NPC_GENN, NPC_MEKKATORQUE, NPC_JAINA, NPC_THRALL, NPC_SYLVANAS })
                if (Creature* ally = me->GetInstanceScript()->GetCreature(entry))
                    if ((entry == NPC_THRALL || entry == NPC_SYLVANAS) == bool(_quarter % 2))
                        ally->AI()->AttackStart(me);
        }
    }

    void ChangeBanks()
    {
        _moving = true;
        me->InterruptNonMeleeSpells(true);
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->AttackStop();
        me->DeleteThreatList();
        if (_quarter)
        {
            me->SetAIAnimKitId(ANIM_KIT_SUBMERGED);
            DoCastSelf(SPELL_SUBMERGE, true);
        }
        me->DoNotReacquireTarget();
        me->GetMotionMaster()->MovePoint(POINT_BANK, _quarter % 2 ? HordeEdge : AllianceEdge, false);
    }

    bool CanCast(uint32 eventId, uint32 spellId)
    {
        if (me->GetSpellHistory()->IsReady(sSpellMgr->GetSpellInfo(spellId)))
            return true;

        _events.ScheduleEvent(eventId, 500);
        return false;
    }

    void HandleEvent(uint32 id)
    {
        InstanceScript* script = me->GetInstanceScript();
        switch (id)
        {
            case EVENT_EMERGE:
                me->SetAIAnimKitId(ANIM_KIT_SUBMERGED);
                me->SetVisible(true);
                DoCastSelf(SPELL_EMERGE, true);
                _events.ScheduleEvent(EVENT_SURFACE, 2000);
                break;
            case EVENT_SURFACE:
                me->SetAIAnimKitId(0);
                break;
            case EVENT_BREATH:
                if (Creature* guldan = script->GetCreature(NPC_GULDAN))
                    guldan->Yell(99239);
                if (Creature* tirion = script->GetCreature(NPC_TIRION))
                {
                    me->SetFacingToObject(tirion);
                    DoCastSelf(SPELL_BAD_BREATH, true);
                    tirion->CastSpell(tirion, SPELL_TIRION_BURNING, true);
                }
                break;
            case EVENT_TIRION_FALLS:
                me->RemoveAurasDueToSpell(SPELL_BAD_BREATH);
                if (Creature* tirion = script->GetCreature(NPC_TIRION))
                {
                    tirion->RemoveAurasDueToSpell(SPELL_FEL_CHAINS);
                    tirion->RemoveAurasDueToSpell(SPELL_TIRION_BURNING);
                    tirion->Yell(99240);
                    tirion->CastSpell(tirion, SPELL_TIRION_SCORCHED, true);
                    tirion->GetMotionMaster()->MovePoint(1, 1494.33f, 1752.15f, 9.25f, false);
                    tirion->DespawnOrUnsummon(5500);
                }
                break;
            case EVENT_FORDRING:
                script->SetData(DATA_STORY_DIALOGUE, CONVERSATION_FORDRING);
                break;
            case EVENT_DESTROY_THEM:
                if (Creature* guldan = script->GetCreature(NPC_GULDAN))
                {
                    guldan->Yell(99247);
                    guldan->GetMotionMaster()->MovePoint(1, 1660.13f, 1655.79f, 79.36f, false);
                    guldan->SetHomePosition(1660.13f, 1655.79f, 79.36f, 2.33f);
                }
                break;
            case EVENT_APPROACH:
                me->RemoveAurasDueToSpell(SPELL_EMERGE);
                me->Yell(99248);
                for (uint32 entry : { NPC_VARIAN, NPC_JAINA, NPC_GENN, NPC_MEKKATORQUE })
                    if (Creature* leader = script->GetCreature(entry))
                    {
                        // A runner interrupted on the march must rejoin the
                        // fight before Krosus chooses his first target.
                        if (!leader->IsWithinDist3d(&AllianceCamp, 45.0f))
                            leader->NearTeleportTo(leader->GetHomePosition());
                        leader->SetReactState(REACT_AGGRESSIVE);
                    }
                if (Creature* varian = script->GetCreature(NPC_VARIAN))
                    varian->Yell(99249);
                script->SetData(DATA_DEFEND_BANK, 1);
                ChangeBanks();
                break;
            case EVENT_SWITCH_BANKS:
                script->SetData(DATA_STORY_DIALOGUE, _quarter == 1 ? CONVERSATION_KROSUS_75 :
                    _quarter == 2 ? CONVERSATION_KROSUS_50 : CONVERSATION_KROSUS_25);
                ChangeBanks();
                break;
            case EVENT_SUMMON:
                DoCastSelf(SPELL_FIRE_ELEMENTALS, true);
                DoCastSelf(SPELL_FIRE_LORD, true);
                _events.ScheduleEvent(EVENT_SUMMON, 30000);
                break;
            case EVENT_BEAM:
                // Fel Beam targets a player, even when a leader has threat.
                if (Player* player = me->SelectNearestPlayer(50.0f))
                {
                    uint32 beam = _quarter % 2 ? SPELL_FEL_BEAM_HORDE : SPELL_FEL_BEAM;
                    if (!CanCast(id, beam))
                        break;
                    DoCast(player, beam);
                }
                _events.ScheduleEvent(EVENT_BEAM, 20000);
                break;
            case EVENT_SLAM:
                if (!CanCast(id, SPELL_SLAM))
                    break;
                DoCastAOE(SPELL_SLAM);
                _events.ScheduleEvent(EVENT_SLAM, 14000);
                break;
            case EVENT_ORB:
            {
                if (!CanCast(id, SPELL_ORB))
                    break;
                Unit* target = _quarter % 2 ? me->GetVictim() : me->SelectNearestPlayer(70.0f);
                if (!target)
                    target = me->GetVictim();
                if (target)
                    me->CastSpell(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), SPELL_ORB, false);
                _events.ScheduleEvent(EVENT_ORB, urand(20000, 29000));
                break;
            }
            case EVENT_FEL_STORM:
                if (!CanCast(id, SPELL_FEL_STORM))
                    break;
                DoCastSelf(SPELL_FEL_STORM);
                _events.ScheduleEvent(EVENT_FEL_STORM, 14000);
                break;
            default:
                break;
        }
    }

    EventMap _events;
    SummonList _summons;
    bool _started = false;
    bool _fighting = false;
    bool _moving = false;
    uint8 _quarter = 0;
};

// Fel Storm rains on the army fighting Krosus. The elementals emerge at
// the opposite bank. Random points around the caster would be in the lava.
class spell_broken_shore_fel_missile : public SpellScript
{
    PrepareSpellScript(spell_broken_shore_fel_missile);

    void SelectLanding(SpellDestination& destination)
    {
        Unit* caster = GetCaster();
        if (caster->GetMapId() != MAP_BROKEN_SHORE || caster->GetEntry() != NPC_KROSUS)
            return;

        bool alliance = caster->GetPositionX() > 1470.0f;
        if (GetSpellInfo()->Id == SPELL_FIRE_ELEMENTAL || GetSpellInfo()->Id == SPELL_FIRE_LORD)
            alliance = !alliance;

        Position const& camp = alliance ? AllianceCamp : HordeCamp;
        Position pos = camp;
        pos.m_positionX += frand(-10.0f, 10.0f);
        pos.m_positionY += frand(-10.0f, 10.0f);
        float height = caster->GetMap()->GetHeight(caster->GetPhaseShift(), pos.GetPositionX(), pos.GetPositionY(), camp.GetPositionZ() + 2.0f);
        if (std::abs(height - camp.GetPositionZ()) < 2.0f)
            pos.m_positionZ = height;
        else
            pos = camp;

        destination.Relocate(pos);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_broken_shore_fel_missile::SelectLanding, EFFECT_0, TARGET_DEST_DEST_RANDOM);
    }
};

void AddSC_broken_shore_krosus()
{
    RegisterCreatureAI(npc_broken_shore_krosus);
    RegisterCreatureAI(npc_broken_shore_horde);
    RegisterSpellScript(spell_broken_shore_fel_missile);
}
