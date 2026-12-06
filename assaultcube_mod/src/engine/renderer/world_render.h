#ifndef WORLDRENDER_H
#define WORLDRENDER_H
#include "cube.h"

void render_world(class physent* pCamera, float changelod, float fov, float fovy, int w, int h);
int lod_factor();

#endif