#ifndef MATERIAL_H
#define MATERIAL_H
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include "maths/VectorMaths.h"
#include "../api/gl/Texture.h"
#include "../api/gl/Shader.h"

/*
* ==========
* 
* ==========
*/
typedef unsigned int materialHandle;
#define INVALID_MATERIAL 0

/*
* ==========
* main material
* ==========
*/
class Material
{
private:
    std::string     m_name;
    Shader*         m_pShader;
    Texture*        m_pTexture;
    Vector4         m_colour;

public:
    Material();
    Material(const std::string& name, int id = -1);
    virtual ~Material();

    void setName(const std::string& name);
    void setShader(Shader* pShader);
    void setTexture(Texture* pTexture);
    void setColour(const Vector4& colour);

    // getters
    bool hasTexture() const;
    bool isValid() const;
    const std::string& getName() const;
    Shader* getShader();
    Texture* getTexture();
    const Vector4& getColour() const;
};

/*
* ==========
* material handler
* ==========
*/
class MaterialManager
{
private:
    std::vector<std::shared_ptr<Material>> m_materials;
    std::unordered_map<std::string, size_t> m_materialNameIndexEditor;
    Shader* m_pShaderDefault;

public:
    MaterialManager();
    ~MaterialManager();

    // clear and deallocate vector memory
    void shutdown();
    void createDefault();

    // add & return pointer to valid 
    Material* addMaterial(const Material& material);
    Material* getMaterial(const std::string& name);
    // Material* getMaterial(int id);
};
extern MaterialManager g_MaterialMgr;

#endif