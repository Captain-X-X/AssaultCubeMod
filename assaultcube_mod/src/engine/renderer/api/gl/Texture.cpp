#include "pch.h"
#include "cube.h"
#include "Texture.h"
#include "glutil.h"

#include "client/Client.h"
#include "lib/stb_image.h"
#include "resource/ResourceManager.h"

TextureManager g_TextureMgr;

Texture *notexture = NULL, *noworldtexture = NULL;
Texture notexture_noptr, noworldtexture_noptr;

#define FUNCNAME(name) name##1
#define DEFPIXEL uint OP(r, 0);
#define PIXELOP OP(r, 0);
#define BPP 1
#include "scale.h"

#define FUNCNAME(name) name##2
#define DEFPIXEL uint OP(r, 0), OP(g, 1);
#define PIXELOP OP(r, 0); OP(g, 1);
#define BPP 2
#include "scale.h"

#define FUNCNAME(name) name##3
#define DEFPIXEL uint OP(r, 0), OP(g, 1), OP(b, 2);
#define PIXELOP OP(r, 0); OP(g, 1); OP(b, 2);
#define BPP 3
#include "scale.h"

#define FUNCNAME(name) name##4
#define DEFPIXEL uint OP(r, 0), OP(g, 1), OP(b, 2), OP(a, 3);
#define PIXELOP OP(r, 0); OP(g, 1); OP(b, 2); OP(a, 3);
#define BPP 4
#include "scale.h"

void scaletexture(uchar *src, uint sw, uint sh, uint bpp, uchar *dst, uint dw, uint dh)
{
    if(sw == dw*2 && sh == dh*2) {
        switch(bpp) {
        case 1: return halvetexture1(src, sw, sh, dst);
        case 2: return halvetexture2(src, sw, sh, dst);
        case 3: return halvetexture3(src, sw, sh, dst);
        case 4: return halvetexture4(src, sw, sh, dst);
        }
    }
    else if(sw < dw || sh < dh || sw&(sw-1) || sh&(sh-1)) {
        switch(bpp) {
        case 1: return scaletexture1(src, sw, sh, dst, dw, dh);
        case 2: return scaletexture2(src, sw, sh, dst, dw, dh);
        case 3: return scaletexture3(src, sw, sh, dst, dw, dh);
        case 4: return scaletexture4(src, sw, sh, dst, dw, dh);
        }
    }
    else {
        switch(bpp) {
        case 1: return shifttexture1(src, sw, sh, dst, dw, dh);
        case 2: return shifttexture2(src, sw, sh, dst, dw, dh);
        case 3: return shifttexture3(src, sw, sh, dst, dw, dh);
        case 4: return shifttexture4(src, sw, sh, dst, dw, dh);
        }
    }
}

VAR(hwtexsize, 1, 0, 0);
VAR(hwmaxaniso, 1, 0, 0);
VARFP(maxtexsize, 0, 0, 1<<12, initwarning("texture quality", INIT_LOAD));
VARFP(texreduce, -1, 0, 3, initwarning("texture quality", INIT_LOAD));
VARFP(trilinear, 0, 1, 1, initwarning("texture filtering", INIT_LOAD));
VARFP(bilinear, 0, 1, 1, initwarning("texture filtering", INIT_LOAD));
VARFP(aniso, 0, 0, 16, initwarning("texture filtering", INIT_LOAD));

void resizetexture(int w, int h, bool mipmap, bool canreduce, GLenum target, int &tw, int &th)
{
    int hwlimit = hwtexsize,
        sizelimit = mipmap && maxtexsize ? min(maxtexsize, hwlimit) : hwlimit;
    if(canreduce && texreduce) {
        if(texreduce==-1) {
            w = 2;
            h = 2;
        }
        else {
            w = max(w>>texreduce, 2); // 1);
            h = max(h>>texreduce, 2); // 1);
        }
    }
    w = min(w, sizelimit);
    h = min(h, sizelimit);
    if(mipmap || w&(w-1) || h&(h-1)) {
        tw = th = 1;
        while(tw < w) tw *= 2;
        while(th < h) th *= 2;
        if(w < tw - tw/4) tw /= 2;
        if(h < th - th/4) th /= 2;
    }
    else {
        tw = w;
        th = h;
    }
}

