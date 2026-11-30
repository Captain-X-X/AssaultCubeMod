#include "pch.h"
#include "Sprite.h"

Sprite::Sprite()
    : m_created(false), m_vertexBase(0)
{
    // if (m_mesh.getVertices().empty()) {
    //     m_mesh.allocMeshSize(4, 6);
    // }
}

Sprite::~Sprite()
{

}

void Sprite::setMaterial(Material* material)
{
    m_pMaterial = material;
}

void Sprite::addRect(float x, float y, float width, float height, const Vector4& tint)
{
    // m_colour = tint;
    VertexData2D v2d;

    // set sprite colour
    v2d.colour.x = tint.x;
    v2d.colour.y = tint.y;
    v2d.colour.z = tint.z;
    v2d.colour.w = tint.w;

    // this is 2d so hard set all Z axis to 0
    v2d.position.z = 0.0f;

    // top right
    v2d.position.x = x;
    v2d.position.y = y;
    v2d.uv.x = 0.0f;
    v2d.uv.y = 0.0f;
    m_mesh.addVertex(v2d);
    
    // bottom right
    v2d.position.x = x;
    v2d.position.y = y + height;
    v2d.uv.x = 0.0f;
    v2d.uv.y = 1.0f;
    m_mesh.addVertex(v2d);
    
    // bottom left
    v2d.position.x = x + width;
    v2d.position.y = y + height;
    v2d.uv.x = 1.0f;
    v2d.uv.y = 1.0f;
    m_mesh.addVertex(v2d);
    
    // top left
    v2d.position.x = x + width;
    v2d.position.y = y;
    v2d.uv.x = 1.0f;
    v2d.uv.y = 0.0f;
    m_mesh.addVertex(v2d);
    
    m_mesh.addIndex(0 + m_vertexBase);
    m_mesh.addIndex(1 + m_vertexBase);
    m_mesh.addIndex(2 + m_vertexBase);
    m_mesh.addIndex(2 + m_vertexBase);
    m_mesh.addIndex(3 + m_vertexBase);
    m_mesh.addIndex(0 + m_vertexBase);
    m_vertexBase += 4;
    m_created = true;
}

void Sprite::addTriangle(float x, float y, float width, float height, const Vector4& tint)
{
    // m_colour = tint;

    VertexData2D v2d;

    // set sprite colour
    v2d.colour.x = tint.x;
    v2d.colour.y = tint.y;
    v2d.colour.z = tint.z;
    v2d.colour.w = tint.w;

    // this is 2d so hard set all Z axis to 0
    v2d.position.z = 0.0f;

    // bottom left
    v2d.position.x = x;
    v2d.position.y = y + height;
    v2d.uv.x = 0.0f;
    v2d.uv.y = 1.0f;
    m_mesh.addVertex(v2d);
    
    // bottom right
    v2d.position.x = x + width;
    v2d.position.y = y + height;
    v2d.uv.x = 1.0f;
    v2d.uv.y = 1.0f;
    m_mesh.addVertex(v2d);
    
    // top center
    v2d.position.x = x + (width / 2.0f);
    v2d.position.y = y;
    v2d.uv.x = 0.5f;
    v2d.uv.y = 0.0f;
    m_mesh.addVertex(v2d);
    
    m_mesh.addIndex(0 + m_vertexBase);
    m_mesh.addIndex(1 + m_vertexBase);
    m_mesh.addIndex(2 + m_vertexBase);
    m_vertexBase += 3;
    m_created = true;
}

void Sprite::addMeshData(Mesh2D& mesh, bool destroyMeshOnCombine)
{
    m_mesh.mergeMesh(mesh);
    if (destroyMeshOnCombine) {
        mesh.destroyMesh();
    }
}

const Vector4& Sprite::getTint() const
{
    return m_colour;
}