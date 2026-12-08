#ifndef GLSHADER_H
#define GLSHADER_H

#include "pch.h"

class Shader
{
private:
    std::string m_file;
    unsigned int m_id;
    std::unordered_map<std::string, int> m_uniformLocations;

    int getUniform(const std::string& name);

public:
    Shader();
    ~Shader();

    bool load(const std::string& vertFile, const std::string& fragFile);
    bool load(const std::string& file);
    void destroy();

    void bind();
    void unbind();

    void setInt(const std::string& name, int value);
    void setInt(const std::string& name, int* value, int size);
    void setFloat(const std::string& name, float value);
    void setVec2(const std::string& name, const vec2_t& value);
    void setVec3(const std::string& name, const vec3_t& value);
    void setVec4(const std::string& name, const vec4_t& value);
    void setMat3(const std::string& name, const mat3_t& value);
    void setMat4(const std::string& name, const mat4_t& value);

    // getters
    unsigned int getId() const;
};

/*
* ==========
* shader manager...
*  i think all these managers should be more generic and put into the resource/ folder.
*  .this is a VERY hot manager so we should use unordered_map with the name of the shader 
* ==========
*/
class ShaderManager
{
private:
    // std::vector<Shader> m_shaders;
    std::unordered_map<std::string, Shader> m_shaders;

public:
    ShaderManager();
    ~ShaderManager();

    void initilize();
    void shutdown();

    Shader* load(const std::string& vert, const std::string& frag, const std::string& name);
    Shader* add(const Shader& shader, const std::string& name);
    
    // getters
    Shader* get(const std::string& name);

};
extern ShaderManager g_ShaderMgr;

#endif