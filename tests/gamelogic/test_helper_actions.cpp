#include "stdafx.h"
#include "doctest.h"

#include "Engine/AI/ZzzAI.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Automation/Pickup.h"
#include "GameLogic/Automation/Skill.h"
#include "GameLogic/Skills/SkillManager.h"
#include "MUHelper/MuHelper.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Scenes/SceneCore.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <map>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr ActionSkillType Primary = static_cast<ActionSkillType>(41);
constexpr ActionSkillType Extra = static_cast<ActionSkillType>(42);
constexpr int HeroTile = 103;
constexpr int HeroRow = 100;
constexpr int DropSlot = MAX_ITEMS - 1;
constexpr int OtherDropSlot = MAX_ITEMS - 2;
constexpr auto HelperTick = std::chrono::milliseconds(250);
std::vector<std::pair<ActionSkillType, int>> submittedCasts;
// Whether each of submittedCasts was aimed at its target.
std::vector<bool> submittedCastsAimed;
std::map<ActionSkillType, GameLogic::Automation::SkillResult> castResults;
std::map<int, GameLogic::Automation::SkillResult> targetCastResults;
std::vector<int> pickupAttempts;
GameLogic::Automation::PickupResult pickupResult;

struct HelperActionFixture
{
    CHARACTER hero;
    CHARACTER_MACHINE machine{};
    std::array<SKILL_ATTRIBUTE, MAX_SKILLS> attributes{};
    std::unique_ptr<CHARACTER[]> characters = std::make_unique<CHARACTER[]>(MAX_CHARACTERS_CLIENT);
    CHARACTER* previousHero = Hero;
    CHARACTER* previousCharacters = CharactersClient;
    CHARACTER_MACHINE* previousMachine = CharacterMachine;
    CHARACTER_ATTRIBUTE* previousCharacter = CharacterAttribute;
    SKILL_ATTRIBUTE* previousAttributes = SkillAttribute;
    EGameScene previousScene = SceneFlag;
    std::chrono::steady_clock::time_point now;
    std::array<WORD, 9> previousWalls;
    std::array<bool, 2> previousDropLive = {Items[DropSlot].Object.Live, Items[OtherDropSlot].Object.Live};
    std::array<std::array<float, 3>, 2> previousDropPositions;

    HelperActionFixture()
    {
        submittedCasts.clear();
        submittedCastsAimed.clear();
        castResults.clear();
        targetCastResults.clear();
        pickupAttempts.clear();
        pickupResult = GameLogic::Automation::PickupResult::NoPath;
        for (int drop = 0; drop < previousDropLive.size(); ++drop)
            std::copy_n(Items[DropSlot - drop].Object.Position, 3, previousDropPositions[drop].begin());
        InitializeCharacter();
        MUHelper::ConfigData config;
        config.aiSkill = {Primary, Extra, 0};
        config.iHuntingRange = config.iObtainingRange = 8;
        config.bPickAllItems = true;
        config.bReturnToOriginalPosition = true;
        MUHelper::g_MuHelper.Load(config);
        MUHelper::g_MuHelper.Start();
        now = std::chrono::steady_clock::now();
        hero.PositionX = HeroTile;
        hero.Object.Position[0] = (HeroTile + 0.5f) * TERRAIN_SCALE;
        hero.Object.Position[1] = (HeroRow + 0.5f) * TERRAIN_SCALE;
        auto& target = characters[0];
        target.Key = 123;
        target.Object.Live = true;
        target.Object.Kind = KIND_MONSTER;
        target.PositionX = target.TargetX = HeroTile;
        target.PositionY = target.TargetY = HeroRow;
        target.Object.Position[0] = hero.Object.Position[0];
        target.Object.Position[1] = hero.Object.Position[1];
        MUHelper::g_MuHelper.AddTarget(target.Key, false);
        PlaceDrop(DropSlot, HeroTile + 3);
        BlockReturnPath();
    }

