#include "pch.h"
#include "Renderer2D.h"

void PrintMatrix4(const Matrix4& mat)
{
    Vector4 vCamArry[4];
    // 0, 1, 2, 3
    memcpy(&vCamArry[0].x, &mat.v[0], (sizeof(float) * 4));
    
    // 4, 5, 6, 7
    memcpy(&vCamArry[1].x, &mat.v[4], (sizeof(float) * 4));
    
    // 8, 9, 10, 11
    memcpy(&vCamArry[2].x, &mat.v[8], (sizeof(float) * 4));
    
    // 12, 13, 14, 15
    memcpy(&vCamArry[3].x, &mat.v[12], (sizeof(float) * 4));
    printf("ortho:\n");
    printf(" vec4[0]: { %.9f, %.9f, %.9f, %.9f }\n", vCamArry[0].x, vCamArry[0].y, vCamArry[0].z, vCamArry[0].w);
    printf(" vec4[1]: { %.9f, %.9f, %.9f, %.9f }\n", vCamArry[1].x, vCamArry[1].y, vCamArry[1].z, vCamArry[1].w);
    printf(" vec4[2]: { %.9f, %.9f, %.9f, %.9f }\n", vCamArry[2].x, vCamArry[2].y, vCamArry[2].z, vCamArry[2].w);
    printf(" vec4[3]: { %.9f, %.9f, %.9f, %.9f }\n", vCamArry[3].x, vCamArry[3].y, vCamArry[3].z, vCamArry[3].w);
    printf("end:\n");
}

size_t Renderer2D::uploadVertexData(VertexData2D* map, const std::vector<VertexData2D>& vertices, const Transform& tform, size_t bufferStart, size_t bufferStop)
{
    if (map == nullptr) {
        return 0;
    }
    if (m_vertCount == RENDERER2D_VBUFFER_SIZE) {
        printf("Renderer2D: max vertex count hit! [max=%ld]\n", RENDERER2D_VBUFFER_SIZE);
        return 0;
    }

    const VertexData2D* pMeshVertexData = vertices.data();
    size_t vertexCount = (bufferStop - bufferStart);
    for (size_t i = 0; i < vertexCount; i++) {
        size_t src = bufferStart + i;
        size_t dst = m_vertCount + i;

        map[dst].position.x = ( pMeshVertexData[src].position.x + tform.origin.x );
        map[dst].position.y = ( pMeshVertexData[src].position.y + tform.origin.y );
        map[dst].position.z = ( pMeshVertexData[src].position.z + tform.origin.z );

        map[dst].uv.x = pMeshVertexData[src].uv.x;
        map[dst].uv.y = pMeshVertexData[src].uv.y;

        map[dst].colour = pMeshVertexData[src].colour;
    }
    m_vertCount += vertexCount;
    return vertexCount;
}

size_t Renderer2D::uploadIndexData(unsigned int* map, const std::vector<unsigned int>& indices, unsigned int vertexBaseOffset, size_t bufferStart, size_t bufferStop)
{
    if (map == nullptr) {
        return 0;
    }
    if (m_indxCount == RENDERER2D_IBUFFER_SIZE) {
        printf("Renderer2D: max vertex count hit! [max=%d]\n", RENDERER2D_IBUFFER_SIZE);
        return 0;
    }

    size_t indexCount = (bufferStop - bufferStart);
    // printf("inds:");
    int iiii = 0;
    for (size_t i = 0; i < indexCount; i++) {
        size_t src = bufferStart + i;
        size_t dst = m_indxCount + i;
        map[dst] = (indices[src] + vertexBaseOffset);

        // if (iiii == 6) {
        //     printf("\n");
        //     iiii = 0;
        // }
        // if (iiii == 5) {
        //     printf("%d\n", map[dst]);
        // }
        // else {
        //     printf("%d, ", map[dst]);
        // }
        // iiii += 1;
    }
    // printf("\n");
    m_indxCount += indexCount;
    return indexCount;
}

size_t Renderer2D::uploadVertexData(VertexData2D* map, RenderCommand2D& cmd)
{
    if (!cmd.data.pMeshData) {
        return 0;
    }
    return uploadVertexData(map, cmd.data.pMeshData->getVertices(), cmd.transform, 0, cmd.data.pMeshData->vertexCount());
}

size_t Renderer2D::uploadIndexData(unsigned int* map, RenderCommand2D& cmd, unsigned int vertexBaseOffset)
{
    if (!cmd.data.pMeshData) {
        return 0;
    }
    return uploadIndexData(map, cmd.data.pMeshData->getIndices(), vertexBaseOffset, 0, cmd.data.pMeshData->indexCount());
}

