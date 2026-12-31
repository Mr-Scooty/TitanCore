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
#include "MoveSpline.h"
#include "PassiveAI.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

using namespace JadeForest;

namespace
{
    enum FamilyTree
    {
        QUEST_MILE_IN_MY_SHOES      = 31132,
        QUEST_PEERING_INTO_THE_PAST = 31152,
        QUEST_FAMILY_TREE           = 31167,
        NPC_TRAVELLING_CHO          = 63290,
        NPC_CHO_AT_THE_CIRCLE       = 63307,
        CREDIT_CHO_ESCORT           = 63305,
        SPELL_RIDE_FROM_CAVE        = 123464,
        SPELL_SUMMON_CHO            = 123630,
        SPELL_IGNITING              = 123729,
        MOUNT_DRAGON_TURTLE         = 42250
    };

    Position const ToCircleOfStone[] =
    {
        { 2067.9f, -701.1f, 354.6f }, { 2087.0f, -684.0f, 354.6f },
        { 2090.0f, -678.0f, 356.4f }, { 2090.0f, -672.0f, 360.2f },
        { 2096.0f, -666.0f, 363.5f }, { 2102.0f, -660.0f, 364.3f },
        { 2123.0f, -639.0f, 375.4f }, { 2132.0f, -624.0f, 384.7f },
        { 2138.0f, -615.0f, 389.1f }, { 2138.0f, -603.0f, 391.3f },
        { 2138.0f, -582.0f, 391.5f }, { 2133.76f, -560.16f, 391.52f }
    };

    struct Lineage
    {
        uint32 Detection;
        uint32 Text;
    };

    Lineage FamilyFor(Player const* player)
    {
        switch (player->getRace())
        {
            case RACE_ORC:            return { 123749, 62824 };
            case RACE_UNDEAD_PLAYER:  return { 123751, 62825 };
            case RACE_TAUREN:         return { 123752, 62826 };
            case RACE_TROLL:          return { 123753, 62827 };
            case RACE_BLOODELF:       return { 123754, 62828 };
            case RACE_GOBLIN:         return { 123755, 62829 };
            case RACE_PANDAREN_HORDE: return { 123756, 62830 };
            // The client has only seven groups. Allied races see the
            // human figures without the Forsaken-specific voice-over.
            default:                  return { 123751, 0 };
        }
    }
}

class quest_jade_family : public QuestScript
{
public:
    quest_jade_family() : QuestScript("quest_jade_family") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus, QuestStatus status) override
    {
        if (quest->GetQuestId() == QUEST_PEERING_INTO_THE_PAST)
        {
            if (status == QUEST_STATUS_INCOMPLETE)
                player->CastSpell(player, SPELL_SUMMON_CHO, true);
            else
            {
                if (TempSummon* cho = FindCompanion(player, NPC_TRAVELLING_CHO))
                    cho->DespawnOrUnsummon();
                player->RemoveAurasDueToSpell(SPELL_SUMMON_CHO);
            }
        }
        else if (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE)
        {
            uint32 text = status == QUEST_STATUS_INCOMPLETE ? 62823 : FamilyFor(player).Text;
            if (text)
                Line(player, player->FindNearestCreature(NPC_CHO_AT_THE_CIRCLE, 40.0f), text, 600);
        }
    }
};

class player_jade_cho_escort : public PlayerScript
{
public:
    player_jade_cho_escort() : PlayerScript("player_jade_cho_escort") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        // Neither travelling guide persists across logout. The first ride
        // just leads to a turn-in, the second is a required escort.
        if (player->HasAura(SPELL_RIDE_FROM_CAVE) && player->GetQuestStatus(QUEST_MILE_IN_MY_SHOES) == QUEST_STATUS_COMPLETE)
            player->RemoveAurasDueToSpell(SPELL_RIDE_FROM_CAVE);
        if (Needs(player, QUEST_PEERING_INTO_THE_PAST))
            player->FailQuest(QUEST_PEERING_INTO_THE_PAST);
    }
};

struct npc_jade_peering_into_the_past : public PassiveAI
{
    npc_jade_peering_into_the_past(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* who) override
    {
        if (Player* player = who->ToPlayer())
        {
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            Line(player, me, 62717, 200);
            Perform(player, me, 3100, [](Player*, Creature* cho)
            {
                cho->Mount(MOUNT_DRAGON_TURTLE);
                cho->SetSpeed(MOVE_RUN, 6.5f);
                cho->GetMotionMaster()->MoveSmoothPath(1, ToCircleOfStone, std::size(ToCircleOfStone));
            });
            Line(player, me, 62718, 5200);
            Line(player, me, 62719, 12200);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_check > diff)
        {
            _check -= diff;
            return;
        }

        _check = 500;
        TempSummon* guide = me->ToTempSummon();
        Player* player = guide ? ObjectAccessor::GetPlayer(*me, guide->GetSummonerGUID()) : nullptr;
        if (!Needs(player, QUEST_PEERING_INTO_THE_PAST))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (!player->HasAura(SPELL_SUMMON_CHO) || !me->IsWithinDistInMap(player, 65.0f))
        {
            player->FailQuest(QUEST_PEERING_INTO_THE_PAST);
            return;
        }

        if (!_arrived && me->movespline->Finalized() && me->IsWithinDist3d(&ToCircleOfStone[std::size(ToCircleOfStone) - 1], 3.0f))
        {
            _arrived = true;
            me->Dismount();
            me->SetFacingTo(5.39f);
            Line(player, me, 62731);
            Line(player, me, 62760, 8600);
            Line(player, me, 62761, 16200);
            Perform(player, me, 22800, [](Player* owner, Creature* cho)
            {
                if (Needs(owner, QUEST_PEERING_INTO_THE_PAST))
                {
                    if (cho->IsWithinDistInMap(owner, 40.0f))
                        owner->KilledMonsterCredit(CREDIT_CHO_ESCORT);
                    else
                        owner->FailQuest(QUEST_PEERING_INTO_THE_PAST);
                }
            });
        }
    }

private:
    uint32 _check = 4600;
    bool _arrived = false;
};

// The Incense Bundle casts 123732. Start the interruptible channel after
// that spell has finished. Igniting itself grants the objective credit.
class spell_jade_incense_bundle : public SpellScript
{
    PrepareSpellScript(spell_jade_incense_bundle);

    void Light(SpellEffIndex)
    {
        if (Player* player = GetHitPlayer())
            After(player, 100, [](Player* owner)
            {
                if (Needs(owner, QUEST_FAMILY_TREE) && owner->FindNearestGameObject(212969, 8.0f))
                    owner->CastSpell(owner, SPELL_IGNITING, false);
            });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_incense_bundle::Light, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// Re-entering the circle after lighting the incense restores the same
// vision until the player turns in Family Tree.
class spell_jade_family_tree : public AuraScript
{
    PrepareAuraScript(spell_jade_family_tree);

    void Reveal(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            _detection = FamilyFor(player).Detection;
            player->CastSpell(player, _detection, true);
        }
    }

    void Hide(AuraEffect const*, AuraEffectHandleModes)
    {
        if (_detection)
            GetTarget()->RemoveAurasDueToSpell(_detection);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_jade_family_tree::Reveal, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_family_tree::Hide, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    uint32 _detection = 0;
};

void AddSC_jade_forest_family()
{
    new quest_jade_family();
    new player_jade_cho_escort();
    RegisterCreatureAI(npc_jade_peering_into_the_past);
    RegisterSpellScript(spell_jade_incense_bundle);
    RegisterAuraScript(spell_jade_family_tree);
}
