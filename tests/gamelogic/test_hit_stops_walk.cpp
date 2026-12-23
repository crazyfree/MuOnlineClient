// Tests of what the server is told when a hit makes a walking player flinch: it keeps walking the hero to the end of
// the path until the hero's stop is reported.

#include "stdafx.h"
#include "doctest.h"

#include "Dotnet/Connection.h"
#include "Dotnet/ManagedSymbols.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Network/Server/WSclient.h"
#include "Render/Models/ZzzBMD.h"
#include "World/MapInfra/MapManager.h"

#include <memory>
#include <string_view>
#include <vector>

namespace
{
constexpr BYTE HeroTileX = 120;
constexpr BYTE HeroTileY = 87;
constexpr int Damage = 25;
constexpr int Missed = 0;
constexpr int32_t FakeHandle = 1;

struct WalkRequest
{
    BYTE x;
    BYTE y;
    BYTE stepCount;
    uint32_t directionsLength;
};

std::vector<WalkRequest> g_walkRequests;

void CORECLR_DELEGATE_CALLTYPE RecordWalkRequest(int32_t, BYTE x, BYTE y, BYTE stepCount, BYTE, const BYTE*,
                                                 uint32_t directionsLength)
{
    g_walkRequests.push_back({x, y, stepCount, directionsLength});
}

int32_t CORECLR_DELEGATE_CALLTYPE FakeConnect(const char16_t*, int32_t, BYTE, void (*)(int32_t, int32_t, BYTE*),
                                              void (*)(int32_t), void (*)(int32_t))
{
    return FakeHandle;
}

void CORECLR_DELEGATE_CALLTYPE IgnoreHandle(int32_t) {}

void CORECLR_DELEGATE_CALLTYPE IgnoreLogCallback(void (*)(BYTE, const char*)) {}

// Stands in for the exports these tests never call.
void Unused()
{
    FAIL("an unexpected call of the network library");
}

void* FindFakeExport(const char* name)
{
    const std::string_view wanted = name;
    if (wanted == "SendWalkRequest")
        return reinterpret_cast<void*>(&RecordWalkRequest);
    if (wanted == "ConnectionManager_BeginConnect")
        return reinterpret_cast<void*>(&FakeConnect);
    if (wanted == "ConnectionManager_Disconnect" || wanted == "ConnectionManager_BeginReceive")
        return reinterpret_cast<void*>(&IgnoreHandle);
    if (wanted == "ConnectionManager_SetLogCallback")
        return reinterpret_cast<void*>(&IgnoreLogCallback);
    // Optional exports, called as soon as they are there.
    if (wanted == "ConnectionManager_GetLibraryVersion" || wanted == "ConnectionManager_SetRelay")
        return nullptr;
    return reinterpret_cast<void*>(&Unused);
}

void IgnorePacket(int32_t, const BYTE*, int32_t) {}

// The hero and another player, both walking, with a connection that records the walk requests.
struct WalkingPlayersFixture
{
    CHARACTER* previousCharacters = CharactersClient;
    CHARACTER* previousHero = Hero;
    BMD* previousModels = Models;
    Connection* previousSocket = SocketClient;
    int previousWorld = gMapManager.WorldActive;
    std::unique_ptr<CHARACTER[]> characters = std::make_unique<CHARACTER[]>(MAX_CHARACTERS_CLIENT + 1);
    std::unique_ptr<BMD[]> models = std::make_unique<BMD[]>(MODEL_PLAYER + 1);
    std::unique_ptr<Action_t[]> playerActions = std::make_unique<Action_t[]>(MAX_PLAYER_ACTION);
    std::unique_ptr<Connection> connection;
    CHARACTER& hero = characters[0];
    CHARACTER& other = characters[1];

    WalkingPlayersFixture()
    {
        InitializeDotNetBridge({"fake network library", &FindFakeExport});
        REQUIRE(DotNetBridge::ProcessManagedSymbols().State() == DotNetBridge::ManagedSymbolsState::Resolved);
        connection = std::make_unique<Connection>(u"test", 1, false, &IgnorePacket);
        SocketClient = connection.get();

        gMapManager.WorldActive = WD_0LORENCIA;
        Models = models.get();
        Models[MODEL_PLAYER].NumActions = MAX_PLAYER_ACTION;
        Models[MODEL_PLAYER].Actions = playerActions.get();
        CharactersClient = characters.get();
        Hero = &hero;
        StartWalking(hero);
        StartWalking(other);
        g_walkRequests.clear();
    }

    ~WalkingPlayersFixture()
    {
        Models[MODEL_PLAYER].Actions = nullptr;
        Models = previousModels;
        Hero = previousHero;
        CharactersClient = previousCharacters;
        SocketClient = previousSocket;
        gMapManager.WorldActive = previousWorld;
    }

    static void StartWalking(CHARACTER& player)
    {
        player.Object.Live = true;
        player.Object.Type = MODEL_PLAYER;
        player.Object.Kind = KIND_PLAYER;
        player.Helper.Type = -1;
        player.Weapon[0].Type = -1;
        player.Weapon[1].Type = -1;
        player.PositionX = HeroTileX;
        player.PositionY = HeroTileY;
        player.Movement = true;
    }
};
} // namespace

TEST_CASE_FIXTURE(WalkingPlayersFixture, "A hit that stops the walking hero reports where it stopped [gamelogic][walk]")
{
    SetPlayerShock(&hero, Damage);

    CHECK_FALSE(hero.Movement);
    REQUIRE(g_walkRequests.size() == 1);
    CHECK(g_walkRequests[0].x == HeroTileX);
    CHECK(g_walkRequests[0].y == HeroTileY);
    // A walk request without steps is a stop.
    CHECK(g_walkRequests[0].stepCount == 0);
    CHECK(g_walkRequests[0].directionsLength == 0);
}

TEST_CASE_FIXTURE(WalkingPlayersFixture, "Further hits on the stopped hero report nothing more [gamelogic][walk]")
{
    SetPlayerShock(&hero, Damage);
    SetPlayerShock(&hero, Damage);
    SetPlayerShock(&hero, Damage);

    CHECK(g_walkRequests.size() == 1);
}

TEST_CASE_FIXTURE(WalkingPlayersFixture, "A hero that keeps walking through a hit reports no stop [gamelogic][walk]")
{
    SUBCASE("a miss")
    {
        SetPlayerShock(&hero, Missed);
    }
    SUBCASE("on a Uniria")
    {
        hero.Helper.Type = MODEL_HORN_OF_UNIRIA;
        SetPlayerShock(&hero, Damage);
    }

    CHECK(hero.Movement);
    CHECK(g_walkRequests.empty());
}

TEST_CASE_FIXTURE(WalkingPlayersFixture, "A hit on another player stops it here and reports nothing [gamelogic][walk]")
{
    SetPlayerShock(&other, Damage);

    CHECK_FALSE(other.Movement);
    CHECK(hero.Movement);
    CHECK(g_walkRequests.empty());
}
