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

#include "ScriptMgr.h"
#include "CombatAI.h"
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "Log.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedEscortAI.h"
#include "ScriptedGossip.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

/*######
##Quest 12848
######*/

enum UnworthyInitiate
{
    QUEST_THE_ENDLESS_HUNGER        = 12848,
    ITEM_SOUL_PRISON_KEY            = 40732,

    SPELL_SOUL_PRISON_CHAIN_SELF    = 54612,
    SPELL_SOUL_PRISON_CHAIN         = 54613,
    SPELL_DK_INITIATE_VISUAL        = 51519,

    SPELL_ICY_TOUCH                 = 52372,
    SPELL_PLAGUE_STRIKE             = 52373,
    SPELL_BLOOD_STRIKE              = 52374,
    SPELL_DEATH_COIL                = 52375,
    SPELL_DEATH_COIL_DAMAGE         = 47632,

    SAY_EVENT_START                 = 0,
    SAY_EVENT_ATTACK                = 1
};

enum UnworthyInitiatePhase
{
    PHASE_CHAINED,
    PHASE_TO_EQUIP,
    PHASE_EQUIPING,
    PHASE_TO_ATTACK,
    PHASE_ATTACKING,
};

uint32 acherus_soul_prison[12] =
{
    191577,
    191580,
    191581,
    191582,
    191583,
    191584,
    191585,
    191586,
    191587,
    191588,
    191589,
    191590
};

uint32 acherus_unworthy_initiate[5] =
{
    29519,
    29520,
    29565,
    29566,
    29567
};