void createtexture(int tnum, int w, int h, void *pixels, int clamp, bool mipmap, bool canreduce, GLenum format)
{
    glBindTexture(GL_TEXTURE_2D, tnum);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, clamp&1 ? GL_CLAMP_TO_EDGE : GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, clamp&2 ? GL_CLAMP_TO_EDGE : GL_REPEAT);
    if(hasAF && min(aniso, hwmaxaniso) > 0 && mipmap) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, min(aniso, hwmaxaniso));
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, bilinear ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
        mipmap ?
            (trilinear ?
                (bilinear ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_LINEAR) :
                (bilinear ? GL_LINEAR_MIPMAP_NEAREST : GL_NEAREST_MIPMAP_NEAREST)) :
            (bilinear ? GL_LINEAR : GL_NEAREST));

    int tw = w, th = h;
    if(pixels) {
        resizetexture(w, h, mipmap, canreduce, GL_TEXTURE_2D, tw, th);
    }
    ///////////////////
    unsigned int bpp = GL_GetTextureFormatSize(format);
    uchar *buf = NULL;
    if(w!=tw || h!=th) {
        buf = new uchar[tw*th*bpp];
        scaletexture((uchar *)pixels, w, h, bpp, buf, tw, th);
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for(int level = 0;; level++) {
        uchar *src = buf ? buf : (uchar *)pixels;
        glTexImage2D(GL_TEXTURE_2D, level, format, tw, th, 0, format, GL_UNSIGNED_BYTE, src);
        if(!mipmap || max(tw, th) <= 1) break;
        int srcw = tw, srch = th;
        if(tw > 1) tw /= 2;
        if(th > 1) th /= 2;
        if(!buf) buf = new uchar[tw*th*bpp];
        scaletexture(src, srcw, srch, bpp, buf, tw, th);
    }
    if(buf) {
        delete[] buf;
    }
}

bool silent_texture_load = false;
VARFP(hirestextures, 0, 1, 1, initwarning("texture resolution", INIT_LOAD));
bool uniformtexres = !hirestextures;

void texturereset() 
{ 
    if(execcontext==IEXC_MAPCFG) {
        g_TextureMgr.reset(true); 
    }
}
COMMAND(texturereset, "");

void texture(float *scale, char *name)
{
    // printf("textureFilePath: %s\n", name);
    std::string textureFilePath = "textures/" + std::string(name);
    Texture tex0;
    tex0.preset(textureFilePath, 0, true, false, (*scale > 0 && *scale <= 2.0f) ? *scale : 1.0f);
    g_TextureMgr.add(tex0, true);
}
COMMAND(texture, "fs");

/*
* ==========
* 
* ==========
*/
void Texture::scaleTexture()
{
    uint dw = m_width * m_scale, dh = m_height * m_scale;
    uchar *buf = new uchar[dw*dh*m_bpp];
    scaletexture(m_pixels, m_width, m_height, m_bpp, buf, dw, dh);
    m_width = dw;
    m_height = dh;
    m_pixels = buf;
}

Texture::Texture()
    : m_id(0), m_preset(false)
{
    m_id = 0;
}

Texture::~Texture()
{
    // destroy();
}

void Texture::preset(const std::string& file, int clamp, bool mipmap, bool canreduce, float scale)
{
    m_id = 0;
    m_file = file;
    m_clamp = clamp;
    m_mipmap = mipmap;
    m_canreduce = canreduce;
    m_scale = scale;
    m_preset = true;
}

bool Texture::load(const std::string& file, int clamp, bool mipmap, bool canreduce, float scale)
{
    if (file.empty()) {
        return false;
    }
    // printf("texture: %s\n", file.c_str());
    std::vector<char> textureBuffer;
    if (!g_ResourceMgr.getFileData(file, textureBuffer)) {
        printf("cant open file: %s\n", file.c_str());
        return false;
    }
    // textureBuffer.push_back('\0');
    // textureBuffer.shrink_to_fit();
    // stbi_load_from_memory()
    // unsigned char* data = stbi_load(file.c_str(), &m_width, &m_height, &m_bpp, 0);
    unsigned char* data = stbi_load_from_memory((const stbi_uc*)textureBuffer.data(), (int)textureBuffer.size(), &m_width, &m_height, &m_bpp, 0);
    if (!data) {
        printf("fail to load texture: %s\n", file.c_str());
        return false;
    }
    
    m_file = file;
    m_clamp = clamp;
    m_mipmap = mipmap;
    m_canreduce = canreduce;
    m_bpp = m_bpp * 8;
    unsigned int format = GL_GetTextureFormat(m_bpp);
    
    glGenTextures(1, &m_id);
    if (m_id == 0) {
        printf("failed to create texture!\n");
        stbi_image_free(data);
        return false;
    }
    createtexture(m_id, m_width, m_height, (void*)data, clamp, mipmap, canreduce, format);

    // m_scale = scale / 1.0f;
    // if(uniformtexres && scale > 1.0f) scaleTexture();
    m_scale = scale;

    stbi_image_free(data);

    if(m_id == NULL) {
        // destroy();
        return false;
    }
    return true;
}

