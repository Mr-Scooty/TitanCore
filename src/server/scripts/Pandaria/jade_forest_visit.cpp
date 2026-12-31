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
#include "PhasingHandler.h"
#include "SceneMgr.h"
#include "ScriptedGossip.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

using namespace JadeForest;

namespace
{
    enum Visit
    {
        QUEST_BORROWED_BREW = 29889,
        QUEST_VISIT         = 31130,
        NPC_TASTED_BREW     = 56260,
        NPC_PERSONAL_CHO    = 61218,
        NPC_TREE            = 63140,
        NPC_WALL            = 63141,
        NPC_BIRDS           = 63142,

        GO_SHAPELESS_TREE   = 211659,
        GO_ART              = 211661,
        GO_FEED             = 213191,
        MENU_ART            = 14280,

        SPELL_DRINK         = 105583,
        SPELL_DREAM         = 127894,
        SPELL_TRIM          = 123303,
        SPELL_TREE_DONE     = 123307,
        SPELL_ORIGINAL_TREE = 123308,
        SPELL_SHAPED_TREE   = 123310,
        SPELL_PAINT         = 123346,
        SPELL_ANDUIN        = 123371,
        SPELL_ORIGINAL_ART  = 123374,
        SPELL_ABSTRACT      = 123923,
        SPELL_HERO          = 123924,
        SPELL_FEED          = 123945,
        SPELL_BIRDS_DONE    = 123946,
        SPELL_VISIT         = 123331
    };

    Position const Garden[] =
    {
        { -583.4f, -2299.2f, 19.83f, 0.0f },
        { -568.1f, -2321.6f, 18.46f, 4.9f },
        { -596.9f, -2320.7f, 18.53f, 3.0f }
    };

    struct Painting
    {
        uint32 Option;
        uint32 FinishSpell;
        uint32 Detection;
        uint32 Response;
    };

    Painting const Choices[] =
    {
        { 0, SPELL_ANDUIN,   123373, 62652 },
        { 2, SPELL_ABSTRACT, 123920, 63370 },
        { 3, SPELL_HERO,     123921, 63372 }
    };

    uint32 Errand(Player* player)
    {
        if (!player->GetReqKillOrCastCurrentCount(QUEST_VISIT, NPC_TREE))
            return 0;
        if (!player->GetReqKillOrCastCurrentCount(QUEST_VISIT, NPC_WALL))
            return 1;
        if (!player->GetReqKillOrCastCurrentCount(QUEST_VISIT, NPC_BIRDS))
            return 2;
        return 3;
    }

    void WalkTo(Creature* cho, uint32 stop)
    {
        cho->SetWalk(true);
        cho->GetMotionMaster()->MovePoint(stop + 1, Garden[stop]);
    }

    void Invite(Player* player)
    {
        if (!player || !player->IsAlive() || !player->HasAura(SPELL_VISIT))
            return;

        if (!Needs(player, QUEST_VISIT))
        {
            // A saved aura without its guide must not hide the pavilion on login.
            if (!FindCompanion(player, NPC_PERSONAL_CHO))
                player->RemoveAurasDueToSpell(SPELL_VISIT);
            return;
        }

        uint32 stage = Errand(player);
        player->CastSpell(player, stage ? SPELL_SHAPED_TREE : SPELL_ORIGINAL_TREE, true);
        if (stage < 2)
            player->CastSpell(player, SPELL_ORIGINAL_ART, true);
        else if (!player->HasAura(123373) && !player->HasAura(123920) && !player->HasAura(123921))
            player->CastSpell(player, Choices[0].Detection, true);

        if (FindCompanion(player, NPC_PERSONAL_CHO))
            return;

        Position start = stage ? Garden[std::min(stage, 2u)] : Position(-602.15f, -2294.62f, 21.72f, 5.16f);
        if (TempSummon* cho = player->SummonCreature(NPC_PERSONAL_CHO, start, TEMPSUMMON_MANUAL_DESPAWN, 0, 0, true))
        {
            cho->setActive(true);
            cho->SetReactState(REACT_PASSIVE);
            cho->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            if (stage < 3)
                cho->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
            if (!stage)
            {
                Line(player, cho, 62625, 500);
                WalkTo(cho, 0);
                // The client substitutes the actor's name in this emote.
                Perform(player, cho, 8200, [](Player* visitor, Creature* guide)
                {
                    Talk(visitor, guide, 62628, CHAT_MSG_MONSTER_EMOTE);
                });
            }
        }
    }

    bool CanStart(Player* player, uint32 step)
    {
        return Needs(player, QUEST_VISIT) && player->HasAura(SPELL_VISIT) && Errand(player) == step &&
            !player->HasAura(SPELL_TRIM) && !player->HasAura(SPELL_PAINT) && !player->HasAura(SPELL_FEED);
    }