// 52375 - Death Coil (Unworthy Initiates and Death Knight Initiates)
class spell_acherus_initiate_death_coil : public SpellScript
{
    PrepareSpellScript(spell_acherus_initiate_death_coil);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DEATH_COIL_DAMAGE });
    }

    void HandleDummy(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        // The initiate's spell targets an enemy. Its tooltip specifies 40%
        // of the dummy effect plus the damage spell's attack power bonus.
        int32 damage = CalculatePct(GetEffectValue(), 40);
        GetCaster()->CastCustomSpell(GetHitUnit(), SPELL_DEATH_COIL_DAMAGE, &damage, nullptr, nullptr, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_acherus_initiate_death_coil::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Both sets of initiates use the same four abilities. Their creature class
// has neither runes nor Runic Power, so only waive those spell costs.
struct AcherusInitiateAI : public ScriptedAI
{
    explicit AcherusInitiateAI(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _rotation.Reset();
    }

    void EnterCombat(Unit* /*who*/) override
    {
        _rotation.ScheduleEvent(SPELL_ICY_TOUCH, 1000);
        _rotation.ScheduleEvent(SPELL_BLOOD_STRIKE, 2000);
        _rotation.ScheduleEvent(SPELL_PLAGUE_STRIKE, 3000);
        _rotation.ScheduleEvent(SPELL_DEATH_COIL, 5000);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _rotation.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (uint32 spellId = _rotation.ExecuteEvent())
        {
            me->CastSpell(me->GetVictim(), spellId, TRIGGERED_IGNORE_POWER_AND_REAGENT_COST);
            _rotation.DelayEvents(1000);
            _rotation.ScheduleEvent(spellId, 5000);
        }

        DoMeleeAttackIfReady();
    }

private:
    EventMap _rotation;
};

class npc_unworthy_initiate : public CreatureScript
{
public:
    npc_unworthy_initiate() : CreatureScript("npc_unworthy_initiate") { }

    struct npc_unworthy_initiateAI : public AcherusInitiateAI
    {
        npc_unworthy_initiateAI(Creature* creature) : AcherusInitiateAI(creature)
        {
            Initialize();
            me->SetReactState(REACT_PASSIVE);
            if (!me->GetCurrentEquipmentId())
                me->SetCurrentEquipmentId(me->GetOriginalEquipmentId());

            wait_timer = 0;
            anchorX = 0.f;
            anchorY = 0.f;
        }

        void Initialize()
        {
            playerGUID.Clear();
            anchorGUID.Clear();
            phase = PHASE_CHAINED;
        }

        ObjectGuid playerGUID;
        UnworthyInitiatePhase phase;
        uint32 wait_timer;
        float anchorX, anchorY;
        ObjectGuid anchorGUID;

        void Reset() override
        {
            AcherusInitiateAI::Reset();
            Initialize();
            me->setFaction(7);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
            me->SetStandState(UNIT_STAND_STATE_KNEEL);
            me->LoadEquipment(0, true);
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (type != POINT_MOTION_TYPE)
                return;

            if (id == 1 && phase == PHASE_EQUIPING)
            {
                wait_timer = 5000;
                me->LoadEquipment(1);
                me->CastSpell(me, SPELL_DK_INITIATE_VISUAL, true);

                if (Player* starter = ObjectAccessor::GetPlayer(*me, playerGUID))
                    Talk(SAY_EVENT_ATTACK, starter);

                phase = PHASE_TO_ATTACK;
            }
        }

        bool EventStart(Creature* anchor, Player* target)
        {
            if (phase != PHASE_CHAINED || anchorGUID != anchor->GetGUID() || me->IsInEvadeMode() || !me->IsAlive())
                return false;

            wait_timer = 5000;
            phase = PHASE_TO_EQUIP;

            me->SetStandState(UNIT_STAND_STATE_STAND);
            me->RemoveAurasDueToSpell(SPELL_SOUL_PRISON_CHAIN_SELF);
            me->RemoveAurasDueToSpell(SPELL_SOUL_PRISON_CHAIN);

            float z;
            anchor->GetContactPoint(me, anchorX, anchorY, z, 1.0f);

            playerGUID = target->GetGUID();
            Talk(SAY_EVENT_START, target);
            return true;
        }

        void UpdateAI(uint32 diff) override
        {
            Player* challenger = nullptr;
            if (phase != PHASE_CHAINED)
            {
                challenger = ObjectAccessor::GetPlayer(*me, playerGUID);
                if (!challenger || !challenger->IsAlive() || !me->IsWithinDistInMap(challenger, 60.0f) ||
                    challenger->GetQuestStatus(QUEST_THE_ENDLESS_HUNGER) != QUEST_STATUS_INCOMPLETE)
                {
                    EnterEvadeMode();
                    return;
                }
            }

            switch (phase)
            {
            case PHASE_CHAINED:
                // Reset runs before the walk home. Reconnect to the correct
                // anchor and reset its lock only once we are back at the cell.
                if (!anchorGUID && !me->IsInEvadeMode())
                {
                    if (Creature* anchor = me->FindNearestCreature(29521, 30))
                    {
                        anchor->AI()->SetGUID(me->GetGUID());
                        anchor->CastSpell(me, SPELL_SOUL_PRISON_CHAIN, true);
                        anchorGUID = anchor->GetGUID();
                    }
                    else
                        TC_LOG_ERROR("scripts", "npc_unworthy_initiateAI: unable to find anchor!");

                    float dist = 99.0f;
                    GameObject* prison = NULL;

                    for (uint8 i = 0; i < 12; ++i)
                    {
                        if (GameObject* temp_prison = me->FindNearestGameObject(acherus_soul_prison[i], 30))
                        {
                            if (me->IsWithinDist(temp_prison, dist, false))
                            {
                                dist = me->GetDistance2d(temp_prison);
                                prison = temp_prison;
                            }
                        }
                    }

                    if (prison)
                        prison->ResetDoorOrButton();
                    else
                        TC_LOG_ERROR("scripts", "npc_unworthy_initiateAI: unable to find prison!");
                }
                break;
            case PHASE_TO_EQUIP:
                if (wait_timer)
                {
                    if (wait_timer > diff)
                        wait_timer -= diff;
                    else
                    {
                        me->GetMotionMaster()->MovePoint(1, anchorX, anchorY, me->GetPositionZ());
                        //TC_LOG_DEBUG("scripts", "npc_unworthy_initiateAI: move to %f %f %f", anchorX, anchorY, me->GetPositionZ());
                        phase = PHASE_EQUIPING;
                        wait_timer = 0;
                    }
                }
                break;
            case PHASE_TO_ATTACK:
                if (wait_timer)
                {
                    if (wait_timer > diff)
                        wait_timer -= diff;
                    else
                    {
                        me->setFaction(14);
                        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                        phase = PHASE_ATTACKING;

                        AttackStart(challenger);
                        wait_timer = 0;
                    }
                }
                break;
            case PHASE_ATTACKING:
                AcherusInitiateAI::UpdateAI(diff);
                break;
            default:
                break;
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_unworthy_initiateAI(creature);
    }
};

class npc_unworthy_initiate_anchor : public CreatureScript
{
public:
    npc_unworthy_initiate_anchor() : CreatureScript("npc_unworthy_initiate_anchor") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_unworthy_initiate_anchorAI(creature);
    }

    struct npc_unworthy_initiate_anchorAI : public PassiveAI
    {
        npc_unworthy_initiate_anchorAI(Creature* creature) : PassiveAI(creature) { }

        ObjectGuid prisonerGUID;

        void SetGUID(ObjectGuid guid, int32 /*id*/) override
        {
            if (!prisonerGUID)
                prisonerGUID = guid;
        }

        ObjectGuid GetGUID(int32 /*id*/) const override
        {
            return prisonerGUID;
        }
    };
};

class go_acherus_soul_prison : public GameObjectScript
{
public:
    go_acherus_soul_prison() : GameObjectScript("go_acherus_soul_prison") { }

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        if (player->GetQuestStatus(QUEST_THE_ENDLESS_HUNGER) != QUEST_STATUS_INCOMPLETE ||
            !player->HasItemCount(ITEM_SOUL_PRISON_KEY, 1))
            return true;

        if (Creature* anchor = go->FindNearestCreature(29521, 15))
        {
            ObjectGuid prisonerGUID = anchor->AI()->GetGUID();
            if (!prisonerGUID.IsEmpty())
                if (Creature* prisoner = ObjectAccessor::GetCreature(*player, prisonerGUID))
                    if (auto* ai = CAST_AI(npc_unworthy_initiate::npc_unworthy_initiateAI, prisoner->AI()))
                        return !ai->EventStart(anchor, player);
        }

        return true;
    }

};

 /*######
## npc_eye_of_acherus
######*/

enum EyeOfAcherus
{
    SPELL_EYE_CONTROL           = 51852,
    SPELL_EYE_VISUAL            = 51892,
    SPELL_EYE_FLIGHT_BOOST      = 51923,
    SPELL_EYE_FLIGHT            = 51890,

    EVENT_MOVE_START            = 1,

    TALK_MOVE_START             = 0,
    TALK_CONTROL                = 1,

    POINT_EYE_FALL              = 1,
    POINT_EYE_MOVE_END          = 3
};

Position const EyeOFAcherusFallPoint = { 2361.21f, -5660.45f, 496.7444f, 0.0f };

class npc_eye_of_acherus : public CreatureScript
{
    public:
        npc_eye_of_acherus() : CreatureScript("npc_eye_of_acherus") { }

        struct npc_eye_of_acherusAI : public ScriptedAI
        {
            npc_eye_of_acherusAI(Creature* creature) : ScriptedAI(creature)
            {
                me->SetDisplayId(me->GetCreatureTemplate()->Modelid1);
                if (Player* owner = me->GetCharmerOrOwnerPlayerOrPlayerItself())
                {
                    me->GetCharmInfo()->InitPossessCreateSpells();
                    owner->SendAutoRepeatCancel(me);
                }

                me->SetReactState(REACT_PASSIVE);

                me->GetMotionMaster()->MovePoint(POINT_EYE_FALL, EyeOFAcherusFallPoint, false);

                Movement::MoveSplineInit init(me);
                init.MoveTo(EyeOFAcherusFallPoint.GetPositionX(), EyeOFAcherusFallPoint.GetPositionY(), EyeOFAcherusFallPoint.GetPositionZ(), false);
                init.SetFall();
                init.Launch();
            }

            void OnCharmed(bool apply) override
            {
                // Losing the Eye to a Crusader ends possession without
                // casting Recall. Return the knight to the control room.
                if (!apply)
                    if (Unit* owner = me->GetCharmer())
                    {
                        owner->RemoveAurasDueToSpell(SPELL_EYE_FLIGHT_BOOST);
                        owner->RemoveAurasDueToSpell(SPELL_EYE_CONTROL);
                    }
            }

            void UpdateAI(uint32 diff) override
            {
                _events.Update(diff);

                while (uint32 eventId = _events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_MOVE_START:
                        {
                            DoCast(me, SPELL_EYE_FLIGHT_BOOST);

                            me->SetControlled(false, UNIT_STATE_ROOT);
                            if (Player* owner = me->GetCharmerOrOwnerPlayerOrPlayerItself())
                            {
                                for (uint8 i = 0; i < MAX_MOVE_TYPE; ++i)
                                    me->SetSpeedRate(UnitMoveType(i), owner->GetSpeedRate(UnitMoveType(i)));
                                Talk(TALK_MOVE_START, owner);
                            }
                            me->GetMotionMaster()->MovePath(me->GetEntry() * 100, false);
                            break;
                        }
                        default:
                            break;
                    }
                }
            }

            void MovementInform(uint32 movementType, uint32 pointId) override
            {
                if (movementType == WAYPOINT_MOTION_TYPE && pointId == POINT_EYE_MOVE_END - 1)
                {
                    me->SetSheath(SHEATH_STATE_MELEE);
                    me->RemoveAllAuras();

                    if (Player* owner = me->GetCharmerOrOwnerPlayerOrPlayerItself())
                    {
                        owner->RemoveAura(SPELL_EYE_FLIGHT_BOOST);
                        for (uint8 i = 0; i < MAX_MOVE_TYPE; ++i)
                            me->SetSpeedRate(UnitMoveType(i), owner->GetSpeedRate(UnitMoveType(i)));

                        Talk(TALK_CONTROL, owner);
                    }
                    me->SetDisableGravity(false);
                    DoCast(me, SPELL_EYE_FLIGHT);
                }

                if (movementType == POINT_MOTION_TYPE && pointId == POINT_EYE_FALL)
                {
                    me->SetDisableGravity(true);
                    me->SetControlled(true, UNIT_STATE_ROOT);
                    _events.ScheduleEvent(EVENT_MOVE_START, 5000);
                }
            }

        private:
            EventMap _events;
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new npc_eye_of_acherusAI(creature);
        }
};

/*######
## npc_death_knight_initiate
######*/

enum Spells_DKI
{
    SPELL_DUEL                  = 52996,
    //SPELL_DUEL_TRIGGERED        = 52990,
    SPELL_DUEL_VICTORY          = 52994,
    SPELL_DUEL_FLAG             = 52991,
    SPELL_GROVEL                = 7267,
};

enum Says_VBM
{
    SAY_DUEL                    = 0,
};

enum Misc_VBN
{
    QUEST_DEATH_CHALLENGE       = 12733,
    FACTION_HOSTILE             = 2068
};

class npc_death_knight_initiate : public CreatureScript
{
public:
    npc_death_knight_initiate() : CreatureScript("npc_death_knight_initiate") { }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        ClearGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF)
        {
            CloseGossipMenuFor(player);

            if (player->GetQuestStatus(QUEST_DEATH_CHALLENGE) != QUEST_STATUS_INCOMPLETE ||
                player->IsInCombat() || creature->IsInCombat() || player->HealthBelowPct(10) ||
                !creature->IsFullHealth() || player->GetGameObject(SPELL_DUEL_FLAG))
                return true;

            if (npc_death_knight_initiateAI* pInitiateAI = CAST_AI(npc_death_knight_initiate::npc_death_knight_initiateAI, creature->AI()))
            {
                if (pInitiateAI->m_bIsDuelInProgress)
                    return true;
            }

            creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
            creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_UNK_15);

            player->CastSpell(creature, SPELL_DUEL, false);
        }
        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (player->GetQuestStatus(QUEST_DEATH_CHALLENGE) == QUEST_STATUS_INCOMPLETE && creature->IsFullHealth())
        {
            if (player->HealthBelowPct(10))
                return true;

            if (player->IsInCombat() || creature->IsInCombat() || player->GetGameObject(SPELL_DUEL_FLAG))
                return true;

            AddGossipItemFor(player, Player::GetDefaultGossipMenuForSource(creature), 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
            SendGossipMenuFor(player, player->GetGossipTextId(creature), creature->GetGUID());
        }
        return true;
    }

    struct npc_death_knight_initiateAI : public AcherusInitiateAI
    {
        npc_death_knight_initiateAI(Creature* creature) : AcherusInitiateAI(creature)
        {
            Initialize();
        }

        void Initialize()
        {
            m_uiDuelerGUID.Clear();
            m_uiDuelTimer = 5000;
            m_bIsDuelInProgress = false;
            lose = false;
        }

        bool lose;
        ObjectGuid m_uiDuelerGUID;
        uint32 m_uiDuelTimer;
        bool m_bIsDuelInProgress;

        void EndChallenge(Player* player)
        {
            player->RemoveGameObject(SPELL_DUEL_FLAG, true);
            player->RemoveAurasDueToSpell(SPELL_ICY_TOUCH, me->GetGUID());
            player->RemoveAurasDueToSpell(SPELL_PLAGUE_STRIKE, me->GetGUID());
        }

        void Reset() override
        {
            if (!lose && !m_uiDuelerGUID.IsEmpty())
                if (Player* player = ObjectAccessor::GetPlayer(*me, m_uiDuelerGUID))
                    EndChallenge(player);

            Initialize();

            me->RestoreFaction();
            AcherusInitiateAI::Reset();
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_UNK_15);
        }

        void SpellHit(Unit* pCaster, const SpellInfo* pSpell) override
        {
            if (!m_bIsDuelInProgress && pSpell->Id == SPELL_DUEL && pCaster->IsPlayer())
            {
                m_uiDuelerGUID = pCaster->GetGUID();
                pCaster->CastSpell(pCaster, SPELL_DUEL_FLAG, true);
                Talk(SAY_DUEL, pCaster);
                m_bIsDuelInProgress = true;
            }
        }

        void DamageDealt(Unit* victim, uint32& damage, DamageEffectType /*damageType*/) override
        {
            // Let the surrender check run even if one hit crosses the threshold.
            if (m_bIsDuelInProgress && victim->GetGUID() == m_uiDuelerGUID && victim->GetHealth() && damage >= victim->GetHealth())
                damage = victim->GetHealth() - 1;
        }

        void DamageTaken(Unit* attacker, uint32& damage) override
        {
            if (!m_bIsDuelInProgress)
                return;

            // A ghoul or another guardian can land the last blow. The flag
            // and quest credit belong to the challenger in either case.
            Player* player = attacker ? attacker->GetAffectingPlayer() : nullptr;
            if (lose || !player || player->GetGUID() != m_uiDuelerGUID)
            {
                damage = 0;
                return;
            }

            if (damage < me->GetHealth())
                return;

            damage = 0;
            lose = true;
            EndChallenge(player);
            player->AttackStop();
            attacker->AttackStop();
            me->CastSpell(player, SPELL_DUEL_VICTORY, true);
            me->CastSpell(me, SPELL_GROVEL, true);
            me->RestoreFaction();
        }

        void UpdateAI(uint32 uiDiff) override
        {
            if (m_bIsDuelInProgress)
            {
                if (lose)
                {
                    if (!me->HasAura(SPELL_GROVEL))
                        EnterEvadeMode();
                    return;
                }

                Player* player = ObjectAccessor::GetPlayer(*me, m_uiDuelerGUID);
                if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 60.0f) ||
                    player->GetQuestStatus(QUEST_DEATH_CHALLENGE) != QUEST_STATUS_INCOMPLETE)
                {
                    EnterEvadeMode();
                    return;
                }

                if (player->HealthBelowPct(10))
                {
                    player->CastSpell(player, SPELL_GROVEL, true);
                    EnterEvadeMode();
                    return;
                }

                if (m_uiDuelTimer > uiDiff)
                {
                    m_uiDuelTimer -= uiDiff;
                    return;
                }

                if (m_uiDuelTimer)
                {
                    m_uiDuelTimer = 0;
                    me->setFaction(FACTION_HOSTILE);
                    AttackStart(player);
                }
            }

            AcherusInitiateAI::UpdateAI(uiDiff);
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_death_knight_initiateAI(creature);
    }
};

