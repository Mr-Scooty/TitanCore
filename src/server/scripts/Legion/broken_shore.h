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

#ifndef LEGION_BROKEN_SHORE_H
#define LEGION_BROKEN_SHORE_H

#include "legion_intro.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include <algorithm>

namespace BrokenShore
{
    inline float InvaderHealthScale(uint32 players)
    {
        return 0.20f + 0.04f * std::max(1u, std::min(players, 20u));
    }

    struct SoldierAI : public ScriptedAI
    {
        using ScriptedAI::ScriptedAI;

        static constexpr uint32 PointMarch = 1;

        static void ProtectMarch(Creature* actor, bool apply)
        {
            // Erupting Slam and Fel Stomp can replace a scripted spline
            // with a knockback. Keep the damage and protect only the march.
            actor->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, apply);
            actor->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK_DEST, apply);
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (type == EFFECT_MOTION_TYPE && id == PointMarch)
                ProtectMarch(me, false);
        }

        void EnterEvadeMode(EvadeReason why) override
        {
            // The march already takes us to the new home position. A
            // pathfinding request here would go under the summoned bridge.
            if (!me->HasReactState(REACT_PASSIVE))
                ScriptedAI::EnterEvadeMode(why);
            else if (_EnterEvadeMode(why))
                Reset();
        }
    };

    enum Steps : uint32
    {
        THE_BROKEN_SHORE    = 1504,
        STORM_THE_BEACH     = 1522,
        DEFEAT_COMMANDER    = 2685,
        FIND_VARIAN         = 1589,
        DESTROY_THE_PORTAL  = 1532,
        RAZE_THE_BLACK_CITY = 1505,
        THE_HIGHLORD        = 1506,
        KROSUS              = 1761,
        STOP_GULDAN         = 2084
    };

    enum Events : uint32
    {
        REACH_THE_SHORE    = 44060,
        KILL_DEMON         = 44095,
        DESTROY_SPIRE      = 44077,
        KILL_FEL_LORD      = 52643,
        KILL_ARGANOTH      = 45131,
        LOCATE_VARIAN      = 45228,
        SHATTER_ANCHOR     = 45288,
        CITY_ONE           = 44384,
        CITY_TWO           = 53062,
        CITY_FIVE          = 53063,
        CITY_TEN           = 53064,
        LOCATE_TIRION      = 50027,
        KILL_KROSUS        = 44669,
        CONFRONT_GULDAN    = 44826
    };

    enum Spells : uint32
    {
        SPELL_LEAVE_STORMWIND    = 216356,
        SPELL_INTRO_SKYBOX       = 217061,
        SPELL_ENTER_SCENARIO     = 217273,
        SPELL_SHIPWRECK          = 199357,
        SPELL_STAGE_ONE_PORT     = 199358,
        SPELL_STAGE_TWO_SCENE    = 218626,
        SPELL_STAGE_TWO_SIGHT    = 218636,
        SPELL_STAGE_TWO_PORT     = 227791,
        SPELL_FEL_ARTILLERY      = 188901,
        SPELL_STAGE_THREE_SCENE  = 181926,
        SPELL_STAGE_THREE_PORT   = 181546,
        SPELL_STAGE_THREE_DONE   = 181678,
        SPELL_PORTAL_DESPAWN     = 183842,
        SPELL_SUMMON_ICE         = 220571,
        SPELL_FEL_CHAINS         = 186589,
        SPELL_GAZE_OF_SARGERAS   = 181559,
        SPELL_BROKEN_SHORE_END   = 208513,
        SPELL_RETURN_TO_SKYFIRE  = 208514
    };

    enum Scenes : uint32
    {
        SCENE_TOMB_OF_SARGERAS = 1340,
        SCENE_CANNONBALLS      = 1351,
        PACKAGE_TOMB_OF_SARGERAS = 1666,
        PACKAGE_CANNONBALLS      = 1677,
        PACKAGE_CLIFF            = 1678,
        PACKAGE_BLACK_CITY       = 1691
    };

    enum Creatures : uint32
    {
        NPC_ANGELICA             = 101084,
        NPC_TIDESONG             = 101086,
        NPC_GENN                 = 90717,
        NPC_JAINA                = 90714,
        NPC_VARIAN               = 90713,
        NPC_MEKKATORQUE          = 90716,
        NPC_KIRIN_TOR_MAGE       = 91353,
        NPC_KIRIN_TOR_MAGE_2     = 97496,
        NPC_IRONFORGE_CANNONEER  = 92586,
        NPC_GILNEAN_GUARD        = 93219,
        NPC_GILNEAN_GUARD_2      = 97486,
        NPC_GILNEAN_GUARD_3      = 101056,
        NPC_GILNEAN_GUARD_4      = 101057,
        NPC_GNOMEREGAN_TINKERER  = 91949,
        NPC_GNOMEREGAN_TINKERER_2 = 92122,
        NPC_STORMWIND_KNIGHT     = 94209,
        NPC_STORMWIND_KNIGHT_2   = 97503,
        NPC_DREADHOUND           = 90686,
        NPC_LEGIONNAIRE_KURDUZ   = 109591,
        NPC_LEGIONNAIRE_RAKKAN   = 109604,
        NPC_LEGIONNAIRE_ZARDAK   = 109592,
        NPC_FEL_LORD_KURDUZ      = 91588,
        NPC_FEL_LORD_RAKKAN      = 109586,
        NPC_FEL_LORD_ZARDAK      = 109587,
        NPC_ANCHOR_VEHICLE       = 109494,
        NPC_ANCHORING_CRYSTAL    = 91704,
        NPC_ARGANOTH             = 90705,
        NPC_FELBLAZE_INFERNAL    = 93060,
        NPC_EREDAR_CHAOS_GUARD   = 90525,
        NPC_MOARG_PAINBRINGER   = 92564,
        NPC_SHIELDED_ANCHOR      = 101667,
        NPC_PORTAL_FOCUS         = 55091,
        NPC_COMMAND_SHIP         = 101103,
        NPC_ARGENT_SCOUT         = 92121,
        NPC_ARGENT_CAPTIVE       = 105217,
        NPC_DAWNBRINGER          = 94223,
        NPC_DAWNBRINGER_FEMALE   = 97502,
        NPC_UNATTENDED_CANNON    = 100959,
        NPC_FELFIRE_IMP          = 90506,
        NPC_INFERNAL_SIEGEBREAKER = 91967,
        NPC_FELGUARD_INVADER     = 91970,
        NPC_LIVING_FELBLAZE      = 94189,
        NPC_BURNING_SENTRY       = 94190,
        NPC_BURNING_TERRORHOUND  = 94191,
        NPC_SOULBOUND_DESTRUCTOR = 97510,
        NPC_MOTHER_VIRILA        = 100621,
        NPC_FELSLAG_IMP          = 102696,
        NPC_BAELINAR             = 102697,
        NPC_ANOSTRONOTH          = 102698,
        NPC_VARUDIS              = 102699,
        NPC_CITY_PAINBRINGER     = 102701,
        NPC_WRATHGUARD_DREADBLADE = 102702,
        NPC_FEL_LORD_DUKAZ       = 102703,
        NPC_FEL_LORD_ZARNOZ      = 102704,
        NPC_FEL_LORD_RAKAZ       = 102705,
        NPC_GRINNING_SHADOWSTALKER = 102706,
        NPC_MALIFICUS            = 110614,
        NPC_ENSLAVED_DAWNBRINGER = 110615,
        NPC_DARK_WORSHIPPER      = 110616,
        NPC_SHADOWSWORN_HARBINGER = 110617,
        NPC_TIRION               = 91951,
        NPC_VOLJIN               = 90708,
        NPC_SYLVANAS             = 90709,
        NPC_BAINE                = 90710,
        NPC_THRALL               = 90711,
        NPC_EARTHEN_RING_SHAMAN  = 90712,
        NPC_DARK_RANGER          = 112920,
        NPC_DARKSPEAR_HEADHUNTER = 93704,
        NPC_THUNDER_BLUFF_BRAVE  = 97525,
        NPC_FEL_LAVA             = 113129,
        NPC_KROSUS_SENTRY        = 113130,
        NPC_KROSUS_FELBLAZE      = 113131,
        NPC_KROSUS               = 90544,
        NPC_FELSTALKER_DREADHOUND = 105199,
        NPC_SHADOWSTALKER        = 111074,
        NPC_SPINEBREAKER         = 105205,
        NPC_LORD_JARAXXUS        = 105179,
        NPC_BRUTALLUS            = 91902,
        NPC_TICHONDRIUS          = 90688,
        NPC_GULDAN               = 94276
    };

    enum Actions : int32
    {
        ACTION_LAND = 1,
        ACTION_RESCUE,
        ACTION_TIRION,
        ACTION_CONFRONT_GULDAN
    };

    enum Data : uint32
    {
        DATA_CLIFF_ARRIVAL = 10,
        DATA_CITY_ARRIVAL,
        DATA_PRISONER_RESCUED,
        DATA_RESCUED,
        DATA_DEMON_SLAIN,
        DATA_DEFEND_BANK,
        DATA_EXTRACT_SURVIVORS
    };

    enum Conversations : uint32
    {
        CONVERSATION_CRYSTALS    = 949,
        CONVERSATION_FIRST_SPIRE = 950,
        CONVERSATION_ARGANOTH    = 951,
        CONVERSATION_NEXT_SPIRE  = 952,
        CONVERSATION_LAST_SPIRE  = 953,
        CONVERSATION_LANDING     = 954,
        CONVERSATION_WOUNDED     = 957,
        CONVERSATION_DEFEATED    = 958,
        CONVERSATION_CLIFF       = 959,
        CONVERSATION_ADVANCE     = 960,
        CONVERSATION_PORTAL      = 1042,
        CONVERSATION_ANCHORS     = 1043,
        CONVERSATION_INFERNALS   = 1050,
        CONVERSATION_CRUSADE     = 1750,
        CONVERSATION_REGROUP     = 1751,
        CONVERSATION_THE_HIGHLORD = 1788,
        CONVERSATION_FORDRING     = 1794,
        CONVERSATION_KROSUS_75    = 3581,
        CONVERSATION_KROSUS_50    = 3582,
        CONVERSATION_KROSUS_25    = 3583,
        CONVERSATION_KROSUS_DIES  = 3584,
        CONVERSATION_THE_RIDGE    = 3585,
        CONVERSATION_COMBINED_ARMIES = 3591,
        CONVERSATION_SECOND_SPIRE = 2865
    };

    enum GameObjects : uint32
    {
        GO_BATTLESHIP       = 251513,
        GO_WRECK            = 251604,
        GO_SPIRE_OF_WOE     = 240194,
        GO_LEGION_GATEWAY   = 240211,
        GO_SIEGE_CANNON     = 240214,
        GO_PORTAL_ONE       = 254015,
        GO_PORTAL_TWO       = 254016,
        GO_PORTAL_THREE     = 254017,
        GO_PORTAL_FOUR      = 254018,
        GO_LEGION_CAGE      = 240535,
        GO_ICE_BRIDGE       = 242549,
        GO_HORDE_BRIDGE     = 254234,
        GO_LEGION_CAGE_PATH = 248819
    };

    // Beach spires and city cannons use the same rotating vehicle and
    // passengers. Only the structure under the vehicle identifies the goal.
    inline GameObject* FindAnchorObjective(Unit const* vehicle, uint32 step)
    {
        if (step == STORM_THE_BEACH)
            return vehicle->FindNearestGameObject(GO_SPIRE_OF_WOE, 10.0f);
        if (step == RAZE_THE_BLACK_CITY)
            return vehicle->FindNearestGameObject(GO_SIEGE_CANNON, 10.0f);
        return nullptr;
    }

    inline bool OnMission(Player const* player)
    {
        return player->GetTeam() == ALLIANCE &&
            (player->GetQuestStatus(LegionIntro::QUEST_THE_BATTLE_FOR_BROKEN_SHORE) == QUEST_STATUS_INCOMPLETE ||
             player->GetQuestStatus(LegionIntro::QUEST_BROKEN_SHORE_BOOST) == QUEST_STATUS_INCOMPLETE);
    }

    inline bool AssaultComplete(Player const* player)
    {
        return player->GetTeam() == ALLIANCE &&
            (player->GetQuestStatus(LegionIntro::QUEST_THE_BATTLE_FOR_BROKEN_SHORE) == QUEST_STATUS_COMPLETE ||
             player->GetQuestStatus(LegionIntro::QUEST_BROKEN_SHORE_BOOST) == QUEST_STATUS_COMPLETE);
    }
}

#endif
