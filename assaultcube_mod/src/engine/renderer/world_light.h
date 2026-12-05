#ifndef WORLDLIGHT_H
#define WORLDLIGHT_H
#include "cube.h"
#include "world/World.h"

extern int lastcalclight;

/*
* ==========
* 
* ==========
*/
struct zone 
{ 
    int x1, x2, y1, y2, color; 
}; // zones (drawn on the minimap)

extern int maxtmus;
void inittmus();
void resettmu(int n);
void scaletmu(int n, int rgbscale, int alphascale = 0);
void colortmu(int n, float r = 0, float g = 0, float b = 0, float a = 0);
void setuptmu(int n, const char *rgbfunc = NULL, const char *alphafunc = NULL);

void fullbrightlight(int level = -1);
void calclight();
void adddynlight(physent *owner, const vec &o, int reach, int expire, int fade, uchar r, uchar g = 0, uchar b = 0);
void dodynlights();
void undodynlights();
void cleardynlights();
void removedynlights(physent *owner);
block *blockcopy(const block &b);
void blockpaste(const block &b, int bx, int by, bool light);
void blockpaste(const block &b);
void freeblock(block *&b);

#endif