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
#include "CreatureTextMgr.h"
#include "GameObject.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedEscortAI.h"
#include "SpellInfo.h"

//How to win friends and influence enemies
// texts signed for creature 28939 but used for 28939, 28940, 28610
enum win_friends
{
    SAY_CRUSADER                      = 1,
    SAY_PERSUADED1                    = 2,
    SAY_PERSUADED2                    = 3,
    SAY_PERSUADED3                    = 4,
    SAY_PERSUADED4                    = 5,
    SAY_PERSUADED5                    = 6,
    SAY_PERSUADED6                    = 7,
    SAY_PERSUADE_RAND                 = 8,
    SPELL_PERSUASIVE_STRIKE           = 52781,
    QUEST_HOW_TO_WIN_FRIENDS          = 12720,
};

class npc_crusade_persuaded : public CreatureScript
{
public:
    npc_crusade_persuaded() : CreatureScript("npc_crusade_persuaded") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_crusade_persuadedAI(creature);
    }

    struct npc_crusade_persuadedAI : public ScriptedAI
    {
        npc_crusade_persuadedAI(Creature* creature) : ScriptedAI(creature)
        {
            Initialize();
        }

        void Initialize()
        {
            speechTimer = 0;
            speechCounter = 0;
            playerGUID.Clear();
        }

        uint32 speechTimer;
        uint32 speechCounter;
        ObjectGuid playerGUID;

        void Reset() override
        {
            Initialize();
            me->SetReactState(REACT_AGGRESSIVE);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_NPC);
            me->RestoreFaction();
        }

        void DamageTaken(Unit* /*attacker*/, uint32& damage) override
        {
            if (speechCounter)
                damage = 0; // Diseases and attacks already in flight.
        }

        void SpellHit(Unit* caster, const SpellInfo* spell) override
        {
            if (spell->Id == SPELL_PERSUASIVE_STRIKE && caster->GetTypeId() == TYPEID_PLAYER && me->IsAlive() && !speechCounter)
            {
                if (Player* player = caster->ToPlayer())
                {
                    if (player->GetQuestStatus(QUEST_HOW_TO_WIN_FRIENDS) == QUEST_STATUS_INCOMPLETE)
                    {
                        playerGUID = player->GetGUID();
                        speechTimer = 1000;
                        speechCounter = 1;
                        // The captive changes sides during the confession.
                        // Nearby crusaders must not kill the quest target.
                        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_NPC);
                        me->setFaction(player->getFaction());
                        me->CombatStop(true);
                        me->GetMotionMaster()->MoveIdle();
                        me->SetReactState(REACT_PASSIVE);

                        sCreatureTextMgr->SendChat(me, SAY_PERSUADE_RAND, NULL, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_NORMAL, 0, TEAM_OTHER, false, player);
                        Talk(SAY_CRUSADER);
                    }
                }
            }
        }

        void UpdateAI(uint32 diff) override
        {
            if (speechCounter)
            {
                if (speechTimer <= diff)
                {
                    Player* player = ObjectAccessor::GetPlayer(*me, playerGUID);
                    if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 60.0f) ||
                        player->GetQuestStatus(QUEST_HOW_TO_WIN_FRIENDS) != QUEST_STATUS_INCOMPLETE)
                    {
                        EnterEvadeMode();
                        return;
                    }

                    switch (speechCounter)
                    {
                        case 1:
                            Talk(SAY_PERSUADED1);
                            speechTimer = 8000;
                            break;

                        case 2:
                            Talk(SAY_PERSUADED2);
                            speechTimer = 8000;
                            break;

                        case 3:
                            Talk(SAY_PERSUADED3);
                            speechTimer = 8000;
                            break;

                        case 4:
                            Talk(SAY_PERSUADED4);
                            speechTimer = 8000;
                            break;

                        case 5:
                            sCreatureTextMgr->SendChat(me, SAY_PERSUADED5, NULL, CHAT_MSG_ADDON, LANG_ADDON, TEXT_RANGE_NORMAL, 0, TEAM_OTHER, false, player);
                            speechTimer = 8000;
                            break;

                        case 6:
                            Talk(SAY_PERSUADED6);
                            player->GroupEventHappens(QUEST_HOW_TO_WIN_FRIENDS, me);
                            speechCounter = 0;
                            player->Kill(me);
                            return;
                    }

                    ++speechCounter;

                } else
                    speechTimer -= diff;

                return;
            }

            if (!UpdateVictim())
                return;

            DoMeleeAttackIfReady();
        }
    };

};

