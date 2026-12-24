// Tests of who a Summoner's Damage Reflection is sent to.

#include "stdafx.h"

#include "doctest.h"

#include "Dotnet/Connection.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Combat/ClassAttack.h"
#include "GameLogic/Skills/SkillManager.h"
#include "Network/Server/WSclient.h"
#include "Render/Models/ZzzBMD.h"
#include "World/MapInfra/MapManager.h"

#include <algorithm>
#include <array>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

extern MovementSkill g_MovementSkill;
extern int SelectedCharacter, TargetX, TargetY;
extern DWORD g_dwLatestMagicTick;

namespace
{
constexpr int32_t FakeHandle = 1;
constexpr int CasterIndex = 1;
constexpr int MemberIndex = 2;
constexpr int CasterKey = 501;
constexpr int MemberKey = 502;
constexpr int CasterTile = 120;
constexpr float Range = 5.0f;

// Skill and target of every targeted skill request.
std::vector<std::pair<int, int>> sentSkills;

void CORECLR_DELEGATE_CALLTYPE RecordTargetedSkill(int32_t, uint16_t skill, uint16_t target)
{
    sentSkills.emplace_back(skill, target);
}

// The caster stops walking before a cast.
void CORECLR_DELEGATE_CALLTYPE IgnoreWalkRequest(int32_t, BYTE, BYTE, BYTE, BYTE, const BYTE*, uint32_t) {}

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
    if (wanted == "SendTargetedSkill")
        return reinterpret_cast<void*>(&RecordTargetedSkill);
    if (wanted == "SendWalkRequest")
        return reinterpret_cast<void*>(&IgnoreWalkRequest);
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

// A Summoner and a member of the party, with a connection that records the skill requests.
struct SummonerFixture
{
    CHARACTER* previousCharacters = CharactersClient;
    CHARACTER* previousHero = Hero;
    CHARACTER_MACHINE* previousMachine = CharacterMachine;
    CHARACTER_ATTRIBUTE* previousAttribute = CharacterAttribute;
    SKILL_ATTRIBUTE* previousSkills = SkillAttribute;
    BMD* previousModels = Models;
    Connection* previousSocket = SocketClient;
    MovementSkill previousMovementSkill = g_MovementSkill;
    std::array<PARTY_t, 2> previousParty = {Party[0], Party[1]};
    int previousPartyNumber = PartyNumber;
    int previousSelected = SelectedCharacter;
    int previousTargetX = TargetX;
    int previousTargetY = TargetY;
    int previousHeroKey = HeroKey;
    int previousWorld = gMapManager.WorldActive;
    DWORD previousMagicTick = g_dwLatestMagicTick;

    std::unique_ptr<CHARACTER[]> characters = std::make_unique<CHARACTER[]>(MAX_CHARACTERS_CLIENT + 1);
    std::unique_ptr<BMD[]> models = std::make_unique<BMD[]>(MODEL_PLAYER + 1);
    std::unique_ptr<Action_t[]> playerActions = std::make_unique<Action_t[]>(MAX_PLAYER_ACTION);
    std::array<SKILL_ATTRIBUTE, MAX_SKILLS> skills{};
    CHARACTER_MACHINE machine{};
    std::unique_ptr<Connection> connection;
    CHARACTER& caster = characters[CasterIndex];
    CHARACTER& member = characters[MemberIndex];

    SummonerFixture()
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
        CharacterMachine = &machine;
        CharacterAttribute = &machine.Character;
        CharacterAttribute->Skill[0] = AT_SKILL_ALICE_THORNS;
        CharacterAttribute->SkillNumber = 1;
        SkillAttribute = skills.data();
        gSkillManager.InvalidateSkillAttributeRequirementsCache();

