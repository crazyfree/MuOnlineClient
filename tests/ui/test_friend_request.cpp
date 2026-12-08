#include <doctest.h>

#include "UI/Social/FriendRequest.h"

// Issue #887: adding your own character as a friend must be refused on the client.
TEST_CASE("IsOwnName matches only the hero's exact name")
{
    CHECK(UI::Social::IsOwnName(L"Hero", L"Hero"));
    CHECK_FALSE(UI::Social::IsOwnName(L"Hero2", L"Hero"));
    CHECK_FALSE(UI::Social::IsOwnName(L"Her", L"Hero"));
    CHECK_FALSE(UI::Social::IsOwnName(L"hero", L"Hero"));
}

TEST_CASE("IsOwnName is false for an empty name")
{
    CHECK_FALSE(UI::Social::IsOwnName(L"", L""));
    CHECK_FALSE(UI::Social::IsOwnName(L"", L"Hero"));
}