/*######
## npc_dark_rider_of_acherus
######*/

enum DarkRiderOfAcherus
{
    SAY_DARK_RIDER              = 0,
    SPELL_DESPAWN_HORSE         = 52267
};

class npc_dark_rider_of_acherus : public CreatureScript
{
    public:
        npc_dark_rider_of_acherus() : CreatureScript("npc_dark_rider_of_acherus") { }

        struct npc_dark_rider_of_acherusAI : public ScriptedAI
        {
            npc_dark_rider_of_acherusAI(Creature* creature) : ScriptedAI(creature)
            {
                Initialize();
            }

            void Initialize()
            {
                PhaseTimer = 4000;
                Phase = 0;
                Intro = false;
                TargetGUID.Clear();
            }

            void Reset() override
            {
                Initialize();
            }

            void UpdateAI(uint32 diff) override
            {
                if (!Intro || !TargetGUID)
                    return;

                if (PhaseTimer <= diff)
                {
                    switch (Phase)
                    {
                       case 0:
                            Talk(SAY_DARK_RIDER);
                            PhaseTimer = 5000;
                            Phase = 1;
                            break;
                        case 1:
                            if (Creature* target = ObjectAccessor::GetCreature(*me, TargetGUID))
                            {
                                DoCast(target, SPELL_DESPAWN_HORSE, true);
                                target->DespawnOrUnsummon(500);
                            }
                            PhaseTimer = 3000;
                            Phase = 2;
                            break;
                        case 2:
                            me->SetVisible(false);
                            PhaseTimer = 2000;
                            Phase = 3;
                            break;
                        case 3:
                            me->DespawnOrUnsummon();
                            break;
                        default:
                            break;
                    }
                }
                else
                    PhaseTimer -= diff;
            }

