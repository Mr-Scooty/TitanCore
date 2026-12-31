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

using namespace JadeForest;

namespace
{
    enum Quests
    {
        QUEST_APPLEBLOOM = 31739,
        QUEST_ELLIE      = 31772,
        QUEST_GI_OH      = 31978
    };

    struct Delivery
    {
        uint32 Carrier;
        uint32 Credit;
        uint32 Greeting;
        uint32 Auras[6];
        uint32 Lines[6];
    };

    Delivery const Applebloom =
    {
        66209, 64354, 67365,
        { 131855, 131856, 131857, 131858, 131859, 131860 },
        { 67351, 67352, 67353, 67354, 67355, 67356 }
    };

    Delivery const Honeybrew =
    {
        66874, 66873, 68021,
        { 131417, 131433, 131418, 131434, 131419, 131435 },
        { 68128, 68110, 68126, 68111, 68129, 68133 }
    };

    uint32 ActiveDelivery(Player* owner)
    {
        if (owner && owner->GetMapId() == 870 && owner->IsAlive())
            for (uint32 quest : { QUEST_APPLEBLOOM, QUEST_ELLIE, QUEST_GI_OH })
                if (Needs(owner, quest) || owner->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE)
                    return quest;
        return 0;
    }

    Delivery const& Route(uint32 quest)
    {
        return quest == QUEST_APPLEBLOOM ? Applebloom : Honeybrew;
    }

    // The objective is authoritative even after logout or losing the follower.
    void SetKegs(Creature* carrier, Delivery const& delivery, uint32 count)
    {
        for (uint32 spell : delivery.Auras)
            carrier->RemoveAurasDueToSpell(spell);
        if (count && count <= 6)
            carrier->CastSpell(carrier, delivery.Auras[count - 1], true);
    }

    TempSummon* GetCarrier(Player* player, uint32 quest)
    {
        Delivery const& delivery = Route(quest);
        TempSummon* carrier = FindCompanion(player, delivery.Carrier);
        if (!carrier)
        {
            carrier = player->SummonCreature(delivery.Carrier, player->GetNearPosition(2.0f, 2.4f), TEMPSUMMON_MANUAL_DESPAWN, 0, 0, true);
            if (carrier)
            {
                carrier->GetMotionMaster()->MoveFollow(player, 2.0f, 2.4f);
                SetKegs(carrier, delivery, player->GetReqKillOrCastCurrentCount(quest, delivery.Credit));
            }
        }
        return carrier;
    }
}

struct npc_jade_keg_carrier : public PassiveAI
{
    explicit npc_jade_keg_carrier(Creature* creature) : PassiveAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsSummon())
            return;
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        _timer = 1000;

        Unit* owner = me->ToTempSummon()->GetSummoner();
        uint32 quest = owner ? ActiveDelivery(owner->ToPlayer()) : 0;
        if (!quest || Route(quest).Carrier != me->GetEntry() || !me->IsWithinDistInMap(owner, 100.0f))
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (me->GetEntry() == Honeybrew.Carrier && ++_idle >= 45)
        {
            uint32 const lines[] = { 68119, 68115, 68114, 68116, 68121 };
            JadeForest::Talk(owner->ToPlayer(), me, lines[_line]);
            _line = (_line + 1) % std::size(lines);
            _idle = 0;
        }
    }

private:
    uint32 _timer = 1000;
    uint8 _idle = 0;
    uint8 _line = 0;
};

class go_jade_keg : public GameObjectScript
{
public:
    explicit go_jade_keg(char const* name) : GameObjectScript(name) { }

    bool OnGossipHello(Player* player, GameObject* barrel) override
    {
        uint32 quest = ActiveDelivery(player);
        if (!quest || !Needs(player, quest) || (barrel->GetEntry() == 215695) != (quest != QUEST_APPLEBLOOM) ||
            barrel->getLootState() != GO_READY || !barrel->isSpawned())
            return true;

        Delivery const& delivery = Route(quest);
        uint32 count = player->GetReqKillOrCastCurrentCount(quest, delivery.Credit);
        if (count < 6)
            if (TempSummon* carrier = GetCarrier(player, quest))
            {
                barrel->SetLootState(GO_JUST_DEACTIVATED);
                carrier->SetFacingToObject(barrel);
                carrier->HandleEmoteCommand(EMOTE_ONESHOT_LOOT);
                player->KilledMonsterCredit(delivery.Credit);
                SetKegs(carrier, delivery, count + 1);
                JadeForest::Talk(player, carrier, delivery.Lines[count]);
            }

        return true;
    }
};

class player_jade_priorities : public PlayerScript
{
public:
    player_jade_priorities() : PlayerScript("player_jade_priorities") { }

    void OnLogin(Player* player, bool /*first*/) override { RestoreCarrier(player); }
    void OnMapChanged(Player* player) override { RestoreCarrier(player); }

    void OnQuestStatusChange(Player* player, uint32 quest) override
    {
        if ((quest != QUEST_APPLEBLOOM && quest != QUEST_ELLIE && quest != QUEST_GI_OH) ||
            !player->IsInWorld() || player->GetMapId() != 870)
            return;

        Delivery const& delivery = Route(quest);
        if (Needs(player, quest))
            Line(player, GetCarrier(player, quest), delivery.Greeting, 500);
        else if (player->GetQuestStatus(quest) != QUEST_STATUS_COMPLETE)
            if (TempSummon* carrier = FindCompanion(player, delivery.Carrier))
            {
                if (quest != QUEST_APPLEBLOOM && !player->GetQuestRewardStatus(quest))
                    JadeForest::Talk(player, carrier, 68084);
                carrier->DespawnOrUnsummon();
            }
    }

private:
    static void RestoreCarrier(Player* player)
    {
        if (ActiveDelivery(player))
            After(player, 500, [](Player* owner)
            {
                if (uint32 quest = ActiveDelivery(owner))
                    GetCarrier(owner, quest);
            });
    }
};

void AddSC_jade_forest_kegs()
{
    new GenericCreatureScript<npc_jade_keg_carrier>("npc_jade_teng");
    new GenericCreatureScript<npc_jade_keg_carrier>("npc_jade_gi_oh");
    new go_jade_keg("go_jade_applebloom_cider");
    new go_jade_keg("go_jade_honeybrew");
    new player_jade_priorities();
}
