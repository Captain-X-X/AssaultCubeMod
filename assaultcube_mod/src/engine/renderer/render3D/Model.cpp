#include "pch.h"
#include "Model.h"
#include "../render_particles.h"
#include "ShadowRender.h"
#include "../render_cubes.h"
#include "lib/glad/glad.h"
#include "physics.h"

#include "ModelRender.h"
#include "../world_ocull.h"
#include "physics.h"

//  i dont like this include.
#include "client/client.h"

VARP(dynshadowsize, 4, 5, 8);
VARP(aadynshadow, 0, 2, 3);
VARP(saveshadows, 0, 1, 1);
VARP(dynshadowquad, 0, 0, 1);
VAR(shadowyaw, 0, 45, 360);
Vector3 shadowdir(0, 0, -1), shadowpos(0, 0, 0);
int dbgstenc = 0;
int dbgvlight = 0;
VARP(mdldlist, 0, 1, 1);
Vector3 modelpos;
float modelyaw, modelpitch;
extern int dynshadow;
extern int dynshadowdecay;
VARP(animationinterpolationtime, 0, 150, 1000);
extern int numbatches;
Model* loadingmodel = NULL;
Model* nomodel = NULL;

#include "../types/tristrip.h"
#include "../types/ModelCache.h"
#include "Model.h"
#include "ModelMD2.h"
#include "ModelMD3.h"
#define checkmdl if(!loadingmodel) { conoutf("not loading a model"); return; }

/*
* ==========
* 
* ==========
*/
bool Model::enablealphablend = false, Model::enablealphatest = false, Model::enabledepthmask = true, Model::enableoffset = false;
GLuint Model::lasttex = 0;
float Model::lastalphatest = -1;
void *Model::lastvertexarray = NULL, *Model::lasttexcoordarray = NULL, *Model::lastcolorarray = NULL;
mat4_t Model::matrixstack[32];
int Model::matrixpos = 0;

VARF(mdldyncache, 1, 2, 32, Model::dynalloc.resize(mdldyncache << 20));
VARF(mdlstatcache, 1, 1, 32, Model::statalloc.resize(mdlstatcache << 20));

ModelCache Model::dynalloc(mdldyncache << 20), Model::statalloc(mdlstatcache << 20);

Model::Model()
{

}

Model::Model(const char* name, ModelTypes_t mtype) 
    : cullface(true), vertexlight(false),  alphablend(false), alphatest(0.9f), translucency(0.25f), scale(1), 
        radius(0), shadowdist(0), translate(0, 0, 0), cachelimit(8), batch(-1)
{
    m_type = mtype;
    m_name = name;
    m_loaded = false;
}

Model::~Model()
{
    for (size_t i = 0; i < m_meshes.size(); i++) {
        delete m_meshes[i];
    }
    // printf("model: %s -deleted!\n", m_name.c_str());
}

void Model::cleanup()
{
    for (size_t i = 0; i < m_meshes.size(); i++) {
        m_meshes[i]->cleanup();
    }
}

