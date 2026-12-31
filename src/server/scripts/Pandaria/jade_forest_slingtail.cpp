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
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "Vehicle.h"

using namespace JadeForest;

namespace
{
    enum Quests
    {
        QUEST_FREEING_OUR_BROTHERS = 29559,
        QUEST_KUNG_DIN             = 29759
    };

    enum Creatures
    {
        NPC_JINYU_PRISONER     = 55201,
        NPC_ALLIANCE_PRISONER  = 55490,
        NPC_KUNG_DIN           = 59037
    };

    enum Spells
    {
        SPELL_POUNCE           = 116481,
        SPELL_MAKE_VEHICLE     = 116480,
        SPELL_RIDE_PLAYER      = 116489,
        SPELL_RAVAGE           = 116487,
        SPELL_FIGHT_FOR_LIFE   = 116504
    };

    Creature* Prisoner(GameObject* cage)
    {
        if (!cage || cage->GetEntry() != 209586 || cage->getLootState() != GO_READY)
            return nullptr;

        for (uint32 entry : { NPC_JINYU_PRISONER, NPC_ALLIANCE_PRISONER })
            if (Creature* captive = cage->FindNearestCreature(entry, 2.0f))
                if (captive->GetStandState() == UNIT_STAND_STATE_SIT)
                    return captive;

        return nullptr;
    }
}

// The item casts Opening. Let the core check the lock, consume the key and
// animate the cage. Its area effect must not free a second nearby prisoner.
class spell_jade_bamboo_key : public SpellScript
{
    PrepareSpellScript(spell_jade_bamboo_key);

    SpellCastResult CheckCage()
    {
        return Needs(GetCaster()->ToPlayer(), QUEST_FREEING_OUR_BROTHERS) && Prisoner(GetExplTargetGObj()) ?
            SPELL_CAST_OK : SPELL_FAILED_BAD_TARGETS;
    }

    void Release(SpellEffIndex /*index*/)
    {
        Player* player = GetCaster()->ToPlayer();
        Creature* captive = Prisoner(GetHitGObj());
        if (!Needs(player, QUEST_FREEING_OUR_BROTHERS) || !captive)
            return;

        captive->SetStandState(UNIT_STAND_STATE_STAND);
        Talk(player, captive, captive->GetEntry() == NPC_JINYU_PRISONER ? urand(53948, 53952) : urand(53953, 53957));
        captive->SetWalk(false);
        captive->DespawnOrUnsummon(6000);
        After(player, 1200, [guid = captive->GetGUID()](Player* owner)
        {
            if (Creature* prisoner = ObjectAccessor::GetCreature(*owner, guid))
                prisoner->GetMotionMaster()->MovePoint(1, prisoner->GetNearPosition(18.0f, 0.0f));
        });
        player->KilledMonsterCredit(NPC_JINYU_PRISONER);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_bamboo_key::CheckCage);
        OnEffectHitTarget += SpellEffectFn(spell_jade_bamboo_key::Release, EFFECT_0, SPELL_EFFECT_OPEN_LOCK);
    }
};

struct npc_jade_kung_din : public ScriptedAI
{
    explicit npc_jade_kung_din(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        ReleaseVictim();
        _events.Reset();
    }

