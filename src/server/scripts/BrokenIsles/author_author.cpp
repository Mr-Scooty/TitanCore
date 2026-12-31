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

#include "legion_intro.h"
#include "dalaran_dialogue.h"
#include "Conversation.h"
#include "EventMap.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "PhasingHandler.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"

using namespace LegionIntro;

namespace
{
    enum Ritual : uint32
    {
        NPC_ARCHMAGE_MODERA     = 114099,
        NPC_ALODI               = 114204,
        CREDIT_ALODI            = 114097,
        SPELL_SUMMON_ALODI      = 227167,
        SAY_FIRST_GUARDIAN      = 122960,
        CONVERSATION_ALODI      = 3780,
        SAY_GATHER_STRENGTH     = 123010
    };

    Position const ModeraHome = { -11110.75f, -2015.321f, 747.456f, 5.184176f };
    Position const ModeraPlace = { -11109.60f, -2022.00f, 747.456f, 5.21f };
    Position const AlodiSpawn = { -11102.40f, -2031.45f, 747.131f, 2.55f };
    Position const AlodiPlace = { -11106.80f, -2028.32f, 747.237f, 2.55f };
}

// Khadgar looks to his right, beyond the ring of mages. Keep the
// original summon spell's personal visibility, cast visual and duration.
class spell_dalaran_summon_alodi : public SpellScript
{
    PrepareSpellScript(spell_dalaran_summon_alodi);

    void SetDestination(SpellDestination& dest)
    {
        dest.Relocate(AlodiSpawn);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_dalaran_summon_alodi::SetDestination, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
    }
};

struct npc_khadgar_ritual : public PassiveAI
{
    explicit npc_khadgar_ritual(Creature* creature) : PassiveAI(creature) { }

    enum Events
    {
        EVENT_ARRIVAL = 1,
        EVENT_QUESTION,
        EVENT_LEAVE,
        EVENT_RETURN
    };

    void IsSummonedBy(Unit* summoner) override
    {
        me->SetUInt32Value(UNIT_NPC_FLAGS, 0);
        Player* player = summoner->ToPlayer();
        Aura* aura = summoner->GetAura(SPELL_ALODI_RITUAL);
        if (!player || !aura)
        {
            me->DespawnOrUnsummon();
            return;
        }

        _cast = aura->GetCastGUID();
        TempSummon* modera = player->SummonCreature(NPC_ARCHMAGE_MODERA, ModeraHome, TEMPSUMMON_TIMED_DESPAWN, 95000, 0, true);
        if (!modera)
        {
            Finish(player);
            return;
        }

        _modera = modera->GetGUID();
        modera->SetWalk(true);
        modera->GetMotionMaster()->MovePoint(1, ModeraPlace, false);
        me->SetFacingTo(me->GetAngle(&AlodiSpawn));
        SpeakTo(player, me, SAY_FIRST_GUARDIAN);
        me->CastSpell(nullptr, SPELL_SUMMON_ALODI, false, nullptr, nullptr, player->GetGUID());
        _events.ScheduleEvent(EVENT_ARRIVAL, 3500);
    }