void Model::render(
    int anim, int varseed, float speed, int basetime,
    const Vector3& o, float yaw, float pitch,
    dynent* d, modelattach* a, float scale)
{
    if(m_type == ModelTypes_t::NONE || !m_loaded) {
        return;
    }

    const bool md2 = m_type == ModelTypes_t::MDL_MD2;
    const bool mirror = anim & ANIM_MIRROR;

    // handle attachments before rendering.
    if(a) {
        for(int i = 0; a[i].tag; i++) {
            Model* m = (Model *)a[i].pModel;

            if (md2) {
                if(a[i].pos) {
                    link(NULL, a[i].tag, a[i].pos);
                }
            }
            else {
                Mesh* p = m ? m->m_meshes[0] : NULL;
                if (link(p, a[i].tag, a[i].pos) && p) {
                    p->index = m_meshes.size() + i;
                }
            }
        }
    }

    // rendering state.
    if(!cullface) {
        glDisable(GL_CULL_FACE);
    }
    else if(mirror) {
        glCullFace(GL_BACK);
    }

    // shadow positioning.
    if(stenciling && (md2 ? !m_meshes[0]->index : true)) {
        shadowdir = Vector3(0, 1/SQRT2, -1/SQRT2);
        shadowdir.rotate_around_z((-shadowyaw-yaw-180.0f)*RAD);
        shadowdir.rotate_around_y(-pitch*RAD);
        (shadowpos = shadowdir).mul(shadowdist);
    }

    // Model transform.
    modelpos = o;
    modelyaw = yaw;
    modelpitch = pitch;

    matrixpos = 0;
    matrixstack[0].identity();
    matrixstack[0].translate(o);
    matrixstack[0].rotate_around_z((yaw+180)*RAD);
    matrixstack[0].rotate_around_y(-pitch*RAD);

    if(mirror || scale != 1) {
        matrixstack[0].scale(
            scale,
            mirror ? -scale : scale,
            scale
        );
    }

    for (size_t i = 0; i < m_meshes.size(); i++) {
        m_meshes[i]->render(anim, varseed, speed, basetime, d);
    }

    // restore rendering state.
    if(!cullface) glEnable(GL_CULL_FACE);
    else if(mirror) glCullFace(GL_FRONT);

    // handle attachments after rendering.
    if(a) {
        for(int i = 0; a[i].tag; i++) {
            if(md2) {
                if(a[i].pos) {
                    link(NULL, a[i].tag, NULL);
                }

                Model *m = a[i].pModel;
                if(!m) {
                    continue;
                }

                m->m_meshes[0]->index = m_meshes.size() + i;
                m->setskin();
                m->render(
                    anim, varseed, speed, basetime,
                    o, yaw, pitch, d, NULL, scale
                );
            }
            else {
                link(NULL, a[i].tag);
            }
        }
    }

    if(d) {
        d->lastrendered = lastmillis;
    }
}

bool Model::link(Mesh* pLink, const char *tag, Vector3* pos)
{
    for (size_t i = 0; i < m_meshes.size(); i++) if (m_meshes[i]->link(pLink, tag, pos)) return true;
    return false;
}

void Model::setskin(int tex)
{
    // if(parts.length()!=1 || parts[0]->m_meshes.size()!=1) return;
    if (m_meshes.size() < 1 || m_meshes.size() < 1)
        return;
    Mesh& m = *m_meshes[0];
    m.tex = tex;
}

void Model::genshadows(float height, float rad)
{
    if (m_meshes.size() > 1)
        return;

    for (size_t i = 0; i < m_meshes.size(); i++) {
        if (m_meshes[i]) {
            m_meshes[i]->genshadows(height, rad);
        }
    }
}

void Model::rendershadow(int anim, int varseed, float speed, int basetime, const vec3_t &o, float yaw, modelattach *a)
{
    if(m_meshes.size()>1) {
        return;
    }
    m_meshes[0]->rendershadow(anim, varseed, speed, basetime, o, yaw);

    if (m_type == ModelTypes_t::MDL_MD2){
        if(a) {
            for(int i = 0; a[i].tag; i++) {
                Model* m = a[i].pModel;
                if(!m) {
                    continue;
                }
                Mesh* p = m->getMeshes()[0];
                p->rendershadow(anim, varseed, speed, basetime, o, yaw);
            }
        }
    }
}

bool Model::hasshadows()
{
    return m_meshes.size() == 1 && m_meshes[0]->m_shadows.empty() == false;
}

void Model::calcneighbors()
{
    for (size_t i = 0; i < m_meshes.size(); i++) {
        m_meshes[i]->calcneighbors();
    }
}

void Model::calcbbs()
{
    for (size_t i = 0; i < m_meshes.size(); i++) {
        m_meshes[i]->calcbbs();
    }
}

void Model::startrender()
{
    enablealphablend = enablealphatest = enableoffset = false;
    enabledepthmask = true;
    lasttex = 0;
    lastalphatest = -1;
    lastvertexarray = lasttexcoordarray = lastcolorarray = NULL;
}