    void EnterCombat(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_POUNCE, 4200);
    }

    void JustDied(Unit* /*killer*/) override
    {
        ReleaseVictim();
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_victim.IsEmpty())
        {
            Player* player = ObjectAccessor::GetPlayer(*me, _victim);
            if (!Needs(player, QUEST_KUNG_DIN) || !player->IsAlive())
            {
                ReleaseVictim();
                _events.Reset();
                EnterEvadeMode();
                return;
            }
        }
        else if (!UpdateVictim())
            return;

        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case EVENT_POUNCE:
            {
                Player* player = me->GetVictim() ? me->GetVictim()->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
                if (!Needs(player, QUEST_KUNG_DIN) || !player->IsAlive() || player->GetVehicle() || player->GetVehicleKit() ||
                    !me->IsWithinDistInMap(player, 12.0f))
                {
                    _events.ScheduleEvent(EVENT_POUNCE, 3000);
                    break;
                }

                _victim = player->GetGUID();
                me->StopMoving();
                DoCast(player, SPELL_POUNCE, true);
                if (!player->HasAura(SPELL_MAKE_VEHICLE, me->GetGUID()))
                    DoCast(player, SPELL_MAKE_VEHICLE, true);
                _events.ScheduleEvent(EVENT_GRAB, 150);
                break;
            }
            case EVENT_GRAB:
                if (Player* player = ObjectAccessor::GetPlayer(*me, _victim))
                    if (player->HasAura(SPELL_MAKE_VEHICLE, me->GetGUID()) && player->GetVehicleKit())
                        DoCast(player, SPELL_RIDE_PLAYER, true);
                _events.ScheduleEvent(EVENT_RAVAGE, 350);
                break;
            case EVENT_RAVAGE:
                if (Player* player = ObjectAccessor::GetPlayer(*me, _victim))
                    if (me->GetVehicleBase() == player)
                    {
                        Trinity::BroadcastTextBuilder warning(me, CHAT_MSG_RAID_BOSS_EMOTE, 59814, me->getGender(), player);
                        Trinity::LocalizedPacketDo<Trinity::BroadcastTextBuilder> send(warning);
                        send(player);
                        DoCastSelf(SPELL_RAVAGE, true);
                        DoCastSelf(SPELL_FIGHT_FOR_LIFE, true);
                        _events.ScheduleEvent(EVENT_RELEASE, 5600);
                        break;
                    }
                // A dismount or a failed boarding must not leave the victim stunned.
                [[fallthrough]];
            case EVENT_RELEASE:
                ReleaseVictim();
                if (Unit* victim = me->GetVictim())
                    me->GetMotionMaster()->MoveChase(victim);
                _events.ScheduleEvent(EVENT_POUNCE, 12000);
                break;
            default:
                break;
        }

        if (_victim.IsEmpty())
            DoMeleeAttackIfReady();
    }

private:
    void ReleaseVictim()
    {
        if (_victim.IsEmpty())
            return;

        me->RemoveAurasDueToSpell(SPELL_RAVAGE);
        if (Player* player = ObjectAccessor::GetPlayer(*me, _victim))
        {
            player->RemoveAurasDueToSpell(SPELL_FIGHT_FOR_LIFE, me->GetGUID());
            player->RemoveAurasDueToSpell(SPELL_RIDE_PLAYER, me->GetGUID());
            player->RemoveAurasDueToSpell(SPELL_MAKE_VEHICLE, me->GetGUID());
        }
        _victim.Clear();
    }

    enum Events
    {
        EVENT_POUNCE = 1,
        EVENT_GRAB,
        EVENT_RAVAGE,
        EVENT_RELEASE
    };

    EventMap _events;
    ObjectGuid _victim;
};

class spell_jade_fight_for_your_life : public SpellScript
{
    PrepareSpellScript(spell_jade_fight_for_your_life);

    SpellCastResult CheckAttacker()
    {
        Player* player = GetCaster()->ToPlayer();
        if (Needs(player, QUEST_KUNG_DIN) && player->GetVehicleKit())
            if (Unit* attacker = player->GetVehicleKit()->GetPassenger(0))
                if (attacker->GetEntry() == NPC_KUNG_DIN && player->HasAura(SPELL_FIGHT_FOR_LIFE, attacker->GetGUID()))
                    return SPELL_CAST_OK;
        return SPELL_FAILED_BAD_TARGETS;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_jade_fight_for_your_life::CheckAttacker);
    }
};

void AddSC_jade_forest_slingtail()
{
    RegisterSpellScript(spell_jade_bamboo_key);
    RegisterCreatureAI(npc_jade_kung_din);
    RegisterSpellScript(spell_jade_fight_for_your_life);
}
