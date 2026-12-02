#ifndef CUBEVERTVESH_H
#define CUBEVERTVESH_H
#include "cube.h"
#include "maths/aabb.h"
#include "maths/vector_maths.h"
#include "maths/matrix_maths.h"
#include "../api/gl/Texture.h"
#include "../types/VertexData.h"
#include "VertexAnimation.h"
#include "ModelCache.h"
#include "tristrip.h"


/*
* ==========
* predef
* ==========
*/
class Model;
struct modelattach;
class dynent;

/*
* ==========
* 
* ==========
*/
struct dyncacheentry : ModelCacheEntry<dyncacheentry> {
    anpos cur, prev;
    float t;

    Vector3* verts() { return (Vector3*)getdata(); }
    int numverts() { return int((size - sizeof(dyncacheentry)) / sizeof(Vector3)); }
};

struct shadowcacheentry : ModelCacheEntry<shadowcacheentry> {
    anpos cur, prev;
    float t;
    Vector3 dir;

    ushort *idxs() { return (ushort *)getdata(); }
    int numidxs() { return int((size - sizeof(shadowcacheentry)) / sizeof(ushort)); }
};

struct lightcacheentry : ModelCacheEntry<lightcacheentry> 
{
    anpos cur, prev;
    float t;
    int lastcalclight;
    Vector3 pos;
    float yaw, pitch;

    LightVertex* verts() { return (LightVertex*)getdata(); }
    int numverts() { return int((size - sizeof(lightcacheentry)) / sizeof(LightVertex)); }
};

/*
* ==========
* 
* ==========
*/
struct tri { 
    ushort vert[3]; 
    ushort neighbor[3]; 
};

class Mesh 
{
public:
    char* name;
    char* filename;

    // ModelPart* owner;
    Model* owner;

    std::vector<Vector3>        m_verts;
    std::vector<Vector2>        m_uvs;
    std::vector<aabb_s>         m_aabbs;
    std::vector<ushort>         m_shareverts;
    std::vector<tri>            m_tris;
    std::vector<ushort>         m_dynidx;
    std::vector<drawcall>       m_dyndraws;
    std::vector<linkedpart>     m_links;
    std::vector<tag>            m_tags;
    std::vector<GLuint>         m_shadows;
    std::vector<std::vector<animinfo>> m_anims;

    int index;
    int numverts;
    int numtris;
    int numframes;
    int numtags;
    float shadowrad;
    
    Texture* skin;
    int tex;
    
    ModelCacheList<dyncacheentry> dyncache;
    ModelCacheList<shadowcacheentry> shadowcache;
    ModelCacheList<lightcacheentry> lightcache;
    
    GLuint statlist;
    int statlen;

public:
    Mesh();
    ~Mesh();

    void genstrips();
    dyncacheentry *gendynverts(animstate &as, anpos &cur, anpos *prev, float ai_t);
    void weldverts();
    void findneighbors();
    void cleanup();
    shadowcacheentry *genshadowvolume(animstate &as, anpos &cur, anpos *prev, float ai_t, vec3_t *buf);
    lightcacheentry *lightvertexes(animstate &as, anpos &cur, anpos *prev, float ai_t, vec3_t *buf);
    void getcurbb(aabb_s& b, animstate &as, anpos &cur, anpos *prev, float ai_t);
    void render(animstate &as, anpos &cur, anpos *prev, float ai_t);
    int findvert(int axis, int dir);
    float calcradius();
    void calcneighbors();
    void calcbbs();

    bool link(Mesh* pLink, const char* tag, Vector3* pos = NULL);
    bool gentag(const char *name, int *verts, int numverts, Mesh* m = NULL);
    bool addemitter(const char *tag, int type, int arg1 = 0, int arg2 = 0);
    void scaleverts(const float scale, const Vector3& translate);
    // void genstrips();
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

    //
    char* getFileName() { return filename; }
    char* getName() { return name; }
};

#endif