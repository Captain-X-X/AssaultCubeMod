/*
* ==========
* this is part of render3d but its also a part of world/map/scene so its here untill a better api is made. 
* ==========
*/
#ifndef SKYBOX_H
#define SKYBOX_H
#include "types/Material.h"

class Skybox
{
private:
    std::vector<Texture> m_textures; // this is not a PTR its an addy from texMgr
    std::string m_name;

public:
    Skybox();
    Skybox(const std::string& sbname);
    ~Skybox();

    bool load(const std::string& sbname);
    void destroy();

    // this is tmp till 3d renderer
    void draw(int w);
    
    // getters
    const std::string& getName() const;
    const std::vector<Texture> getTextures() const;
};

/*
* ==========
* 
* ==========
*/
extern Skybox g_Skybox;
extern float skyfloor;
void loadsky(char *basename, bool reload);

#endif