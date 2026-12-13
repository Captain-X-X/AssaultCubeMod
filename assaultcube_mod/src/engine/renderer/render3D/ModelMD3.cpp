#include "pch.h"
#include "ModelMD3.h"
#include "Model.h"
#include "cube.h"
#include "ModelRender.h"
#include "resource/ResourceManager.h"

extern int dynshadowsize;
extern int aadynshadow;
extern int saveshadows;
extern int dynshadowquad;
extern int shadowyaw;
extern vec3_t shadowdir;
extern vec3_t shadowpos;
extern int dbgstenc;
extern int dbgvlight;
extern int mdldlist;
extern vec3_t modelpos;
extern float modelyaw;
extern float modelpitch;
extern int animationinterpolationtime;

string md3dir;
ModelMD3* loadingmd3 = NULL;

class MD3Loader
{
private:
    struct MD3Tag_s {
        char name[64];
        Vector3 pos;
        float rotation[3][3];
    };

    struct MD3Vertex {
        short vertex[3];
        short normal;
    };

    struct MD3Triangle_s {
        int vertexindices[3];
    };

    struct MD3Header_s {
        char id[4];
        int version;
        char name[64];
        int flags;
        int numframes, numtags, nummeshes, numskins;
        int ofs_frames, ofs_tags, ofs_meshes, ofs_eof; // offsets
    };

    struct MD3MeshHeader_s {
        char id[4];
        char name[64];
        int flags;
        int numframes, numshaders, numvertices, numtriangles;
        int ofs_triangles, ofs_shaders, ofs_uv, ofs_vertices, meshsize; // offsets
    };

    bool loadHeader(ResourceBufferReader& reader, MD3Header_s& header)
    {
        if (!reader.read(0, header)) {
            return false;
        }
        lilswap(&header.version, 1);
        lilswap(&header.flags, 9);
        if (strncmp(header.id, "IDP3", 4) != 0 || header.version != 15) {
            return false;
        }
        return true;
    }

    bool loadTags(ResourceBufferReader& reader, MD3Header_s& header, Mesh& mesh)
    {
        mesh.numframes = header.numframes;
        mesh.numtags = header.numtags;
        mesh.m_tags.resize(mesh.numframes * mesh.numtags);
        size_t offset = header.ofs_tags;
        MD3Tag_s tag;

        for (int i = 0; i < (mesh.numframes * mesh.numtags); i++) {
            if (!reader.read(offset + i * sizeof(MD3Tag_s), tag)) {
                return false;
            }
            lilswap((float*)&tag.pos, 12);

            if (tag.name[0] && i < mesh.numtags) {
                mesh.m_tags[i].name = newstring(tag.name);
            }
            mesh.m_tags[i].pos = vec3_t(tag.pos.y, tag.pos.x, tag.pos.z);
            memcpy(mesh.m_tags[i].transform, tag.rotation, sizeof(tag.rotation));

            // x/y swap
            for (int j = 0; j < 3; j++) {
                swap(mesh.m_tags[i].transform[0][j], mesh.m_tags[i].transform[1][j]);
            }

            // restore it
            for (int j = 0; j < 3; j++) {
                swap(mesh.m_tags[i].transform[j][0], mesh.m_tags[i].transform[j][1]);
            }
        }
        mesh.m_links.resize(mesh.numtags);
        return true;
    }

public:
    bool load(char* path, Model* pModel)
    {
        if (!pModel || !path) {
            return false;
        }

        std::string modelFilePath(path);
        std::vector<char> modelData;
        if (g_ResourceMgr.getFileData(modelFilePath, modelData) == false) {
            return false;
        }
        ResourceBufferReader reader(modelData);

        MD3Header_s header;
        if (!reader.read(0, header)) {
            return false;
        }
        lilswap(&header.id, 17);

        if (!pModel->m_meshes.empty()) {
            return true;
        }
        pModel->m_meshes.resize(header.nummeshes);
        int mesh_offset = header.ofs_meshes;

        for (int i = 0; i < header.nummeshes; i++) {
            pModel->m_meshes[i] = new Mesh();
            Mesh& mesh = *pModel->m_meshes[i];

            if (!loadTags(reader, header, mesh)) {
                printf("failed to load tags!\n");
            }

            // read mesh header
            MD3MeshHeader_s mheader;

            if (!reader.read(mesh_offset, mheader)) {
                return false;
            }

            lilswap(&mheader.flags, 10);

            if (mheader.numtriangles <= 0) {
                mesh_offset += mheader.meshsize;
                continue;
            }

            mesh.owner = pModel;
            mesh.m_name = std::string(mheader.name);
            mesh.numtris = mheader.numtriangles;
            mesh.numverts = mheader.numvertices;
            mesh.index = 0;

            mesh.m_tris.resize(mesh.numtris);
            mesh.m_uvs.resize(mesh.numverts);
            mesh.m_verts.resize(mesh.numframes * mesh.numverts + 1);

            // read tri data
            size_t tri_offset = mesh_offset + mheader.ofs_triangles;

            for (int j = 0; j < mheader.numtriangles; j++) {
                MD3Triangle_s tri;

                if (!reader.read(tri_offset + j * sizeof(MD3Triangle_s), tri)) {
                    return false;
                }
                lilswap((int*)&tri, 3);

                for (int k = 0; k < 3; k++) {
                    mesh.m_tris[j].vert[k] = (ushort)tri.vertexindices[k];
                }
            }

            // read uv data
            size_t uv_offset = mesh_offset + mheader.ofs_uv;
            if (!reader.read(uv_offset, mesh.m_uvs.data(), sizeof(float) * 2 * mesh.numverts)) {
                return false;
            }

            if (mesh.numverts > 0) {
                lilswap(&mesh.m_uvs[0].x, 2 * mesh.numverts);
            }

            // read vert data
            size_t vertex_offset = mesh_offset + mheader.ofs_vertices;
            for (int j = 0; j < mesh.numframes * mheader.numvertices; j++) {
                MD3Vertex v;
                if (!reader.read(vertex_offset + j * sizeof(MD3Vertex), v)) {
                    return false;
                }

                lilswap((short*)&v, 4);

                mesh.m_verts[j].x = v.vertex[1] / 64.0f;
                mesh.m_verts[j].y = v.vertex[0] / 64.0f;
                mesh.m_verts[j].z = v.vertex[2] / 64.0f;
            }
            mesh_offset += mheader.meshsize;
        }
        return true;
    }

};