bool Texture::load()
{
    if (m_preset) {
        m_preset = false;
        return load(m_file, m_clamp, m_mipmap, m_canreduce, m_scale);
    }
    return false;
}

bool Texture::createImage(const std::string& name, unsigned char* data, int w, int h, unsigned int colourFormat)
{
    // glGenTextures(1, &m_id);
    m_width = w;
    m_height = h;
    m_file = name;
    // if (m_id == 0) {
    //     printf("failed to create texture!\n");
    //     return false;
    // }
    glGenTextures(1, &m_id);
    glBindTexture(GL_TEXTURE_2D, m_id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        colourFormat,
        w,
        h,
        0,
        colourFormat,
        GL_UNSIGNED_BYTE,
        data
    );

    return true;
}

bool Texture::reload()
{
    if (m_file.empty()) {
        return false;
    }

    if (isValid()) {
        destroy();
    }
    return load(m_file.c_str(), m_clamp, m_mipmap, m_canreduce, m_scale);
}

void Texture::destroy()
{
    if (m_id != 0) {
        // printf("texture: %d destroyed!\n", m_id);
        glDeleteTextures(1, &m_id);
        m_id = 0;
    }
}

bool Texture::isValid() const
{
    if (m_id == NULL) {
        return false;
    }
    return true;
}

bool Texture::isPreset() const
{
    return m_preset;
}

const std::string& Texture::getFileName() const
{
    return m_file;
}

/*
* ==========
* 
* ==========
*/
TextureManager::TextureManager()
    : m_mloutput(false)
{

}

TextureManager::~TextureManager()
{
    shutdown();
}

void TextureManager::shutdown()
{
    if (m_textures.empty() == false) {
        for (size_t i = 0; i < m_textures.size(); i++) {
            if (m_textures[i]) {
                m_textures[i]->destroy();
            }
        }
        std::vector<std::shared_ptr<Texture>> emptyTextures;
        m_textures.swap(emptyTextures);
    }

    if (m_texturesDelayedLoad.empty() == false) {
        for (size_t i = 0; i < m_texturesDelayedLoad.size(); i++) {
            if (m_texturesDelayedLoad[i]) {
                m_texturesDelayedLoad[i]->destroy();
            }
        }
        std::vector<std::shared_ptr<Texture>> emptyTexturesDelay;
        m_texturesDelayedLoad.swap(emptyTexturesDelay);
    }
}

void TextureManager::reset(bool delayedLoadTexture, bool deleteTextures)
{
    if (delayedLoadTexture) {
        m_texturesDelayedLoad.clear();
    }
    else {
        m_textures.clear();
    }
    printf("================texture manager has reset!\n");
}

void TextureManager::add(Texture& tex, bool isDelayedLoadTexture)
{
    if (isDelayedLoadTexture) {
        m_texturesDelayedLoad.push_back(std::make_shared<Texture>(tex));
        return;
    }
    m_textures.push_back(std::make_shared<Texture>(tex));
}

Texture* TextureManager::load(const std::string& file, int clamp, bool mipmap, bool canreduce, float scale)
{
    Texture* pTextureFind = getByFileName(file);
    if (pTextureFind != nullptr) {
        if (pTextureFind->getId() != 0) {
            return pTextureFind;
        }
    }

    if (pTextureFind == nullptr) {
        Texture tex0;
        if (!tex0.load(file, clamp, mipmap, canreduce, scale)) {
            return notexture;
        }
        m_textures.push_back(std::make_shared<Texture>(tex0));
    }
    else {
        pTextureFind->load(file, clamp, mipmap, canreduce, scale);
    }
    // printf("[%ld] added texture: %s\n", m_textures.size(), file.c_str());
    return m_textures.back().get();
}

