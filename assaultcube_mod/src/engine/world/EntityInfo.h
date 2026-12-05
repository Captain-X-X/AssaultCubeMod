#ifndef ENTITYINFO_H
#define ENTITYINFO_H

enum // static entity types
{
    NOTUSED = 0, // entity slot not in use in map
    LIGHT,       // lightsource, attr1 = radius, attr2 = intensity
    PLAYERSTART, // attr1 = angle, attr2 = team
    I_CLIPS,
    I_AMMO,
    I_GRENADE,
    I_HEALTH,
    I_HELMET,
    I_ARMOUR,
    I_AKIMBO,
    // helmet : 2010may16 -> mapversion:8
    MAPMODEL, // attr1 = angle, attr2 = idx
    CARROT,   // attr1 = tag, attr2 = type
    LADDER,
    CTF_FLAG, // attr1 = angle, attr2 = red/blue
    SOUND,
    CLIP,
    PLCLIP,
    MAXENTTYPES
};

#define isitem(i) ((i) >= I_CLIPS && (i) <= I_AKIMBO)

enum
{
    MAP_IS_BAD,
    MAP_IS_EDITABLE,
    MAP_IS_GOOD
};

/** roseta stone:
       0000,         0001,      0010,           0011,            0100,       0101,     0110 */
enum
{
    TEAM_CLA = 0,
    TEAM_RVSF,
    TEAM_CLA_SPECT,
    TEAM_RVSF_SPECT,
    TEAM_SPECT,
    TEAM_NUM,
    TEAM_ANYACTIVE
};
extern const char *teamnames[TEAM_NUM + 1];
extern const char *teamnames_s[TEAM_NUM + 1];

#define TEAM_VOID TEAM_NUM
#define isteam(a, b) (m_teammode && (a) == (b))
#define team_opposite(o) (team_isvalid(o) && (o) < TEAM_SPECT ? (o) ^ 1 : TEAM_SPECT)
#define team_base(t) ((t) & 1)
#define team_basestring(t) ((t) == 1 ? teamnames[1] : ((t) == 0 ? teamnames[0] : "SPECT"))
#define team_isvalid(t) ((int(t)) >= 0 && (t) < TEAM_NUM)
#define team_isactive(t) ((t) == TEAM_CLA || (t) == TEAM_RVSF)
#define team_isspect(t) ((t) > TEAM_RVSF && (t) < TEAM_VOID)
#define team_group(t) ((t) == TEAM_SPECT ? TEAM_SPECT : team_base(t))
#define team_tospec(t) ((t) == TEAM_SPECT ? TEAM_SPECT : team_base(t) + TEAM_CLA_SPECT - TEAM_CLA)
// note: team_isactive and team_base can/should be used to check the limits for arrays of size '2'
static inline const char *team_string(int t, bool abbr = false)
{
    const char **n = abbr ? teamnames_s : teamnames;
    return team_isvalid(t) ? n[t] : n[TEAM_NUM];
}

enum
{
    ENT_PLAYER = 0,
    ENT_BOT,
    ENT_CAMERA,
    ENT_BOUNCE
};
enum
{
    CS_ALIVE = 0,
    CS_DEAD,
    CS_SPAWNING,
    CS_LAGGED,
    CS_EDITING,
    CS_SPECTATE
};
enum
{
    CR_DEFAULT = 0,
    CR_ADMIN
};
enum
{
    SM_NONE = 0,
    SM_DEATHCAM,
    SM_FOLLOW1ST,
    SM_FOLLOW3RD,
    SM_FOLLOW3RD_TRANSPARENT,
    SM_FLY,
    SM_OVERVIEW,
    SM_NUM
};
enum
{
    FPCN_VOID = -4,
    FPCN_DEATHCAM = -2,
    FPCN_FLY = -2,
    FPCN_OVERVIEW = -1
};


#endif