            void InitDespawnHorse(Unit* who)
            {
                if (!who)
                    return;

                TargetGUID = who->GetGUID();
                me->SetWalk(true);
                me->SetSpeedRate(MOVE_RUN, 0.4f);
                me->GetMotionMaster()->MoveChase(who);
                me->SetTarget(TargetGUID);
                Intro = true;
            }

        private:
            uint32 PhaseTimer;
            uint32 Phase;
            bool Intro;
            ObjectGuid TargetGUID;
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new npc_dark_rider_of_acherusAI(creature);
        }
};

/*######
## npc_salanar_the_horseman
######*/

enum SalanarTheHorseman
{
    GOSSIP_SALANAR_MENU                = 9739,
    GOSSIP_SALANAR_OPTION              = 0,
    SALANAR_SAY                        = 0,
    QUEST_INTO_REALM_OF_SHADOWS        = 12687,
    NPC_DARK_RIDER_OF_ACHERUS          = 28654,
    NPC_SALANAR_IN_REALM_OF_SHADOWS    = 28788,
    NPC_DARK_RIDER_IN_REALM_OF_SHADOWS = 28768,
    NPC_ACHERUS_DEATHCHARGER           = 28782,
    SPELL_EFFECT_STOLEN_HORSE          = 52263,
    SPELL_DELIVER_STOLEN_HORSE         = 52264,
    SPELL_CALL_DARK_RIDER              = 52266,
    SPELL_UNBOUND_CHARGER              = 52280,
    SPELL_REALM_OF_SHADOWS             = 52693
};

