#ifndef RENDERMODEL_H
#define RENDERMODEL_H
#include "cube.h"
#include "../api/gl/Texture.h"

/*
* ==========
* 
* ==========
*/
struct BatchedModel
{
    Vector3 o;
    int anim, varseed, tex;
    float yaw, pitch, speed;
    int basetime;
    playerent* d;
    int attached;
    float scale;
};

struct ModelBatch
{
    Model* m;
    vector<BatchedModel> batched;
};

struct TranslucentModel
{
    Model* m;
    BatchedModel *batched;
    float dist;
};

/*
* ==========
* 
* ==========
*/
class ModelRender
{
private:
    std::vector<ModelBatch*> m_batches;
    std::vector<modelattach> m_modelattached;
    int m_numBatches;

public:
    void startModelBatches();
    BatchedModel& addBatchedModel(Model* m);
    void renderBatchedModel(Model* m, BatchedModel &b);
    void renderBatchedModelShadow(Model* m, BatchedModel &b);
    void endModelBatches(bool flush = true);
    void clearModelBatches();
    void renderModel(const char *mdl, int anim, int tex, float rad, const Vector3& o, float yaw, float pitch, float speed = 0, int basetime = 0, playerent *d = NULL, modelattach *a = NULL, float scale = 1.0f);

    void renderModel(Model* pModel, int anim, int varseed, float speed, int basetime, const Vector3& o, float yaw, float pitch, dynent *d, modelattach *a = NULL, float scale = 1.0f);

};
extern ModelRender g_ModelRender;

#endif