/*
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 3 of the License, or (at your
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
#include "CombatAI.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include <algorithm>

namespace
{
enum KezanQuests
{
    QUEST_ROLLING_WITH_MY_HOMIES = 14071,
    QUEST_ROBBING_HOODS          = 14121,
    QUEST_GREAT_BANK_HEIST       = 14122,
    QUEST_LIBERATE_KAJAMITE      = 14124
};

struct FriendPickup
{
    uint32 Waiting;
    uint32 Passenger;
    int8 Seat;
};

FriendPickup const Friends[] =
{
    { 34892, 34957, 1 }, // Ace
    { 34954, 34958, 2 }, // Gobber
    { 34890, 34959, 3 }  // Izzy
};

// Summon at the driver's feet. The random offset can put the car on
// the other side of a wall and break the triggered ride spell.
class spell_kezan_hot_rod : public SpellScript
{
    PrepareSpellScript(spell_kezan_hot_rod);

    void SetDestination(SpellDestination& dest)
    {
        dest.Relocate(GetCaster()->GetPosition());
    }

    void Register() override
    {
        if (m_scriptSpellId == 70321)
            OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_kezan_hot_rod::SetDestination, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
        else
            OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_kezan_hot_rod::SetDestination, EFFECT_0, TARGET_DEST_CASTER_RADIUS);
    }
};

struct npc_kezan_hot_rod : VehicleAI
{
    explicit npc_kezan_hot_rod(Creature* creature) : VehicleAI(creature) { }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (caster == me && spell->Id == 66299) // Radio
            if (Player* driver = ObjectAccessor::GetPlayer(*me, _driver))
            {
                _radio = !_radio;
                me->PlayDirectMusic(_radio ? 23406 : 0, driver);
            }
    }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        if (Creature* rider = passenger->ToCreature())
        {
            if (!apply)
                rider->DespawnOrUnsummon();
            else if (Player* driver = ObjectAccessor::GetPlayer(*me, _driver))
                for (FriendPickup const& pickup : Friends)
                    if (pickup.Seat == seat && pickup.Passenger == rider->GetEntry())
                        driver->KilledMonsterCredit(pickup.Passenger);
            return;
        }

        if (seat != 0)
            return;

        if (apply)
            _driver = passenger->GetGUID();
        else
        {
            if (_radio)
                me->PlayDirectMusic(0, passenger->ToPlayer());
            _driver.Clear();
            me->DespawnOrUnsummon(Milliseconds(100));
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 250;
        Player* driver = ObjectAccessor::GetPlayer(*me, _driver);
        if (!driver || driver->GetVehicleBase() != me)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (driver->GetQuestStatus(QUEST_ROBBING_HOODS) == QUEST_STATUS_INCOMPLETE)
            if (Creature* looter = me->FindNearestCreature(35234, 4.0f))
                if (driver->AddItem(47530, 1)) // Stolen Loot
                    looter->DespawnOrUnsummon();

        // Restore the seats from the driver's quest log when the keys are reused.
        QuestStatus status = driver->GetQuestStatus(QUEST_ROLLING_WITH_MY_HOMIES);
        for (FriendPickup const& rider : Friends)
        {
            if (me->GetVehicleKit()->GetPassenger(rider.Seat))
                continue;

            bool pickedUp = status == QUEST_STATUS_REWARDED || driver->GetReqKillOrCastCurrentCount(QUEST_ROLLING_WITH_MY_HOMIES, rider.Passenger);
            if (!pickedUp && (status != QUEST_STATUS_INCOMPLETE || !me->FindNearestCreature(rider.Waiting, 10.0f)))
                continue;

            if (Creature* passenger = me->SummonCreature(rider.Passenger, me->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN))
            {
                passenger->SetReactState(REACT_PASSIVE);
                passenger->EnterVehicle(me, rider.Seat);
            }
        }
    }

private:
    ObjectGuid _driver;
    bool _radio = false;
    uint32 _timer = 1000;
};
enum Footbomb
{
    QUEST_NECESSARY_ROUGHNESS = 24502,
    QUEST_FOURTH_AND_GOAL     = 24503,
    QUEST_FOURTH_AND_GOAL_ALT = 28414,

    NPC_BUCCANEER             = 37179,
    NPC_SHARK                 = 37114,
    NPC_GOAL                  = 37203,
    NPC_DEATHWING             = 48572,

    SPELL_THROW_IMPACT        = 69993,
    SPELL_KICK_IMPACT         = 70052,
    SPELL_EARTHQUAKE          = 90615,
    SOUND_DEATHWING           = 23230
};

struct npc_kezan_buccaneer : VehicleAI
{
    explicit npc_kezan_buccaneer(Creature* creature) : VehicleAI(creature), _sharks(me) { }

    void IsSummonedBy(Unit* summoner) override
    {
        me->SetControlled(true, UNIT_STATE_ROOT);
        me->SetFacingTo(float(M_PI));
        // Only the first summon spell has a built-in control vehicle effect.
        if (me->GetEntry() != NPC_BUCCANEER)
            summoner->EnterVehicle(me);
    }

    void PassengerBoarded(Unit*, int8 seat, bool apply) override
    {
        if (!apply && seat == 0)
        {
            _sharks.DespawnAll();
            me->DespawnOrUnsummon(Milliseconds(100));
        }
    }

    Player* GetDriver() const
    {
        if (Unit* driver = me->GetVehicleKit()->GetPassenger(0))
            return driver->ToPlayer();
        return nullptr;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 1000;
        Player* player = GetDriver();
        bool throwing = me->GetEntry() == NPC_BUCCANEER;
        if (!player || (throwing ? player->GetQuestStatus(QUEST_NECESSARY_ROUGHNESS) != QUEST_STATUS_INCOMPLETE :
            player->GetQuestStatus(QUEST_FOURTH_AND_GOAL) != QUEST_STATUS_INCOMPLETE && player->GetQuestStatus(QUEST_FOURTH_AND_GOAL_ALT) != QUEST_STATUS_INCOMPLETE))
        {
            _sharks.DespawnAll();
            me->DespawnOrUnsummon();
            return;
        }

        if (!throwing)
            return;

        // Replenish the eight lanes. A missed throw must never strand the driver.
        for (uint8 lane = 0; lane < 8; ++lane)
        {
            if (Creature* shark = ObjectAccessor::GetCreature(*me, _lanes[lane]))
            {
                if (shark->GetPositionX() < -8255.0f)
                    continue;

                shark->DespawnOrUnsummon();
            }

            float y = 1466.0f + 5.0f * lane;
            if (Creature* shark = me->SummonCreature(NPC_SHARK, -8318.0f, y, 45.7f, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 40000))
            {
                _lanes[lane] = shark->GetGUID();
                _sharks.Summon(shark);
                shark->SetReactState(REACT_PASSIVE);
                shark->SetWalk(true);
                shark->GetMotionMaster()->MovePoint(1, -8253.0f, y, 41.6f, false);
            }
        }
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _sharks.Despawn(summon);
    }

    void SpellHitTarget(Unit* target, SpellInfo const* spell) override
    {
        Player* player = GetDriver();
        if (!player)
            return;

        if (spell->Id == SPELL_THROW_IMPACT && target->GetEntry() == NPC_SHARK)
        {
            // Adjacent players may be playing on the same field.
            for (ObjectGuid& lane : _lanes)
                if (lane == target->GetGUID())
                {
                    lane.Clear();
                    target->ToCreature()->DespawnOrUnsummon();
                    player->KilledMonsterCredit(NPC_SHARK);
                    break;
                }
        }
        else if (spell->Id == SPELL_KICK_IMPACT && target->GetEntry() == NPC_GOAL && !_scored)
        {
            _scored = true;
            player->KilledMonsterCredit(NPC_GOAL);
            if (Creature* dragon = player->SummonCreature(NPC_DEATHWING, -8400.0f, 1482.0f, 146.0f, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 10000, true))
            {
                dragon->SetReactState(REACT_PASSIVE);
                dragon->SetDisableGravity(true);
                dragon->SetCanFly(true);
                dragon->SetSpeedRate(MOVE_FLIGHT, 4.0f);
                dragon->GetMotionMaster()->MovePoint(1, -8170.0f, 1482.0f, 73.0f, false);
                dragon->PlayDirectSound(SOUND_DEATHWING, player);
            }
            player->CastSpell(player, SPELL_EARTHQUAKE, true);
            _timer = 8000;
        }
    }

private:
    SummonList _sharks;
    ObjectGuid _lanes[8];
    uint32 _timer = 1000;
    bool _scored = false;
};
struct PartyFavor
{
    uint32 Request;
    uint32 Spell;
    SpellCustomErrors Error;
    uint8 Response;
};

PartyFavor const PartyFavors[] =
{
    { 75042, 66909, SPELL_CUSTOM_ERROR_PARTYGOER_MORE_BUBBLY,    5 },
    { 75044, 66910, SPELL_CUSTOM_ERROR_PARTYGOER_NEED_BUCKET,    6 },
    { 75046, 66911, SPELL_CUSTOM_ERROR_PARTYGOER_WANT_TO_DANCE,  7 },
    { 75048, 66912, SPELL_CUSTOM_ERROR_PARTYGOER_WANT_FIREWORKS, 8 },
    { 75050, 66913, SPELL_CUSTOM_ERROR_PARTYGOER_WANT_APPETIZER, 9 }
};

class spell_kezan_party_favor : public SpellScript
{
    PrepareSpellScript(spell_kezan_party_favor);

    enum Party
    {
        NPC_PARTYGOER        = 35175,
        NPC_PARTYGOER_TALK   = 35186,
        SPELL_PARTY_ENSEMBLE = 66908,
        SPELL_HAPPY          = 66916
    };

    SpellCastResult CheckGuest()
    {
        Unit* guest = GetExplTargetUnit();
        if (!GetCaster()->IsPlayer() || !GetCaster()->HasAura(SPELL_PARTY_ENSEMBLE) || !guest ||
            (guest->GetEntry() != NPC_PARTYGOER && guest->GetEntry() != NPC_PARTYGOER_TALK) ||
            guest->HasAura(SPELL_HAPPY, GetCaster()->GetGUID()))
            return SPELL_FAILED_BAD_TARGETS;

        for (PartyFavor const& favor : PartyFavors)
            if (guest->HasAura(favor.Request))
            {
                if (GetSpellInfo()->Id == favor.Spell)
                    return SPELL_CAST_OK;

                SetCustomCastResultMessage(favor.Error);
                return SPELL_FAILED_CUSTOM_ERROR;
            }

        return SPELL_FAILED_BAD_TARGETS;
    }

    void Entertain(SpellEffIndex)
    {
        Creature* guest = GetHitCreature();
        Player* player = GetCaster()->ToPlayer();
        if (!guest || !player || guest->HasAura(SPELL_HAPPY, player->GetGUID()))
            return;

        for (PartyFavor const& favor : PartyFavors)
            if (favor.Spell == GetSpellInfo()->Id && guest->HasAura(favor.Request))
            {
                // The request belongs to the spawn. Remember the response per host.
                if (Aura* happy = player->AddAura(SPELL_HAPPY, guest))
                    happy->SetDuration(60000);

                if (guest->GetEntry() == NPC_PARTYGOER_TALK)
                    guest->AI()->Talk(favor.Response, player);
                guest->HandleEmoteCommand(EMOTE_ONESHOT_CHEER);
                player->KilledMonsterCredit(NPC_PARTYGOER);
                break;
            }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_kezan_party_favor::CheckGuest);
        OnEffectHitTarget += SpellEffectFn(spell_kezan_party_favor::Entertain, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};
enum Vault
{
    NPC_VAULT           = 35486,
    SPELL_SUMMON_VAULT  = 67488,
    SPELL_VAULT_CRACKED = 67492,
    SPELL_TOOL_TIMER    = 67502,
    ITEM_RICHES         = 46858
};

// The prompt groups in creature_text follow the vault's action bar order.
uint32 const VaultTools[] = { 67526, 67508, 67524, 67525, 67522 };

struct go_kezan_vault : GameObjectAI
{
    explicit go_kezan_vault(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool isUse) override
    {
        if (!isUse)
            return false;

        if (player->GetQuestStatus(QUEST_GREAT_BANK_HEIST) == QUEST_STATUS_INCOMPLETE && !player->GetVehicle() && !player->IsInCombat())
            player->CastSpell(player, SPELL_SUMMON_VAULT, true);

        return true;
    }
};

struct npc_kezan_vault : VehicleAI
{
    explicit npc_kezan_vault(Creature* creature) : VehicleAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        if (seat != 0 || !passenger->IsPlayer())
            return;

        if (!apply)
        {
            passenger->RemoveAurasDueToSpell(SPELL_TOOL_TIMER);
            _player.Clear();
            me->DespawnOrUnsummon(Milliseconds(100));
            return;
        }

        _player = passenger->GetGUID();
        me->SetControlled(true, UNIT_STATE_ROOT);
        me->RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_REGENERATE_POWER);
        me->SetMaxPower(POWER_MANA, 100);
        me->SetPower(POWER_MANA, 0);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        Player* player = ObjectAccessor::GetPlayer(*me, _player);
        if (!player || player->GetQuestStatus(QUEST_GREAT_BANK_HEIST) != QUEST_STATUS_INCOMPLETE || _finished)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (_waiting)
            me->ModifyPower(POWER_MANA, -10);

        uint8 index = urand(0, 4);
        _tool = VaultTools[index];
        me->CastSpell(player, SPELL_TOOL_TIMER, true);
        Talk(index, player);
        _timer = 5000;
        _waiting = true;
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (!_waiting || caster->GetGUID() != _player || std::find(std::begin(VaultTools), std::end(VaultTools), spell->Id) == std::end(VaultTools))
            return;

        Player* player = ObjectAccessor::GetPlayer(*me, _player);
        if (!player || player->GetQuestStatus(QUEST_GREAT_BANK_HEIST) != QUEST_STATUS_INCOMPLETE)
            return;

        player->RemoveAurasDueToSpell(SPELL_TOOL_TIMER);
        _waiting = false;
        _timer = 1000;
        me->ModifyPower(POWER_MANA, spell->Id == _tool ? 10 : -10);
        if (me->GetPower(POWER_MANA) == 100)
        {
            _finished = true;
            if (!player->HasItemCount(ITEM_RICHES))
                me->CastSpell(player, SPELL_VAULT_CRACKED, true);
            if (player->HasItemCount(ITEM_RICHES))
            {
                Talk(5, player);
                player->KilledMonsterCredit(NPC_VAULT);
            }
        }
    }

private:
    ObjectGuid _player;
    uint32 _timer = 1000;
    uint32 _tool = 0;
    bool _waiting = false;
    bool _finished = false;
};

class spell_kezan_kablooey_bombs : public SpellScript
{
    PrepareSpellScript(spell_kezan_kablooey_bombs);

    void Blast(SpellEffIndex index)
    {
        PreventHitDefaultEffect(index);
        Player* player = GetCaster()->ToPlayer();
        GameObject* deposit = GetHitGObj();
        if (!player || player->GetQuestStatus(QUEST_LIBERATE_KAJAMITE) != QUEST_STATUS_INCOMPLETE ||
            !deposit || deposit->GetEntry() != 195488 || !deposit->isSpawned())
            return;

        for (uint8 i = 0; i < 3; ++i)
            player->SummonGameObject(195492, deposit->GetNearPosition(1.5f, i * 2.0f * float(M_PI) / 3.0f), QuaternionData(), 60);

        deposit->SetRespawnTime(30);
        deposit->UpdateObjectVisibility();
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_kezan_kablooey_bombs::Blast, EFFECT_0, SPELL_EFFECT_ACTIVATE_OBJECT);
    }
};
enum Evacuation
{
    QUEST_447                 = 14125,
    QUEST_LIFE_SAVINGS        = 14126,
    GO_GENERATOR              = 201735,
    GO_STOVE                  = 201733,
    GO_BED                    = 201734,
    NPC_GASBOT                = 37598,
    NPC_SASSY_DRIVER          = 37680,
    NPC_FIREWORKS             = 37682,
    SPELL_GASBOT_MASTER       = 70253,
    SPELL_GAS_STREAM          = 70256,
    SPELL_EXPLOSION           = 70259,
    SPELL_FIRE                = 70262,
    SPELL_ROPE_LADDER         = 70390,
    SPELL_LIFE_SAVINGS        = 91847,
    SPELL_LOST_ISLES          = 74100,
    MOVIE_KEZAN               = 22,
    ZONE_KEZAN                = 4737
};

struct go_kezan_gasbot_panel : GameObjectAI
{
    explicit go_kezan_gasbot_panel(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool isUse) override
    {
        if (!isUse)
            return false;

        if (player->GetQuestStatus(QUEST_447) != QUEST_STATUS_INCOMPLETE || player->HasAura(SPELL_GASBOT_MASTER) ||
            !player->GetReqKillOrCastCurrentCount(QUEST_447, GO_GENERATOR) ||
            !player->GetReqKillOrCastCurrentCount(QUEST_447, GO_STOVE) ||
            !player->GetReqKillOrCastCurrentCount(QUEST_447, GO_BED))
            return true;

        if (player->SummonCreature(NPC_GASBOT, go->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 25000, 0, true))
            player->CastSpell(player, SPELL_GASBOT_MASTER, true);

        return true;
    }
};

struct npc_kezan_gasbot : ScriptedAI
{
    explicit npc_kezan_gasbot(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(Unit* owner) override
    {
        _owner = owner->GetGUID();
        me->SetReactState(REACT_PASSIVE);
        me->SetWalk(false);
        me->CastSpell(me, SPELL_GAS_STREAM, true);
        Move();
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == _point + 1)
            _arrived = true;
    }

    void UpdateAI(uint32) override
    {
        if (!_arrived)
            return;

        _arrived = false;
        ++_point;
        if (_point < 4)
        {
            Move();
            return;
        }

        if (Player* player = ObjectAccessor::GetPlayer(*me, _owner))
            if (player->HasAura(SPELL_GASBOT_MASTER) && player->GetQuestStatus(QUEST_447) == QUEST_STATUS_INCOMPLETE)
            {
                me->CastSpell(me, SPELL_EXPLOSION, true);
                std::list<Creature*> fireworks;
                me->GetCreatureListWithEntryInGrid(fireworks, NPC_FIREWORKS, 45.0f);
                for (Creature* bunny : fireworks)
                    if (Aura* fire = bunny->AddAura(SPELL_FIRE, bunny))
                        fire->SetDuration(20000);

                player->RemoveAurasDueToSpell(SPELL_GASBOT_MASTER);
                player->KilledMonsterCredit(NPC_GASBOT);
            }

        me->DespawnOrUnsummon(Milliseconds(1000));
    }

private:
    void Move()
    {
        static Position const path[] =
        {
            { -8431.0f, 1343.0f, 102.0f },
            { -8416.0f, 1350.0f, 102.0f },
            { -8398.0f, 1349.0f, 102.0f },
            { -8396.0f, 1369.0f, 102.0f }
        };
        me->GetMotionMaster()->MovePoint(_point + 1, path[_point]);
    }

    ObjectGuid _owner;
    uint32 _point = 0;
    bool _arrived = false;
};

struct go_kezan_yacht : GameObjectAI
{
    explicit go_kezan_yacht(GameObject* object) : GameObjectAI(object) { }

    bool GossipHello(Player* player, bool isUse) override
    {
        if (!isUse)
            return false;

        if (player->GetQuestStatus(QUEST_LIFE_SAVINGS) == QUEST_STATUS_COMPLETE && !player->GetVehicle())
            player->CastSpell(player, SPELL_ROPE_LADDER, true);
        return true;
    }
};

class player_kezan_evacuation : public PlayerScript
{
public:
    player_kezan_evacuation() : PlayerScript("player_kezan_evacuation") { }

    void OnMovieComplete(Player* player, uint32 movie) override
    {
        if (movie == MOVIE_KEZAN)
            LeaveKezan(player);
    }

    void OnLogin(Player* player, bool) override
    {
        // A disconnect during the movie must not strand a rewarded player.
        LeaveKezan(player);
    }

private:
    static void LeaveKezan(Player* player)
    {
        if (player->GetZoneId() != ZONE_KEZAN || player->GetQuestStatus(QUEST_LIFE_SAVINGS) != QUEST_STATUS_REWARDED)
            return;

        player->RemoveAurasDueToSpell(SPELL_LIFE_SAVINGS);
        player->CastSpell(player, SPELL_LOST_ISLES, true);
    }
};

struct npc_kezan_sassys_hot_rod : VehicleAI
{
    explicit npc_kezan_sassys_hot_rod(Creature* creature) : VehicleAI(creature) { }

    void PassengerBoarded(Unit* passenger, int8 seat, bool apply) override
    {
        if (!apply && seat == 1)
            me->DespawnOrUnsummon(Milliseconds(100));
        else if (!apply && passenger->GetEntry() == NPC_SASSY_DRIVER)
            passenger->ToCreature()->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 200;
        Unit* passenger = me->GetVehicleKit()->GetPassenger(1);
        if (!passenger || !passenger->IsPlayer() || passenger->ToPlayer()->GetQuestStatus(QUEST_LIFE_SAVINGS) != QUEST_STATUS_COMPLETE)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (!me->movespline->Finalized())
            return;

        switch (_stage++)
        {
            case 0:
            {
                if (Creature* sassy = me->SummonCreature(NPC_SASSY_DRIVER, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 60000))
                {
                    sassy->SetReactState(REACT_PASSIVE);
                    sassy->EnterVehicle(me, 0);
                }
                _timer = 1000;
                break;
            }
            case 1:
            {
                // Descend from KTC, turn at the river and take the ramp by Swindle Street.
                Movement::PointsArray path =
                {
                    { -8425, 1322, 103 }, { -8380, 1325, 103 }, { -8360, 1330, 96 },
                    { -8340, 1330, 86 }, { -8310, 1330, 81 }, { -8300, 1330, 73 },
                    { -8280, 1320, 46 }, { -8250, 1310, 41 }, { -8220, 1310, 32 },
                    { -8190, 1310, 28 }, { -8160, 1320, 27 }, { -8140, 1340, 20 },
                    { -8100, 1370, 14 }, { -8100, 1420, 11 }, { -8120, 1470, 11 },
                    { -8100, 1520, 10 }, { -8100, 1600, 9 }, { -8090, 1650, 11 },
                    { -8090, 1700, 16 }, { -8070, 1720, 17 }
                };
                Movement::MoveSplineInit drive(me);
                drive.MovebyPath(path);
                drive.SetUncompressed();
                drive.SetSmooth();
                drive.SetVelocity(25.0f);
                drive.Launch();
                break;
            }
            case 2:
                me->GetMotionMaster()->MoveJump({ -7859.0f, 1838.5f, 7.8f, 1.1f }, 48.0f, 46.0f);
                break;
            default:
                passenger->ExitVehicle();
                break;
        }
    }

private:
    uint32 _timer = 1500;
    uint8 _stage = 0;
};
}

void AddSC_kezan()
{
    RegisterSpellScript(spell_kezan_hot_rod);
    RegisterCreatureAI(npc_kezan_hot_rod);
    RegisterCreatureAI(npc_kezan_buccaneer);
    RegisterSpellScript(spell_kezan_party_favor);
    RegisterGameObjectAI(go_kezan_vault);
    RegisterCreatureAI(npc_kezan_vault);
    RegisterSpellScript(spell_kezan_kablooey_bombs);
    RegisterGameObjectAI(go_kezan_gasbot_panel);
    RegisterCreatureAI(npc_kezan_gasbot);
    RegisterGameObjectAI(go_kezan_yacht);
    RegisterCreatureAI(npc_kezan_sassys_hot_rod);
    new player_kezan_evacuation();
}
