#include "pch.h"
#include "EntityList.h"

EntityList g_EntityList;
EntityList::EntityList()
{
    m_players.resize(MAX_PLAYERS);
    for (size_t i = 0; i < m_players.size(); i++) {
        m_players[i] = nullptr;
    }
}

EntityList::~EntityList()
{
    for (size_t i = 0; i < m_players.size(); i++) {
        if (m_players[i] != nullptr) {
            delete m_players[i];
            m_players[i] = nullptr;
        }
    }
}

playerent* EntityList::addPlayer(playerent& plr)
{
    if (m_playerCamHit) {
        return nullptr;
    }
    size_t nextPlrIndex = 0;
    for (size_t i = 0; i < m_players.size(); i++) {
        if (m_players[i] == nullptr) {
            if (nextPlrIndex == 0) {
                nextPlrIndex = i;
            }
            continue;
        }
        if (strcmp(plr.name, m_players[i]->name)) {
            return m_players[i];
        }
    }
    if (nextPlrIndex == 0) {
        printf("player cap hit!\n");
        m_playerCamHit = true;
        return nullptr;
    }
    m_players[nextPlrIndex] = new playerent(plr);
    return m_players[nextPlrIndex];
}

bool EntityList::removePlayer(playerent* pPlr)
{
    if (!pPlr) {
        return false;
    }
    for (size_t i = 0; i < m_players.size(); i++) {
        if (m_players[i] == pPlr) {
            delete m_players[i];
            m_players[i] = nullptr;
            break;
        }
    }
    m_playerCamHit = true;
    return true;
}

playerent* EntityList::getPlayer(int id)
{
    if (id <= -1) {
        return nullptr;
    }
    size_t localIdCast = (size_t(id));
    if (m_players.size() < localIdCast) {
        return nullptr;
    }
    if (m_players[localIdCast] == nullptr) {
        return nullptr;
    }
    return m_players[localIdCast];
}

// helper
bool EntityList::isDupeName(char* name)
{
    if(!name) {
        return false;
    }
    for (size_t i = 0; i < m_players.size(); i++) {
        if (m_players[i] != nullptr) {
            if (strcmp(name, m_players[i]->name)) {
                return true;
            }
        }
    }
    return false;
}

// getters
std::vector<playerent*>& EntityList::getPlayerList()
{
    return m_players;
}

const std::vector<playerent*>& EntityList::getPlayerList() const
{
    return m_players;
}