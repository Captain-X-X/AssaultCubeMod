#ifndef ENTITY_H
#define ENTITY_H
// #include "cube.h"
#include "tools/cube_types.h"
#include "server/protocol.h"

#include "EntityInfo.h"

extern const char *entnames[MAXENTTYPES];

class persistent_entity // map entity
{
public:
    short x, y, z; // cube aligned position
    short attr1;
    uchar type; // type is one of the above
    uchar attr2, attr3, attr4;

public:
    persistent_entity(short x, short y, short z, uchar type, short attr1, uchar attr2, uchar attr3, uchar attr4);
    persistent_entity();
};

class entity : public persistent_entity
{
public:
    bool spawned; // the dynamic states of a map entity
    int lastmillis;
    
public:
    entity(short x, short y, short z, uchar type, short attr1, uchar attr2, uchar attr3, uchar attr4);
    entity();
    
    bool fitsmode(int gamemode);
    void transformtype(int gamemode);
};

class worldobject
{
public:
    virtual ~worldobject() {};
};

// struct EntityViewAngles
// {
//     Vector3 angles;
// };

class physent : public worldobject
{
public:
    Vector3 origin;
    Vector3 vel, vel_t;      // origin, velocity
    Vector3 deltapos, newpos;   // movement interpolation
    // float yaw, pitch, roll; // used as Vector3 in one place
    Vector3 viewAngles;
    
    float pitchvel;
    float maxspeed;                                  // cubes per second, 24 for player
    int timeinair;                                   // used for fake gravity
    float radius, eyeheight, maxeyeheight, aboveeye; // bounding box size
    bool inwater;
    bool onfloor, onladder, jumpnext, crouching, crouchedinair, trycrouch, cancollide, stuck, scoping, shoot;
    int lastjump;
    float lastjumpheight;
    int lastsplash;
    char move, strafe;
    uchar state, type;
    float eyeheightvel;
    int last_pos;

public:
    physent();
    virtual ~physent();
    
    void resetinterp();
    void reset();
    virtual void oncollision() {}
    virtual void onmoved(const Vector3& dist) {}
};

class dynent : public physent // animated ent
{
public:
    bool k_left, k_right, k_up, k_down; // see input code

    animstate prev[2], current[2]; // md2's need only [0], md3's need both for the lower&upper model
    int lastanimswitchtime[2];
    void *lastmodel[2];
    int lastrendered;

public:
    dynent();
    virtual ~dynent();
  
    void stopmoving();
    void resetanim();
    void reset();
};

// flag-mode entities
enum {
    CTFF_INBASE = 0,
    CTFF_STOLEN,
    CTFF_DROPPED,
    CTFF_IDLE
};

class flaginfo
{
public:
    int team;
    entity *flagent;
    int actor_cn;
    class playerent *actor;
    Vector3 pos;
    int state; // one of CTFF_*
    bool ack;
    
public:
    flaginfo() 
        : flagent(0), actor(0), state(CTFF_INBASE), ack(false)
    {

    }
    ~flaginfo() 
    {

    }
};

// nades, gibs
enum {
    BT_NONE,
    BT_NADE,
    BT_GIB
};

class bounceent : public physent
{
public:
    int millis, timetolive, bouncetype; // see enum above
    float rotspeed;
    bool plclipped;
    playerent *owner;

public:
    bounceent();
    virtual ~bounceent();

    bool isalive(int lastmillis);
    virtual void destroy() {}
    virtual bool applyphysics() { return true; }
};

struct hitmsg
{
    int target, lifesequence, info;
    ivec dir;
};

class grenadeent : public bounceent
{
public:
    bool local;
    int nadestate;
    float distsincebounce;

public:
    grenadeent(playerent *owner, int millis = 0);
    ~grenadeent();
    void activate(const Vector3& from, const Vector3& to);
    void _throw(const Vector3& from, const Vector3& vel);
    void explode();
    void splash();
    virtual void destroy();
    virtual bool applyphysics();
    void moveoutsidebbox(const Vector3& direction, playerent *boundingbox);
    void oncollision();
    void onmoved(const Vector3& dist);
};

enum {
    MD_FRAGS = 0,
    MD_DEATHS,
    END_MDS
};
struct medalsst
{
    bool assigned;
    int cn;
    int item;
};

#define MAXKILLMSGLEN 16
extern char killmessages[2][NUMGUNS][MAXKILLMSGLEN];
static inline const char *killmessage(int gun, bool gib = false)
{
    if (gun < 0 || gun >= NUMGUNS) {
        return "";
    }
    return killmessages[gib ? 1 : 0][gun];
}

#endif