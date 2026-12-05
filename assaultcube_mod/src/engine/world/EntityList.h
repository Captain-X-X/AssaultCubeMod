/*
* ==========
* this will change soon but for now its fine.
* ==========
*/
#ifndef ENTITYLIST_H
#define ENTITYLIST_H
#include "pch.h"

#define MAX_PLAYERS 32

class EntityList
{
private:
    std::vector<playerent*> m_players;
    bool m_playerCamHit;
public:
    EntityList();
    ~EntityList();

    playerent* addPlayer(playerent& plr);
    bool removePlayer(playerent* pPlr);
    playerent* getPlayer(int id);
    // playerent* getPlayer(int id);

    // helpers
    bool isDupeName(char* name);

    // getters
    std::vector<playerent*>& getPlayerList();
    const std::vector<playerent*>& getPlayerList() const;

    size_t count() const { return m_players.size(); }
};
extern EntityList g_EntityList;

#endif