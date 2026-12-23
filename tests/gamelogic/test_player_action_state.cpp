// Tests of which player animations count as a swing, which holds the next attack back until it ends, and of how fast
// the swings of a mounted Rage Fighter play.

#include "stdafx.h"
#include "doctest.h"

#include "Engine/Object/PlayerActionState.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Render/Models/ZzzBMD.h"

#include <memory>

namespace
{
// A player model with nothing but its animations' settings, and a hero with an attack speed.
struct AttackSpeedScope
{
    std::unique_ptr<BMD[]> models = std::make_unique<BMD[]>(MAX_MODELS);
    std::unique_ptr<Action_t[]> actions = std::make_unique<Action_t[]>(MAX_PLAYER_ACTION);
    CHARACTER_ATTRIBUTE attribute{};
    BMD* previousModels = Models;
    CHARACTER_ATTRIBUTE* previousAttribute = CharacterAttribute;

    AttackSpeedScope()
    {
        models[MODEL_PLAYER].Actions = actions.get();
        Models = models.get();
        CharacterAttribute = &attribute;
    }

    ~AttackSpeedScope()
    {
        models[MODEL_PLAYER].Actions = nullptr;
        Models = previousModels;
        CharacterAttribute = previousAttribute;
    }

    float PlaySpeedAt(int attackSpeed, int action)
    {
        attribute.AttackSpeed = attackSpeed;
        SetAttackSpeed();
        return actions[action].PlaySpeed;
    }
};
} // namespace

TEST_CASE("The swings on foot and on a mount are attack actions [gamelogic][attack]")
{
    using Engine::Object::IsAttackAction;

    CHECK(IsAttackAction(PLAYER_ATTACK_FIST));
    CHECK(IsAttackAction(PLAYER_ATTACK_RIDE_SWORD));
    CHECK(IsAttackAction(PLAYER_FENRIR_ATTACK_ONE_SWORD));
    CHECK(IsAttackAction(PLAYER_RIDE_SKILL));
}

TEST_CASE("The swings of a mounted Rage Fighter are attack actions [gamelogic][attack]")
{
    using Engine::Object::IsAttackAction;

    CHECK(IsAttackAction(PLAYER_RAGE_UNI_ATTACK));
    CHECK(IsAttackAction(PLAYER_RAGE_UNI_ATTACK_ONE_RIGHT));
    CHECK(IsAttackAction(PLAYER_RAGE_FENRIR_ATTACK_RIGHT));
}

TEST_CASE("A mounted Rage Fighter who runs, stands or is hit is not attacking [gamelogic][attack]")
{
    using Engine::Object::IsAttackAction;

    for (int action = PLAYER_RAGE_UNI_RUN; action < PLAYER_RAGE_FENRIR_ATTACK_RIGHT; ++action)
    {
        CAPTURE(action);
        CHECK_FALSE(IsAttackAction(action));
    }
    CHECK_FALSE(IsAttackAction(PLAYER_STOP_RAGEFIGHTER));
}

TEST_CASE("A Rage Fighter on a Uniria swings as fast as the other classes [gamelogic][attack]")
{
    constexpr int SlowAttackSpeed = 20;
    constexpr int FastAttackSpeed = 200;
    AttackSpeedScope scope;

    for (const int swing : {PLAYER_RAGE_UNI_ATTACK, PLAYER_RAGE_UNI_ATTACK_ONE_RIGHT})
    {
        CAPTURE(swing);
        const float slow = scope.PlaySpeedAt(SlowAttackSpeed, swing);
        const float fast = scope.PlaySpeedAt(FastAttackSpeed, swing);
        CHECK(slow == scope.PlaySpeedAt(SlowAttackSpeed, PLAYER_ATTACK_RIDE_SWORD));
        CHECK(fast == scope.PlaySpeedAt(FastAttackSpeed, PLAYER_ATTACK_RIDE_SWORD));
        CHECK(fast > slow);
    }
}
