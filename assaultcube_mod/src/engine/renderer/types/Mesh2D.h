/*
* ==========
* this is 2D ONLY... the 3d mesh is just called Mesh...
* ==========
*/
#ifndef RENDERERMESH2D_H
#define RENDERERMESH2D_H

#include <vector>
#include "VertexData.h"

class Mesh2D
{
private:
    std::vector<VertexData2D> m_vertices;
    std::vector<unsigned int> m_indices;

public:
    Mesh2D();
    virtual ~Mesh2D();

    void allocMeshSize(size_t verts, size_t indis);
    void mergeMesh(const Mesh2D& mesh, class Material* bakeMaterial = nullptr);
    void destroyMesh(); // swap with empty vectors
    void reset(); // .clear

    void addVertex(const VertexData2D& vert);
    void addVertex(float x, float y, float u, float v, const Vector4& tint) {
        VertexData2D v2d;
        v2d.position = Vector3(x, y, 0.0f);
        v2d.uv = Vector2(u, v);
        v2d.colour = tint;
        addVertex(v2d);
    }
    void addIndex(unsigned int index);

    // getters
    std::vector<VertexData2D>& getVertices()    { return m_vertices; };
    std::vector<unsigned int>& getIndices()     { return m_indices; };
    const std::vector<VertexData2D>& getVertices() const   { return m_vertices; };
    const std::vector<unsigned int>& getIndices() const    { return m_indices; };
    bool isValid() const {
        if (m_vertices.empty()) {
            return false;
        }
        return true;
    }

    size_t vertexCount() const { return m_vertices.size(); }
    size_t indexCount() const { return m_indices.size(); }
};

#endif