    void UpdateAI(uint32 diff) override
    {
        Player* player = ObjectAccessor::GetPlayer(*me, me->ToTempSummon()->GetSummonerGUID());
        Aura* aura = player ? player->GetAura(SPELL_ALODI_RITUAL) : nullptr;
        Creature* modera = ObjectAccessor::GetCreature(*me, _modera);
        if (!aura || aura->GetCastGUID() != _cast || !modera || !player->IsAlive() ||
            !player->IsWithinDistInMap(me, 35.0f) || player->GetQuestStatus(QUEST_AUTHOR_AUTHOR) != QUEST_STATUS_INCOMPLETE)
        {
            Finish(player);
            return;
        }

        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case EVENT_ARRIVAL:
            {
                // Other players may be performing the ritual at the same time.
                std::list<Creature*> spirits;
                me->GetCreatureListWithEntryInGrid(spirits, NPC_ALODI, 20.0f);
                for (Creature* spirit : spirits)
                    if (spirit->IsSummon() && spirit->ToTempSummon()->GetSummonerGUID() == player->GetGUID())
                    {
                        _alodi = spirit->GetGUID();
                        spirit->SetWalk(true);
                        spirit->GetMotionMaster()->MovePoint(1, AlodiPlace, false);
                        _events.ScheduleEvent(EVENT_QUESTION, 3400);
                        return;
                    }

                Finish(player);
                break;
            }
            case EVENT_QUESTION:
            {
                Creature* spirit = ObjectAccessor::GetCreature(*me, _alodi);
                if (!spirit)
                {
                    Finish(player);
                    break;
                }

                modera->SetFacingToObject(spirit);
                spirit->SetFacingToObject(me);
                Conversation* dialogue = Conversation::CreateConversation(CONVERSATION_ALODI, player, me->GetPosition(), { player->GetGUID() });
                if (!dialogue)
                {
                    Finish(player);
                    break;
                }

                _dialogue = dialogue->GetGUID();
                dialogue->AddActor(me->GetGUID(), 0);
                dialogue->AddActor(_alodi, 1);
                dialogue->AddActor(_modera, 2);
                _events.ScheduleEvent(EVENT_LEAVE, dialogue->GetDuration());
                break;
            }
            case EVENT_LEAVE:
                if (Creature* spirit = ObjectAccessor::GetCreature(*me, _alodi))
                {
                    spirit->DespawnOrUnsummon();
                    modera->GetMotionMaster()->MovePoint(2, ModeraHome, false);
                    _events.ScheduleEvent(EVENT_RETURN, 3300);
                }
                else
                    Finish(player);
                break;
            case EVENT_RETURN:
                SpeakTo(player, me, SAY_GATHER_STRENGTH);
                player->KilledMonsterCredit(CREDIT_ALODI);
                Finish(player);
                break;
            default:
                break;
        }
    }

private:
    void Finish(Player* player)
    {
        if (Conversation* dialogue = ObjectAccessor::GetConversation(*me, _dialogue))
            dialogue->Remove();
        if (Creature* spirit = ObjectAccessor::GetCreature(*me, _alodi))
            spirit->DespawnOrUnsummon();
        if (Creature* modera = ObjectAccessor::GetCreature(*me, _modera))
            modera->DespawnOrUnsummon();

        if (player)
        {
            if (Aura* aura = player->GetAura(SPELL_ALODI_RITUAL))
                if (aura->GetCastGUID() == _cast)
                    aura->Remove();

            PhasingHandler::OnConditionChange(player);
        }
        me->DespawnOrUnsummon();
    }

    EventMap _events;
    ObjectGuid _cast;
    ObjectGuid _modera;
    ObjectGuid _alodi;
    ObjectGuid _dialogue;
};

CreatureAI* LegionIntro::CreateKhadgarRitualAI(Creature* creature)
{
    return new npc_khadgar_ritual(creature);
}

void LegionIntro::StartAlodiRitual(Player* player, Creature* khadgar)
{
    player->Dismount();
    player->CastSpell(player, SPELL_ALODI_RITUAL, true);
    Aura* aura = player->GetAura(SPELL_ALODI_RITUAL);
    if (!aura)
        return;

    // Restore the public actors even if the private grid unloads.
    aura->SetMaxDuration(96000);
    aura->SetDuration(96000);
    PhasingHandler::OnConditionChange(player);
    if (!player->SummonCreature(khadgar->GetEntry(), khadgar->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 95000, 0, true))
    {
        aura->Remove();
        PhasingHandler::OnConditionChange(player);
    }
}

void AddSC_author_author()
{
    RegisterSpellScript(spell_dalaran_summon_alodi);
}
