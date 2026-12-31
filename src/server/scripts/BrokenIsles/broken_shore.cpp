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
#include "DB2Stores.h"
#include "Player.h"
#include "SceneMgr.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "WorldSession.h"

using namespace BrokenShore;

namespace
{
    bool CanSail(Player* player)
    {
        return player->GetMapId() == 0 && OnMission(player) && player->IsAlive() &&
            !player->IsInCombat() && !player->IsBeingTeleported() && !player->IsInFlight();
    }
}

class npc_legion_captain_angelica : public CreatureScript
{
public:
    npc_legion_captain_angelica() : CreatureScript("npc_legion_captain_angelica") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (CanSail(player) && !player->HasAura(SPELL_LEAVE_STORMWIND))
        {
            BroadcastTextEntry const* option = sBroadcastTextStore.LookupEntry(114581);
            BroadcastTextEntry const* confirmation = sBroadcastTextStore.LookupEntry(114582);
            if (option && confirmation)
            {
                LocaleConstant locale = player->GetSession()->GetSessionDbcLocale();
                AddGossipItemFor(player, GOSSIP_ICON_CHAT, DB2Manager::GetBroadcastTextValue(option, locale),
                    GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF, DB2Manager::GetBroadcastTextValue(confirmation, locale), 0, false);
            }
            else
                AddGossipItemFor(player, 19870, 0, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);
        }

        SendGossipMenuFor(player, 29515, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (action == GOSSIP_ACTION_INFO_DEF && CanSail(player) && !player->HasAura(SPELL_LEAVE_STORMWIND))
            player->CastSpell(player, SPELL_LEAVE_STORMWIND, true);

        return true;
    }
};

class scene_legion_leave_stormwind : public SceneScript
{
public:
    scene_legion_leave_stormwind() : SceneScript("scene_legion_leave_stormwind") { }

    void OnSceneCancel(Player* player, uint32 sceneId, SceneTemplate const* scene) override
    {
        OnSceneComplete(player, sceneId, scene);
    }

    void OnSceneComplete(Player* player, uint32 /*sceneId*/, SceneTemplate const* /*scene*/) override
    {
        if (!CanSail(player) || !player->IsWithinDist3d(-8336.25f, 1376.66f, 9.12f, 35.0f))
            return;

        // The LFG entrance (WorldSafeLocs 4981) is relative to the ship.
        // Transfer to the first waypoint before boarding the moving transport.
        player->TeleportTo(LegionIntro::MAP_BROKEN_SHORE, -1067.65f, 1919.06f, 10.21f, 0.0f);
    }
};

class scene_broken_shore_cliff : public SceneScript
{
public:
    scene_broken_shore_cliff() : SceneScript("scene_broken_shore_cliff") { }

    void OnSceneTriggerEvent(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/, std::string const& trigger) override
    {
        if (player->GetMapId() != LegionIntro::MAP_BROKEN_SHORE || !OnMission(player))
            return;

        if (trigger == "farsight" && !player->GetDynObject(SPELL_STAGE_TWO_SIGHT))
            player->CastSpell(player, SPELL_STAGE_TWO_SIGHT, true);
        else if (trigger == "teleport")
            Arrive(player);
    }

    void OnSceneCancel(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/) override
    {
        Arrive(player);
    }

    void OnSceneComplete(Player* player, uint32 /*instanceId*/, SceneTemplate const* /*scene*/) override
    {
        Arrive(player);
    }

private:
    static void Arrive(Player* player)
    {
        player->RemoveDynObject(SPELL_STAGE_TWO_SIGHT);
        player->RemoveAurasDueToSpell(SPELL_STAGE_TWO_SIGHT);
        if (player->GetMapId() == LegionIntro::MAP_BROKEN_SHORE && OnMission(player))
            if (InstanceScript* script = player->GetInstanceScript())
                script->SetGuidData(DATA_CLIFF_ARRIVAL, player->GetGUID());
    }
};

void AddSC_broken_shore()
{
    new scene_broken_shore_cliff();
    new npc_legion_captain_angelica();
    new scene_legion_leave_stormwind();
}
