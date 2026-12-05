#include "pch.h"
#include "Pickups.h"
#include "sound/Sound.h"

/*
* ==========
* ammo pickup
* ==========
*/
AmmoPickup::AmmoPickup()
    : CPickupBase(PickupTypes_t::PU_AMMO, 0, PickupSpawnState_t::SPWN_SPAWNED)
{
    m_weaponType = GUN_ASSAULT;
    m_ammoGain = 10;
}

AmmoPickup::AmmoPickup(int ammoResv, int weaponType)
    : CPickupBase(PickupTypes_t::PU_AMMO, 0, PickupSpawnState_t::SPWN_SPAWNED)
{
    m_weaponType = weaponType;
    m_ammoGain = ammoResv;
    m_soundId = S_ASSAULT;
}

AmmoPickup::~AmmoPickup()
{

}

void AmmoPickup::create()
{
    if (!m_modelId) {
        return;
    }
}

void AmmoPickup::update()
{

}

void AmmoPickup::destroy()
{
    m_state = PickupSpawnState_t::SPWN_USPAWNED;
}