void Model::endrender()
{
    if (enablealphablend)
        glDisable(GL_BLEND);
    if (enablealphatest)
        glDisable(GL_ALPHA_TEST);
    if (!enabledepthmask)
        glDepthMask(GL_TRUE);
    if (lastvertexarray)
        glDisableClientState(GL_VERTEX_ARRAY);
    if (lasttexcoordarray)
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    if (lastcolorarray)
        glDisableClientState(GL_COLOR_ARRAY);
    if (enableoffset)
        disablepolygonoffset(GL_POLYGON_OFFSET_FILL);
}

float Model::calcradius()
{
    float rad = 0.0f;
    for (size_t i = 0; i < m_meshes.size(); i++) {
        rad = Maths::max(rad, m_meshes[i]->calcradius());
    }
    return rad;
}

// 
const std::string& Model::getName() const
{ 
    return m_name; 
}

bool Model::isLoaded() const 
{ 
    return m_loaded; 
}

const std::vector<Mesh*>& Model::getMeshes() const 
{ 
    return m_meshes; 
};

std::vector<Mesh*>& Model::getMeshes() 
{ 
    return m_meshes; 
};

/*
* ==========
* manage raw model ptrs
* ==========
*/
ModelManager g_ModelMgr;

ModelManager::ModelManager()
{

}

ModelManager::~ModelManager()
{
    for (size_t i = 0; i < m_models.size(); i++) {
        if (m_models[i] == nullptr) {
            continue;
        }
        delete m_models[i];
    }
}

/*
* ==========
* when new resource system is made this will get a list of models to preload and list of
*   model file names to store for quick ref
* ==========
*/
void ModelManager::initilize()
{
    m_models.reserve(1);
}

void ModelManager::shutdown()
{
    for (size_t i = 0; i < m_models.size(); i++) {
        if (m_models[i] == nullptr) {
            continue;
        }
        delete m_models[i];
    }
    std::vector<Model*> emptyModelsVector;
    m_models.swap(emptyModelsVector);
    m_modelIndexs.clear();
}

Model* ModelManager::addModel()
{
    m_models.push_back(new Model());
    return m_models.back();
}

Model* ModelManager::addModel(const std::string& name, ModelTypes_t type)
{
    // if (name.empty()) {
    // }
    m_models.push_back(new Model(name.c_str(), type));
}

Model* ModelManager::addModel(const Model& mdl)
{
    if (mdl.getName().empty()) {
        return nullptr;
    }
    m_models.push_back(new Model(mdl));
    return m_models.back();
}

Model* ModelManager::addModel(Model* pMdl)
{
    if (pMdl == nullptr) {
        return nullptr;
    }
    m_models.push_back(pMdl);
    return pMdl;
}

Model* ModelManager::getModelByName(const std::string& name)
{
    for (size_t i = 0; i < m_models.size(); i++) {
        if (m_models[i]->getName() == name) {
            return m_models[i];
        }
    }
    return nullptr;
}

Model* ModelManager::getModelByIndex(int ind)
{
    if ((int)m_models.size() < ind) {
        return nullptr;
    }
    return m_models[ind];
}

void ModelManager::cleanupModels()
{
    for (size_t i = 0; i < m_models.size(); i++) {
        if (m_models[i] != nullptr) {
            m_models[i]->cleanup();
        }
    }
}

void ModelManager::addMapModelInfo(const MapModelInfo_S& mminfo)
{
    m_mapModelInfo.push_back(mminfo);
}

MapModelInfo_S* ModelManager::getMapModelInfoByIndex(int ind)
{
    if ((int)m_mapModelInfo.size() < ind) {
        return nullptr;
    }
    return &m_mapModelInfo[ind];
}

/*
* ==========
* thiw will all be cleaned up soon.
* ==========
*/

void mdlcullface(int *cullface)
{
    checkmdl;
    loadingmodel->cullface = *cullface!=0;
}
COMMAND(mdlcullface, "i");

void mdlvertexlight(int *vertexlight)
{
    checkmdl;
    loadingmodel->vertexlight = *vertexlight!=0;
}
COMMAND(mdlvertexlight, "i");

void mdltranslucent(int *translucency)
{
    checkmdl;
    loadingmodel->translucency = *translucency/100.0f;
}
COMMAND(mdltranslucent, "i");