Texture* TextureManager::get(unsigned int textureIndex)
{
    if (m_textures.size() > textureIndex) {
        if (m_textures[textureIndex]->isPreset()) {
            m_textures[textureIndex]->load();
        }
        return m_textures[textureIndex].get();
    }

    // if (m_mloutput) {
    //     printf("check: failed to get texture: %d ... %ld\n", textureIndex, m_textures.size());
    // }
    return nullptr;
}

Texture* TextureManager::getByFileName(const std::string& fileName)
{
    for (size_t i = 0; i < m_textures.size(); i++) {
        if (m_textures[i]) {
            // printf("texture check = %s != %s\n", fileName.c_str(), m_textures[i]->getFileName().c_str());
            if (m_textures[i]->getFileName() == fileName) {
                return m_textures[i].get();
            }
        }
    }
    // if (m_mloutput) {
    //     printf("check: failed to get texture: %s\n", fileName.c_str());
    // }
    return nullptr;
}

Texture* TextureManager::getDelayedLoadTexture(unsigned int textureIndex)
{
    if (m_texturesDelayedLoad.size() > textureIndex) {
        if (m_texturesDelayedLoad[textureIndex]->isPreset()) {
            m_texturesDelayedLoad[textureIndex]->load();
        }
        return m_texturesDelayedLoad[textureIndex].get();
    }

    // if (m_mloutput) {
    //     printf("check dlt: failed to get texture: %d ... %ld\n", textureIndex, m_texturesDelayedLoad.size());
    // }
    return nullptr;
}

void TextureManager::unloadtexture(unsigned int id)
{
    for (size_t i = 0; i < m_textures.size(); i++) {
        if (m_textures[i]->getId() == id) {
            m_textures[i]->destroy();
        }
    }
}

bool TextureManager::reload(Texture &t)
{
    return t.reload();
}

bool TextureManager::reload(const std::string& file)
{
    for (size_t i = 0; i < m_textures.size(); i++) {
        if (m_textures[i]) {
            if (m_textures[i]->getFileName() == file) {
                return m_textures[i]->reload();
            }
        }
    }
    return false;
}

void TextureManager::reloadAll()
{
    for (size_t i = 0; i < m_textures.size(); i++) {
        if (m_textures[i]) {
            m_textures[i]->reload();
        }
    }
}

Texture* lookupworldtexture(int tex, bool trydl)
{
    Texture* pReturnTexture = g_TextureMgr.getDelayedLoadTexture(tex);
    if (pReturnTexture == nullptr) {
        return noworldtexture;
    }
    return pReturnTexture;
}

void loadnotexture(char *c)
{
    noworldtexture = notexture; // reset to default
    if(c[0]) {
        defformatstring(p)("textures/%s", c);
        noworldtexture_noptr.load(p);
        noworldtexture = &noworldtexture_noptr;
        if(noworldtexture==notexture) {
            conoutf("could not load alternative texture '%s'.", p);
        }
    }
}
COMMAND(loadnotexture, "s");

Texture *e_wall = NULL, *e_floor = NULL, *e_ceil = NULL;

void guidetoggle()
{
    if(player1->state == CS_EDITING) {
        // Texture *sw = &g_TextureMgr.slots[DEFAULT_WALL];
        // Texture *sf = &g_TextureMgr.slots[DEFAULT_FLOOR];
        // Texture *sc = &g_TextureMgr.slots[DEFAULT_CEIL];

        //if textures match original texture
        if(e_wall == NULL || e_floor == NULL || e_ceil == NULL) {
            //replace defaults with grid texures
            e_wall = g_TextureMgr.load("textures/map_editor/wall.png");
            e_floor = g_TextureMgr.load("textures/map_editor/floor.png");
            e_ceil = g_TextureMgr.load("textures/map_editor/ceil.png");
            conoutf("Guide: \f0on");
        }
        else {
            // // restore textures
            // if(e_wall) sw->tex = e_wall;
            // if(e_floor) sf->tex = e_floor;
            // if(e_ceil) sc->tex = e_ceil;
            e_wall = NULL;
            e_floor = NULL;
            e_ceil = NULL;
            conoutf("Guide: \fBoff");
        }
    }
    else {
        // conoutf("\fBGuide view is only avaiable when editing.");
    }
}

COMMAND(guidetoggle, "");