/*######
## npc_koltira_deathweaver
######*/

enum Koltira
{
    SAY_BREAKOUT1                   = 0,
    SAY_BREAKOUT2                   = 1,
    SAY_BREAKOUT3                   = 2,
    SAY_BREAKOUT4                   = 3,
    SAY_BREAKOUT5                   = 4,
    SAY_BREAKOUT6                   = 5,
    SAY_BREAKOUT7                   = 6,
    SAY_BREAKOUT8                   = 7,
    SAY_BREAKOUT9                   = 8,
    SAY_BREAKOUT10                  = 9,

    SPELL_KOLTIRA_TRANSFORM         = 52899,
    SPELL_ANTI_MAGIC_ZONE           = 52894,

    QUEST_BREAKOUT                  = 12727,

    NPC_CRIMSON_ACOLYTE             = 29007,
    NPC_HIGH_INQUISITOR_VALROTH     = 29001,

    //not sure about this id
    //NPC_DEATH_KNIGHT_MOUNT        = 29201,
    MODEL_DEATH_KNIGHT_MOUNT        = 25278
};

class npc_koltira_deathweaver : public CreatureScript
{
public:
    npc_koltira_deathweaver() : CreatureScript("npc_koltira_deathweaver") { }

    struct npc_koltira_deathweaverAI : public npc_escortAI
    {
        npc_koltira_deathweaverAI(Creature* creature) : npc_escortAI(creature)
        {
            Initialize();
            me->SetReactState(REACT_PASSIVE);
        }

        void StartBreakout(Player* player)
        {
            if (HasEscortState(STATE_ESCORT_ESCORTING))
                return;

            me->CombatStop(true);
            me->SetStandState(UNIT_STAND_STATE_STAND);
            Start(false, false, player->GetGUID());
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
        }

        void sQuestAccept(Player* player, Quest const* quest) override
        {
            if (quest->GetQuestId() == QUEST_BREAKOUT)
                StartBreakout(player);
        }

        // Do not chase the guards upstairs. Players returning after a wipe
        // or disconnect can resume by approaching the prisoner again.
        void MoveInLineOfSight(Unit* who) override
        {
            if (!HasEscortState(STATE_ESCORT_ESCORTING) && who->IsPlayer() && who->IsAlive() &&
                me->IsWithinDistInMap(who, INTERACTION_DISTANCE) && who->ToPlayer()->GetQuestStatus(QUEST_BREAKOUT) == QUEST_STATUS_INCOMPLETE)
                StartBreakout(who->ToPlayer());
        }

        void Initialize()
        {
            wave = 0;
            waveTimer = 3000;
            valrothGUID.Clear();
            valrothDefeated = false;
        }

        void Reset() override
        {
            if (!HasEscortState(STATE_ESCORT_ESCORTING))
            {
                Initialize();
                me->LoadEquipment(0, true);
                me->RemoveAurasDueToSpell(SPELL_ANTI_MAGIC_ZONE);
                me->RemoveAurasDueToSpell(SPELL_KOLTIRA_TRANSFORM);
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
                me->SetControlled(false, UNIT_STATE_ROOT);
            }
        }

        void WaypointReached(uint32 waypointId) override
        {
            switch (waypointId)
            {
                case 0:
                    Talk(SAY_BREAKOUT1);
                    break;
                case 1:
                    me->SetStandState(UNIT_STAND_STATE_KNEEL);
                    break;
                case 2:
                    me->SetStandState(UNIT_STAND_STATE_STAND);
                    DoCast(me, SPELL_KOLTIRA_TRANSFORM);
                    me->LoadEquipment();
                    break;
                case 3:
                    SetEscortPaused(true);
                    me->SetControlled(true, UNIT_STATE_ROOT);
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    me->SetStandState(UNIT_STAND_STATE_KNEEL);
                    Talk(SAY_BREAKOUT2);
                    DoCast(me, SPELL_ANTI_MAGIC_ZONE);
                    break;
                case 4:
                    SetRun(true);
                    break;
                case 9:
                    me->Mount(MODEL_DEATH_KNIGHT_MOUNT);
                    break;
                case 10:
                    me->Dismount();
                    break;
            }
        }

        void JustSummoned(Creature* summoned) override
        {
            if (summoned->GetEntry() == NPC_HIGH_INQUISITOR_VALROTH)
                valrothGUID = summoned->GetGUID();

            summoned->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
            if (Player* player = GetPlayerForEscort())
                summoned->AI()->AttackStart(player);
        }

