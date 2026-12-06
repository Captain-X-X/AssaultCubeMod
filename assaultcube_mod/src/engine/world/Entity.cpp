#include "pch.h"
#include "Entity.h"
#include "tools/cube_types.h"
#include "server/protocol.h"
#include "Player.h"

// sound
#include "sound/Sound.h"

/*
* ==========
*
* ==========
*/

/*
* ==========
* persistent_entity
* ==========
*/
persistent_entity::persistent_entity(short x, short y, short z, uchar type, short attr1, uchar attr2, uchar attr3, uchar attr4) 
    : x(x), y(y), z(z), attr1(attr1), type(type), attr2(attr2), attr3(attr3), attr4(attr4) 
{

}

persistent_entity::persistent_entity() 
{

}

/*
* ==========
* main entity : persistent_entity
* ==========
*/
entity::entity(short x, short y, short z, uchar type, short attr1, uchar attr2, uchar attr3, uchar attr4) 
    : persistent_entity(x, y, z, type, attr1, attr2, attr3, attr4), spawned(false) 
{

}

entity::entity() 
{

}

bool entity::fitsmode(int gamemode) 
{ 
    return !m_noitems && isitem(type) && !(m_noitemsnade && type != I_GRENADE) && !(m_pistol && type == I_AMMO); 
}

void entity::transformtype(int gamemode)
{
    if (m_noitemsnade && type == I_CLIPS)
        type = I_GRENADE;
    else if (m_pistol && (type == I_AMMO || type == I_GRENADE))
        type = I_CLIPS;
}

/*
* ==========
* main physent : public worldobject -
*  this is what most world/scene player type ents are based on
* ==========
*/
physent::physent() 
    : origin(Vector3(0.0f, 0.0f, 0.0f)), deltapos(0, 0, 0), newpos(0, 0, 0), /*yaw(270), pitch(0), roll(0),*/ pitchvel(0), crouching(false), crouchedinair(false), 
        trycrouch(false), cancollide(true), stuck(false), scoping(false), shoot(false), lastjump(0), lastjumpheight(0), lastsplash(0), state(CS_ALIVE), last_pos(0)
{
    reset();
    viewAngles.x = 0.0f;
    viewAngles.y = 0.0f;
    viewAngles.z = 0.0f;
}
physent::~physent()
{

}

void physent::resetinterp()
{
    newpos = origin;
    newpos.z -= eyeheight;
    deltapos = vec3_t(0, 0, 0);
}

void physent::reset()
{
    vel.x = vel.y = vel.z = eyeheightvel = vel_t.x = vel_t.y = vel_t.z = 0.0f;
    move = strafe = 0;
    timeinair = lastjump = lastsplash = 0;
    onfloor = onladder = inwater = jumpnext = crouching = crouchedinair = trycrouch = stuck = false;
    last_pos = 0;
}

/*
* ==========
* main dynent : public physent -
*  animated entity 
* ==========
*/
dynent::dynent()
{
    reset();
    resetanim();
}

dynent::~dynent() 
{

}

void dynent::stopmoving()
{
    k_left = k_right = k_up = k_down = jumpnext = false;
    move = strafe = 0;
}

void dynent::resetanim()
{
    loopi(2)
    {
        prev[i].reset();
        current[i].reset();
        lastanimswitchtime[i] = -1;
        lastmodel[i] = NULL;
    }
    lastrendered = 0;
}

void dynent::reset()
{
    physent::reset();
    stopmoving();
}

/*
* ==========
* bounceent : public physent -
*  used by grenades mainly  
* ==========
*/
bounceent::bounceent() 
    : bouncetype(BT_NONE), rotspeed(1.0f), plclipped(false), owner(NULL)
{
    type = ENT_BOUNCE;
    maxspeed = 40;
    radius = 0.2f;
    eyeheight = maxeyeheight = 0.3f;
    aboveeye = 0.0f;
}

bounceent::~bounceent() 
{

}

bool bounceent::isalive(int lastmillis) 
{ 
    return lastmillis - millis < timetolive; 
}
