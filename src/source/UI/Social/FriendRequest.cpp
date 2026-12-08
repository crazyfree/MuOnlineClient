#include "stdafx.h"

#include "UI/Social/FriendRequest.h"

#include "Engine/Object/ZzzCharacter.h"
#include "I18N/All.h"
#include "Network/Server/WSclient.h"
#include "UI/Social/SocialUpdates.h"

#include <string>

void UI::Social::RequestFriend(std::wstring_view name)
{
    if (name.empty())
        return;

    if (Hero != nullptr && IsOwnName(name, Hero->ID))
    {
        ShowNotice(I18N::Game::YouCannotRegisterYourOwnID);
        return;
    }

    const std::wstring friendName(name);
    SocketClient->ToGameServer()->SendFriendAddRequest(MU_C16(friendName.c_str()));
}
