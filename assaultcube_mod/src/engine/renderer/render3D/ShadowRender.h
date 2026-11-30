#ifndef SHADOW_H
#define SHADOW_H
#include "cube.h"

struct shadowvertex 
{ 
    float u, v, x, y, z; 
};

bool addshadowbox(const vec &bbmin, const vec &bbmax, const vec &extrude, const glmatrixf &mat);
void drawstencilshadows();
void rendershadow(int x, int y, int xs, int ys, const Vector3& texgenS, const Vector3& texgenT);

#endif