    void InitializeCharacter()
    {
        Hero = &hero;
        SceneFlag = MAIN_SCENE;
        CharactersClient = characters.get();
        CharacterMachine = &machine;
        CharacterAttribute = &machine.Character;
        SkillAttribute = attributes.data();
        hero.Class = CLASS_KNIGHT;
        hero.Object.Type = MODEL_PLAYER;
        hero.Object.CurrentAction = PLAYER_STOP_MALE;
        hero.PositionX = HeroTile - 3;
        hero.PositionY = HeroRow;
        machine.Character.Mana = machine.Character.SkillMana = 100;
        machine.Character.Strength = 500;
        machine.Character.Level = 100;
        machine.Character.SkillNumber = 2;
        machine.Character.Skill[0] = Primary;
        machine.Character.Skill[1] = Extra;
        attributes[Primary].Distance = attributes[Extra].Distance = 8;
        gSkillManager.InvalidateSkillAttributeRequirementsCache();
    }

    void BlockReturnPath()
    {
        int wall = 0;
        for (int y = -1; y <= 1; ++y)
            for (int x = -1; x <= 1; ++x)
            {
                auto& terrain = TerrainWall[TERRAIN_INDEX(HeroTile + x, HeroRow + y)];
                previousWalls[wall++] = terrain;
                terrain = x == 0 && y == 0 ? 0 : TW_NOMOVE;
            }
        InitPath();
    }

    ~HelperActionFixture()
    {
        MUHelper::g_MuHelper.Stop();
        MUHelper::g_MuHelper.DeleteAllTargets();
        MUHelper::g_MuHelper.DeleteItem(DropSlot);
        MUHelper::g_MuHelper.DeleteItem(OtherDropSlot);
        for (int drop = 0; drop < previousDropLive.size(); ++drop)
        {
            auto& object = Items[DropSlot - drop].Object;
            object.Live = previousDropLive[drop];
            std::copy(previousDropPositions[drop].begin(), previousDropPositions[drop].end(), object.Position);
        }
        int wall = 0;
        for (int y = -1; y <= 1; ++y)
            for (int x = -1; x <= 1; ++x)
                TerrainWall[TERRAIN_INDEX(HeroTile + x, HeroRow + y)] = previousWalls[wall++];
        Hero = previousHero;
        CharactersClient = previousCharacters;
        CharacterMachine = previousMachine;
        CharacterAttribute = previousCharacter;
        SkillAttribute = previousAttributes;
        SceneFlag = previousScene;
        gSkillManager.InvalidateSkillAttributeRequirementsCache();
    }

    void PlaceDrop(int slot, int tileX)
    {
        Items[slot].Object.Live = true;
        Items[slot].Object.Position[0] = (tileX + 0.5f) * TERRAIN_SCALE;
        Items[slot].Object.Position[1] = (HeroRow + 0.5f) * TERRAIN_SCALE;
        MUHelper::g_MuHelper.AddItem(slot, {tileX, HeroRow});
    }

    void Tick(std::chrono::milliseconds elapsed = HelperTick)
    {
        now += elapsed;
        MUHelper::g_MuHelper.Tick(now);
    }
};

// The hero in a party with one member in view, supporting the party with one buff.
struct PartySupportFixture : HelperActionFixture
{
    static constexpr int HeroIndex = 1;
    static constexpr int MemberIndex = 2;
    static constexpr int HeroKeyInParty = 501;
    static constexpr int MemberKey = 502;
    // Enough for the party's turns through all three buff slots, twice.
    static constexpr int TicksForEveryBuffTwice = 12;

    std::array<PARTY_t, 2> previousParty = {Party[0], Party[1]};
    int previousPartyNumber = PartyNumber;
    CHARACTER& partyHero = characters[HeroIndex];
    CHARACTER& member = characters[MemberIndex];

    explicit PartySupportFixture(ActionSkillType buff)
    {
        PlacePlayer(partyHero, HeroKeyInParty, L"Caster", 0);
        PlacePlayer(member, MemberKey, L"Friend", 1);
        PartyNumber = 2;
        Hero = &partyHero;

        auto config = MUHelper::g_MuHelper.GetConfig();
        config.aiBuff = {static_cast<uint32_t>(buff), 0, 0};
        config.bSupportParty = true;
        MUHelper::g_MuHelper.Load(config);
    }

