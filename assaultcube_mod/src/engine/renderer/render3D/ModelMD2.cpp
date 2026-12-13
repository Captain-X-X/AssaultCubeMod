#include "pch.h"
#include "ModelMD2.h"
#include "ModelRender.h"
#include "resource/ResourceManager.h"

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

/*
* ==========
* MD2 loader
* ==========
*/
class MD2Loader
{
private:
    struct MD2Header {
        int magic;
        int version;
        int skinwidth, skinheight;
        int framesize;
        int numskins, numvertices, numtexcoords;
        int numtriangles, numglcommands, numframes;
        int offsetskins, offsettexcoords, offsettriangles;
        int offsetframes, offsetglcommands, offsetend;
    };

    struct MD2Vertex {
        uchar vertex[3], normalindex;
    };

    struct MD2Frame {
        float      scale[3];
        float      translate[3];
        char       name[16];
    };

    bool loadHeader(ResourceBufferReader& md2BufferReader, MD2Header& header)
    {
        if (!md2BufferReader.read((char*)&header, sizeof(MD2Header))) {
            return false;
        }
        lilswap((int *)&header, sizeof(MD2Header)/sizeof(int));
        if(header.magic!=844121161 || header.version!=8) {
            return false;
        }
        return true;
    }

    bool gentcverts(ResourceBufferReader& md2BufferReader, MD2Header& header, std::vector<ushort> &vindexes, Mesh& mesh)
    {
        hashtable<ivec, int> tchash;
        std::vector<ushort> idxs;
        std::vector<int> glCommands;
        glCommands.resize(header.numglcommands);
        // file.seekg(header.offsetglcommands);
        if (!md2BufferReader.read(header.offsetglcommands, (char*)glCommands.data(), sizeof(int) * header.numglcommands)) {
            return false;
        }
        lilswap(glCommands.data(), glCommands.size());
        if(glCommands.size() < static_cast<size_t>(header.numglcommands)) {
            memset(&glCommands[glCommands.size()], 0, (header.numglcommands-glCommands.size())*sizeof(int));
        }

        for (int* command = glCommands.data(); (*command)!=0;) {
            int numvertex = *command++;
            bool isfan = numvertex<0;
            if(isfan) numvertex = -numvertex;
            idxs.clear();
            for (int i = 0; i < numvertex; i++) {
                union { int i; float f; } u, v;
                u.i = *command++;
                v.i = *command++;
                int vindex = *command++;
                ivec tckey(u.i, v.i, vindex);
                int *idx = tchash.access(tckey);
                if(!idx) {
                    idx = &tchash[tckey];
                    *idx = mesh.m_uvs.size();
                    Vector2 uv;// = tcverts.add();
                    uv.x = u.f;
                    uv.y = v.f;
                    vindexes.push_back((ushort)vindex);
                    mesh.m_uvs.push_back(uv);
                }
                idxs.push_back(*idx);
            }
            for (int i = 0; i < numvertex - 2; i++) {
                tri tri;// = tris.add();
                if(isfan) {
                    tri.vert[0] = idxs[0];
                    tri.vert[1] = idxs[i+1];
                    tri.vert[2] = idxs[i+2];
                }
                else loopk(3) tri.vert[k] = idxs[i&1 && k ? i+(1-(k-1))+1 : i+k];
                mesh.m_tris.push_back(tri);
            }
        }
        return true;
    }

public:
    bool load(const std::string& path, Model* pModel)
    {
        if (!pModel || path.empty()) {
            return false;
        }

        std::vector<char> md2FileData;
        if (!g_ResourceMgr.getFileData(path, md2FileData)) {
            // printf("failed to read md2 file: %s\n", path.c_str());
            return false;
        }
        ResourceBufferReader md2BufferReader(md2FileData);

        MD2Header header;
        if (!loadHeader(md2BufferReader, header)) {
            printf("failed to read md2 header data: %s\n", path.c_str());
            return false;
        }

        pModel->m_meshes.push_back(new Mesh());
        Mesh& mesh = *pModel->m_meshes[0];
        mesh.numframes = header.numframes;
        mesh.owner = pModel;
        mesh.index = 0;

        std::vector<ushort> vgen;
        if (!gentcverts(md2BufferReader, header, vgen, mesh)) {
            return false;
        }

        mesh.numverts = mesh.m_uvs.size();
        mesh.numtris = mesh.m_tris.size();
        mesh.m_verts.resize(mesh.numverts * mesh.numframes + 1);

        std::vector<MD2Vertex> tmpverts;
        tmpverts.resize(header.numvertices);

        int frame_offset = header.offsetframes;
        Vector3* curvert = mesh.m_verts.data();

        for (int i = 0; i < header.numframes; i++) {
            MD2Frame frame;
            if (!md2BufferReader.read(frame_offset, &frame, sizeof(MD2Frame))) {
                printf("failed to read md2 frame[%d]: %s\n", i, path.c_str());
                return false;   
            }
            lilswap((float*)&frame, 6);
            
            if (!md2BufferReader.read(frame_offset + sizeof(MD2Frame), &tmpverts[0], sizeof(MD2Vertex) * header.numvertices)) {
                printf("failed to read md2 vertex data on frame[%d]: %s\n", i, path.c_str());
                return false;   
            }
            for (int j = 0; j < mesh.numverts; j++) {
                const MD2Vertex& v = tmpverts[vgen[j]];
                *curvert++ = Vector3(
                     ( v.vertex[0] * frame.scale[0] + frame.translate[0] ), // X
                    -( v.vertex[1] * frame.scale[1] + frame.translate[1] ), // Y
                     ( v.vertex[2] * frame.scale[2] + frame.translate[2] )  // Z
                );
            }
            frame_offset += header.framesize;
            tmpverts.clear();
        }
        return true;
    }
};