class npc_salanar_the_horseman : public CreatureScript
{
public:
    npc_salanar_the_horseman() : CreatureScript("npc_salanar_the_horseman") { }

    struct npc_salanar_the_horsemanAI : public ScriptedAI
    {
        npc_salanar_the_horsemanAI(Creature* creature) : ScriptedAI(creature) { }

        void sGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
        {
            if (menuId == GOSSIP_SALANAR_MENU && gossipListId == GOSSIP_SALANAR_OPTION &&
                player->GetQuestStatus(QUEST_INTO_REALM_OF_SHADOWS) == QUEST_STATUS_INCOMPLETE)
            {
                player->CastSpell(player, SPELL_REALM_OF_SHADOWS, true);
                player->PlayerTalkClass->SendCloseGossip();
            }
        }

        void SpellHit(Unit* caster, SpellInfo const* spell) override
        {
            if (spell->Id != SPELL_DELIVER_STOLEN_HORSE || !caster->IsVehicle())
                return;

            Unit* rider = caster->GetCharmer();
            if (!rider || !rider->HasAura(SPELL_EFFECT_STOLEN_HORSE))
                return;

            // The control aura lives on the mount, the timer on the player.
            rider->ExitVehicle();
            rider->RemoveAurasDueToSpell(SPELL_EFFECT_STOLEN_HORSE);
            caster->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
            caster->setFaction(35);
            _horse = caster->GetGUID();
            DoCast(caster, SPELL_CALL_DARK_RIDER, true);
            _horse.Clear();
        }

        void JustSummoned(Creature* summon) override
        {
            if (summon->GetEntry() == NPC_DARK_RIDER_OF_ACHERUS)
                if (Creature* horse = ObjectAccessor::GetCreature(*me, _horse))
                    ENSURE_AI(npc_dark_rider_of_acherus::npc_dark_rider_of_acherusAI, summon->AI())->InitDespawnHorse(horse);
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (me->GetEntry() != NPC_SALANAR_IN_REALM_OF_SHADOWS || who->GetEntry() != NPC_ACHERUS_DEATHCHARGER ||
                !me->IsWithinDistInMap(who, 10.0f) || !who->GetCharmer())
                return;

            // Horseman's Call summons a personal Salanar. Other riders in
            // Death's Breach must still deliver their own chargers.
            Player* player = who->GetCharmer()->ToPlayer();
            if (!player || !me->IsSummon() || me->ToTempSummon()->GetSummonerGUID() != player->GetGUID() ||
                player->GetQuestStatus(QUEST_INTO_REALM_OF_SHADOWS) != QUEST_STATUS_INCOMPLETE)
                return;

            Talk(SALANAR_SAY, player);
            player->ExitVehicle();
            player->RemoveAurasDueToSpell(SPELL_UNBOUND_CHARGER);
            player->AreaExploredOrEventHappens(QUEST_INTO_REALM_OF_SHADOWS);
            me->DespawnOrUnsummon(5000);
        }

    private:
        ObjectGuid _horse;
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_salanar_the_horsemanAI(creature);
    }
};

// The charger owns its rider through combat and evade. A nearest-creature
// lookup at death could unlock a different horse or none after a long pull.
struct npc_acherus_deathcharger : public VehicleAI
{
    explicit npc_acherus_deathcharger(Creature* creature) : VehicleAI(creature) { }

    void JustRespawned() override
    {
        _rider.Clear();
        _availableTime = 0;
        me->RestoreFaction();
        me->SetReactState(REACT_PASSIVE);
        Lock();
    }