    ~PartySupportFixture()
    {
        std::copy(previousParty.begin(), previousParty.end(), Party);
        PartyNumber = previousPartyNumber;
    }

    void PlacePlayer(CHARACTER& player, int key, const wchar_t* name, int partySlot)
    {
        player.Key = key;
        player.Class = hero.Class;
        player.Object.Live = true;
        player.Object.Kind = KIND_PLAYER;
        player.Object.Type = MODEL_PLAYER;
        player.Object.CurrentAction = PLAYER_STOP_MALE;
        player.PositionX = HeroTile;
        player.PositionY = HeroRow;
        std::copy_n(hero.Object.Position, 3, player.Object.Position);
        wcscpy_s(player.ID, name);
        Party[partySlot] = {};
        wcscpy_s(Party[partySlot].Name, name);
    }

    void RunEveryBuffTwice()
    {
        for (int tick = 0; tick < TicksForEveryBuffTwice; ++tick)
            Tick();
    }

    static int CastsOf(ActionSkillType skill)
    {
        return static_cast<int>(std::count_if(submittedCasts.begin(), submittedCasts.end(),
                                              [skill](const auto& cast) { return cast.first == skill; }));
    }
};
} // namespace

// Link-time action spies verify helper submissions without a game server; the real primitives have separate tests.
namespace GameLogic::Automation
{
SkillResult CastSkill(ActionSkillType skill, bool targetRequired, int targetKey, bool, int)
{
    submittedCasts.emplace_back(skill, targetKey);
    submittedCastsAimed.push_back(targetRequired);
    if (const auto target = targetCastResults.find(targetKey); target != targetCastResults.end())
        return target->second;
    const auto result = castResults.find(skill);
    return result == castResults.end() ? SkillResult::Cast : result->second;
}

bool IsSelfPositionSkill(ActionSkillType)
{
    return false;
}

PickupResult PickUpItem(int slot, int)
{
    pickupAttempts.push_back(slot);
    return pickupResult;
}
} // namespace GameLogic::Automation

TEST_CASE("Blocked loot and return paths still submit successful cast actions [helper_actions]")
{
    HelperActionFixture fixture;
    constexpr int TicksThroughReturn = 6;
    for (int tick = 0; tick < TicksThroughReturn; ++tick)
        fixture.Tick();
    REQUIRE(submittedCasts.size() == TicksThroughReturn);
    for (int tick = 0; tick < TicksThroughReturn; ++tick)
    {
        CHECK(submittedCasts[tick].first == (tick % 2 == 0 ? Primary : Extra));
        CHECK(submittedCasts[tick].second == 123);
    }
    CHECK(pickupAttempts == std::vector<int>{DropSlot, DropSlot});
}

TEST_CASE("Blocked drops retry after cooldown while other loot and casts continue [helper_actions]")
{
    HelperActionFixture fixture;
    fixture.Tick();
    REQUIRE(pickupAttempts == std::vector<int>{DropSlot});
    fixture.PlaceDrop(OtherDropSlot, HeroTile + 4);
    pickupResult = GameLogic::Automation::PickupResult::Requested;
    fixture.Tick();
    CHECK(pickupAttempts == std::vector<int>{DropSlot, OtherDropSlot});
    CHECK(submittedCasts.size() == 2);
    constexpr auto AfterPickupRetry = std::chrono::milliseconds(1100);
    fixture.Tick(AfterPickupRetry);
    CHECK(pickupAttempts == std::vector<int>{DropSlot, OtherDropSlot, DropSlot});
    CHECK(submittedCasts.size() == 3);
}

TEST_CASE("A reused drop slot does not inherit a failed pickup cooldown [helper_actions]")
{
    HelperActionFixture fixture;
    fixture.Tick();
    MUHelper::g_MuHelper.DeleteItem(DropSlot);
    fixture.PlaceDrop(DropSlot, HeroTile + 2);
    fixture.Tick();
    CHECK(pickupAttempts == std::vector<int>{DropSlot, DropSlot});
    CHECK(submittedCasts.size() == 2);
}

