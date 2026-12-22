// Tests that the skill files ask for what the server asks for (docs/skill-requirements.md): the level, energy and
// command of every skill, and that the cast check uses them as they are.

#include "stdafx.h"

#include "doctest.h"

#include "../data/CharacterMachineScope.h"
#include "../data/ClientDataScope.h"
#include "../data/HeroScope.h"

#include "Data/DataHandler/SkillData/SkillDataLoader.h"
#include "GameLogic/Skills/SkillManager.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
const std::filesystem::path ClientDirectory = std::filesystem::path(MU_TEST_DATA_DIR).parent_path();

struct ServerRequirement
{
    int number = 0;
    int level = 0;
    int energy = 0;
    int leadership = 0;
    std::string name;
};

std::vector<ServerRequirement> ReadServerRequirements()
{
    std::ifstream file(MU_TEST_SERVER_SKILL_REQUIREMENTS);
    REQUIRE(file.is_open());

    std::vector<ServerRequirement> requirements;
    std::string line;
    std::getline(file, line); // the column names
    while (std::getline(file, line))
    {
        std::istringstream columns(line);
        ServerRequirement requirement;
        char comma = '\0';
        columns >> requirement.number >> comma >> requirement.level >> comma >> requirement.energy >> comma >>
            requirement.leadership >> comma;
        std::getline(columns, requirement.name);
        requirements.push_back(requirement);
    }
    return requirements;
}

// The skill table of the test's own, filled from a shipped skill file.
class ShippedSkillsScope
{
public:
    explicit ShippedSkillsScope(std::wstring fileName)
        : m_client(ClientDirectory), m_skills(MAX_SKILLS, SKILL_ATTRIBUTE{}), m_previous(SkillAttribute)
    {
        SkillAttribute = m_skills.data();
        m_isLoaded = SkillDataLoader::Load(fileName.data());
        gSkillManager.InvalidateSkillAttributeRequirementsCache();
    }

    ~ShippedSkillsScope()
    {
        SkillAttribute = m_previous;
        gSkillManager.InvalidateSkillAttributeRequirementsCache();
    }

    ShippedSkillsScope(const ShippedSkillsScope&) = delete;
    ShippedSkillsScope& operator=(const ShippedSkillsScope&) = delete;

    bool IsLoaded() const
    {
        return m_isLoaded;
    }

private:
    ClientDataScope m_client;
    std::vector<SKILL_ATTRIBUTE> m_skills;
    SKILL_ATTRIBUTE* m_previous;
    bool m_isLoaded = false;
};

void CheckSkillFile(const wchar_t* fileName)
{
    const std::vector<ServerRequirement> requirements = ReadServerRequirements();
    REQUIRE_FALSE(requirements.empty());

    const ShippedSkillsScope skills(fileName);
    REQUIRE(skills.IsLoaded());
    for (const ServerRequirement& requirement : requirements)
    {
        const SKILL_ATTRIBUTE& skill = SkillAttribute[requirement.number];
        if (skill.Name[0] == L'\0')
        {
            continue; // a skill only the server has, e.g. a monster's
        }

        CAPTURE(requirement.number);
        CAPTURE(requirement.name);
        CHECK(static_cast<int>(skill.Level) == requirement.level);
        CHECK(static_cast<int>(skill.Energy) == requirement.energy);
        CHECK(static_cast<int>(skill.Charisma) == requirement.leadership);
        CHECK(static_cast<int>(skill.Strength) == 0);
        CHECK(static_cast<int>(skill.Dexterity) == 0);
    }
}

bool CanCast(ActionSkillType skill, int level, int energy)
{
    CharacterMachine->Character.Level = static_cast<WORD>(level);
    CharacterMachine->Character.Energy = static_cast<WORD>(energy);
    gSkillManager.InvalidateSkillAttributeRequirementsCache();
    return gSkillManager.AreSkillAttributeRequirementsMet(skill);
}
} // namespace

TEST_CASE("The English skill file asks for what the server asks for [gamelogic][skills]")
{
    CheckSkillFile(L"Data\\Local\\Eng\\Skill_Eng.bmd");
}

TEST_CASE("The Portuguese skill file asks for what the server asks for [gamelogic][skills]")
{
    CheckSkillFile(L"Data\\Local\\Por\\Skill_Por.bmd");
}

TEST_CASE("The Spanish skill file asks for what the server asks for [gamelogic][skills]")
{
    CheckSkillFile(L"Data\\Local\\Spn\\Skill_Spn.bmd");
}

TEST_CASE("A skill is cast with exactly the level and energy of the skill file [gamelogic][skills]")
{
    const ShippedSkillsScope skills(L"Data\\Local\\Eng\\Skill_Eng.bmd");
    REQUIRE(skills.IsLoaded());
    const CharacterMachineScope machine;
    HeroScope hero;

    SUBCASE("Fire Ball needs energy but no level")
    {
        CHECK(CanCast(AT_SKILL_FIREBALL, 1, 40));
        CHECK_FALSE(CanCast(AT_SKILL_FIREBALL, 1, 39));
    }

    SUBCASE("Rageful Blow needs a level but no energy")
    {
        CHECK(CanCast(AT_SKILL_RAGEFUL_BLOW, 170, 0));
        CHECK_FALSE(CanCast(AT_SKILL_RAGEFUL_BLOW, 169, 0));
    }

    SUBCASE("A knight needs the same energy as any other class")
    {
        hero.HeroCharacter().Class = CLASS_KNIGHT;
        int energy = 0;
        gSkillManager.GetSkillInformation_Energy(AT_SKILL_FIREBALL, &energy);
        CHECK(energy == 40);
    }

    SUBCASE("A master skill needs what its own row asks for, not its base skill's")
    {
        CHECK(CanCast(AT_SKILL_EXPANSION_OF_WIZARDRY_STR, 220, 118));
        CHECK_FALSE(CanCast(AT_SKILL_EXPANSION_OF_WIZARDRY_STR, 219, 118));
        CHECK(CanCast(AT_SKILL_INFERNO_STR, 88, 200));
        CHECK_FALSE(CanCast(AT_SKILL_INFERNO_STR, 88, 199));
    }
}
