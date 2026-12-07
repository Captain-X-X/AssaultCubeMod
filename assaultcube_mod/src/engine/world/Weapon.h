#ifndef WEAPON_H
#define WEAPON_H
#include "pch.h"
#include "EntityInfo.h"

enum {
    GUN_KNIFE = 0,
    GUN_PISTOL,
    GUN_CARBINE,
    GUN_SHOTGUN,
    GUN_SUBGUN,
    GUN_SNIPER,
    GUN_ASSAULT,
    GUN_CPISTOL,
    GUN_GRENADE,
    GUN_AKIMBO,
    NUMGUNS
};
#define reloadable_gun(g) (g != GUN_KNIFE && g != GUN_GRENADE)

#define SGRAYS 21
#define SGDMGTOTAL 90

#define SGDMGBONUS 65
#define SGDMGDISTB 50

#define SGCCdmg 500
#define SGCCbase 0
#define SGCCrange 40

#define SGCMdmg 375
#define SGCMbase 25
#define SGCMrange 60

#define SGCOdmg 125
#define SGCObase 45
#define SGCOrange 75

#define SGMAXDMGABS 105
#define SGMAXDMGLOC 84
#define SGBONUSDIST 80
#define SGSEGDMG_O 3
#define SGSEGDMG_M 6
#define SGSEGDMG_C 4
#define SGSPREAD 2.25
#define EXPDAMRAD 10

struct itemstat
{
    int add, start, max, sound;
};
extern itemstat ammostats[NUMGUNS];
extern itemstat powerupstats[I_ARMOUR - I_HEALTH + 1];

struct WeaponInfo
{
    string modelname;
    short sound;
    short reload, reloadtime;
    short attackdelay, damage, piercing, projspeed, part, spread, recoil;
    short magsize, mdl_kick_rot, mdl_kick_back, recoilincrease, recoilbase, maxrecoil, recoilbackfade;
    short pushfactor;
    bool isauto;
};
extern WeaponInfo guns[NUMGUNS];

static inline int reloadtime(int gun)
{
    return guns[gun].reloadtime;
}

static inline int attackdelay(int gun)
{
    return guns[gun].attackdelay;
}

static inline int magsize(int gun)
{
    return guns[gun].magsize;
}

class playerent;
class bounceent;

/*
* ==========
* base weapon type
* ==========
*/
class Weapon
{
public:
    const static int weaponchangetime;
    const static float weaponbeloweye;
    static void equipplayer(playerent *pl);

public:
    Weapon(class playerent *owner, int type);
    virtual ~Weapon() {}

    int type;
    playerent *owner;
    WeaponInfo* m_pInfo;
    int &ammo, &mag, &gunwait, shots;
    virtual int dynspread();
    virtual float dynrecoil();
    int reloading, lastaction;

    virtual bool attack(Vector3& targ);// = 0;
    virtual void attackfx(const Vector3& from, const Vector3& to, int millis);// = 0;
    virtual void attackphysics(Vector3& from, Vector3& to);
    virtual void attacksound();
    virtual bool reload(bool autoreloaded);
    virtual void reset() {}
    virtual bool busy() { return false; }

    virtual int modelanim();// = 0;
    virtual void updatetimers(int millis);
    virtual bool selectable();
    virtual bool deselectable();
    virtual void renderstats();
    virtual void renderhudmodel();
    virtual void renderaimhelp(bool teamwarning);

    virtual void onselecting();
    virtual void ondeselecting() {}
    virtual void onammopicked() {}
    virtual void onownerdies() {}
    virtual void removebounceent(bounceent *b) {}

    void sendshoot(Vector3& from, Vector3& to, int millis);
    bool modelattacking();
    void renderhudmodel(int lastaction, int index = 0);
    void checkautoreload();
    static bool valid(int id);
    virtual int flashtime() const;
};

/*
* ==========
* grenades & throwables
* ==========
*/
class grenadeent;

enum { 
    GST_NONE = 0, 
    GST_INHAND, 
    GST_THROWING
};

struct grenades : public Weapon
{
    grenadeent *inhandnade;
    const int throwwait;
    int throwmillis;
    int state;

    grenades(playerent *owner);
    bool attack(Vector3& targ);
    void attackfx(const Vector3& from, const Vector3& to, int millis);
    int modelanim();
    void activatenade(const Vector3& to);
    void thrownade();
    void thrownade(const Vector3& vel);
    void dropnade();
    void renderstats();
    bool selectable();
    void reset();
    bool busy();
    void onselecting();
    void onownerdies();
    void removebounceent(bounceent *b);
    int flashtime() const;
};

/*
* ==========
* SMG
* ==========
*/
struct subgun : public Weapon
{
    subgun(playerent *owner);
    int dynspread();
    bool selectable();
};

/*
* ==========
* SNIPER
* ==========
*/
struct sniperrifle : public Weapon
{
    bool scoped;
    int scoped_since;

    sniperrifle(playerent *owner);
    void attackfx(const Vector3& from, const Vector3& to, int millis);
    bool reload(bool autoreloaded);

    int dynspread();
    float dynrecoil();
    bool selectable();
    void onselecting();
    void ondeselecting();
    void onownerdies();
    void renderhudmodel();
    void renderaimhelp(bool teamwarning);
    void setscope(bool enable);
};

/*
* ==========
* RIFLE
* ==========
*/
struct carbine : public Weapon
{
    carbine(playerent *owner);
    bool selectable();
};

/*
* ==========
* SHOTGUN
* ==========
*/
struct shotgun : public Weapon
{
    shotgun(playerent *owner);
    void attackphysics(Vector3& from, Vector3& to);
    bool attack(Vector3& targ);
    void attackfx(const Vector3& from, const Vector3& to, int millis);
    bool selectable();
};

/*
* ==========
* ASSAULT RIFLES
* ==========
*/
struct assaultrifle : public Weapon
{
    assaultrifle(playerent *owner);
    int dynspread();
    float dynrecoil();
    bool selectable();
};

/*
* ==========
* PISTOL
* ==========
*/
struct cpistol : public Weapon
{
    bool bursting;
    cpistol(playerent *owner);
    bool reload(bool autoreloaded);
    bool selectable();
    void onselecting();
    void ondeselecting();
    bool attack(Vector3& targ);
    void setburst(bool enable);
};

struct pistol : public Weapon
{
    pistol(playerent *owner);
    bool selectable();
};

struct akimbo : public Weapon
{
    akimbo(playerent *owner);

    int akimboside;
    int akimbomillis;
    int akimbolastaction[2];

    void attackfx(const Vector3& from, const Vector3& to, int millis);
    void onammopicked();
    void onselecting();
    bool selectable();
    void updatetimers(int millis);
    void reset();
    void renderhudmodel();
    bool timerout();
};

/*
* ==========
* MELEE
* ==========
*/
struct knife : public Weapon
{
    knife(playerent *owner);

    bool attack(Vector3& targ);
    int modelanim();

    void drawstats();
    void attackfx(const Vector3& from, const Vector3& to, int millis);
    void renderstats();

    int flashtime() const;
};

#endif