TEST_CASE("A requested pickup stays tracked until the server removes the drop [helper_actions]")
{
    HelperActionFixture fixture;
    pickupResult = GameLogic::Automation::PickupResult::Requested;
    fixture.Tick();
    REQUIRE(pickupAttempts == std::vector<int>{DropSlot});
    fixture.Tick();
    CHECK(pickupAttempts.size() == 1);
    constexpr auto AfterRejectedPickup = std::chrono::seconds(3);
    fixture.Tick(AfterRejectedPickup);
    CHECK(pickupAttempts == std::vector<int>{DropSlot, DropSlot});
    MUHelper::g_MuHelper.DeleteItem(DropSlot);
    fixture.Tick(AfterRejectedPickup);
    CHECK(pickupAttempts.size() == 2);
}

TEST_CASE("A buff that cannot be cast does not starve later helper actions [helper_actions]")
{
    HelperActionFixture fixture;
    auto config = MUHelper::g_MuHelper.GetConfig();
    config.aiBuff = {AT_SKILL_ATTACK, 0, 0};
    MUHelper::g_MuHelper.Load(config);
    castResults[AT_SKILL_ATTACK] = GameLogic::Automation::SkillResult::Refused;
    fixture.Tick();
    REQUIRE(submittedCasts.size() == 2);
    CHECK(submittedCasts[0].first == AT_SKILL_ATTACK);
    CHECK(submittedCasts[1].first == Primary);
}

TEST_CASE("The helper casts Berserker Proficiency as a buff [helper_actions]")
{
    HelperActionFixture fixture;
    auto config = MUHelper::g_MuHelper.GetConfig();
    config.aiBuff = {AT_SKILL_BerserkerProficiency, 0, 0};
    MUHelper::g_MuHelper.Load(config);
    fixture.Tick();
    REQUIRE_FALSE(submittedCasts.empty());
    CHECK(submittedCasts[0].first == AT_SKILL_BerserkerProficiency);
}

TEST_CASE("A buff that only lands on its caster is not cast for a party member without it [helper_actions]")
{
    struct CasterOnlyBuff
    {
        ActionSkillType skill;
        eBuffState effect;
    };
    for (const CasterOnlyBuff buff : {CasterOnlyBuff{AT_SKILL_ALICE_BERSERKER, eBuff_Berserker},
                                      CasterOnlyBuff{AT_SKILL_ALICE_BERSERKER_STR, eBuff_Berserker},
                                      CasterOnlyBuff{AT_SKILL_BerserkerProficiency, eBuff_Berserker},
                                      CasterOnlyBuff{AT_SKILL_INFINITY_ARROW, eBuff_InfinityArrow},
                                      CasterOnlyBuff{AT_SKILL_INFINITY_ARROW_STR, eBuff_InfinityArrow}})
    {
        CAPTURE(buff.skill);
        PartySupportFixture fixture(buff.skill);
        g_CharacterRegisterBuff((&fixture.partyHero.Object), buff.effect);
        fixture.RunEveryBuffTwice();
        CHECK(fixture.CastsOf(buff.skill) == 0);
        CHECK(fixture.CastsOf(Primary) + fixture.CastsOf(Extra) == fixture.TicksForEveryBuffTwice);
    }
}

TEST_CASE("In a party the caster still gets a buff that only lands on its caster [helper_actions]")
{
    PartySupportFixture fixture(AT_SKILL_ALICE_BERSERKER);
    fixture.RunEveryBuffTwice();
    CHECK(fixture.CastsOf(AT_SKILL_ALICE_BERSERKER) == 2);
    CHECK(std::count(submittedCasts.begin(), submittedCasts.end(),
                     std::pair{AT_SKILL_ALICE_BERSERKER, fixture.HeroKeyInParty}) == 2);
}