/*
* ==========
* MD3 model loader
* ==========
*/
ModelMD3::ModelMD3(const char *name) 
    : Model(name, ModelTypes_t::MDL_MD3) 
{

}

ModelMD3::~ModelMD3() 
{ 

}

bool ModelMD3::load()
{
    if (m_loaded) {
        return true;
    }

    //
    formatstring(md3dir)("models/%s", getName().c_str());
    const char *pname = parentdir(getName().c_str());
    defformatstring(cfgname)("models/%s/md3.cfg", getName().c_str());

    loadingmd3 = this;
    per_idents = false;
    neverpersist = true;
    if(execfile(cfgname) && m_meshes.size()) { // configured md3, will call the md3* commands below
        neverpersist = false;
        per_idents = true;
        loadingmd3 = NULL;
        if(m_meshes.empty()) {
            return false;
        }
        for (size_t i = 0; i < m_meshes.size(); i++) {
            if (m_meshes[i]->m_name.empty()) {
                return false;
            }
        }
    }
    else { // md3 without configuration, try default tris and skin
        per_idents = false;
        loadingmd3 = NULL;
        MD3Loader mdl;

        defformatstring(name1)("models/%s/tris.md3", getName().c_str());
        if(!mdl.load(path(name1), this)) {
            formatstring(name1)("models/%s/tris.md3", pname);    // try md3 in parent folder (vert sharing)
            if(!mdl.load(path(name1), this)) {
                return false;
            }
        };
        Texture *skin;
        loadskin(getName().c_str(), pname, skin);
        for (size_t i = 0; i < m_meshes.size(); i++) {
            m_meshes[i]->skin  = skin;
        }
        if (skin == notexture) {
            printf("could not load model skin for %s\n", name1);
        }
    }
    for (size_t i = 0; i < m_meshes.size(); i++) {
        m_meshes[i]->scaleverts(scale/16.0f, vec3_t(translate.x, -translate.y, translate.z));
    }
    radius = calcradius();
    if(shadowdist) {
        calcneighbors();
    }
    calcbbs();
    m_loaded = true;
    // printf("loaded model: %s\n", getName().c_str());
    return true;
}

/*
* ==========
* md3 cube scrip functions
* ==========
*/
void md3load(char *model)
{
    if (!loadingmd3) { 
        conoutf("not loading an md3"); 
        return; 
    };
    
    defformatstring(filename)("%s/%s", md3dir, model);
    
    MD3Loader mdl;
    if (!mdl.load(path(filename), loadingmd3)) {
        printf("could not load %s\n", filename); // ignore failure
    }
}
COMMAND(md3load, "s");

void md3skin(char* objname, char* skin)
{
    if(!objname || !skin) {
        return;
    }
    if(!loadingmd3 || loadingmd3->getMeshes().empty()) {
        printf("not loading an md3\n");
        return;
    };

    for (size_t i = 0; i < loadingmd3->m_meshes.size(); i++) { 
        Mesh& m = *loadingmd3->m_meshes[i];
        if(!strcmp(objname, "*") || !strcmp(m.m_name.c_str(), objname)) {
            defformatstring(spath)("%s/%s", md3dir, skin);
            m.skin = g_TextureMgr.load(spath);
        }
    }
}
COMMAND(md3skin, "ss");

void md3anim(char *anim, int *startframe, int *range, float *speed)
{
    if(!loadingmd3 || loadingmd3->getMeshes().empty()) { 
        printf("not loading an md3"); 
        return; 
    };

    int num = findanim(anim);
    if (num < 0) { 
        printf("could not find animation %s\n", anim); 
        return; 
    };
    loadingmd3->getMeshes().back()->setanim(num, *startframe, *range, *speed);
}
COMMAND(md3anim, "siif");

void md3link(int *parent, int *child, char *tagname)
{
    if (!loadingmd3) { 
        printf("not loading an md3\n"); 
        return; 
    };
    int meshCount = static_cast<int>(loadingmd3->getMeshes().size());
    if (!meshCount > *parent || !meshCount > *child) { 
        printf("no models loaded to link\n"); 
        return; 
    }
    if (!loadingmd3->getMeshes()[*parent]->link(loadingmd3->getMeshes()[*child], tagname)) {
        printf("could not link model %s\n", loadingmd3->getName().c_str());
    }
    printf("tag link = %s\n", tagname);
}
COMMAND(md3link, "iis");

void md3emit(char *tag, int *type, int *arg1, int *arg2)
{
    if(!loadingmd3 || loadingmd3->getMeshes().empty()) { 
        printf("not loading an md3\n"); 
        return; 
    };
    
    Mesh& mdl = *loadingmd3->getMeshes().back();
    if (!mdl.addemitter(tag, *type, *arg1, *arg2))  { 
        printf("could not find tag %s\n", tag); 
        return; 
    }
}
COMMAND(md3emit, "siii");
