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
#include "Conversation.h"
#include "Creature.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Group.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"

using namespace LegionIntro;

namespace
{
    enum StormwindAttack : uint32
    {
        NPC_ROYAL_GUARD             = 100449,
        NPC_MALFURION               = 100977,
        NPC_MOIRA                   = 100979,
        NPC_TYRANDE                 = 100980,
        NPC_VELEN                   = 100981,
        NPC_FELBLADE_ASSASSIN       = 100993,
        NPC_JACE                    = 101055,
        NPC_MURADIN                 = 102554,
        CREDIT_LEARN_ABOUT_DEMONS   = 111585,

        SPELL_DEMON_ATTACK          = 225500,
        SPELL_MOONFIRE              = 15798,
        SPELL_MIND_BLAST            = 84825,
        SPELL_SHOOT                 = 224681,
        SPELL_HOLY_SMITE            = 9734,
        SPELL_BLADE_DANCE           = 222938,
        SPELL_STORM_BOLT            = 84831,

        GOSSIP_JACE                 = 19134,
        SAY_REVEAL_THE_ENEMY        = 122115,
        SAY_YOUR_SOUL_WILL_BURN     = 101191,
        SAY_THIS_WORLD_WILL_PERISH  = 101192,
        SAY_WE_ARE_INFINITE         = 101193,
        CONVERSATION_ILLIDARI_ALLIES = 3256
    };

    bool CanRevealDemons(Player const* player)
    {
        return player->GetQuestStatus(QUEST_DEMONS_AMONG_US) == QUEST_STATUS_INCOMPLETE &&
            !player->GetReqKillOrCastCurrentCount(QUEST_DEMONS_AMONG_US, CREDIT_LEARN_ABOUT_DEMONS) &&
            !player->HasAura(SPELL_DEMON_ATTACK);
    }
}

class npc_demons_among_us_jace : public CreatureScript
{
public:
    npc_demons_among_us_jace() : CreatureScript("npc_demons_among_us_jace") { }

    bool OnQuestAccept(Player* player, Creature* creature, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_DEMONS_AMONG_US)
            creature->Say(SAY_REVEAL_THE_ENEMY, player);
        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        player->PrepareQuestMenu(creature->GetGUID());
        if (CanRevealDemons(player))
            AddGossipItemFor(player, GOSSIP_JACE, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        SendGossipMenuFor(player, player->GetGossipTextId(creature), creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && CanRevealDemons(player))
            player->CastSpell(player, SPELL_DEMON_ATTACK, true);
        return true;
    }
};

class scene_demons_among_us : public SceneScript
{
public:
    scene_demons_among_us() : SceneScript("scene_demons_among_us") { }

    void OnSceneComplete(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/) override
    {
        Reveal(player);
    }

    void OnSceneCancel(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/) override
    {
        Reveal(player);
    }

private:
    static void Reveal(Player* player)
    {
        if (!CanRevealDemons(player) || !player->IsAlive() || player->GetMapId() != 0 ||
            !player->IsWithinDist3d(-8369.70f, 240.366f, 155.315f, 40.0f))
            return;

        // The scene runs on one client. Other party members must still
        // be able to speak to Jace and see the reveal themselves.
        player->KilledMonsterCredit(CREDIT_LEARN_ABOUT_DEMONS);
        PhasingHandler::OnConditionChange(player);
    }
};

struct npc_stormwind_felblade_assassin : public ScriptedAI
{
    explicit npc_stormwind_felblade_assassin(Creature* creature) : ScriptedAI(creature) { }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        // Keep an untapped assassin fighting the guards until a player
        // intervenes, even if the Keep has been loaded for some time.
        if (!attacker || !attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
        {
            if (me->HealthBelowPctDamaged(30, damage))
                damage = 0;
            return;
        }

        if (!me->GetVictim() || !me->GetVictim()->IsControlledByPlayer())
        {
            if (roll_chance_i(20))
                me->Say(SAY_YOUR_SOUL_WILL_BURN, attacker);
            AttackStart(attacker);
        }
    }

    void JustDied(Unit* killer) override
    {
        if (roll_chance_i(25))
            me->Say(urand(0, 1) ? SAY_THIS_WORLD_WILL_PERISH : SAY_WE_ARE_INFINITE, killer);
    }
};