TEST_CASE("Damage Reflection is aimed at the party member who lacks it [helper_actions]")
{
    PartySupportFixture fixture(AT_SKILL_ALICE_THORNS);
    g_CharacterRegisterBuff((&fixture.partyHero.Object), eBuff_Thorns);
    fixture.RunEveryBuffTwice();
    REQUIRE(fixture.CastsOf(AT_SKILL_ALICE_THORNS) == 2);
    for (std::size_t cast = 0; cast < submittedCasts.size(); ++cast)
    {
        if (submittedCasts[cast].first != AT_SKILL_ALICE_THORNS)
            continue;
        CHECK(submittedCasts[cast].second == fixture.MemberKey);
        CHECK(submittedCastsAimed[cast]);
    }

    // Once the member has it too, nobody is cast on.
    g_CharacterRegisterBuff((&fixture.member.Object), eBuff_Thorns);
    submittedCasts.clear();
    submittedCastsAimed.clear();
    fixture.RunEveryBuffTwice();
    CHECK(fixture.CastsOf(AT_SKILL_ALICE_THORNS) == 0);
}

TEST_CASE("The helper casts Attack Increase Mastery as a buff [helper_actions]")
{
    HelperActionFixture fixture;
    auto config = MUHelper::g_MuHelper.GetConfig();
    config.aiBuff = {AT_SKILL_ATTACK_MASTERY, 0, 0};
    MUHelper::g_MuHelper.Load(config);
    fixture.Tick();
    REQUIRE_FALSE(submittedCasts.empty());
    CHECK(submittedCasts[0].first == AT_SKILL_ATTACK_MASTERY);
}

TEST_CASE("Starting the helper finds monsters that were already in view [helper_actions]")
{
    HelperActionFixture fixture;
    MUHelper::g_MuHelper.Stop();
    MUHelper::g_MuHelper.DeleteAllTargets();
    MUHelper::g_MuHelper.Start();
    fixture.Tick();
    REQUIRE_FALSE(submittedCasts.empty());
    CHECK(submittedCasts.back().second == 123);
}

TEST_CASE("Helper seconds follow the clock rather than the number of ticks [helper_actions]")
{
    HelperActionFixture fixture;
    auto config = MUHelper::g_MuHelper.GetConfig();
    config.aiSkillCondition[1] = MUHelper::ON_TIMER;
    config.aiSkillInterval[1] = 2;
    MUHelper::g_MuHelper.Load(config);
    fixture.Tick(std::chrono::milliseconds(0));
    for (int tick = 0; tick < 10; ++tick)
        fixture.Tick(std::chrono::milliseconds(150));
    CHECK(std::count(submittedCasts.begin(), submittedCasts.end(), std::pair{Extra, 123}) == 0);
    fixture.Tick(std::chrono::milliseconds(600));
    CHECK(std::count(submittedCasts.begin(), submittedCasts.end(), std::pair{Extra, 123}) == 1);
    fixture.Tick();
    CHECK(std::count(submittedCasts.begin(), submittedCasts.end(), std::pair{Extra, 123}) == 1);
}

TEST_CASE("Ending the session stops the helper and forgets its world [helper_actions]")
{
    HelperActionFixture fixture;
    MUHelper::g_MuHelper.EndSession();
    CHECK_FALSE(MUHelper::g_MuHelper.IsActive());
    MUHelper::g_MuHelper.Start();
    MUHelper::g_MuHelper.DeleteAllTargets();
    fixture.Tick();
    CHECK(pickupAttempts.empty());
    CHECK(submittedCasts.empty());
}

TEST_CASE("Refused pickups back off and are given up after three requests [helper_actions]")
{
    HelperActionFixture fixture;
    pickupResult = GameLogic::Automation::PickupResult::Requested;
    fixture.Tick();
    fixture.Tick(std::chrono::seconds(3));
    REQUIRE(pickupAttempts.size() == 2);
    fixture.Tick(std::chrono::seconds(3));
    CHECK(pickupAttempts.size() == 2);
    fixture.Tick(std::chrono::seconds(3));
    CHECK(pickupAttempts.size() == 3);
    fixture.Tick(std::chrono::seconds(30));
    CHECK(pickupAttempts.size() == 3);
}

