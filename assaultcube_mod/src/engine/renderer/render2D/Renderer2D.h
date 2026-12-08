/*
* ==========
* this is a version 1 and prob will change soon
* ==========
*/
#ifndef RENDERER2D_H
#define RENDERER2D_H

#include "../api/gl/VertexBuffer.h"
#include "../api/gl/VertexArray.h"
#include "../api/gl/IndexBuffer.h"
#include "../api/gl/Shader.h"
#include "../types/Material.h"
#include "../types/Transform.h"
#include "../types/Mesh2D.h"
#include "../types/Viewport.h"
#include "Camera2D.h"
#include "Sprite.h"

#define RENDERER2D_MAX_SPRITES  100000 // 100K  
#define RENDERER2D_VBUFFER_SIZE (sizeof(VertexData2D) * 4) * RENDERER2D_MAX_SPRITES
#define RENDERER2D_IBUFFER_SIZE (                       6) * RENDERER2D_MAX_SPRITES

/*
* ==========
* 
* ==========
*/
enum class RenderCommand2DTypes_t : unsigned int {
    DRAW_INDEXED,
    DRAW_ARRAYS,
    DRAW_INSTANCED
};

struct BufferMeshDrawData_s
{
    // vertex
    size_t start_vert;
    size_t stop_vert;
    // index
    size_t start_indx;
    size_t stop_indx;
    Mesh2D* pMeshData;
    Material* pMaterial;
    size_t commandIndex;
};

struct RenderCommand2D
{
    // draw type
    RenderCommand2DTypes_t  type;
    
    // render data
    BufferMeshDrawData_s data;
    Transform transform;
    bool bUseMaterialColour;
};

/*
* ==========
* !!!!!WIP!!!!!!!!
*   there is enforced indis but soon im changing to beable to use just verts
* ==========
*/
class Renderer2D
{
private:
    struct RenderDrawCallInfo_s {
        unsigned int buffer_start;
        unsigned int buffer_stop;
        unsigned int buffer_count;
        Material* pMaterial;
    };

private:
    bool                            m_collectDrawCommands;
    std::vector<RenderCommand2D>    m_cmds;
    Viewport                        m_viewport;
    Camera2D                        m_camera;
    Material*                       m_lastMaterial;
    // api data
    VertexBuffer*                   m_pVertexBuffer;
    VertexArray*                    m_pVertexArray;
    IndexBuffer*                    m_pindexBuffer;
    Mesh2D                          m_drawDataMesh;
    unsigned int                    m_vertCount;
    unsigned int                    m_indxCount;
    std::vector<RenderDrawCallInfo_s> m_drawCallInfo;

    // raw data uploads
    size_t uploadVertexData(
        VertexData2D* map, 
        const std::vector<VertexData2D>& vertices, 
        const Transform& tform,
        size_t bufferStart,
        size_t bufferStop
    ); // is start and stop = 0 it will upload the entire buffer
    
    size_t uploadIndexData(
        unsigned int* map, 
        const std::vector<unsigned int>& indices, 
        unsigned int vertexBaseOffset, 
        size_t bufferStart,
        size_t bufferStop
    ); // is start and stop = 0 it will upload the entire buffer
    
    // parse mesh to raw data upload
    size_t uploadVertexData(VertexData2D* map, RenderCommand2D& cmd);
    size_t uploadIndexData(unsigned int* map, RenderCommand2D& cmd, unsigned int vertexBaseOffset);

public:
    Renderer2D();
    virtual ~Renderer2D();

    bool initialize(const Camera2D& camera);
    void shutdown();

    // !!!!!!!!DO NOT USE PTR BEYOND THE SUBMIT SCOPE FOR 1 ALLOC!!!!!
    BufferMeshDrawData_s* allocMeshSpace(size_t size_vert, size_t size_index, Material* material);

    void begin();
    void submitCommand(const RenderCommand2D& cmd);
    void submitCommandList(const std::vector<RenderCommand2D>& cmd);
    void submitMesh(const Mesh2D& mesh, Material* material);
    void submitVertex(const VertexData2D& vert, unsigned int indice);
    void end();
    void flush();

private:
    void flushBuffered(const RenderDrawCallInfo_s& data);

public:

    //
    void setViewport(const Viewport& vp);

    std::vector<RenderCommand2D>& getRenderCommands();
    const std::vector<RenderCommand2D>& getRenderCommands() const;
    Viewport& getViewport() { return m_viewport; }
    Mesh2D*   get2DDrawMesh() { return &m_drawDataMesh; }
};

#endif