        void SummonedCreatureDies(Creature* summoned, Unit* killer) override
        {
            // Valroth's JustDied only creates the lootable remains for a player or their controlled unit.
            if (summoned->GetGUID() == valrothGUID && killer && killer->GetAffectingPlayer())
                valrothDefeated = true;
        }

        void SummonAcolyte(uint32 uiAmount)
        {
            for (uint32 i = 0; i < uiAmount; ++i)
                me->SummonCreature(NPC_CRIMSON_ACOLYTE, 1642.329f, -6045.818f, 127.583f, 0.0f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 5000);
        }

        void SummonValroth()
        {
            me->SummonCreature(NPC_HIGH_INQUISITOR_VALROTH, 1642.329f, -6045.818f, 127.583f, 0.0f, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 1000);
        }

        void UpdateAI(uint32 uiDiff) override
        {
            npc_escortAI::UpdateAI(uiDiff);

            if (me->IsAlive() && HasEscortState(STATE_ESCORT_PAUSED))
            {
                Player* player = GetPlayerForEscort();
                if (!player || player->GetQuestStatus(QUEST_BREAKOUT) == QUEST_STATUS_NONE || !player->IsAlive())
                {
                    me->DespawnOrUnsummon();
                    return;
                }

                if (waveTimer <= uiDiff)
                {
                    switch (wave)
                    {
                        case 0:
                            Talk(SAY_BREAKOUT3);
                            SummonAcolyte(3);
                            waveTimer = 20000;
                            break;
                        case 1:
                            Talk(SAY_BREAKOUT4);
                            SummonAcolyte(3);
                            waveTimer = 20000;
                            break;
                        case 2:
                            Talk(SAY_BREAKOUT5);
                            SummonAcolyte(4);
                            waveTimer = 20000;
                            break;
                        case 3:
                            Talk(SAY_BREAKOUT6);
                            SummonValroth();
                            waveTimer = 1000;
                            break;
                        case 4:
                            if (!valrothDefeated)
                            {
                                // Keep the barrier up and retry only the boss after a failed summon or evade.
                                if (!ObjectAccessor::GetCreature(*me, valrothGUID))
                                    SummonValroth();
                                waveTimer = 2500;
                                return;
                            }

                            Talk(SAY_BREAKOUT8);
                            waveTimer = 5000;
                            break;
                        case 5:
                            Talk(SAY_BREAKOUT9);
                            me->RemoveAurasDueToSpell(SPELL_ANTI_MAGIC_ZONE);
                            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                            waveTimer = 2500;
                            break;
                        case 6:
                            Talk(SAY_BREAKOUT10);
                            me->SetControlled(false, UNIT_STATE_ROOT);
                            SetEscortPaused(false);
                            break;
                    }

                    ++wave;
                }
                else
                    waveTimer -= uiDiff;
            }
        }

    private:
        uint8 wave;
        uint32 waveTimer;
        ObjectGuid valrothGUID;
        bool valrothDefeated;

    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_koltira_deathweaverAI(creature);
    }
};

// Ambush at the Overlook. The tree and courier are separate summons of
// the knight who used Makeshift Cover. Multiple ambushes may overlap.
enum ScarletCourier
{
    SAY_TREE1             = 0,
    SAY_TREE2             = 1,
    QUEST_AMBUSH          = 12754,
    SPELL_COVER           = 53061,
    GO_INCONSPICUOUS_TREE = 191144,
    POINT_TREE            = 1
};

struct npc_scarlet_courier : public ScriptedAI
{
    explicit npc_scarlet_courier(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        _tree.Clear();
        _timer = 3000;
    }

    void IsSummonedBy(Unit* summoner) override
    {
        _knight = summoner->GetGUID();
    }