        Hero = &caster;
        HeroKey = CasterKey;
        PlacePlayer(caster, CasterKey, L"Caster", 0, 0);
        PlacePlayer(member, MemberKey, L"Friend", 1, 2);
        caster.Class = CLASS_SUMMONER;
        caster.CurrentSkill = 0;
        PartyNumber = 2;
        // Long enough ago that the limit on how often skills are sent lets the next one through.
        constexpr DWORD SinceLastSkill = 1000;
        g_dwLatestMagicTick = GetTickCount() - SinceLastSkill;
        sentSkills.clear();
    }

    ~SummonerFixture()
    {
        Models[MODEL_PLAYER].Actions = nullptr;
        Models = previousModels;
        CharactersClient = previousCharacters;
        Hero = previousHero;
        HeroKey = previousHeroKey;
        CharacterMachine = previousMachine;
        CharacterAttribute = previousAttribute;
        SkillAttribute = previousSkills;
        SocketClient = previousSocket;
        g_MovementSkill = previousMovementSkill;
        std::copy(previousParty.begin(), previousParty.end(), Party);
        PartyNumber = previousPartyNumber;
        SelectedCharacter = previousSelected;
        TargetX = previousTargetX;
        TargetY = previousTargetY;
        gMapManager.WorldActive = previousWorld;
        g_dwLatestMagicTick = previousMagicTick;
        gSkillManager.InvalidateSkillAttributeRequirementsCache();
    }

    void PlacePlayer(CHARACTER& player, int key, const wchar_t* name, int partySlot, int tilesEast)
    {
        player.Key = key;
        player.Object.Live = true;
        player.Object.Type = MODEL_PLAYER;
        player.Object.Kind = KIND_PLAYER;
        player.Object.CurrentAction = PLAYER_STOP_MALE;
        player.Helper.Type = -1;
        player.Weapon[0].Type = player.Weapon[1].Type = -1;
        player.PositionX = CasterTile + tilesEast;
        player.PositionY = CasterTile;
        player.Object.Position[0] = (player.PositionX + 0.5f) * TERRAIN_SCALE;
        player.Object.Position[1] = (player.PositionY + 0.5f) * TERRAIN_SCALE;
        wcscpy_s(player.ID, name);
        Party[partySlot] = {};
        wcscpy_s(Party[partySlot].Name, name);
        Party[partySlot].index = partySlot + CasterIndex;
    }

    void CastOn(int selected)
    {
        SelectedCharacter = selected;
        GameLogic::Combat::AttackWizard(&caster, AT_SKILL_ALICE_THORNS, Range);
    }
};

const std::vector<std::pair<int, int>> CastOnCaster = {{AT_SKILL_ALICE_THORNS, CasterKey}};
const std::vector<std::pair<int, int>> CastOnMember = {{AT_SKILL_ALICE_THORNS, MemberKey}};
} // namespace

TEST_CASE("Damage Reflection cast at a party member is sent to that member [gamelogic][skills]")
{
    SummonerFixture fixture;
    fixture.CastOn(MemberIndex);
    CHECK(sentSkills == CastOnMember);
    CHECK(fixture.caster.Object.CurrentAction == PLAYER_SKILL_SLEEP);
}

TEST_CASE("Damage Reflection aimed at the caster goes to the caster [gamelogic][skills]")
{
    SummonerFixture fixture;
    fixture.CastOn(CasterIndex);
    CHECK(sentSkills == CastOnCaster);
    CHECK(fixture.caster.Object.CurrentAction == PLAYER_SKILL_SLEEP);
}

TEST_CASE("Damage Reflection goes to the caster when someone other than a player is selected [gamelogic][skills]")
{
    SummonerFixture fixture;
    fixture.member.Object.Kind = KIND_NPC;
    fixture.CastOn(MemberIndex);
    CHECK(sentSkills == CastOnCaster);
}

TEST_CASE("Damage Reflection is not cast at a dead party member [gamelogic][skills]")
{
    SummonerFixture fixture;
    fixture.member.Dead = 1;
    fixture.CastOn(MemberIndex);
    CHECK(sentSkills.empty());
}
