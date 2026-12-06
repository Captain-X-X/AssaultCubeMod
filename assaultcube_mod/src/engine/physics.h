#ifndef PHYSICS_H
#define PHYSICS_H
#include "cube.h"

// Structure for storing traceresults
struct traceresult_s
{  
    Vector3 end;
    bool collided;
};

// shotty: shotgun rays def
struct sgray {
    int ds; // damage flag: outer, medium, center: SGSEGDMG_*
    vec rv; // ray vector
};
extern sgray sgr[SGRAYS*3];
extern sgray pat[SGRAYS*3]; // DEBUG 2011may27

/*
* ==========
* 
* ==========
*/
float raycube(const Vector3& o, const Vector3& ray, Vector3& surface);
bool raycubelos(const Vector3& from, const Vector3& to, float margin = 0);

bool intersectbox(const Vector3& o, const Vector3& rad, const Vector3& from, const Vector3& to, Vector3* end); // if lineseg hits entity bounding box
bool intersectsphere(const Vector3& from, const Vector3& to, vec center, float radius, float &dist);
bool intersectcylinder(const Vector3& from, const Vector3& to, const Vector3& start, const Vector3& end, float radius, float &dist);


extern physent* hitplayer;

float GetCubeFloor(int x, int y);
float GetCubeHeight(int x, int y);

void TraceLine(Vector3 from, Vector3 to, dynent *pTracer, bool CheckPlayers, traceresult_s *tr, bool SkipTags = false);
bool plcollide(physent *d, physent *o, float &headspace, float &hi, float &lo); // collide with physent
bool cornertest(int mip, int x, int y, int dx, int dy, int &bx, int &by, int &bs); // recursively collide with a mipmapped corner cube
bool mmcollide(physent *d, float &hi, float &lo); // collide with a mapmodel
bool objcollide(physent *d, const Vector3& objpos, float objrad, float objheight); // collide with custom/typeless objects
bool collide(physent *d, bool spawn, float drop, float rise, int level); // levels 1 = map, 2 = players, 4 = models, default: 1+2+4
int intersect(playerent *d, const Vector3& from, const Vector3& to, Vector3* end = NULL);
bool intersect(entity *e, const Vector3& from, const Vector3& to, Vector3* end = NULL);
playerent *intersectclosest(const Vector3& from, const Vector3& to, playerent *at, float &bestdist, int &hitzone, bool aiming = true);
playerent *playerincrosshair();

void moveplayer(physent *pl, int moveres, bool local);
void moveplayer(physent *pl, int moveres, bool local, int curtime);
void movebounceent(bounceent *p, int moveres, bool local);
void entinmap(physent *d);
void physicsframe();
void MouseInput(int mdX, int mdY);
void fixcamerarange(physent *cam = camera1);
void updatecrouch(playerent *p, bool on);
bool objcollide(physent *d, const Vector3& objpos, float objrad, float objheight);
bool collide(physent *d, bool spawn = false, float drop = 0, float rise = 0, int level = 7);
void attack(bool on);
void vecfromyawpitch(float yaw, float pitch, int move, int strafe, Vector3& m);
void vectoyawpitch(const Vector3& v, float &yaw, float &pitch);

#endif