    void Lock()
    {
        me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
    }

    void UpdateAI(uint32 diff) override
    {
        VehicleAI::UpdateAI(diff);
        if (_availableTime)
        {
            if (!me->GetCharmer())
            {
                if (_availableTime <= diff)
                    me->DespawnOrUnsummon();
                else
                    _availableTime -= diff;
            }
            return;
        }

        if (!_rider.IsEmpty())
            return;

        if (Creature* rider = me->SummonCreature(NPC_DARK_RIDER_IN_REALM_OF_SHADOWS, *me, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 30000))
        {
            _rider = rider->GetGUID();
            rider->EnterVehicle(me, 0);
        }
    }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        if (passenger->IsPlayer())
        {
            if (!apply)
            {
                Lock();
                me->DespawnOrUnsummon(500);
            }
        }
        else
            Lock();
    }

    void SummonedCreatureDies(Creature* summon, Unit* killer) override
    {
        if (summon->GetGUID() != _rider)
            return;

        if (!killer || !killer->GetAffectingPlayer())
        {
            _rider.Clear();
            return;
        }

        _availableTime = 60000;
        me->StopMoving();
        me->GetMotionMaster()->MoveIdle();
        me->setFaction(2096);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
    }

private:
    ObjectGuid _rider;
    uint32 _availableTime = 0;
};

struct npc_ros_dark_rider : public ScriptedAI
{
    explicit npc_ros_dark_rider(Creature* creature) : ScriptedAI(creature) { }

    void EnterCombat(Unit* /*who*/) override
    {
        me->ExitVehicle();
    }

    void JustReachedHome() override
    {
        if (TempSummon* rider = me->ToTempSummon())
            if (Unit* mount = rider->GetSummoner())
                if (mount->GetEntry() == NPC_ACHERUS_DEATHCHARGER && !me->GetVehicle())
                    me->EnterVehicle(mount, 0);
    }
};

enum GiftOfTheHarvester
{
    QUEST_GIFT_THAT_KEEPS_ON_GIVING = 12698,
    NPC_SCARLET_GHOUL               = 28845,
    NPC_SCARLET_GHOST               = 28846,
    SPELL_GHOUL_EMERGE              = 50142,
    SPELL_GHOUL_SUBMERGE            = 26234,
    SPELL_SCARLET_GHOUL_CREDIT      = 52517,
    SAY_GHOUL_BIRTH                 = 0,
    SAY_GOTHIK_PIT                  = 0,
    POINT_GHOUL_PIT                 = 1
};

struct npc_scarlet_ghoul : public ScriptedAI
{
    explicit npc_scarlet_ghoul(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* owner) override
    {
        // The guardian defaults to aggressive. Chasing every miner in the
        // mine leaves the player with five summons but none to turn in.
        me->SetReactState(REACT_PASSIVE);
        me->CastSpell(me, SPELL_GHOUL_EMERGE, true);
        Talk(SAY_GHOUL_BIRTH, owner);
        _angle = frand(0.0f, float(2 * M_PI));
    }

    void AttackStart(Unit* target) override
    {
        if (!_delivered && target && target->GetEntry() == NPC_SCARLET_GHOST)
            ScriptedAI::AttackStart(target);
    }

    void OwnerAttackedBy(Unit* attacker) override
    {
        if (!me->GetVictim())
            AttackStart(attacker);
    }

    bool Deliver(Player* player)
    {
        if (_delivered)
            return false;

        _delivered = true;
        me->CombatStop(true);
        me->GetMotionMaster()->Clear();
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
        me->CastSpell(player, SPELL_SCARLET_GHOUL_CREDIT, true);
        _timer = 2000;
        return true;
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == POINT_MOTION_TYPE && pointId == POINT_GHOUL_PIT)
        {
            me->CastSpell(me, SPELL_GHOUL_SUBMERGE, true);
            me->DespawnOrUnsummon(1500);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        if (_delivered)
        {
            if (_timer)
            {
                _timer = 0;
                me->GetMotionMaster()->MovePoint(POINT_GHOUL_PIT, 2364.8f, -5776.1f, 151.4f);
                me->DespawnOrUnsummon(12000); // Fallback if the path is obstructed.
            }
            return;
        }

        _timer = 500;
        Player* player = me->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!player || player->GetQuestStatus(QUEST_GIFT_THAT_KEEPS_ON_GIVING) != QUEST_STATUS_INCOMPLETE)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (Unit* victim = me->GetVictim())
        {
            if (victim->IsAlive() && victim->GetEntry() == NPC_SCARLET_GHOST && me->IsWithinDistInMap(player, 20.0f))
            {
                DoMeleeAttackIfReady();
                return;
            }
            me->AttackStop();
        }

        if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
            me->GetMotionMaster()->MoveFollow(player, PET_FOLLOW_DIST, _angle);
    }

private:
    uint32 _timer = 1000;
    float _angle = 0.0f;
    bool _delivered = false;
};

struct npc_dkc1_gothik : public ScriptedAI
{
    explicit npc_dkc1_gothik(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* who) override
    {
        if (who->GetEntry() != NPC_SCARLET_GHOUL || !who->IsAlive() || !me->IsWithinDistInMap(who, 10.0f))
            return;

        Player* owner = who->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!owner || owner->GetQuestStatus(QUEST_GIFT_THAT_KEEPS_ON_GIVING) != QUEST_STATUS_INCOMPLETE)
            return;

