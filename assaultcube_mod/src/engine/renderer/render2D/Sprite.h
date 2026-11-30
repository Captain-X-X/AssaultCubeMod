#ifndef RENDERERSPRITE_H
#define RENDERERSPRITE_H

#include "../types/Mesh2D.h"
#include "../types/Material.h"

/*
* ==========
* this is a static shape mesh subtype for rendering basic 2d graphics...
*  this should not be used for UI/Hud or menus instead for more static 2d things within a map.
*  like a picture on a wall within a map or a fixed decal
* ==========
*/
class Sprite
{
private:
    Mesh2D      m_mesh;
    size_t      m_vertexBase;
    Material*   m_pMaterial;
    Vector4     m_colour;
    bool        m_created;

public:
    Sprite();
    virtual ~Sprite();

    void setMaterial(Material* material);

    void addRect(float x, float y, float width, float height, const Vector4& tint);
    void addTriangle(float x, float y, float width, float height, const Vector4& tint);
    void addMeshData(Mesh2D& mesh, bool destroyMeshOnCombine);
    
    // getters
    bool isCreated() const { return m_created; } 
    Mesh2D& getMesh() { return m_mesh; }
    Material* getMaterial() { return m_pMaterial; }
    const Material* getMaterial() const { return m_pMaterial; }
    const Vector4& getTint() const;

    // // operators
    // void operator=(const Mesh2D& mesh) {
    //     this->m_mesh = mesh;
    // }
    // void operator=(Material* material) {
    //     this->m_pMaterial = material;
    // }
};

#endif