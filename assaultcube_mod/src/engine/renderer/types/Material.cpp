#include "pch.h"
#include "Material.h"
#include "../api/gl/Shader.h"

Material::Material()
    : m_pTexture(nullptr), m_colour(Vector4(1.0f, 1.0f, 1.0f, 1.0f))
{
    m_name.clear();
}

Material::Material(const std::string& name, int id) 
    : m_name(name), m_pTexture(nullptr), m_colour(Vector4(1.0f, 1.0f, 1.0f, 1.0f))
{

}

Material::~Material()
{
    if (m_pTexture) { // destroy by texture manager
        m_pTexture = nullptr;
    }

    if (m_pShader) { // destroy by shader manager
        m_pShader = nullptr;
    }
}

void Material::setName(const std::string& name)
{
    if (name.empty()) {
        printf("material: failed to set name- is invalid/empty\n");
        return;
    }
    this->m_name = name;
}

void Material::setTexture(Texture* pTexture)
{
    if (!pTexture) {
        return;
    }
    m_pTexture = pTexture;
}

void Material::setColour(const Vector4& colour)
{
    m_colour = colour;
}

void Material::setShader(Shader* pShader)
{
    m_pShader = pShader;
}

// getters
bool Material::hasTexture() const
{
    if (m_pTexture != nullptr) {
        return true;
    }
    return false;
}

bool Material::isValid() const
{
    if (m_name.empty() == false) {
        return true;
    }
    return false;
}

const std::string& Material::getName() const
{
    return m_name;
}

Shader* Material::getShader()
{
    return m_pShader;
}

Texture* Material::getTexture()
{
    return m_pTexture;
}

const Vector4& Material::getColour() const
{
    return m_colour;
}

/*
* ==========
* material handler
* ==========
*/
MaterialManager::MaterialManager()
    : m_pShaderDefault(nullptr)
{
    // m_materials.reserve(2);
}

MaterialManager::~MaterialManager()
{
    if (m_pShaderDefault != nullptr) {
        m_pShaderDefault->destroy();
        delete m_pShaderDefault;
        m_pShaderDefault = nullptr;
    }
}

// this needs some more thinking...
void MaterialManager::shutdown()
{
    //
    if (m_materialNameIndexEditor.empty() == false) {
        m_materialNameIndexEditor.clear();
    }

    if (m_materials.empty() == false) {
        m_materials.clear();
        m_materials.shrink_to_fit();
    }

    if (m_pShaderDefault != nullptr) {
        delete m_pShaderDefault;
        m_pShaderDefault = nullptr;
    }
}

void MaterialManager::createDefault()
{
    if (m_pShaderDefault == nullptr) {
        m_pShaderDefault = new Shader();
        m_pShaderDefault->load("bin_unix/data/shaders/gl_default2d.vert", "bin_unix/data/shaders/gl_default2d.frag");
    }

    // quake IOQ3
    constexpr int width = 8;
    constexpr int height = 8;
    unsigned char whiteImage[width * height * 4];
    memset(whiteImage, 255, sizeof(whiteImage));

    Texture tex0;
    tex0.createImage("white_image", (unsigned char*)&whiteImage, 8, 8, GL_RGBA);
    
    g_TextureMgr.add(tex0, false);

    Material mat;
    mat.setName("white");
    mat.setColour(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    mat.setTexture(g_TextureMgr.getByFileName("white_image"));
    mat.setShader(m_pShaderDefault);
    addMaterial(mat);
}

Material* MaterialManager::addMaterial(const Material& material)
{
    if (material.isValid()) {
        // avoid copys
        Material* pMat = getMaterial(material.getName());
        if (pMat != nullptr) {
            return pMat;
        }

        for (size_t i = 0; i < m_materials.size(); i++) {
            if (m_materials[i] == nullptr) {
                m_materials[i] = std::make_shared<Material>(std::move(material));
                return m_materials[i].get();
            }
        }

        m_materials.push_back(std::make_shared<Material>(material));
        return m_materials.back().get();
    }
    return nullptr;
}

Material* MaterialManager::getMaterial(const std::string& name)
{
    for (size_t i = 0; i < m_materials.size(); i++) {
        if (m_materials[i] != nullptr) {
            if (m_materials[i]->getName() == name) {
                return m_materials[i].get();
            }
        }
    }
    return nullptr;
}

MaterialManager g_MaterialMgr;