void mdlalphatest(int *alphatest)
{
    checkmdl;
    loadingmodel->alphatest = *alphatest/100.0f;
}
COMMAND(mdlalphatest, "i");

void mdlalphablend(int *alphablend) //ALX Alpha channel models
{ 	 
    checkmdl;
    loadingmodel->alphablend = *alphablend!=0;
}
COMMAND(mdlalphablend, "i");
	 
void mdlscale(int *percent)
{
    checkmdl;
    float scale = 0.3f;
    if(*percent>0) scale = *percent/100.0f;
    else if(*percent<0) scale = 0.0f;
    loadingmodel->scale = scale;
}
COMMAND(mdlscale, "i");

void mdltrans(float *x, float *y, float *z)
{
    checkmdl;
    loadingmodel->translate = vec(*x, *y, *z);
}
COMMAND(mdltrans, "fff");

void mdlshadowdist(int *dist)
{
    checkmdl;
    loadingmodel->shadowdist = *dist;
}
COMMAND(mdlshadowdist, "i");

void mdlcachelimit(int *limit)
{
    checkmdl;
    loadingmodel->cachelimit = *limit;
}
COMMAND(mdlcachelimit, "i");

void mapmodel(int *rad, int *h, int *zoff, char *snap, char *name)
{
    MapModelInfo_S mmi;
    mmi.rad = *rad;
    mmi.h = *h;
    mmi.zoff = *zoff;
    mmi.m = NULL;
    formatstring(mmi.name)("mapmodels/%s", name);
    g_ModelMgr.addMapModelInfo(mmi);
}
COMMAND(mapmodel, "iiiss");

void mapmodelreset()
{
    if (execcontext==IEXC_MAPCFG) {
        g_ModelMgr.resetMapModelInfo();
    }
}
COMMAND(mapmodelreset, "");

MapModelInfo_S* GetMapModelInfo(int i) 
{
    return g_ModelMgr.getMapModelInfoByIndex(i); 
}

Model* LoadModel(const char *name, int i, bool trydl)
{
    //
    if(!name) {
        MapModelInfo_S* mmi = g_ModelMgr.getMapModelInfoByIndex(i);
        if(mmi == nullptr) {
            return NULL;
        }

        if(mmi->m) {
            return mmi->m;
        }
        name = mmi->name;
    }
    
    Model* pModel = g_ModelMgr.getModelByName(name);
    if (pModel != nullptr) {
        return pModel;
    }

    // when there is some actual resource manager this will change!!!!!!
    ModelMD2* md2Mdl = nullptr;
    ModelMD3* md3Mdl = nullptr;

    md2Mdl = new ModelMD2(name);
    loadingmodel = md2Mdl;
    if (md2Mdl->load()) {
        pModel = g_ModelMgr.addModel(md2Mdl);
    }
    else {
        delete md2Mdl;
        md3Mdl = new ModelMD3(name);
        loadingmodel = md3Mdl;
        if (md3Mdl->load()) {
            pModel = g_ModelMgr.addModel(md3Mdl);
        }
        else {
            delete md3Mdl;
        }
    }
    
    loadingmodel = NULL;

    if (pModel == nullptr) {
        printf("failed to load model: %s\n", name);
        return nomodel;
    }
    return pModel;
}

void cleanupmodels()
{
    g_ModelMgr.cleanupModels();
}

int findanim(const char *name)
{
    const char *names[] = { 
        "idle", 
        "run", 
        "attack", 
        "pain", 
        "jump", 
        "land", 
        "flipoff", 
        "salute", 
        "taunt", 
        "wave", 
        "point", 
        "crouch idle", 
        "crouch walk", 
        "crouch attack", 
        "crouch pain", 
        "crouch death", 
        "death", 
        "lying dead", 
        "flag", 
        "gun idle", 
        "gun shoot", 
        "gun reload", 
        "gun throw", 
        "mapmodel", 
        "trigger", 
        "decay", 
        "all" 
    };
    loopi(sizeof(names)/sizeof(names[0])) if(!strcmp(name, names[i])) return i;
    return -1;
}
