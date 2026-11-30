#ifndef RENDERMODEL_H
#define RENDERMODEL_H
#include "cube.h"
#include "../api/gl/Texture.h"

/*
* ==========
* 
* ==========
*/
struct batchedmodel
{
    Vector3 o;
    int anim, varseed, tex;
    float yaw, pitch, speed;
    int basetime;
    playerent* d;
    int attached;
    float scale;
};

struct modelbatch
{
    Model* m;
    vector<batchedmodel> batched;
};

struct translucentmodel
{
    Model* m;
    batchedmodel *batched;
    float dist;
};

/*
* ==========
* 
* ==========
*/
void rendermodel(const char *mdl, int anim, int tex, float rad, const Vector3& o, float yaw, float pitch, float speed = 0, int basetime = 0, playerent *d = NULL, modelattach *a = NULL, float scale = 1.0f);
void startmodelbatches();
batchedmodel& addbatchedmodel(Model* m);
static int sortbatchedmodels(const batchedmodel *x, const batchedmodel *y);
static int sorttranslucentmodels(const translucentmodel *x, const translucentmodel *y);
void renderbatchedmodel(Model* m, batchedmodel &b);
void renderbatchedmodelshadow(Model* m, batchedmodel &b);
void endmodelbatches(bool flush = true);
void clearmodelbatches();

#endif