Renderer2D::Renderer2D()
    : m_pVertexBuffer(nullptr), m_pVertexArray(nullptr), m_pindexBuffer(nullptr)
{
    m_vertCount = 0;
    m_indxCount = 0;
}

Renderer2D::~Renderer2D()
{
    shutdown();
}

bool Renderer2D::initialize(const Camera2D& camera)
{
    if (m_pVertexArray == nullptr) {
        m_pVertexArray = new VertexArray();
        m_pVertexArray->create();
    }
 
    if (m_pVertexBuffer == nullptr) {
        m_pVertexArray->bind();
        m_pVertexBuffer = new VertexBuffer();
        m_pVertexBuffer->create(RENDERER2D_VBUFFER_SIZE, VertexBufferLayoutType_t::DEF_2D);
    }

    if (m_pindexBuffer == nullptr) {
        m_pindexBuffer = new IndexBuffer();
        m_pindexBuffer->create(RENDERER2D_IBUFFER_SIZE);
    }

    m_pVertexBuffer->unbind();
    m_pVertexArray->unbind();
    m_pindexBuffer->unbind();

    m_camera = camera;
    m_viewport = m_camera.getViewport();

    return true;
}

void Renderer2D::shutdown()
{
    if (m_pVertexArray != nullptr) {
        m_pVertexArray->destroy();
        delete m_pVertexArray;
        m_pVertexArray = nullptr;
    }
 
    if (m_pVertexBuffer != nullptr) {
        m_pVertexBuffer->destroy();
        delete m_pVertexBuffer;
        m_pVertexBuffer = nullptr;
    }

    if (m_pindexBuffer != nullptr) {
        m_pindexBuffer->destroy();
        delete m_pindexBuffer;
        m_pindexBuffer = nullptr;
    }
}

BufferMeshDrawData_s* Renderer2D::allocMeshSpace(size_t size_vert, size_t size_index, Material* material)
{
    RenderCommand2D rCmd2d;
    rCmd2d.type = RenderCommand2DTypes_t::DRAW_INDEXED;
    rCmd2d.bUseMaterialColour = false;

    BufferMeshDrawData_s& bData = rCmd2d.data;
    bData.commandIndex = m_cmds.size(); 
    bData.start_vert = m_drawDataMesh.vertexCount();
    bData.start_indx = m_drawDataMesh.indexCount();
    bData.pMaterial = material;
    bData.pMeshData = nullptr;
    bData.stop_vert = m_drawDataMesh.vertexCount() + size_vert;
    bData.stop_indx = m_drawDataMesh.indexCount() + size_index;
    m_cmds.push_back(rCmd2d);
    return &m_cmds.back().data;
}

void Renderer2D::begin()
{
    m_collectDrawCommands = true;
}

void Renderer2D::submitCommand(const RenderCommand2D& cmd)
{
    // if (cmd.data.pMeshData) {
    //     if (cmd.data.pMeshData->isValid() == false) {
    //         return;
    //     }
    // }
    // m_cmds.push_back(cmd);
}

void Renderer2D::submitCommandList(const std::vector<RenderCommand2D>& cmd)
{
    // if (cmd.empty()) {
    //     return;
    // }

    // m_cmds.insert(
    //     m_cmds.end(),
    //     cmd.begin(),
    //     cmd.end()
    // );
}

void Renderer2D::submitMesh(const Mesh2D& mesh, Material* material)
{
    size_t meshVCount = mesh.vertexCount();
    size_t meshICount = mesh.indexCount();
    BufferMeshDrawData_s* meshAlloc = allocMeshSpace(meshVCount, meshICount, material);
    meshAlloc->pMeshData = &m_drawDataMesh;
    m_drawDataMesh.mergeMesh(mesh, nullptr);
}

void Renderer2D::submitVertex(const VertexData2D& vert, unsigned int indice)
{
    m_drawDataMesh.addVertex(vert);
    m_drawDataMesh.addIndex(indice);
}