    void FinishDream(Player* player)
    {
        player->RemoveAurasDueToSpell(SPELL_DRINK);
        player->RemoveAurasDueToSpell(SPELL_DREAM);
        if (Needs(player, QUEST_BORROWED_BREW))
            player->KilledMonsterCredit(NPC_TASTED_BREW);
    }
}

class go_jade_dream_brew : public GameObjectScript
{
public:
    go_jade_dream_brew() : GameObjectScript("go_jade_dream_brew") { }

    bool OnGossipHello(Player* player, GameObject*) override
    {
        if (Needs(player, QUEST_BORROWED_BREW) && !player->HasAura(SPELL_DREAM) && !player->IsInCombat())
        {
            player->CastSpell(player, SPELL_DRINK, true);
            player->CastSpell(player, SPELL_DREAM, true);
        }
        return true;
    }
};

class scene_jade_dream_brew : public SceneScript
{
public:
    scene_jade_dream_brew() : SceneScript("scene_jade_dream_brew") { }

    void OnSceneComplete(Player* player, uint32, SceneTemplate const*) override { FinishDream(player); }
    void OnSceneCancel(Player* player, uint32, SceneTemplate const*) override { FinishDream(player); }
};

// 123331 - Summon Personal Cho. Summon him at the active stop rather
// than at the player's feet, including when resuming a partial visit.
class spell_jade_summon_cho : public SpellScript
{
    PrepareSpellScript(spell_jade_summon_cho);