/*
* ==========
* MD2 model
* ==========
*/
ModelMD2* g_pLoadingMD2 = nullptr;
ModelMD2::ModelMD2(const char *name) 
    : Model(name, ModelTypes_t::MDL_MD2) 
{
    // g_pLoadingMD2 = this;
}

ModelMD2::~ModelMD2() 
{ 
    g_pLoadingMD2 = nullptr;
    // for (size_t i = 0; i < m_meshes.size(); i++) {
    //     if (m_meshes[i]) {
    //         delete m_meshes[i];
    //     }
    // }
}

bool ModelMD2::load()
{
    if(m_loaded) {
        return true;
    }

    MD2Loader MD2;
    const char *pname = parentdir(m_name.c_str());
    defformatstring(name1)("models/%s/tris.md2", m_name.c_str());
    if(!MD2.load(std::string(name1), this)) {
        // printf("failed to load md2: %s - %s\n", m_name.c_str(), name1);
        return false;
    }

    Texture* skin;
    loadskin(m_name.c_str(), pname, skin);
    for (size_t i = 0; i < m_meshes.size(); i++) { 
        m_meshes[i]->skin  = skin;
    }
    if (skin == notexture) {
        printf("could not load model skin for %s\n", name1);
    }

    g_pLoadingMD2 = this;
    defformatstring(name2)("models/%s/md2.cfg", m_name.c_str());
    per_idents = false;
    neverpersist = true;
    if(!execfile(name2)) {
        formatstring(name2)("models/%s/md2.cfg", pname);
        execfile(name2);
    }
    neverpersist = false;
    per_idents = true;
    g_pLoadingMD2 = 0;
    for (size_t i = 0; i < m_meshes.size(); i++) {
        m_meshes[i]->scaleverts(scale/16.0f, Vector3(translate.x, -translate.y, translate.z));
    }

    radius = calcradius();
    if(shadowdist) {
        calcneighbors();
    }
    calcbbs();

    m_loaded = true;
    return true;
}

bool ModelMD2::isValidModel() const
{
    if (m_meshes.empty()) {
        return false;
    }
    return true;
}

/*
* ==========
* MD2 loader command/script funcs
* ==========
*/
void md2anim(char *anim, int *frame, int *range, float *speed)
{
    if(!g_pLoadingMD2 || !g_pLoadingMD2->isValidModel()) { 
        printf("not loading an md2\n"); 
        return; 
    }

    int num = findanim(anim);
    if (num < 0)  { 
        printf("could not find animation %s\n", anim); 
        return; 
    }
    g_pLoadingMD2->getMeshes().back()->setanim(num, *frame, *range, *speed);
}
COMMAND(md2anim, "siif");

void md2tag(char *name, char *vert1, char *vert2, char *vert3, char *vert4)
{
    if(!g_pLoadingMD2 || !g_pLoadingMD2->isValidModel()) { 
        conoutf("not loading an md2"); 
        return; 
    }

    Mesh& mdl = *g_pLoadingMD2->getMeshes().back();
    int indexes[4] = { -1, -1, -1, -1 }, numverts = 0;
    for (int i = 0; i < 4; i++) {
        char *vert = NULL;
        switch(i) {
        case 0: vert = vert1; break;
        case 1: vert = vert2; break;
        case 2: vert = vert3; break;
        case 3: vert = vert4; break;
        }
        if(!vert[0]) {
            break;
        }
        if(isdigit(vert[0])) {
            indexes[i] = ATOI(vert);
        }
        else {
            int axis = 0, dir = 1;
            for(char *s = vert; *s; s++) switch(*s) {
            case '+': dir = 1; break;
            case '-': dir = -1; break;
            case 'x':
            case 'X': axis = 0; break;
            case 'y':
            case 'Y': axis = 1; break;
            case 'z':
            case 'Z': axis = 2; break;
            }
            if(!!g_pLoadingMD2->isValidModel()) {
                indexes[i] = g_pLoadingMD2->getMeshes()[0]->findvert(axis, dir);
            }
        }
        if(indexes[i] < 0) { 
            printf("could not find vertex %s\n", vert); 
            return; 
        }
        numverts = i + 1;
    }
    if(!mdl.gentag(name, indexes, numverts)) { 
        printf("could not generate tag %s\n", name); 
        return; 
    }
}
COMMAND(md2tag, "sssss");

void md2emit(char *tag, int *type, int *arg1, int *arg2)
{
    if(!g_pLoadingMD2 || !g_pLoadingMD2->isValidModel()) { 
        printf("not loading an md2\n"); 
        return; 
    };

    Mesh& mdl = *g_pLoadingMD2->getMeshes().back();
    if (!mdl.addemitter(tag, *type, *arg1, *arg2)) { 
        printf("could not find tag %s\n", tag); 
        return; 
    }
}
COMMAND(md2emit, "siii");
