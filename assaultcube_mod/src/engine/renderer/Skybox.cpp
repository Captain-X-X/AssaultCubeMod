#include "pch.h"
#include "Skybox.h"

/*
* ==========
* 
* ==========
*/
void draw_envbox_face(float s0, float t0, float x0, float y0, float z0,
                      float s1, float t1, float x1, float y1, float z1,
                      float s2, float t2, float x2, float y2, float z2,
                      float s3, float t3, float x3, float y3, float z3,
                      Texture *tex)
{
    if (tex) {
        glBindTexture(GL_TEXTURE_2D, tex->getId());
    }
    glBegin(GL_TRIANGLE_STRIP);
    glTexCoord2f(s3, t3); glVertex3f(x3, y3, z3);
    glTexCoord2f(s2, t2); glVertex3f(x2, y2, z2);
    glTexCoord2f(s0, t0); glVertex3f(x0, y0, z0);
    glTexCoord2f(s1, t1); glVertex3f(x1, y1, z1);
    glEnd();
    xtraverts += 4;
}

/*
* ==========
* 
* ==========
*/
VAR(skyclip, 0, 1, 1);
float skyfloor = 1e16f;

Skybox::Skybox()
{
    m_textures.resize(6);
}

Skybox::Skybox(const std::string& name)
    : m_name(name)
{
    m_textures.resize(6);
    load(name);
}

Skybox::~Skybox()
{
    for (size_t i = 0; i < m_textures.size(); i++) {
        m_textures[i].destroy();
    }
}

bool Skybox::load(const std::string& sbname)
{
    bool reloadSkybox = false;
    if (sbname.empty()) {
        return false;
    }
    if (m_name.empty()) {
        m_name = sbname;
    }
    else {
        if (sbname != m_name) {
            destroy();
            m_name = sbname;
            // printf("================skybox CHANGED! %s\n", sbname.c_str());
        }
        else {
            // this means its trying to reload the same skybox...
            return true;
        }
    }
    // printf("================skybox to laod: %s\n", sbname.c_str());

    bool bLoaded = true;
    const char *side[] = { "lf", "rt", "ft", "bk", "dn", "up" };
    for (size_t i = 0; i < m_textures.size(); i++) {
        defformatstring(name)("packages/%s_%s.jpg", m_name.c_str(), side[i]);
        // printf("skybox texture = %s\n", name);
        if (!m_textures[i].load(name, 3)) {
            m_textures[i] = *notexture;
            bLoaded = false;
        }
    }

    if (bLoaded == false) {
        printf("failed to load skybox! [%s]\n", sbname.c_str());
    }
    return bLoaded;
}

void Skybox::destroy()
{
    for (size_t i = 0; i < m_textures.size(); i++) {
        m_textures[i].destroy();
    }
}

void Skybox::draw(int w)
{
    extern float skyfloor;

    float zclip = skyclip && skyfloor >= camera1->o.z ? 0.5f + float(skyfloor-camera1->o.z)/w : 0.0f,
          vclip = 1-zclip,
          z = 2*w*(vclip-0.5f);

    if(vclip < 0) return;

    glDepthMask(GL_FALSE);

    draw_envbox_face(0.0f, 0.0f, -w, -w, -w,
                     1.0f, 0.0f, -w,  w, -w,
                     1.0f, vclip, -w,  w,  z,
                     0.0f, vclip, -w, -w,  z, &m_textures[0]);

    draw_envbox_face(1.0f, vclip, +w, -w,  z,
                     0.0f, vclip, +w,  w,  z,
                     0.0f, 0.0f, +w,  w, -w,
                     1.0f, 0.0f, +w, -w, -w, &m_textures[1]);

    draw_envbox_face(1.0f, vclip, -w, -w,  z,
                     0.0f, vclip,  w, -w,  z,
                     0.0f, 0.0f,  w, -w, -w,
                     1.0f, 0.0f, -w, -w, -w, &m_textures[2]);

    draw_envbox_face(1.0f, vclip, +w,  w,  z,
                     0.0f, vclip, -w,  w,  z,
                     0.0f, 0.0f, -w,  w, -w,
                     1.0f, 0.0f, +w,  w, -w, &m_textures[3]);

    if(!zclip)
        draw_envbox_face(0.0f, 1.0f, -w,  w,  w,
                         0.0f, 0.0f, +w,  w,  w,
                         1.0f, 0.0f, +w, -w,  w,
                         1.0f, 1.0f, -w, -w,  w, &m_textures[4]);

    draw_envbox_face(0.0f, 1.0f, +w,  w, -w,
                     0.0f, 0.0f, -w,  w, -w,
                     1.0f, 0.0f, -w, -w, -w,
                     1.0f, 1.0f, +w, -w, -w, &m_textures[5]);

    glDepthMask(GL_TRUE);

    skyfloor = 1e16f;
}

// getters
const std::string& Skybox::getName() const
{
    return m_name;
}

const std::vector<Texture> Skybox::getTextures() const
{
    return m_textures;
}

/*
* ==========
* 
* ==========
*/
Skybox g_Skybox;
void loadsky(char *basename, bool reload)
{
    g_Skybox.load(std::string(basename));
}
COMMANDF(loadsky, "s", (char *name) { loadsky(name, false); intret(0); });