        if (npc_scarlet_ghoul* ghoul = CAST_AI(npc_scarlet_ghoul, who->GetAI()))
            if (ghoul->Deliver(owner) && !_orderTimer)
            {
                Talk(SAY_GOTHIK_PIT, owner);
                _orderTimer = 5000;
            }
    }

    void UpdateAI(uint32 diff) override
    {
        _orderTimer = diff < _orderTimer ? _orderTimer - diff : 0;
    }

private:
    uint32 _orderTimer = 0;
};

/*####
## npc_scarlet_miner_cart
####*/

enum ScarletMinerCart
{
    SPELL_CART_CHECK        = 54173,
    SPELL_SUMMON_CART       = 52463,
    SPELL_SUMMON_MINER      = 52464,
    SPELL_CART_DRAG         = 52465,

    NPC_MINER               = 28841
};

class npc_scarlet_miner_cart : public CreatureScript
{
    public:
        npc_scarlet_miner_cart() : CreatureScript("npc_scarlet_miner_cart") { }

        struct npc_scarlet_miner_cartAI : public PassiveAI
        {
            npc_scarlet_miner_cartAI(Creature* creature) : PassiveAI(creature)
            {
                me->SetDisplayId(me->GetCreatureTemplate()->Modelid1); // Modelid2 is a horse.
            }

            void JustSummoned(Creature* summon) override
            {
                if (summon->GetEntry() == NPC_MINER)
                {
                    _minerGUID = summon->GetGUID();
                    summon->AI()->SetGUID(_playerGUID);
                }
            }

            void SummonedCreatureDespawn(Creature* summon) override
            {
                if (summon->GetEntry() == NPC_MINER)
                    _minerGUID.Clear();
            }

            void DoAction(int32 /*param*/) override
            {
                if (Creature* miner = ObjectAccessor::GetCreature(*me, _minerGUID))
                {
                    me->SetWalk(false);

                    // Not 100% correct, but movement is smooth. Sometimes miner walks faster
                    // than normal, this speed is fast enough to keep up at those times.
                    me->SetSpeedRate(MOVE_RUN, 1.25f);

                    me->GetMotionMaster()->MoveFollow(miner, 1.0f, 0);
                }
            }

            void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
            {
                if (apply)
                {
                    _playerGUID = who->GetGUID();
                    me->CastSpell((Unit*)NULL, SPELL_SUMMON_MINER, true);
                }
                else
                {
                    _playerGUID.Clear();
                    if (Creature* miner = ObjectAccessor::GetCreature(*me, _minerGUID))
                        miner->DespawnOrUnsummon();
                }
            }

        private:
            ObjectGuid _minerGUID;
            ObjectGuid _playerGUID;
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new npc_scarlet_miner_cartAI(creature);
        }
};

/*####
## npc_scarlet_miner
####*/

enum Says_SM
{
    SAY_SCARLET_MINER_0         = 0,
    SAY_SCARLET_MINER_1         = 1
};

class npc_scarlet_miner : public CreatureScript
{
    public:
        npc_scarlet_miner() : CreatureScript("npc_scarlet_miner") { }

        struct npc_scarlet_minerAI : public npc_escortAI
        {
            npc_scarlet_minerAI(Creature* creature) : npc_escortAI(creature)
            {
                Initialize();
                me->SetReactState(REACT_PASSIVE);
            }

            void Initialize()
            {
                carGUID.Clear();
                IntroTimer = 0;
                IntroPhase = 0;
            }

            uint32 IntroTimer;
            uint32 IntroPhase;
            ObjectGuid carGUID;

            void Reset() override
            {
                Initialize();
            }

            void IsSummonedBy(Unit* summoner) override
            {
                carGUID = summoner->GetGUID();
            }

            void InitWaypoint()
            {
                // Escort callbacks use zero-based node indices. The run flag
                // is copied into each waypoint when the route is built.
                AddWaypoint(0, 2389.03f,     -5902.74f,     109.014f, 5000);
                SetRun();
                AddWaypoint(1, 2341.812012f, -5900.484863f, 102.619743f);
                AddWaypoint(2, 2306.561279f, -5901.738281f, 91.792419f);
                AddWaypoint(3, 2300.098389f, -5912.618652f, 86.014885f);
                AddWaypoint(4, 2294.142090f, -5927.274414f, 75.316849f);
                AddWaypoint(5, 2286.984375f, -5944.955566f, 63.714966f);
                AddWaypoint(6, 2280.001709f, -5961.186035f, 54.228283f);
                AddWaypoint(7, 2259.389648f, -5974.197754f, 42.359348f);
                AddWaypoint(8, 2242.882812f, -5984.642578f, 32.827850f);
                AddWaypoint(9, 2217.265625f, -6028.959473f, 7.675705f);
                AddWaypoint(10, 2202.595947f, -6061.325684f, 5.882018f);
                AddWaypoint(11, 2188.974609f, -6080.866699f, 3.370027f);

                if (urand(0, 1))
                {
                    AddWaypoint(12, 2176.483887f, -6110.407227f, 1.855181f);
                    AddWaypoint(13, 2172.516602f, -6146.752441f, 1.074235f);
                    AddWaypoint(14, 2138.918457f, -6158.920898f, 1.342926f);
                    AddWaypoint(15, 2129.866699f, -6174.107910f, 4.380779f);
                    AddWaypoint(16, 2117.709473f, -6193.830078f, 13.3542f, 10000);
                }
                else
                {
                    AddWaypoint(12, 2184.190186f, -6166.447266f, 0.968877f);
                    AddWaypoint(13, 2234.265625f, -6163.741211f, 0.916021f);
                    AddWaypoint(14, 2268.071777f, -6158.750977f, 1.822252f);
                    AddWaypoint(15, 2270.028320f, -6176.505859f, 6.340538f);
                    AddWaypoint(16, 2271.739014f, -6195.401855f, 13.3542f, 10000);
                }
            }

