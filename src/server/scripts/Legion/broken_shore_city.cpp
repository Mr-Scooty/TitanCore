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
#include "GameObject.h"
#include "GameObjectAI.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "ScriptedFollowerAI.h"

using namespace BrokenShore;
using namespace LegionIntro;

namespace
{
    enum City : uint32
    {
        SPELL_CRUSADER_STRIKE = 171919,
        SPELL_HOLY_LIGHT      = 172818,
        SPELL_ANCIENT_KINGS   = 186515,
        SPELL_FEL_FURNACE     = 199402,
        ITEM_CHARRED_LOCKET   = 139389
    };
}

struct npc_broken_shore_prisoner : public FollowerAI
{
    explicit npc_broken_shore_prisoner(Creature* creature) : FollowerAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
        me->SetStandState(UNIT_STAND_STATE_KNEEL);
    }

    uint32 GetData(uint32 type) const override
    {
        return type == DATA_RESCUED && _rescued;
    }

    void SetGUID(ObjectGuid rescuer, int32 type) override
    {
        if (type != DATA_RESCUED || _rescued)
            return;

        if (me->GetEntry() == NPC_ARGENT_SCOUT || me->GetEntry() == NPC_ARGENT_CAPTIVE)
        {
            _rescued = true;
            me->SetStandState(UNIT_STAND_STATE_SIT);
            return;
        }

        Player* player = ObjectAccessor::GetPlayer(*me, rescuer);
        if (!player || !OnMission(player))
            return;

        _rescued = true;
        me->SetStandState(UNIT_STAND_STATE_STAND);
        DoCastSelf(SPELL_ANCIENT_KINGS, true);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
        me->SetReactState(REACT_DEFENSIVE);
        StartFollow(player);
    }

    void UpdateFollowerAI(uint32 diff) override
    {
        if (!HasFollowState(STATE_FOLLOW_INPROGRESS))
            return;

        if (me->GetInstanceScript()->GetData(DATA_STORY_STEP) != RAZE_THE_BLACK_CITY)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_assist <= diff)
        {
            _assist = 1000;
            if (Player* player = GetLeaderForFollower())
            {
                if (player->HealthBelowPct(70) && me->IsWithinDistInMap(player, 35.0f) && me->IsWithinLOSInMap(player))
                {
                    DoCast(player, SPELL_HOLY_LIGHT);
                    _assist = 6000;
                    return;
                }

                if (!me->GetVictim())
                    if (Unit* enemy = player->getAttackerForHelper())
                        if (me->IsValidAttackTarget(enemy) && me->IsWithinDistInMap(enemy, 30.0f))
                            AttackStart(enemy);
            }
        }
        else
            _assist -= diff;

        if (!UpdateVictim())
            return;

        if (_strike <= diff)
        {
            DoCastVictim(SPELL_CRUSADER_STRIKE);
            _strike = 5000;
        }
        else
            _strike -= diff;

        DoMeleeAttackIfReady();
    }

private:
    bool _rescued = false;
    uint32 _assist = 500;
    uint32 _strike = 1500;
};

struct go_broken_shore_cage : public GameObjectAI
{
    explicit go_broken_shore_cage(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool /*isUse*/) override
    {
        if (go->GetMapId() != MAP_BROKEN_SHORE)
            return false;

        InstanceScript* script = go->GetInstanceScript();
        return !script || script->GetData(DATA_STORY_STEP) != RAZE_THE_BLACK_CITY || _opened ||
            !player->IsAlive() || !OnMission(player);
    }

    void OnStateChanged(uint32 state, Unit* user) override
    {
        if (state == GO_ACTIVATED && user && user->IsPlayer())
            Rescue(user->GetGUID());
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_RESCUE && !_opened)
        {
            go->SetGoState(GO_STATE_ACTIVE);
            Rescue(ObjectGuid::Empty);
        }
    }

private:
    void Rescue(ObjectGuid rescuer)
    {
        if (_opened || go->GetMapId() != MAP_BROKEN_SHORE)
            return;

        InstanceScript* script = go->GetInstanceScript();
        if (!script || script->GetData(DATA_STORY_STEP) != RAZE_THE_BLACK_CITY)
            return;

        for (uint32 entry : { NPC_ARGENT_SCOUT, NPC_ARGENT_CAPTIVE, NPC_DAWNBRINGER, NPC_DAWNBRINGER_FEMALE })
            if (Creature* prisoner = go->FindNearestCreature(entry, 2.0f))
            {
                if (prisoner->AI()->GetData(DATA_RESCUED))
                    continue;

                prisoner->AI()->SetGUID(rescuer, DATA_RESCUED);
                if (!prisoner->AI()->GetData(DATA_RESCUED))
                    continue;

                _opened = true;
                go->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
                // The two wounded scouts on Varian's path are part of the
                // introduction. Only the prison camp counts toward the bar.
                if (go->GetEntry() == GO_LEGION_CAGE)
                    script->SetData(DATA_PRISONER_RESCUED, 1);
                break;
            }
    }

    bool _opened = false;
};

struct npc_broken_shore_cannon : public NullCreatureAI
{
    explicit npc_broken_shore_cannon(Creature* creature) : NullCreatureAI(creature) { }

    void PassengerBoarded(Unit* rider, int8 /*seat*/, bool apply) override
    {
        if (!apply || !rider->IsPlayer())
            return;

        if (!me->HasAura(SPELL_FEL_FURNACE))
            me->CastSpell(me, SPELL_FEL_FURNACE, true);
    }
};

// The ashes use personal treasure 67299. Do not despawn the chest or
// consume another participant's share when someone takes the locket.
struct go_broken_shore_ashes : public GameObjectAI
{
    explicit go_broken_shore_ashes(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool isUse) override
    {
        if (go->GetMapId() != MAP_BROKEN_SHORE)
            return false;

        if (isUse && OnMission(player) && player->IsAlive() && !_looted.count(player->GetGUID()) &&
            !player->HasItemCount(ITEM_CHARRED_LOCKET, 1, true) && player->AddItem(ITEM_CHARRED_LOCKET, 1))
            _looted.insert(player->GetGUID());

        return true;
    }

private:
    GuidUnorderedSet _looted;
};

class scene_broken_shore_city : public SceneScript
{
public:
    scene_broken_shore_city() : SceneScript("scene_broken_shore_city") { }

    void OnSceneTriggerEvent(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/, std::string const& trigger) override
    {
        if (trigger == "port")
            Arrive(player);
    }

    void OnSceneCancel(Player* player, uint32 sceneId, SceneTemplate const* scene) override
    {
        OnSceneComplete(player, sceneId, scene);
    }

    void OnSceneComplete(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/) override
    {
        Arrive(player);
        if (player->GetMapId() == MAP_BROKEN_SHORE && OnMission(player))
            player->CastSpell(player, SPELL_STAGE_THREE_DONE, true);
    }

private:
    static void Arrive(Player* player)
    {
        if (player->GetMapId() == MAP_BROKEN_SHORE && OnMission(player))
            if (InstanceScript* script = player->GetInstanceScript())
                script->SetGuidData(DATA_CITY_ARRIVAL, player->GetGUID());
    }
};

void AddSC_broken_shore_city()
{
    RegisterCreatureAI(npc_broken_shore_prisoner);
    RegisterCreatureAI(npc_broken_shore_cannon);
    RegisterGameObjectAI(go_broken_shore_cage);
    RegisterGameObjectAI(go_broken_shore_ashes);
    new scene_broken_shore_city();
}
