// PartyManager.h: interface for the CPartyManager class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_PARTYMANAGER_H__9242DD27_52E9_4E31_AB79_4C761D233527__INCLUDED_)
#define AFX_PARTYMANAGER_H__9242DD27_52E9_4E31_AB79_4C761D233527__INCLUDED_

#pragma once

namespace SEASON3B
{
// Where a party member stands on the hero's map, in tiles.
struct PartyMemberMapPosition
{
    int x = 0;
    int y = 0;
    // True when the member is out of sight: the position the last party list sent, not where they are now.
    bool lastKnown = false;
};

class CPartyManager
{
protected:
    CPartyManager();

public:
    virtual ~CPartyManager();

private:
    static CPartyManager* m_pPartyManager;

public:
    bool Create();
    void Release();
    bool Update();
    bool Render();

public:
    void SearchPartyMember();
    bool IsPartyActive();
    bool IsPartyMember(int index);
    bool IsPartyMemberChar(CHARACTER* c);
    CHARACTER* GetPartyMemberChar(PARTY_t* pMember);
    // A member other than the hero on the hero's map: where they stand when in sight, else where the last party
    // list put them. False for the hero and for a member on another map.
    bool FindMemberOnMap(PARTY_t& member, PartyMemberMapPosition& position);

public:
    static CPartyManager* GetInstance();
};
} // namespace SEASON3B

#define g_pPartyManager SEASON3B::CPartyManager::GetInstance()

#endif // !defined(AFX_PARTYMANAGER_H__9242DD27_52E9_4E31_AB79_4C761D233527__INCLUDED_)
