/*
* ==========
* WORK IN PROGRESS
*
*
*
* pickups like ammo, guns, armour and health. and maybe other things like
*  gamemode objective things like CTF flags and so onnn. 
* ==========
*/
#ifndef PICKUPS_H
#define PICKUPS_H

#include "maths/vector_maths.h"
#include "renderer/types/Transform.h"

enum class PickupTypes_t : char {
    PU_AMMO,
    PU_HEALTH,
    PU_ARMOUR,
    PU_GUN,
    PU_FLAG,
};

/*
* ==========
* current spawm state of pickups around map
* ==========
*/
enum class PickupSpawnState_t : char {
    SPWN_DESTROYED,
    SPWN_SPAWNED,
    SPWN_USPAWNED, // not spawned
};

/*
* ==========
* base pickup type
* ==========
*/
class CPickupBase
{
protected:
    PickupTypes_t       m_type;
    unsigned int        m_id;
    PickupSpawnState_t  m_state;
    Vector3             m_origin;
    Vector3             m_rotation;
    unsigned int        m_modelId; // rendered1 model
    unsigned int        m_soundId; // when pickup

public:
    CPickupBase() { }
    CPickupBase(PickupTypes_t type, unsigned int id, PickupSpawnState_t state) 
        : m_type(type), m_id(id), m_state(state)
    { 

    }
    virtual ~CPickupBase() { }

    virtual void create() { }
    virtual void update() { }
    virtual void spawn(bool force = false ) // force = respawn destroyed pickups 
    {
        if (m_state != PickupSpawnState_t::SPWN_SPAWNED) {
            if (force) {
                m_state = PickupSpawnState_t::SPWN_SPAWNED;
                return;
            }

            if (m_state == PickupSpawnState_t::SPWN_DESTROYED) {
                return;
            }
            m_state = PickupSpawnState_t::SPWN_SPAWNED;
        }
    }
    virtual void destroy() { }

    // setters
    virtual void setPosition(const Vector3& nOrigin)
    {
        m_origin = nOrigin;
    }
    virtual void setRotaion(const Vector3& nRotation)
    {
        m_rotation = nRotation;
    }
};

/*
* ==========
* ammo pickup
* ==========
*/
class AmmoPickup : public CPickupBase
{
private:
    int m_weaponType;
    int m_ammoGain;

public:
    AmmoPickup();
    AmmoPickup(int ammoResv, int weaponType);
    ~AmmoPickup();

    void create() override;
    void update() override;
    void destroy() override;
};

#endif