    void EnterCombat(Unit* /*who*/) override
    {
        me->SetReactState(REACT_AGGRESSIVE);
        Talk(SAY_TREE2);
        me->Dismount();
        _timer = 0;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == POINT_TREE && !me->IsInCombat())
            _timer = 3000;
    }

    void UpdateAI(uint32 diff) override
    {
        if (UpdateVictim())
        {
            DoMeleeAttackIfReady();
            return;
        }

        if (!_timer)
            return;

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 0;
        Player* player = ObjectAccessor::GetPlayer(*me, _knight);
        if (!player || !player->IsAlive() || player->GetQuestStatus(QUEST_AMBUSH) != QUEST_STATUS_INCOMPLETE)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (_tree.IsEmpty())
        {
            std::list<GameObject*> trees;
            me->GetGameObjectListWithEntryInGrid(trees, GO_INCONSPICUOUS_TREE, 40.0f);
            for (GameObject* tree : trees)
            {
                if (tree->GetOwnerGUID() != _knight || !tree->isSpawned())
                    continue;

                _tree = tree->GetGUID();
                Talk(SAY_TREE1, player);
                float x, y, z;
                tree->GetContactPoint(me, x, y, z);
                me->SetWalk(true);
                me->GetMotionMaster()->MovePoint(POINT_TREE, x, y, z);
                return;
            }
        }
        else if (me->IsWithinDistInMap(player, 40.0f))
        {
            if (GameObject* tree = ObjectAccessor::GetGameObject(*me, _tree))
                if (tree->GetOwnerGUID() == _knight)
                    tree->Delete();

            player->RemoveAurasDueToSpell(SPELL_COVER);
            me->SetReactState(REACT_AGGRESSIVE);
            AttackStart(player);
            return;
        }

        me->DespawnOrUnsummon();
    }

private:
    ObjectGuid _knight;
    ObjectGuid _tree;
    uint32 _timer = 0;
};


//Koltira & Valroth- Breakout

enum valroth
{
  //SAY_VALROTH1                      = 0, Unused
    SAY_VALROTH_AGGRO                 = 1,
    SAY_VALROTH_RAND                  = 2,
    SAY_VALROTH_DEATH                 = 3,
    SPELL_RENEW                       = 38210,
    SPELL_INQUISITOR_PENANCE          = 52922,
    SPELL_VALROTH_SMITE               = 52926,
    SPELL_SUMMON_VALROTH_REMAINS      = 52929
};

class npc_high_inquisitor_valroth : public CreatureScript
{
public:
    npc_high_inquisitor_valroth() : CreatureScript("npc_high_inquisitor_valroth") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new npc_high_inquisitor_valrothAI(creature);
    }

    struct npc_high_inquisitor_valrothAI : public ScriptedAI
    {
        npc_high_inquisitor_valrothAI(Creature* creature) : ScriptedAI(creature)
        {
            Initialize();
        }

        void Initialize()
        {
            uiRenew_timer = 1000;
            uiInquisitor_Penance_timer = 2000;
            uiValroth_Smite_timer = 1000;
        }

        uint32 uiRenew_timer;
        uint32 uiInquisitor_Penance_timer;
        uint32 uiValroth_Smite_timer;

        void Reset() override
        {
            Initialize();
        }

        void EnterCombat(Unit* who) override
        {
            Talk(SAY_VALROTH_AGGRO);
            DoCast(who, SPELL_VALROTH_SMITE);
        }

        void UpdateAI(uint32 diff) override
        {
            if (uiRenew_timer <= diff)
            {
                Shout();
                DoCast(me, SPELL_RENEW);
                uiRenew_timer = urand(1000, 6000);
            } else uiRenew_timer -= diff;

            if (uiInquisitor_Penance_timer <= diff)
            {
                Shout();
                DoCastVictim(SPELL_INQUISITOR_PENANCE);
                uiInquisitor_Penance_timer = urand(2000, 7000);
            } else uiInquisitor_Penance_timer -= diff;

            if (uiValroth_Smite_timer <= diff)
            {
                Shout();
                DoCastVictim(SPELL_VALROTH_SMITE);
                uiValroth_Smite_timer = urand(1000, 6000);
            } else uiValroth_Smite_timer -= diff;

            DoMeleeAttackIfReady();
        }

        void Shout()
        {
            if (rand32() % 100 < 15)
                Talk(SAY_VALROTH_RAND);
        }

        void JustDied(Unit* killer) override
        {
            Talk(SAY_VALROTH_DEATH);
            if (Player* player = killer ? killer->GetAffectingPlayer() : nullptr)
                player->CastSpell(me, SPELL_SUMMON_VALROTH_REMAINS, true);
        }
    };

};