    void Personal(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_jade_summon_cho::Personal, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

class spell_jade_cho_visit : public AuraScript
{
    PrepareAuraScript(spell_jade_cho_visit);

    void Arrive(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
            After(player, 300, Invite);
    }

    void Leave(AuraEffect const*, AuraEffectHandleModes)
    {
        if (Player* player = GetTarget()->ToPlayer())
        {
            if (TempSummon* cho = FindCompanion(player, NPC_PERSONAL_CHO))
                cho->UnSummon();
            for (uint32 spell : { SPELL_TRIM, SPELL_PAINT, SPELL_FEED, SPELL_ORIGINAL_TREE, SPELL_SHAPED_TREE, SPELL_ORIGINAL_ART })
                player->RemoveAurasDueToSpell(spell);
            for (Painting const& painting : Choices)
                player->RemoveAurasDueToSpell(painting.Detection);
            After(player, 100, [](Player* visitor) { PhasingHandler::OnConditionChange(visitor); });
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_jade_cho_visit::Arrive, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_cho_visit::Leave, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class go_jade_cho_garden : public GameObjectScript
{
public:
    go_jade_cho_garden() : GameObjectScript("go_jade_cho_garden") { }

    bool OnGossipHello(Player* player, GameObject* object) override
    {
        switch (object->GetEntry())
        {
            case GO_SHAPELESS_TREE:
                if (CanStart(player, 0))
                {
                    Invite(player);
                    player->CastSpell(player, SPELL_TRIM, true);
                    Creature* cho = FindCompanion(player, NPC_PERSONAL_CHO);
                    Line(player, cho, 62630, 1000);
                    Line(player, cho, 62631, 5400);
                }
                break;
            case GO_ART:
                if (CanStart(player, 1))
                {
                    Invite(player);
                    for (Painting const& painting : Choices)
                        AddGossipItemFor(player, MENU_ART, painting.Option, GOSSIP_SENDER_MAIN, painting.FinishSpell);
                    SendGossipMenuFor(player, 20127, object->GetGUID());
                }
                break;
            case GO_FEED:
                if (CanStart(player, 2))
                {
                    Invite(player);
                    player->CastSpell(player, SPELL_FEED, true);
                    Creature* cho = FindCompanion(player, NPC_PERSONAL_CHO);
                    Line(player, cho, 63374, 900);
                    Line(player, cho, 63375, 5900);
                    Line(player, cho, 63376, 11700);
                }
                break;
        }
        return true;
    }

    bool OnGossipSelect(Player* player, GameObject* object, uint32, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (object->GetEntry() != GO_ART || !CanStart(player, 1))
            return false;

        for (Painting const& painting : Choices)
            if (painting.FinishSpell == action)
            {
                player->CastCustomSpell(SPELL_PAINT, SPELLVALUE_BASE_POINT0, int32(action), player, true);
                Creature* cho = FindCompanion(player, NPC_PERSONAL_CHO);
                Line(player, cho, 62646, 600);
                Line(player, cho, 62647, 5700);
                return true;
            }
        return false;
    }
};

// Cho is a private companion. His lines and movement are handled here
// instead of sending the client spells' generic summon pings (target 120).
class spell_jade_cho_activity : public SpellScript
{
    PrepareSpellScript(spell_jade_cho_activity);

    void HandlePing(SpellEffIndex index)
    {
        uint32 spell = GetEffectInfo()->TriggerSpell;
        if (spell >= 123320 && spell <= 123327)
            PreventHitDefaultEffect(index);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_jade_cho_activity::HandlePing, EFFECT_ALL, SPELL_EFFECT_FORCE_CAST_2);
    }
};

// Each activity stores its completion spell in the stun effect. Only a
// full cast grants credit, a new painting or tree and the next interaction.
class spell_jade_cho_errand : public AuraScript
{
    PrepareAuraScript(spell_jade_cho_errand);

    void Finish(AuraEffect const* effect, AuraEffectHandleModes)
    {
        Player* player = GetTarget()->ToPlayer();
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE || !Needs(player, QUEST_VISIT) ||
            !player->HasAura(SPELL_VISIT) || !player->IsAlive())
            return;

        Creature* cho = FindCompanion(player, NPC_PERSONAL_CHO);
        if (GetId() == SPELL_TRIM && Errand(player) == 0)
        {
            player->CastSpell(player, SPELL_TREE_DONE, true);
            Line(player, cho, 62632, 300);
            Perform(player, cho, 6000, [](Player*, Creature* guide) { WalkTo(guide, 1); });
            Line(player, cho, 62633, 7900);
            Line(player, cho, 62634, 14600);
        }
        else if (GetId() == SPELL_PAINT && Errand(player) == 1)
        {
            for (Painting const& painting : Choices)
                if (int32(painting.FinishSpell) == effect->GetAmount())
                {
                    player->CastSpell(player, painting.FinishSpell, true);
                    Line(player, cho, painting.Response, 300);
                    Line(player, cho, painting.Response + 1, 6100);
                    Perform(player, cho, 10700, [](Player*, Creature* guide) { WalkTo(guide, 2); });
                    Line(player, cho, 62654, 11800);
                    break;
                }
        }
        else if (GetId() == SPELL_FEED && Errand(player) == 2)
        {
            player->CastSpell(player, SPELL_BIRDS_DONE, true);
            Line(player, cho, 63377, 400);
            if (cho)
                cho->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
        }
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_jade_cho_errand::Finish, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
    }
};

// A teleport can move the player beyond the garden's grid before the
// aura removal hook can find Cho. Avoid leaving a private copy behind.
struct npc_jade_personal_cho : public PassiveAI
{
    npc_jade_personal_cho(Creature* creature) : PassiveAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (TempSummon* summon = me->ToTempSummon())
        {
            Unit* owner = summon->GetSummoner();
            Player* visitor = owner ? owner->ToPlayer() : nullptr;
            if (!visitor || !visitor->HasAura(SPELL_VISIT))
            {
                summon->UnSummon();
                return;
            }

            // The guide can finish the visit and offer the ingredients here.
            // A visitor following the quest marker can also do both at the table.
            if (!Needs(visitor, QUEST_VISIT) && !me->IsWithinDistInMap(visitor, 20.0f))
                visitor->RemoveAurasDueToSpell(SPELL_VISIT);
            else if (!me->IsWithinDistInMap(visitor, 120.0f))
                summon->UnSummon();
        }
    }
};

struct npc_jade_exotic_crane : public PassiveAI
{
    npc_jade_exotic_crane(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(Unit* who) override
    {
        if (Player* player = who->ToPlayer())
            if (Needs(player, QUEST_VISIT))
            {
                me->SetWalk(false);
                me->GetMotionMaster()->MovePoint(1, player->GetNearPosition(2.0f, frand(0.0f, 6.28f)));
                me->DespawnOrUnsummon(24000);
            }
    }
};

class quest_jade_visit : public QuestScript
{
public:
    quest_jade_visit() : QuestScript("quest_jade_visit") { }

    void OnQuestStatusChange(Player* player, Quest const* quest, QuestStatus, QuestStatus status) override
    {
        if (quest->GetQuestId() == QUEST_BORROWED_BREW && status == QUEST_STATUS_NONE)
        {
            player->RemoveAurasDueToSpell(SPELL_DRINK);
            player->RemoveAurasDueToSpell(SPELL_DREAM);
        }

        if (quest->GetQuestId() == QUEST_VISIT)
        {
            if (status == QUEST_STATUS_INCOMPLETE)
                After(player, 400, Invite);
            else if (status == QUEST_STATUS_NONE)
                player->RemoveAurasDueToSpell(SPELL_VISIT);
        }
    }
};

void AddSC_jade_forest_visit()
{
    new go_jade_dream_brew();
    new scene_jade_dream_brew();
    new go_jade_cho_garden();
    new quest_jade_visit();
    RegisterSpellAndAuraScriptPair(spell_jade_summon_cho, spell_jade_cho_visit);
    RegisterSpellScript(spell_jade_cho_activity);
    RegisterAuraScript(spell_jade_cho_errand);
    RegisterCreatureAI(npc_jade_personal_cho);
    RegisterCreatureAI(npc_jade_exotic_crane);
}