void Renderer2D::end()
{
    if (m_collectDrawCommands == false) {
        return;
    }
    m_collectDrawCommands = false;

    // sort commands
    //  the old sort was based on material but i think this should change
    std::sort(m_cmds.begin(), m_cmds.end(), [](const RenderCommand2D& cmdA, const RenderCommand2D& cmdB){
        unsigned int texA = cmdA.data.pMaterial &&
            cmdA.data.pMaterial->getTexture() ? cmdA.data.pMaterial->getTexture()->getId() : 0;

        unsigned int texB = cmdB.data.pMaterial &&
            cmdB.data.pMaterial->getTexture() ? cmdB.data.pMaterial->getTexture()->getId() : 0;

        return texA < texB;
    });

    // start uploading command data
    VertexData2D* pVertexBufferData = (VertexData2D*)m_pVertexBuffer->mapBuffer();
    unsigned int* pIndexBufferData = (unsigned int*)m_pindexBuffer->mapBuffer();
    unsigned int baseVertexOffset = 0;

    Material* pMaterialLast = nullptr;
    Material* pMaterialCurrent = nullptr;

    size_t bufferStart = 0;
    size_t bufferStop = 0;
    bool bLast = false;

    for (size_t i = 0; i < m_cmds.size(); i++) {
        RenderCommand2D& cmd = m_cmds[i];

        // if there is no mesh we should not wait until upload to reject it.
        if (cmd.data.pMeshData == nullptr) {
            continue;
        }

        if (pMaterialLast != cmd.data.pMaterial) {
            if (pMaterialLast != nullptr) {
                RenderDrawCallInfo_s rdc;
                rdc.buffer_start = bufferStart;
                rdc.buffer_stop = bufferStop;
                rdc.buffer_count = (bufferStop - bufferStart);
                rdc.pMaterial = pMaterialLast;
                m_drawCallInfo.push_back(rdc);
            }
            pMaterialLast = cmd.data.pMaterial;
            bufferStart = m_indxCount;
            bLast = true;
        }

        // upload         
        size_t vCount = uploadVertexData(
            pVertexBufferData, 
            m_drawDataMesh.getVertices(), 
            cmd.transform,
            cmd.data.start_vert,
            cmd.data.stop_vert
        );

        if (cmd.type == RenderCommand2DTypes_t::DRAW_INDEXED) {
            uploadIndexData(
                pIndexBufferData, 
                m_drawDataMesh.getIndices(), 
                baseVertexOffset,
                cmd.data.start_indx,
                cmd.data.stop_indx
            );
            baseVertexOffset += vCount;
        }
        
        bufferStop = m_indxCount;
    }
    m_drawDataMesh.getVertices().clear();
    m_drawDataMesh.getIndices().clear();
    m_cmds.clear();

    m_pVertexBuffer->unmapBuffer();
    m_pindexBuffer->unmapBuffer();

    if (bLast) {
        RenderDrawCallInfo_s rdc;
        rdc.buffer_start = bufferStart;
        rdc.buffer_stop = bufferStop;
        rdc.buffer_count = (bufferStop - bufferStart);
        rdc.pMaterial = pMaterialLast;
        m_drawCallInfo.push_back(rdc);
    }
}

void Renderer2D::flush()
{
    glViewport(
        m_viewport.x,
        m_viewport.y,
        m_viewport.width,
        m_viewport.height
    );

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    m_pVertexBuffer->bind();
    m_pVertexArray->bind();
    m_pindexBuffer->bind();

    for (size_t i = 0; i < m_drawCallInfo.size(); i++) {
        // printf("drawcall index = %ld\n", i);
        // printf("material name = %s\n", m_drawCallInfo[i].pMaterial->getName().c_str());
        // printf("[%ld] buffer start: %d, buffer stop: %d\n", i, m_drawCallInfo[i].buffer_start, m_drawCallInfo[i].buffer_stop);
        // printf("[%ld] buffer start: %d, buffer stop: %d, count = %d\n", i, m_drawCallInfo[i].buffer_start, m_drawCallInfo[i].buffer_stop, m_drawCallInfo[i].buffer_count);
        flushBuffered(m_drawCallInfo[i]);
    }
    m_drawCallInfo.clear();

    m_pVertexArray->unbind();
    m_pindexBuffer->unbind();
    m_pVertexBuffer->unbind();

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);

    m_indxCount = 0;
    m_vertCount = 0;
    m_cmds.clear();
}

void Renderer2D::flushBuffered(const RenderDrawCallInfo_s& data)
{
    Material* pMat = data.pMaterial;
    Shader* pShader = nullptr;
    if (pMat) {
        pShader = pMat->getShader();
        pShader->bind();
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, pMat->getTexture()->getId());
        pShader->setInt("u_Texture0", 0);

        m_camera.update();
        pShader->setMat4("u_ViewMatrix", m_camera.getViewMatrix());
    }

    glDrawElements(GL_TRIANGLES, data.buffer_count, GL_UNSIGNED_INT, (void*)(data.buffer_start * sizeof(unsigned int)));

    // glDrawRangeElements(GL_TRIANGLES, data.buffer_start, data.buffer_stop, data.buffer_count, GL_UNSIGNED_INT, 0);

    pShader->unbind();
}

void Renderer2D::setViewport(const Viewport& vp)
{
    m_viewport = vp;
}

std::vector<RenderCommand2D>& Renderer2D::getRenderCommands()
{
    return m_cmds;
}

const std::vector<RenderCommand2D>& Renderer2D::getRenderCommands() const
{
    return m_cmds;
}