/*######
## npc_a_special_surprise
######*/
namespace
{
struct PrisonerScene
{
    uint32 Entry;
    uint32 Quest;
    // Greeting, stand, name, recognition, memories, think, listen, farewell.
    uint8 Lines[8];
};

PrisonerScene const Prisoners[] =
{
    { 29061, 12742, { 0, 7, 10, 12, 22, 33, 37, 47 } }, // Ellen Stanbridge
    { 29072, 12748, { 0, 8, 10, 12, 24, 34, 37, 49 } }, // Kug Ironjaw
    { 29067, 12744, { 1, 4, 10, 14, 19, 31, 38, 44 } }, // Donovan Pulfrost
    { 29065, 12743, { 0, 7, 10, 12, 23, 28, 37, 48 } }, // Yazmina Oakenthorn
    { 29071, 12750, { 0, 5, 10, 15, 20, 27, 39, 45 } }, // Antoine Brack
    { 29032, 12739, { 0, 3, 10, 16, 25, 35, 37, 50 } }, // Malar Bravehorn
    { 29068, 12745, { 0, 6, 10, 12, 21, 32, 37, 46 } }, // Goby Blastenheimer
    { 29073, 12749, { 2, 9, 11, 17, 26, 36, 40, 51 } }, // Iggy Darktusk
    { 49356, 28650, { 0, 1,  2,  3,  4,  5,  6,  7 } }, // Gally Lumpstain
    { 29074, 12747, { 0, 3, 10, 12, 54, 29, 37, 42 } }, // Lady Eonys
    { 29070, 12746, { 0, 3, 10, 13, 18, 30, 37, 43 } }, // Valok the Righteous
    { 49355, 28649, { 0, 1,  2,  3,  4,  5,  6,  7 } }  // Lord Harford
};

enum PrisonerDialogue
{
    NPC_PLAGUEFIST   = 29053,
    SAY_PLAGUEFIST   = 41,
    SAY_EXEC_WAITING = 52,
    EMOTE_DIES       = 53
};
}

struct npc_a_special_surprise : public ScriptedAI
{
    explicit npc_a_special_surprise(Creature* creature) : ScriptedAI(creature)
    {
        for (PrisonerScene const& scene : Prisoners)
            if (scene.Entry == me->GetEntry())
            {
                _scene = &scene;
                break;
            }

        me->SetReactState(REACT_PASSIVE);
        me->SetCorpseDelay(5);
        me->SetRespawnDelay(30);
    }

    void Reset() override
    {
        _player.Clear();
        _step = 0;
        _timer = 0;
        me->SetStandState(UNIT_STAND_STATE_KNEEL);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (!_scene || !_player.IsEmpty() || !who->IsPlayer() || !who->IsAlive() || !me->IsWithinDistInMap(who, INTERACTION_DISTANCE))
            return;

        if (who->ToPlayer()->GetQuestStatus(_scene->Quest) == QUEST_STATUS_INCOMPLETE)
            _player = who->GetGUID();
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        Player* player = attacker ? attacker->GetAffectingPlayer() : nullptr;
        if (_step < 10 || !player || player->GetGUID() != _player)
            damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_player.IsEmpty())
            return;

        Player* player = ObjectAccessor::GetPlayer(*me, _player);
        if (!player || !player->IsAlive() || !me->IsWithinDistInMap(player, 30.0f) ||
            player->GetQuestStatus(_scene->Quest) != QUEST_STATUS_INCOMPLETE)
        {
            me->CombatStop(true);
            Reset();
            return;
        }

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        switch (_step)
        {
            case 0:
                me->SetFacingToObject(player);
                Talk(_scene->Lines[0], player);
                break;
            case 1:
                me->SetStandState(UNIT_STAND_STATE_STAND);
                break;
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
                Talk(_scene->Lines[_step - 1], player);
                break;
            case 8:
                if (Creature* commander = me->FindNearestCreature(NPC_PLAGUEFIST, 85.0f))
                    commander->AI()->Talk(SAY_PLAGUEFIST, player);
                break;
            case 9:
                Talk(_scene->Lines[7], player);
                me->SetStandState(UNIT_STAND_STATE_KNEEL);
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                break;
            case 10:
                Talk(SAY_EXEC_WAITING, player);
                break;
            case 11:
                // Missing the execution is not a kill by the player.
                Talk(EMOTE_DIES);
                me->setDeathState(JUST_DIED);
                me->SetHealth(0);
                return;
        }

        _timer = _step >= 9 ? 15000 : 7000;
        ++_step;
    }

private:
    PrisonerScene const* _scene = nullptr;
    ObjectGuid _player;
    uint32 _timer = 0;
    uint8 _step = 0;
};

void AddSC_the_scarlet_enclave_c2()
{
    new npc_crusade_persuaded();
    RegisterCreatureAI(npc_scarlet_courier);
    new npc_koltira_deathweaver();
    new npc_high_inquisitor_valroth();
    RegisterCreatureAI(npc_a_special_surprise);
}
