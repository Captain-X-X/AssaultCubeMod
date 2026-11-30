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

struct RenderData2D
{
    Mesh2D mesh;
    Material* material;
};

struct RenderCommand2D
{
    // draw type
    RenderCommand2DTypes_t  type;
    
    // render data
    RenderData2D data;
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
    struct DrawCallsData {
        RenderCommand2DTypes_t type;
        size_t start;
        size_t end;
    };

    bool                            m_collectDrawCommands;
    std::vector<RenderCommand2D>    m_cmds;
    Viewport                        m_viewport;
    Camera2D                        m_camera;
    Material*                       m_lastMaterial;
    // api data
    VertexBuffer*                   m_pVertexBuffer;
    VertexArray*                    m_pVertexArray;
    IndexBuffer*                    m_pindexBuffer;

    unsigned int m_vertCount;
    unsigned int m_indxCount;

    size_t uploadVertexData(VertexData2D* map, RenderCommand2D& cmd);
    size_t uploadIndexData(unsigned int* map, RenderCommand2D& cmd, unsigned int vertexBaseOffset);

public:
    Renderer2D();
    virtual ~Renderer2D();

    bool initialize(const Camera2D& camera);
    void shutdown();

    void begin();
    void submitCommand(const RenderCommand2D& cmd);
    void submitCommandList(const std::vector<RenderCommand2D>& cmd);
    void submitMesh(const Mesh2D& mesh, Material* material);
    void end();
    void flush();

    //
    void setViewport(const Viewport& vp);

    std::vector<RenderCommand2D>& getRenderCommands();
    const std::vector<RenderCommand2D>& getRenderCommands() const;
    Viewport& getViewport() { return m_viewport; }
};

#endif