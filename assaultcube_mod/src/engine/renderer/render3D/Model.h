#ifndef MODEL_H
#define MODEL_H
#include "cube.h"
#include "../types/Mesh3D.h"
#include "../types/VertexAnimation.h"
#include "../types/ModelCache.h"

/*
* ==========
* pre def
* ==========
*/
class Model;
struct modelattach;
class dynent;

/*
* ==========
* base model part
* ==========
*/
class ModelPart
{
public:
    char* filename;
    Model* model;
    int index, numframes;
    std::vector<Mesh*> m_meshes;
    std::vector<std::vector<animinfo>> m_anims;
    std::vector<linkedpart> m_links;
    std::vector<tag> m_tags;
    int numtags;
    std::vector<GLuint> m_shadows;
    float shadowrad;

public:
    ModelPart();
    virtual ~ModelPart();
    void cleanup();

    bool link(ModelPart* pLink, const char* tag, Vector3* pos = NULL);
    bool gentag(const char *name, int *verts, int numverts, Mesh* m = NULL);
    bool addemitter(const char *tag, int type, int arg1 = 0, int arg2 = 0);
    void scaleverts(const float scale, const Vector3& translate);
    void genstrips();
    virtual void getdefaultanim(animstate &as, int anim, int varseed);
    void gentagmatrix(anpos &cur, anpos *prev, float ai_t, int i, GLfloat *matrix);
    bool calcanimstate(int anim, int varseed, float speed, int basetime, dynent *d, animstate &as);
    void render(int anim, int varseed, float speed, int basetime, dynent *d);
    void setanim(int num, int frame, int range, float speed);
    virtual void begingenshadow();
    virtual void endgenshadow();
    void blurshadow(const uchar *in, uchar *out, uint size);
    void genshadow(int aasize, int frame, stream *f);

    struct ShadowHeader {
        ushort size, frames;
        float height, rad;
    };

    void genshadows(float height, float rad);
    bool loadshadows(const char *filename);
    void rendershadow(int anim, int varseed, float speed, int basetime, const Vector3 &o, float yaw);
    char *shadowfile();
    float calcradius();
    void calcneighbors();
    void calcbbs();
};

/*
* ==========
* base model
* ==========
*/
enum class ModelTypes_t : unsigned char {
    NONE,
    MDL_MD2,
    MDL_MD3,
};

class Model
{
protected:
    ModelTypes_t m_type;
    std::string m_name;
    bool m_loaded;
    std::vector<ModelPart*> m_parts;

public:
    bool cullface, vertexlight, alphablend;  //ALX Alpha channel models
    float alphatest, translucency, scale, radius, shadowdist;
    Vector3 translate;
    int cachelimit, batch;
    
    static bool enablealphablend, enablealphatest, enabledepthmask, enableoffset;
    static GLuint lasttex;
    static float lastalphatest;
    static void *lastvertexarray, *lasttexcoordarray, *lastcolorarray;
    static Matrix4 matrixstack[32];
    static int matrixpos;
    static ModelCache dynalloc, statalloc;

public:
    Model();
    Model(const char *name, ModelTypes_t mtype);
    virtual ~Model();
    
    virtual bool load() { return false; };
    virtual void cleanup();
    
    virtual void render(int anim, int varseed, float speed, int basetime, const Vector3& o, float yaw, float pitch, dynent *d, modelattach *a = NULL, float scale = 1.0f);
    virtual void setskin(int tex = 0);
    
    virtual void genshadows(float height, float rad);
    virtual void rendershadow(int anim, int varseed, float speed, int basetime, const Vector3& o, float yaw, modelattach *a = NULL);
    virtual bool hasshadows();
    
    virtual void startrender();
    virtual void endrender();
    
    virtual bool link(ModelPart* pLink, const char *tag, Vector3* pos = NULL);
    virtual float calcradius();
    virtual void calcneighbors();
    virtual void calcbbs();

    // getters
    ModelTypes_t getType() const { return m_type; }
    const std::string& getName() const;
    bool isLoaded() const;
    const std::vector<ModelPart*>& getParts() const;
    std::vector<ModelPart*>& getParts();
};

struct MapModelInfo_S
{ 
    int rad, h, zoff; 
    string name; 
    Model* m; 
};

/*
* ==========
* manage raw model ptrs
* ==========
*/
class ModelManager 
{
private:
    std::vector<Model*> m_models;
    std::vector<MapModelInfo_S> m_mapModelInfo;
    std::unordered_map<std::string, size_t> m_modelIndexs;

public:
    ModelManager();
    ~ModelManager();

    void initilize();
    void shutdown();

    // create an empty placeholder for loading models (name should be overwritten within model class)
    Model* addModel();
    Model* addModel(const std::string& name, ModelTypes_t type);

    // !!!!!!!!MAKE SURE THE PTR IS ACTUAL HEAP OR WONT GO OUT OF SCOPE!!!!!!!!
    Model* addModel(Model* pMdl);

    // add ref and return ptr to the ACTUAL heap mdl
    Model* addModel(const Model& mdl);

    Model* getModelByName(const std::string& name);
    Model* getModelByIndex(int ind);

    void cleanupModels();

    // map models
    void addMapModelInfo(const MapModelInfo_S& mminfo);
    MapModelInfo_S* getMapModelInfoByIndex(int ind);
    void resetMapModelInfo() { m_mapModelInfo.clear(); }
};
extern ModelManager g_ModelMgr;

/*
* ==========
*
* ==========
*/
extern int animationinterpolationtime;

extern Model* loadingmodel;
extern int dynshadowsize;
extern int aadynshadow;
extern int saveshadows;
extern int dynshadowquad;
extern int shadowyaw;
extern Vector3 shadowdir;
extern Vector3 shadowpos;
extern int dbgstenc;
extern int dbgvlight;
extern int mdldlist;
extern Vector3 modelpos;
extern float modelyaw;
extern float modelpitch;
extern int animationinterpolationtime;

void mdlcullface(int *cullface);
void mdlvertexlight(int *vertexlight);
void mdltranslucent(int *translucency);
void mdlalphatest(int *alphatest);
void mdlalphablend(int *alphablend); //ALX Alpha channel models
void mdlscale(int *percent);
void mdltrans(float *x, float *y, float *z);
void mdlshadowdist(int *dist);
void mdlcachelimit(int *limit);

void mapmodel(int *rad, int *h, int *zoff, char *snap, char *name);
void mapmodelreset();
MapModelInfo_S* GetMapModelInfo(int i);

extern Model* nomodel ;
Model* loadmodel(const char *name, int i = -1, bool trydl = false);
void cleanupmodels();
int findanim(const char *name);

#endif