struct npc_stormwind_keep_defender : public ScriptedAI
{
    explicit npc_stormwind_keep_defender(Creature* creature) : ScriptedAI(creature)
    {
        // The leaders hold their positions around Anduin.
        SetCombatMovement(me->GetEntry() == NPC_ROYAL_GUARD || me->GetEntry() == NPC_JACE);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!me->GetVictim() && who->GetEntry() == NPC_FELBLADE_ASSASSIN &&
            me->IsWithinDistInMap(who, 18.0f) && me->IsValidAttackTarget(who) && me->IsWithinLOSInMap(who))
            AttackStart(who);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        if (attacker && attacker->GetEntry() == NPC_FELBLADE_ASSASSIN && me->HealthBelowPctDamaged(20, damage))
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_cast <= diff)
        {
            switch (me->GetEntry())
            {
                case NPC_MALFURION:
                    DoCastVictim(SPELL_MOONFIRE);
                    break;
                case NPC_MOIRA:
                    DoCastVictim(SPELL_MIND_BLAST);
                    break;
                case NPC_TYRANDE:
                    DoCastVictim(SPELL_SHOOT);
                    break;
                case NPC_VELEN:
                    DoCastVictim(SPELL_HOLY_SMITE);
                    break;
                case NPC_JACE:
                    DoCastSelf(SPELL_BLADE_DANCE);
                    break;
                case NPC_MURADIN:
                    DoCastVictim(SPELL_STORM_BOLT);
                    break;
                default:
                    break;
            }
            _cast = urand(3500, 6500);
        }
        else
            _cast -= diff;

        DoMeleeAttackIfReady();
    }

private:
    uint32 _cast = 1000;
};

struct go_stormwind_legion_portal : public GameObjectAI
{
    explicit go_stormwind_legion_portal(GameObject* object) : GameObjectAI(object) { }

    void Reset() override
    {
        // GO_STATE_ACTIVE prevents the client from casting Destroy.
        // Animate the rift while leaving the portal ready for interaction.
        go->SetUInt32Value(GAMEOBJECT_STATE_ANIM_ID, ANIM_OPENED);
    }

    bool GossipHello(Player* player, bool isUse) override
    {
        if (!isUse)
            return true;

        // Each portal has its own objective phase. Do not change the
        // shared object's loot state or hide it for unrelated visitors.
        if (Group* group = player->GetGroup())
        {
            for (GroupReference const* ref = group->GetFirstMember(); ref; ref = ref->next())
                if (Player* member = ref->GetSource())
                    if (member->IsAtGroupRewardDistance(go))
                        ClosePortal(member);
        }
        else
            ClosePortal(player);
        return true;
    }

private:
    void ClosePortal(Player* player)
    {
        if (player->GetQuestStatus(QUEST_DEMONS_AMONG_US) != QUEST_STATUS_INCOMPLETE ||
            !player->GetReqKillOrCastCurrentCount(QUEST_DEMONS_AMONG_US, CREDIT_LEARN_ABOUT_DEMONS) ||
            player->GetReqKillOrCastCurrentCount(QUEST_DEMONS_AMONG_US, go->GetEntry()) || !player->IsInPhase(go))
            return;

        player->KillCreditGO(go->GetEntry(), go->GetGUID());
        PhasingHandler::OnConditionChange(player);
    }
};

class player_demons_among_us : public PlayerScript
{
public:
    player_demons_among_us() : PlayerScript("player_demons_among_us") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        // Scene instances are scoped to a session. Allow a player who
        // disconnected during the reveal to speak to Jace again.
        player->RemoveAurasDueToSpell(SPELL_DEMON_ATTACK);
    }

    void OnQuestStatusChange(Player* player, uint32 id) override
    {
        if (id == QUEST_DEMONS_AMONG_US && player->GetQuestStatus(id) == QUEST_STATUS_NONE)
            player->RemoveAurasDueToSpell(SPELL_DEMON_ATTACK);
        else if (id == QUEST_ILLIDARI_ALLIES && player->GetQuestStatus(id) == QUEST_STATUS_INCOMPLETE && player->GetAreaId() == 6292)
            Conversation::CreateConversation(CONVERSATION_ILLIDARI_ALLIES, player, player->GetPosition(), { player->GetGUID() });
    }
};

void AddSC_demons_among_us()
{
    new npc_demons_among_us_jace();
    new scene_demons_among_us();
    RegisterCreatureAI(npc_stormwind_felblade_assassin);
    RegisterCreatureAI(npc_stormwind_keep_defender);
    RegisterGameObjectAI(go_stormwind_legion_portal);
    new player_demons_among_us();
}