TEST_CASE("A monster standing out of hunting range is attacked again once back in range [helper_actions]")
{
    HelperActionFixture fixture;
    constexpr int FarTile = HeroTile - 20;
    fixture.hero.PositionX = FarTile;
    fixture.Tick();
    CHECK(submittedCasts.empty());
    fixture.hero.PositionX = HeroTile;
    fixture.Tick();
    REQUIRE_FALSE(submittedCasts.empty());
    CHECK(submittedCasts.back().second == 123);
}

TEST_CASE("The long range counterattack does not leave monsters in range for a far attacker [helper_actions]")
{
    HelperActionFixture fixture;
    MUHelper::ConfigData config = MUHelper::g_MuHelper.GetConfig();
    config.bLongRangeCounterAttack = true;
    MUHelper::g_MuHelper.Load(config);
    const auto place = [&](int index, int key, int tileX, bool attacking)
    {
        auto& monster = fixture.characters[index];
        monster.Key = key;
        monster.Object.Live = true;
        monster.Object.Kind = KIND_MONSTER;
        monster.PositionX = monster.TargetX = tileX;
        monster.PositionY = monster.TargetY = HeroRow;
        MUHelper::g_MuHelper.AddTarget(key, attacking);
    };
    place(1, 124, HeroTile + 1, true);
    place(2, 125, HeroTile + 20, true);
    place(3, 126, HeroTile + 15, true);

    fixture.Tick();
    REQUIRE(submittedCasts.size() == 1);
    CHECK(submittedCasts[0].second == 123);

    // With nothing left in range, the counterattack goes for the nearest attacker.
    MUHelper::g_MuHelper.DeleteTarget(123);
    MUHelper::g_MuHelper.DeleteTarget(124);
    fixture.Tick();
    REQUIRE(submittedCasts.size() == 2);
    CHECK(submittedCasts[1].second == 126);
}

TEST_CASE("An unreachable monster waits out a cooldown while a reachable one is attacked [helper_actions]")
{
    HelperActionFixture fixture;
    auto& reachable = fixture.characters[1];
    reachable.Key = 124;
    reachable.Object.Live = true;
    reachable.Object.Kind = KIND_MONSTER;
    reachable.PositionX = reachable.TargetX = HeroTile + 2;
    reachable.PositionY = reachable.TargetY = HeroRow;
    MUHelper::g_MuHelper.AddTarget(reachable.Key, false);
    targetCastResults[123] = GameLogic::Automation::SkillResult::NoPath;
    fixture.Tick();
    REQUIRE(submittedCasts.size() == 1);
    CHECK(submittedCasts[0].second == 123);
    MUHelper::g_MuHelper.AddTarget(123, false);
    fixture.Tick();
    REQUIRE(submittedCasts.size() == 2);
    CHECK(submittedCasts[1].second == 124);
    MUHelper::g_MuHelper.DeleteTarget(124);
    MUHelper::g_MuHelper.AddTarget(123, false);
    fixture.Tick(std::chrono::seconds(2));
    REQUIRE(submittedCasts.size() == 3);
    CHECK(submittedCasts[2].second == 123);
}

TEST_CASE("A drop already walked to is picked up before the return home [helper_actions]")
{
    HelperActionFixture fixture;
    pickupResult = GameLogic::Automation::PickupResult::Approaching;
    fixture.Tick();
    REQUIRE(pickupAttempts == std::vector<int>{DropSlot});
    // The return delay has expired while a walk is still under way, so a regroup would wait on it.
    fixture.hero.Movement = true;
    fixture.hero.Path.PathNum = 2;
    fixture.hero.Path.CurrentPath = 0;
    pickupResult = GameLogic::Automation::PickupResult::Requested;
    fixture.Tick(std::chrono::seconds(1));
    CHECK(pickupAttempts == std::vector<int>{DropSlot, DropSlot});
}
