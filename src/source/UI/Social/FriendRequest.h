#pragma once

#include <string_view>

// Asking the friend server to add a friend, from the friend window's add field or the command window (#887).
namespace UI::Social
{
// Whether `name` is the player's own character, `heroName`. Names compare as the gift box compares them: exactly.
[[nodiscard]] constexpr bool IsOwnName(std::wstring_view name, std::wstring_view heroName)
{
    return !name.empty() && name == heroName;
}

// Sends the friend request for `name`. An empty name sends nothing; the player's own name sends nothing either and
// tells the player why, so no request reaches the friend server and no popup asks to accept yourself.
void RequestFriend(std::wstring_view name);
} // namespace UI::Social