            void SetGUID(ObjectGuid guid, int32 /*id = 0*/) override
            {
                InitWaypoint();
                Start(false, true, guid);
                SetDespawnAtFar(false);
            }

            void WaypointReached(uint32 waypointId) override
            {
                switch (waypointId)
                {
                    case 0:
                        if (Unit* car = ObjectAccessor::GetCreature(*me, carGUID))
                            me->SetFacingToObject(car);
                        Talk(SAY_SCARLET_MINER_0);
                        IntroTimer = 4000;
                        IntroPhase = 1;
                        break;
                    case 16:
                        if (Unit* car = ObjectAccessor::GetCreature(*me, carGUID))
                        {
                            me->SetFacingToObject(car);
                            car->GetMotionMaster()->Clear();
                            car->GetMotionMaster()->MovePoint(1, *me, false);
                            car->RemoveAura(SPELL_CART_DRAG);
                        }
                        Talk(SAY_SCARLET_MINER_1);
                        break;
                    default:
                        break;
                }
            }

            void UpdateAI(uint32 diff) override
            {
                if (IntroPhase)
                {
                    if (IntroTimer <= diff)
                    {
                        if (IntroPhase == 1)
                        {
                            if (Creature* car = ObjectAccessor::GetCreature(*me, carGUID))
                                DoCast(car, SPELL_CART_DRAG);
                            IntroTimer = 800;
                            IntroPhase = 2;
                        }
                        else
                        {
                            if (Creature* car = ObjectAccessor::GetCreature(*me, carGUID))
                                car->AI()->DoAction(0);
                            IntroPhase = 0;
                        }
                    }
                    else
                        IntroTimer -= diff;
                }
                npc_escortAI::UpdateAI(diff);
            }
        };

        CreatureAI* GetAI(Creature* creature) const override
        {
            return new npc_scarlet_minerAI(creature);
        }
};

enum LightPoint
{
    QUEST_MASSACRE_AT_LIGHTS_POINT = 12701,
    NPC_SCARLET_FLEET_DEFENDER     = 28834,
    NPC_SCARLET_LAND_CANNON        = 28850,
    SPELL_CANNONBALL               = 52539
};

// Each ship has three usable guns. Defenders rush the occupied gun from
// its own pier, so both routes have enough targets even with other players
// clearing the beach. Unmanned guns do not spawn attackers.
struct npc_lights_point_cannon : public VehicleAI
{
    explicit npc_lights_point_cannon(Creature* creature) : VehicleAI(creature), _defenders(creature) { }

    void PassengerBoarded(Unit* passenger, int8 /*seat*/, bool apply) override
    {
        if (!passenger->IsPlayer())
            return;

        if (apply)
            _waveTimer = 5000;
        else
        {
            _waveTimer = 0;
            _defenders.DespawnAll();
        }
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        // Corpses waiting to despawn must not block the next group.
        _defenders.Despawn(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _defenders.Despawn(summon);
    }

    void UpdateAI(uint32 diff) override
    {
        VehicleAI::UpdateAI(diff);
        if (!_waveTimer)
            return;

        if (_waveTimer > diff)
        {
            _waveTimer -= diff;
            return;
        }

        Player* gunner = me->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!gunner || gunner->GetQuestStatus(QUEST_MASSACRE_AT_LIGHTS_POINT) != QUEST_STATUS_INCOMPLETE)
        {
            _waveTimer = 0;
            return;
        }

        _waveTimer = 6000;
        if (Creature* cannon = me->FindNearestCreature(NPC_SCARLET_LAND_CANNON, 100.0f))
            cannon->CastSpell(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), SPELL_CANNONBALL, false);

        Position const pier = me->GetPositionX() < 2180.0f
            ? Position(2138.9f, -6158.9f, 1.34f, 4.2f)
            : Position(2268.1f, -6158.8f, 1.82f, 4.7f);
        for (uint8 i = 0; i < 7 && _defenders.size() < 21; ++i)
        {
            Position spawn = pier;
            me->MovePosition(spawn, frand(0.0f, 3.0f), frand(0.0f, float(2 * M_PI)));
            if (Creature* defender = me->SummonCreature(NPC_SCARLET_FLEET_DEFENDER, spawn, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 45000))
            {
                _defenders.Summon(defender);
                defender->AI()->AttackStart(me);
            }
        }
    }

private:
    SummonList _defenders;
    uint32 _waveTimer = 0;
};

void AddSC_the_scarlet_enclave_c1()
{
    RegisterSpellScript(spell_acherus_initiate_death_coil);
    new npc_unworthy_initiate();
    new npc_unworthy_initiate_anchor();
    new go_acherus_soul_prison();
    new npc_eye_of_acherus();
    new npc_death_knight_initiate();
    new npc_salanar_the_horseman();
    new npc_dark_rider_of_acherus();
    RegisterCreatureAI(npc_acherus_deathcharger);
    RegisterCreatureAI(npc_ros_dark_rider);
    RegisterCreatureAI(npc_dkc1_gothik);
    RegisterCreatureAI(npc_scarlet_ghoul);
    new npc_scarlet_miner();
    new npc_scarlet_miner_cart();
    RegisterCreatureAI(npc_lights_point_cannon);
}
