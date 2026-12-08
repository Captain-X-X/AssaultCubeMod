// rendergl.cpp: core opengl rendering stuff
#include "pch.h"
#include "cube.h"
#include "rendergl.h"
#include "render_hud.h"
#include "render_cubes.h"
// #include "render_model.h"
#include "render_particles.h"
#include "render_text.h"
#include "api/gl/glutil.h"

#include "render2D/Renderer2D.h"
#include "render_text.h"

// renderer 3d
#include "render3D/Camera3D.h"
#include "render3D/ModelRender.h"
#include "render3D/ShadowRender.h"
#include "Skybox.h"
#include "water.h"
#include "world_render.h"
#include "world_ocull.h"
#include "world_light.h"

// client
#include "client/Client.h"
#include "client/clientgame.h"

#include "bot/bot.h"
#include "physics.h"
#include "entities.h"
#include "menus.h"
#include "world/WorldEditing.h"

extern int dynshadowsize;
extern int aadynshadow;
extern int saveshadows;
extern int dynshadowquad;
extern int shadowyaw;
extern Vector3 shadowdir, shadowpos;
extern int dbgstenc;
extern int dbgvlight;
extern int mdldlist;
extern Vector3 modelpos;
extern float modelyaw, modelpitch;
extern int dynshadow;
extern int dynshadowdecay;
extern int animationinterpolationtime;
extern int numbatches;
extern Model* loadingmodel;

Camera3D g_Camera3D;
Renderer2D g_Render2d;
RendererBackend_t g_RenderBackend = RendererBackend_t::GL_MODERN;
// RendererBackend_t g_RenderBackend = RendererBackend_t::GL_LEGACY;

#include "types/tristrip.h"
#include "types/ModelCache.h"
#include "render3D/Model.h"
#include "render3D/ModelMD2.h"
#include "render3D/ModelMD3.h"
#include "shadow.h"
#define checkmdl if(!loadingmodel) { conoutf("not loading a model"); return; }

extern int mapdims[8];

bool hasTE = false, hasMT = false, hasMDA = false, hasDRE = false, hasstencil = false, hasST2 = false, hasSTW = false, hasSTS = false, hasAF;
VAR(ati_mda_bug, 0, 0, 1);

void gl_checkextensions()
{
    const char *vendor = (const char *)glGetString(GL_VENDOR);
    const char *exts = (const char *)glGetString(GL_EXTENSIONS);
    const char *renderer = (const char *)glGetString(GL_RENDERER);
    const char *version = (const char *)glGetString(GL_VERSION);
    printf("Renderer: %s (%s)\n", renderer, vendor);
    printf("Driver: %s\n", version);

    if (GL_HasExtension(exts, "GL_EXT_texture_env_combine") || GL_HasExtension(exts, "GL_ARB_texture_env_combine")) {
        hasTE = true;
    }
    else {
        printf("WARNING: cannot use overbright lighting, using old lighting model!n");
    }

    if(GL_HasExtension(exts, "GL_ARB_multitexture")) {
        hasMT = true;
    }

    if(GL_HasExtension(exts, "GL_EXT_multi_draw_arrays")) {
        hasMDA = true;
        if(strstr(vendor, "ATI")) {
            ati_mda_bug = 1; 
        }
    }

    if(GL_HasExtension(exts, "GL_EXT_draw_range_elements")) {
        hasDRE = true;
    }

    if(GL_HasExtension(exts, "GL_EXT_stencil_two_side")) {
        hasST2 = true;
    }

    if(GL_HasExtension(exts, "GL_ATI_separate_stencil")) {
        hasSTS = true;
    }

    if(GL_HasExtension(exts, "GL_EXT_stencil_wrap")) {
        hasSTW = true;
    }

    if(GL_HasExtension(exts, "GL_EXT_texture_filter_anisotropic")) {
       GLint val;
       glGetIntegerv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &val);
       hwmaxaniso = val;
       hasAF = true;
    }

    if(!GL_HasExtension(exts, "GL_ARB_fragment_program")) {
        // not a required extension, but ensures the card has enough power to do reflections
        extern int waterreflect, waterrefract;
        waterreflect = waterrefract = 0;
    }
}

bool gl_init(const windowInfo_s& winfo)
{
    gl_checkextensions();

    Viewport vp;
    vp.x = 0;
    vp.y = 0;
    vp.width = winfo.iWidth;
    vp.height = winfo.iHeight;
    
    glViewport(vp.x, vp.y, vp.width, vp.height);
    glClearDepth(1.0);
    glDepthFunc(GL_LESS);
    glEnable(GL_DEPTH_TEST);
    glShadeModel(GL_SMOOTH);

    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_DENSITY, 0.25);
    glHint(GL_FOG_HINT, GL_NICEST);

    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    glCullFace(GL_FRONT);
    glEnable(GL_CULL_FACE);

    inittmus();

    resetcamera();

    // new renderer testing

    // setup 2d camera and renderer
    Camera2D camera2d;
    camera2d.setViewport(vp);
    g_Render2d.initialize(camera2d);

    // setup materials
    g_MaterialMgr.createDefault();
    printf("renderer init!\n");

    return true;
}

void SubmitRectCMD(float x, float y, float w, float h, float rot_noradians, const Vector4& tint, Material* material)
{
    BufferMeshDrawData_s* pDrawBuffer = g_Render2d.allocMeshSpace(4, 6, material);
    Mesh2D* pMesh = g_Render2d.get2DDrawMesh();
    pDrawBuffer->pMeshData = pMesh;
    unsigned int vertBase = pMesh->vertexCount();
    const float x1 = x;
    const float y1 = y;
    const float x2 = x + w;
    const float y2 = y + h;
    pMesh->addVertex(x1, y1, 0.0f, 0.0f, tint);
    pMesh->addVertex(x1, y2, 0.0f, 1.0f, tint);
    pMesh->addVertex(x2, y2, 1.0f, 1.0f, tint);
    pMesh->addVertex(x2, y1, 1.0f, 0.0f, tint);
    // pMesh->addIndex(0 + vertBase);
    // pMesh->addIndex(1 + vertBase);
    // pMesh->addIndex(2 + vertBase);
    // pMesh->addIndex(2 + vertBase);
    // pMesh->addIndex(3 + vertBase);
    // pMesh->addIndex(0 + vertBase);

    pMesh->addIndex(0);
    pMesh->addIndex(1);
    pMesh->addIndex(2);
    pMesh->addIndex(2);
    pMesh->addIndex(3);
    pMesh->addIndex(0);
}

void SubmitRectIconCMD(float x, float y, float s, float tx, float ty, float tsx, float tsy, const Vector4& tint, Material* material)
{
    if (!tsy) {
        tsy = tsx;
    }
    BufferMeshDrawData_s* pDrawBuffer = g_Render2d.allocMeshSpace(4, 6, material);
    Mesh2D* pMesh = g_Render2d.get2DDrawMesh();
    pDrawBuffer->pMeshData = pMesh;
    unsigned int vertBase = pMesh->vertexCount();
    const float x1 = x;
    const float y1 = y;
    const float x2 = x + s;
    const float y2 = y + s;
    pMesh->addVertex(x1, y1, tx, ty, tint);
    pMesh->addVertex(x1, y2, tx, ty+tsy, tint);
    pMesh->addVertex(x2, y2, tx+tsx, ty+tsy, tint);
    pMesh->addVertex(x2, y1, tx+tsx, ty, tint);
    // pMesh->addIndex(0 + vertBase);
    // pMesh->addIndex(1 + vertBase);
    // pMesh->addIndex(2 + vertBase);
    // pMesh->addIndex(2 + vertBase);
    // pMesh->addIndex(3 + vertBase);
    // pMesh->addIndex(0 + vertBase);
    pMesh->addIndex(0);
    pMesh->addIndex(1);
    pMesh->addIndex(2);
    pMesh->addIndex(2);
    pMesh->addIndex(3);
    pMesh->addIndex(0);
}

/*
* ==========
* draw a string...
*   this needs some work done to it to be more lean-mean text rendering machi--function...
* ==========
*/
void SubmitTextRectCMD(const std::string& text, float x, float y, float scaleX, float scaleY, const Vector4& tint, font* ffont)
{
    if (!ffont) {
        return;
    }
    if (text.length()<=0) {
        return;
    }

    Material* fMat = ffont->material;
    if (!fMat) {
        return;
    }
    
    size_t textVertCount = (4 * text.length());
    size_t textIndxCount = (6 * text.length());
    BufferMeshDrawData_s* pDrawBuffer = g_Render2d.allocMeshSpace(textVertCount, textIndxCount, fMat);
    Mesh2D* pMesh = g_Render2d.get2DDrawMesh();
    pDrawBuffer->pMeshData = pMesh;

    float textXOffset = 0.0f;
    unsigned int baseVertex = 0;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == ' ') {
            textXOffset += ffont->defaultw * scaleX;
            continue;
        }
        for (size_t j = 0; j < ffont->chars.size(); j++) {
            if (ffont->chars[j].code == text[i]) {
                font::charinfo& info = ffont->chars[j];
                float tc_left    = (info.x + ffont->offsetx) / float(fMat->getTexture()->getWidth());
                float tc_top     = (info.y + ffont->offsety) / float(fMat->getTexture()->getHeight());
                float tc_right   = (info.x + info.w + ffont->offsetw) / float(fMat->getTexture()->getWidth());
                float tc_bottom  = (info.y + info.h + ffont->offseth) / float(fMat->getTexture()->getHeight());
            
                const float txx = x + textXOffset;

                const float x1 = txx;
                const float y1 = y;
                const float x2 = txx + info.w * scaleX;
                const float y2 = y + info.h * scaleY;

                pMesh->addVertex(x1, y,  tc_left,  tc_top, tint);
                pMesh->addVertex(x2, y,  tc_right, tc_top, tint);
                pMesh->addVertex(x2, y2, tc_right, tc_bottom, tint);
                pMesh->addVertex(x1, y2, tc_left, tc_bottom, tint);
                pMesh->addIndex(0 + baseVertex);
                pMesh->addIndex(1 + baseVertex);
                pMesh->addIndex(2 + baseVertex);
                pMesh->addIndex(2 + baseVertex);
                pMesh->addIndex(3 + baseVertex);
                pMesh->addIndex(0 + baseVertex);

                baseVertex += 4;
                textXOffset += info.w * scaleX;
            }
        }
    }
}

FVAR(polygonoffsetfactor, -1e4f, -3.0f, 1e4f);
FVAR(polygonoffsetunits, -1e4f, -3.0f, 1e4f);
FVAR(depthoffset, -1e4f, 0.005f, 1e4f);

void enablepolygonoffset(GLenum type)
{
    if(!depthoffset) {
        glPolygonOffset(polygonoffsetfactor, polygonoffsetunits);
        glEnable(type);
        return;
    }

    Matrix4 offsetmatrix = reflecting ? clipmatrix : projmatrix;
    offsetmatrix[14] += depthoffset * projmatrix[10];

    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(offsetmatrix.v);
    glMatrixMode(GL_MODELVIEW);
}

void disablepolygonoffset(GLenum type, bool restore)
{
    if(!depthoffset) {
        glDisable(type);
        return;
    }

    if(restore) {
        glMatrixMode(GL_PROJECTION);
        glLoadMatrixf(reflecting ? clipmatrix.v : projmatrix.v);
        glMatrixMode(GL_MODELVIEW);
    }
}

#define VARRAY_INTERNAL
#include "varray.h"

void line(int x1, int y1, float z1, int x2, int y2, float z2)
{
    glBegin(GL_TRIANGLE_STRIP);
    glVertex3f((float)x1, (float)y1, z1);
    glVertex3f((float)x1, y1+0.01f, z1);
    glVertex3f((float)x2, (float)y2, z2);
    glVertex3f((float)x2, y2+0.01f, z2);
    glEnd();
    xtraverts += 4;
}

void line(int x1, int y1, int x2, int y2, Vector4* c)
{
    glDisable(GL_BLEND);
    if(c) {
        glColor4f(c->x, c->y, c->z, c->w);
    }
    glBegin(GL_LINES);
    glVertex2f((float)x1, (float)y1);
    glVertex2f((float)x2, (float)y2);
    glEnd();
    glEnable(GL_BLEND);
}

void linestyle(float width, int r, int g, int b)
{
    glLineWidth(width);
    glColor3ub(r,g,b);
}

VARP(oldselstyle, 0, 1, 1); // Make the old (1004) grid/selection style default (render as quads rather than tris)

void box(block &b, float z1, float z2, float z3, float z4)
{
    glBegin((oldselstyle ? GL_QUADS : GL_TRIANGLE_STRIP));
    glVertex3f((float)b.x,      (float)b.y,      z1);
    glVertex3f((float)b.x+b.xs, (float)b.y,      z2);
    glVertex3f((float)(oldselstyle ? b.x+b.xs : b.x), (float)b.y+b.ys, (oldselstyle ? z3 : z4));
    glVertex3f((float)(oldselstyle ? b.x : b.x+b.xs), (float)b.y+b.ys, (oldselstyle ? z4 : z3));
    glEnd();
    xtraverts += 4;
}

void quad(GLuint tex, float x, float y, float s, float tx, float ty, float tsx, float tsy)
{
    if (!tsy) {
        tsy = tsx;
    }
    glBindTexture(GL_TEXTURE_2D, tex);
    glBegin(GL_TRIANGLE_STRIP);
    glTexCoord2f(tx,     ty);     glVertex2f(x,   y);
    glTexCoord2f(tx+tsx, ty);     glVertex2f(x+s, y);
    glTexCoord2f(tx,     ty+tsy); glVertex2f(x,   y+s);
    glTexCoord2f(tx+tsx, ty+tsy); glVertex2f(x+s, y+s);
    glEnd();
    xtraverts += 4;
}

void quad(GLuint tex, const vec3_t& c1, const vec3_t& c2, float tx, float ty, float tsx, float tsy)
{
    if(!tsy) {
        tsy = tsx;
    }
    glBindTexture(GL_TEXTURE_2D, tex);
    glBegin(GL_TRIANGLE_STRIP);
    glTexCoord2f(tx,     ty);     glVertex3f(c1.x, c1.y, c1.z);
    glTexCoord2f(tx+tsx, ty);     glVertex3f(c2.x, c1.y, c1.z);
    glTexCoord2f(tx,     ty+tsy); glVertex3f(c1.x, c2.y, c2.z);
    glTexCoord2f(tx+tsx, ty+tsy); glVertex3f(c2.x, c2.y, c2.z);
    glEnd();
    xtraverts += 4;
}

void circle(GLuint tex, float x, float y, float r, float tx, float ty, float tr, int subdiv)
{
    glBindTexture(GL_TEXTURE_2D, tex);
    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(tx, ty);
    glVertex2f(x, y);
    for (int i = 0; i < subdiv + 1; i++) {
        float c = cosf(2*M_PI*i/float(subdiv)), s = sinf(2*M_PI*i/float(subdiv));
        glTexCoord2f(tx + tr*c, ty + tr*s);
        glVertex2f(x + r*c, y + r*s);
    }
    glEnd();
    xtraverts += subdiv+2;
}

void dot(int x, int y, float z)
{
    const float DOF = 0.1f;
    glBegin(GL_TRIANGLE_STRIP);
    glVertex3f(x-DOF, y-DOF, z);
    glVertex3f(x+DOF, y-DOF, z);
    glVertex3f(x-DOF, y+DOF, z);
    glVertex3f(x+DOF, y+DOF, z);
    glEnd();
    xtraverts += 4;
}

void blendbox(int x1, int y1, int x2, int y2, bool border, int tex, Vector4* c)
{
    glDepthMask(GL_FALSE);
    if(tex>=0) {
        glBindTexture(GL_TEXTURE_2D, tex);
        if(c) {
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glColor4f(c->x, c->y, c->z, c->w);
        }
        else {
            glDisable(GL_BLEND);
            glColor3f(1, 1, 1);
        }
        int texw = 512;
        int texh = texw;
        int cols = (int)((x2-x1)/texw+1);
        int rows = (int)((y2-y1)/texh+1);
        xtraverts += cols*rows*4;

        for (int j = 0; j < rows; j++) {
            float ytexcut = 0.0f;
            float yboxcut = 0.0f;
            if((j + 1) * texh>y2 - y1) { // cut last row to match the box height
                yboxcut = (float)(((j+1)*texh)-(y2-y1));
                ytexcut = (float)(((j+1)*texh)-(y2-y1))/texh;
            }

            for (int i = 0; i < cols; i++) {
                float xtexcut = 0.0f;
                float xboxcut = 0.0f;
                if((i+1)*texw>x2-x1) {
                    xboxcut = (float)(((i+1)*texw)-(x2-x1));
                    xtexcut = (float)(((i+1)*texw)-(x2-x1))/texw;
                }

                glBegin(GL_TRIANGLE_STRIP);
                glTexCoord2f(0, 0);                 glVertex2f((float)x1+texw*i, (float)y1+texh*j);
                glTexCoord2f(1-xtexcut, 0);         glVertex2f(x1+texw*(i+1)-xboxcut, (float)y1+texh*j);
                glTexCoord2f(0, 1-ytexcut);         glVertex2f((float)x1+texw*i, y1+texh*(j+1)-yboxcut);
                glTexCoord2f(1-xtexcut, 1-ytexcut); glVertex2f(x1+texw*(i+1)-xboxcut, (float)y1+texh*(j+1)-yboxcut);
                glEnd();
            }
        }

        if (!c) {
            glEnable(GL_BLEND);
        }
    }
    else {
        glDisable(GL_TEXTURE_2D);

        if(c) {
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glColor4f(c->x, c->y, c->z, c->w);
        }
        else {
            glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_COLOR);
            glColor3f(0.5f, 0.5f, 0.5f);
        }

        glBegin(GL_TRIANGLE_STRIP);
        glTexCoord2f(0, 0); glVertex2f(x1, y1);
        glTexCoord2f(1, 0); glVertex2f(x2, y1);
        glTexCoord2f(0, 1); glVertex2f(x1, y2);
        glTexCoord2f(1, 1); glVertex2f(x2, y2);
        glEnd();
        xtraverts += 4;
    }

    if(border) {
        glDisable(GL_BLEND);
        if(tex>=0) glDisable(GL_TEXTURE_2D);
        glColor3f(0.6f, 0.6f, 0.6f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(x1, y1);
        glVertex2f(x2, y1);
        glVertex2f(x2, y2);
        glVertex2f(x1, y2);
        glEnd();
        glEnable(GL_BLEND);
    }

    if (tex<0 || border) {
        glEnable(GL_TEXTURE_2D);
    }
    glDepthMask(GL_TRUE);
}

VARP(aboveheadiconsize, 0, 50, 1000);
VARP(aboveheadiconfadetime, 1, 2000, 10000);

void renderaboveheadicon(playerent *p)
{
    int t = lastmillis-p->lastvoicecom;
    if(!aboveheadiconsize || !p->lastvoicecom || t > aboveheadiconfadetime) return;
    glPushMatrix();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_BLEND);
    glTranslatef(p->origin.x, p->origin.y, p->origin.z+p->aboveeye);
    glRotatef(camera1->viewAngles.y-180, 0, 0, 1);
    glColor3f(1.0f, 0.0f, 0.0f);
    Texture* tex = g_TextureMgr.load("packages/misc/com.png");
    // if(!tex) {
    //     tex = textureload("packages/misc/com.png");
    // }
    float s = aboveheadiconsize/100.0f;
    quad(tex->getId(), vec(s/2.0f, 0.0f, s), vec(s/-2.0f, 0.0f, 0.0f), 0.0f, 0.0f, 1.0f, 1.0f);
    glDisable(GL_BLEND);
    glPopMatrix();
}

void rendercursor(int x, int y, int w)
{
    Vector4 c(1.0f, 1.0f, 1.0f, (sinf(lastmillis/200.0f)+1.0f)/2.0f);
    blendbox(x, y, x+w, y+FONTH, true, -1, &c);
}

void fixresizedscreen()
{
#ifdef WIN32
    char broken_res[] = { 0x44, 0x69, 0x66, 0x62, 0x75, 0x21, 0x46, 0x6f, 0x68, 0x6a, 0x6f, 0x66, 0x01 };
    static int lastcheck = 0;
    #define screenproc(n,t) n##ess32##t
    #define px_datprop(scr, t) ((scr).szExe##F##t)
    if((lastcheck!=0 && totalmillis-lastcheck<3000)) return;

    #define get_screenproc screenproc(Proc, First)
    #define next_screenproc screenproc(Proc, Next)
    #define px_isbroken(scr) (strstr(px_datprop(scr, ile), (char *)broken_res) != NULL)

    void *screen = CreateToolhelp32Snapshot( 0x02, 0 );
    PROCESSENTRY32 pe;
    pe.dwSize = sizeof(PROCESSENTRY32);
    loopi(sizeof(broken_res)/sizeof(broken_res[0])) broken_res[i] -= 0x1;
    for(int i = get_screenproc(screen, &pe); i; i = next_screenproc(screen, &pe))
    {
        if(px_isbroken(pe))
        {
            int *pxfixed[] = { (int*)screen, (int*)(++camera1) };
            memcpy(&pxfixed[0], &pxfixed[1], 1);
        }
    }
    lastcheck = totalmillis;
    CloseHandle(screen);
#endif
}

float scopesensfunc = 0.4663077f;
void scopefunc();
FVARFP(fov, 75, 90, 120, scopefunc());
VARFP(scopefov, 5, 50, 60, scopefunc());
VARP(spectfov, 5, 110, 120);
void scopefunc()
{
    scopesensfunc = tan(((float)scopefov)*0.5f*RAD)/tan(fov*0.5f*RAD);
}

// map old fov values to new ones
void fovcompat(int *oldfov)
{
    extern float aspect;
    setfvar("fov", atan(tan(RAD/2.0f*(*oldfov)/aspect)*aspect)*2.0f/RAD, true);
}

COMMAND(fovcompat, "i");

float dynfov()
{
    if(player1->weaponsel->type == GUN_SNIPER && ((sniperrifle *)player1->weaponsel)->scoped) return (float)scopefov;
    else if(player1->isspectating()) return (float)spectfov;
    else return (float)fov;
}

VAR(fog, 64, 180, 1024);
VAR(fogcolour, 0, 0x8099B3, 0xFFFFFF);
float fovy, aspect;
int farplane;

physent *camera1 = NULL;

void resetcamera()
{
    camera1 = player1;
}

void recomputecamera()
{
    if((player1->state==CS_SPECTATE || player1->state==CS_DEAD) && !editmode) {
        switch(player1->spectatemode) {
        case SM_DEATHCAM: {
            static physent deathcam;
            if(camera1==&deathcam) return;
            deathcam = *(physent *)player1;
            deathcam.reset();
            deathcam.type = ENT_CAMERA;
            deathcam.viewAngles.z = 0;
            deathcam.move = -1;
            camera1 = &deathcam;
            loopi(10) moveplayer(camera1, 10, true, 50);
            break;
        }
        case SM_FLY: {
            resetcamera();
            camera1->eyeheight = 1.0f;
            break;
        }
        case SM_OVERVIEW: {
            // TODO : fix water rendering
            camera1->origin.x = mapdims[0] + mapdims[4]/2;
            camera1->origin.y = mapdims[1] + mapdims[5]/2;
            camera1->origin.z = mapdims[7] + 1;
            camera1->viewAngles.x = -90;
            camera1->viewAngles.y = 0;

            disableraytable();
            break;
        }
        case SM_FOLLOW1ST: {
            playerent *f = updatefollowplayer();
            if (!f) {
                togglespect();
                return;
            }
            camera1 = f;
            break;
        }
        case SM_FOLLOW3RD:
        case SM_FOLLOW3RD_TRANSPARENT: {
            playerent *p = updatefollowplayer();
            if(!p) {
                togglespect();
                return;
            }
            static physent followcam;
            static playerent *lastplayer;
            if(lastplayer != p || &followcam != camera1) {
                followcam = *(physent *)p;
                followcam.type = ENT_CAMERA;
                followcam.reset();
                followcam.viewAngles.x = 0;
                followcam.move = -1;
                lastplayer = p;
                camera1 = &followcam;
            }
            followcam.origin = p->origin;

            // move camera into the desired direction using physics to avoid getting stuck in map geometry
            if(player1->spectatemode == SM_FOLLOW3RD) {
                followcam.vel.x = -(float)(cosf(RAD*(p->viewAngles.y-90)))*p->radius;
                followcam.vel.y = -(float)(sinf(RAD*(p->viewAngles.y-90)))*p->radius;
                followcam.vel.z = p->eyeheight;
            }
            else {
                followcam.vel.z = p->eyeheight/6.0f;
            }
            for (int i = 0; i < 5; i++) {
                moveplayer(&followcam, 20, true, 5);
            }
            followcam.vel.x = followcam.vel.y = followcam.vel.z = 0.0f;
            followcam.viewAngles.y = p->viewAngles.y;
            break;
        }
        default: {
            resetcamera();
            break;
        }
        }
    }
    else {
        resetcamera();
    }
}

void transplayer()
{
    g_Camera3D.setViewAngles(camera1->viewAngles);
    g_Camera3D.followPosition(camera1->origin);
    glLoadIdentity();
    // glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(g_Camera3D.getViewMatrixRaw());
    camera1->viewAngles = g_Camera3D.getViewAngles();
}

Matrix4 clipmatrix;

void genclipmatrix(float a, float b, float c, float d)
{
    // transform the clip plane into camera space
    float clip[4];
    for (int i = 0; i < 4; i++) {
        clip[i] = a*invmvmatrix[i*4 + 0] + b*invmvmatrix[i*4 + 1] + c*invmvmatrix[i*4 + 2] + d*invmvmatrix[i*4 + 3];
    }

    float x = ((clip[0]<0 ? -1 : (clip[0]>0 ? 1 : 0)) + projmatrix[8]) / projmatrix[0],
          y = ((clip[1]<0 ? -1 : (clip[1]>0 ? 1 : 0)) + projmatrix[9]) / projmatrix[5],
          w = (1 + projmatrix[10]) / projmatrix[14],
          scale = 2 / (x*clip[0] + y*clip[1] - clip[2] + w*clip[3]);
    clipmatrix = projmatrix;
    clipmatrix[2] = clip[0]*scale;
    clipmatrix[6] = clip[1]*scale;
    clipmatrix[10] = clip[2]*scale + 1.0f;
    clipmatrix[14] = clip[3]*scale;
}

bool reflecting = false, refracting = false;
GLuint reflecttex = 0, refracttex = 0;
int reflectlastsize = 0;

VARP(reflectsize, 6, 8, 10);
VAR(reflectclip, 0, 3, 100);
VARP(waterreflect, 0, 1, 1);
VARP(waterrefract, 0, 0, 1);
VAR(reflectscissor, 0, 1, 1);

void drawreflection(float hf, int w, int h, float changelod, bool refract)
{
    reflecting = true;
    refracting = refract;

    int size = 1<<reflectsize, sizelimit = min(hwtexsize, min(w, h));
    while(size > sizelimit) {
        size /= 2;
    }
    if(size!=reflectlastsize) {
        if(reflecttex) glDeleteTextures(1, &reflecttex);
        if(refracttex) glDeleteTextures(1, &refracttex);
        reflecttex = refracttex = 0;
    }
    if(!reflecttex || (waterrefract && !refracttex)) {
        if(!reflecttex) {
            glGenTextures(1, &reflecttex);
            createtexture(reflecttex, size, size, NULL, 3, false, false, GL_RGB);
        }
        if(!refracttex) {
            glGenTextures(1, &refracttex);
            createtexture(refracttex, size, size, NULL, 3, false, false, GL_RGB);
        }
        reflectlastsize = size;
    }

    extern float wsx1, wsx2, wsy1, wsy2;
    int sx = 0, sy = 0, sw = size, sh = size;
    bool scissor = reflectscissor && (wsx1 > -1 || wsy1 > -1 || wsx1 < 1 || wsy1 < 1);
    if(scissor) {
        sx = int(floor((wsx1+1)*0.5f*size));
        sy = int(floor((wsy1+1)*0.5f*size));
        sw = int(ceil((wsx2+1)*0.5f*size)) - sx;
        sh = int(ceil((wsy2+1)*0.5f*size)) - sy;
        glScissor(sx, sy, sw, sh);
        glEnable(GL_SCISSOR_TEST);
    }

    resetcubes();

    // save diff
    float oldCameraZ = camera1->origin.z;    
    camera1->origin.z = (refract ? camera1->origin.z : hf);    
    
    float oldCameraViewX = camera1->viewAngles.x;
    camera1->viewAngles.x = (refract ? 1 : -1)*(int)camera1->viewAngles.x;
    
    render_world(camera1, changelod, dynfov(), fovy, size, size);
    
    // restore diff
    camera1->origin.z = oldCameraZ;   
    camera1->viewAngles.x = oldCameraViewX; 

    setupstrips();

    if(!refract) glCullFace(GL_BACK);
    glViewport(0, 0, size, size);
    glClear(GL_DEPTH_BUFFER_BIT);

    glEnable(GL_TEXTURE_2D);

    glPushMatrix();
    if(!refract) {
        glTranslatef(0, 0, 2*hf);
        glScalef(1, 1, -1);
    }

    genclipmatrix(0, 0, -1, 0.1f*reflectclip+hf);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadMatrixf(clipmatrix.v);
    glMatrixMode(GL_MODELVIEW);

    renderstripssky();

    glPushMatrix();
    glLoadIdentity();
    glRotatef(camera1->viewAngles.x, -1, 0, 0);
    glRotatef(camera1->viewAngles.y,   0, 1, 0);
    glRotatef(90, 1, 0, 0);
    if (!refract) {
        glScalef(1, 1, -1);
    }
    glColor3f(1, 1, 1);
    glDisable(GL_FOG);
    glDepthFunc(GL_GREATER);
    if (!refracting) {
        skyfloor = max(skyfloor, hf);
    }
    g_Skybox.draw(fog*4/3);
    glDepthFunc(GL_LESS);
    glEnable(GL_FOG);
    glPopMatrix();

    setuptmu(0, "T * P x 2");

    renderstrips();
    rendermapmodels();
    renderentities();
    renderclients();

    resettmu(0);

    render_particles(-1);

    if(refract) {
        glLoadIdentity();
    }
    glMatrixMode(GL_PROJECTION);
    extern int mtwater;
    if(refract && (!mtwater || maxtmus<2)) {
        glLoadIdentity();
        glOrtho(0, 1, 0, 1, -1, 1);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4ubv(hdr.watercolor);
        glBegin(GL_TRIANGLE_STRIP);
        glVertex2f(0, 1);
        glVertex2f(1, 1);
        glVertex2f(0, 0);
        glVertex2f(1, 0);
        glEnd();
        glDisable(GL_BLEND);
        glEnable(GL_TEXTURE_2D);
        glEnable(GL_DEPTH_TEST);
    }
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    if(!refract) {
        glCullFace(GL_FRONT);
    }
    glViewport(0, 0, w, h);

    if(scissor) {
        glDisable(GL_SCISSOR_TEST);
    }

    glBindTexture(GL_TEXTURE_2D, refract ? refracttex : reflecttex);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, sx, sy, sx, sy, sw, sh);

    glDisable(GL_TEXTURE_2D);

    reflecting = refracting = false;
}

bool minimap = false, minimapdirty = true;
int minimaplastsize = 0;
GLuint minimaptex = 0;

std::vector<zone> zones;

void renderzones(float z)
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_TEXTURE_2D);
    for (size_t i = 0; i < zones.size(); i++) {
        glColor4f(((zones[i].color>>16)&0xFF)/255.0f, ((zones[i].color>>8)&0xFF)/255.0f, (zones[i].color&0xFF)/255.0f, 0.3f);
        glBegin(GL_QUADS);
        glVertex3f(zones[i].x1, zones[i].y1, z);
        glVertex3f(zones[i].x2, zones[i].y1, z);
        glVertex3f(zones[i].x2, zones[i].y2, z);
        glVertex3f(zones[i].x1, zones[i].y2, z);
        glEnd();
    }
    glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);
}

void clearminimap()
{
    minimapdirty = true;
}
COMMAND(clearminimap, "");

VARFP(minimapres, 7, 9, 10, clearminimap());
void drawminimap(int w, int h)
{
    if (!minimapdirty) {
        return;
    }

    int size = 1<<minimapres, sizelimit = min(hwtexsize, min(w, h));
    while (size > sizelimit) {
        size /= 2;
    }
    if (size!=minimaplastsize && minimaptex) {
        glDeleteTextures(1, &minimaptex);
        minimaptex = 0;
    }

    if (!minimaptex) {
        glGenTextures(1, &minimaptex);
        createtexture(minimaptex, size, size, NULL, 3, false, false, GL_RGB);
        minimaplastsize = size;
    }
    minimap = true;
    disableraytable();
    physent *oldcam = camera1;
    physent minicam;
    camera1 = &minicam;
    camera1->type = ENT_CAMERA;
    camera1->origin.x = mapdims[0] + mapdims[4]/2.0f;
    camera1->origin.y = mapdims[1] + mapdims[5]/2.0f;

    //float gdim = max(mapdims[4], mapdims[5])+2.0f; //make 1 cube smaller to give it a black edge
    float gdim = max(mapdims[4], mapdims[5]); //no border

    if (!gdim) {
        gdim = ssize/2.0f;
    }
    camera1->origin.z = mapdims[7] + 1;
    camera1->viewAngles.x = -90;
    camera1->viewAngles.y = 0;

    //float orthd = 2 + gdim/2;
    //glViewport(2, 2, size-4, size-4); // !not wsize here

    float orthd = gdim/2.0f;
    glViewport(0, 0, size, size); // !not wsize here

    glClearDepth(0.0);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT); // stencil added 2010jul22
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-orthd, orthd, -orthd, orthd, 0, (mapdims[7]-mapdims[6])+2); // depth of map +2 covered
    glScalef(1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glCullFace(GL_BACK);
    glDisable(GL_FOG);
    glEnable(GL_TEXTURE_2D);
    transplayer();
    resetcubes();
    render_world(camera1, 1.0f, 90.0f, 90.0f, size, size);

    setupstrips();
    setuptmu(0, "T * P x 2");
    glDepthFunc(GL_ALWAYS);
    renderstrips();
    glDepthFunc(GL_LESS);
    rendermapmodels();
    renderzones(mapdims[7]);
    //renderentities();// IMHO better done by radar itself, if at all
    resettmu(0);
    float hf = hdr.waterlevel-0.3f;
    renderwater(hf, 0, 0);

    //draw a black border to prevent the minimap texture edges from bleeding in radarview
    GLfloat prevLineWidth;
    glGetFloatv(GL_LINE_WIDTH, &prevLineWidth);
    glDisable(GL_BLEND);
    glColor3f(0, 0, 0);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
        glVertex3f(mapdims[0]+0.02f,            mapdims[1]+0.02f, mapdims[7]);
        glVertex3f(mapdims[0]+mapdims[4]-0.02f, mapdims[1]+0.02f, mapdims[7]);
        glVertex3f(mapdims[0]+mapdims[4]-0.02f, mapdims[1]+mapdims[5]-0.02f, mapdims[7]);
        glVertex3f(mapdims[0]+0.02f,            mapdims[1]+mapdims[5]-0.02f, mapdims[7]);
    glEnd();
    glLineWidth(prevLineWidth);
    glEnable(GL_BLEND);

    camera1 = oldcam;
    minimap = false;
    glBindTexture(GL_TEXTURE_2D, minimaptex);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, size, size);
    minimapdirty = false;
    glCullFace(GL_FRONT);
    glEnable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glViewport(0, 0, w, h);
    glClearDepth(1.0);
}

void cleanupgl()
{
    if(reflecttex) glDeleteTextures(1, &reflecttex);
    if(refracttex) glDeleteTextures(1, &refracttex);
    if(minimaptex) glDeleteTextures(1, &minimaptex);
    reflecttex = refracttex = minimaptex = 0;
    minimapdirty = true;
}

void drawzone(int *x1, int *x2, int *y1, int *y2, int *color)
{
    zone newZone;
    newZone.x1 = *x1; newZone.x2 = *x2;
    newZone.y1 = *y1; newZone.y2 = *y2;
    newZone.color = *color ? *color : 0x00FF00;
    zones.push_back(newZone);
    clearminimap();
}
COMMAND(drawzone, "iiiii");

void resetzones()
{
    zones.clear();
}
COMMAND(resetzones, "");

int xtraverts;

VARP(hudgun, 0, 1, 1);
VARP(specthudgun, 0, 1, 1);

void SetPerspectiveMatrix(float fovy, float aspect, float nearplane, float farplane)
{
    GLdouble ydist = nearplane * tan(fovy/2*RAD), xdist = ydist * aspect;
    if (player1->isspectating() && player1->spectatemode == SM_OVERVIEW) {
        int gdim = max(mapdims[4], mapdims[5]);
        if(!gdim) {
            gdim = ssize/2;
        }
        int orthd = 2 + gdim/2;
        glOrtho(-orthd, orthd, -orthd, orthd, 0, (mapdims[7]-mapdims[6])+2); // depth of map +2 covered
    }
    else {
        glFrustum(-xdist, xdist, -ydist, ydist, nearplane, farplane);
    }
}

void sethudgunperspective(bool on)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    if(on) {
        glScalef(1, 1, 0.5f); // fix hudugns colliding with map geometry
        SetPerspectiveMatrix(75.0f, aspect, 0.3f, farplane); // y fov fixed at 75 degrees
    }
    else {
        SetPerspectiveMatrix(fovy, aspect, 0.15f, farplane);
    }
    glMatrixMode(GL_MODELVIEW);
}

void drawhudgun(int w, int h, float aspect, int farplane)
{
    sethudgunperspective(true);

    if(hudgun && (specthudgun || !player1->isspectating()) && camera1->type==ENT_PLAYER) {
        playerent *p = (playerent *)camera1;
        if(p->state==CS_ALIVE) p->weaponsel->renderhudmodel();
    }
    rendermenumdl();
    sethudgunperspective(false);
}

bool outsidemap(physent *pl)
{
    if (pl->origin.x < 0 || pl->origin.x >= ssize || pl->origin.y <0 || pl->origin.y > ssize) {
        return true;
    }
    sqr *s = S((int)pl->origin.x, (int)pl->origin.y);
    return SOLID(s)
        || pl->origin.z < s->floor - (s->type==FHF ? s->vdelta/4 : 0)
        || pl->origin.z > s->ceil  + (s->type==CHF ? s->vdelta/4 : 0);
}

float cursordepth = 0.9f;
Matrix4 projmatrix, mvpmatrix, invmvmatrix, invmvpmatrix;
vec3_t worldpos;//, camdir, camup, camright;

void readmatrices()
{
    glGetFloatv(GL_PROJECTION_MATRIX, projmatrix.v);

    mvpmatrix = (projmatrix * g_Camera3D.getViewMatrix());
    invmvmatrix.invert(g_Camera3D.getViewMatrix());
    invmvpmatrix.invert(mvpmatrix);
}

// stupid function to cater for stupid ATI linux drivers that return incorrect depth values
float depthcorrect(float d)
{
    return (d<=1/256.0f) ? d*256 : d;
}

// find out the 3d target of the crosshair in the world easily and very acurately.
// sadly many very old cards and drivers appear to fuck up on glReadPixels() and give false
// coordinates, making shooting and such impossible.
// also hits map entities which is unwanted.
// could be replaced by a more acurate version of monster.cpp los() if needed
void readdepth(int w, int h, vec3_t& pos)
{
    glReadPixels(w/2, h/2, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &cursordepth);
    vec3_t screen(0, 0, depthcorrect(cursordepth)*2 - 1);
    vec4 world;
    invmvpmatrix.transform(screen, world);
    pos = vec(world.x, world.y, world.z).div(world.w);
}

void gl_drawframe(int w, int h, float changelod, float curfps)
{
    dodynlights();
    drawminimap(w, h);

    recomputecamera();

    aspect = float(w)/h;
    fovy = 2*atan2(tan(float(dynfov())/2*RAD), aspect)/RAD;

    float hf = hdr.waterlevel-0.3f;
    bool underwater = camera1->origin.z<hf;

    glFogi(GL_FOG_START, (fog+64)/8);
    glFogi(GL_FOG_END, fog);
    float fogc[4] = { (fogcolour>>16)/256.0f, ((fogcolour>>8)&255)/256.0f, (fogcolour&255)/256.0f, 1.0f },
          wfogc[4] = { hdr.watercolor[0]/255.0f, hdr.watercolor[1]/255.0f, hdr.watercolor[2]/255.0f, 1.0f };
    glFogfv(GL_FOG_COLOR, fogc);
    glClearColor(fogc[0], fogc[1], fogc[2], 1.0f);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    if(underwater) {
        fovy += sinf(lastmillis/1000.0f)*2.0f;
        aspect += sinf(lastmillis/1000.0f+PI)*0.1f;
        glFogfv(GL_FOG_COLOR, wfogc);
        glFogi(GL_FOG_START, 0);
        glFogi(GL_FOG_END, (fog+96)/8);
    }

    farplane = fog*5/2;
    SetPerspectiveMatrix(fovy, aspect, 0.15f, farplane);
    glMatrixMode(GL_MODELVIEW);

    transplayer();
    readmatrices();

    if (!underwater && waterreflect) {
        extern int wx1;
        if (wx1 >= 0) {
            if(reflectscissor) calcwaterscissor();
            drawreflection(hf, w, h, changelod, false);
            if(waterrefract) drawreflection(hf, w, h, changelod, true);
        }
    }

    if(stencilshadow && hasstencil && stencilbits >= 8) glClearStencil((hasSTS || hasST2) && !hasSTW ? 128 : 0);
    glClear((outsidemap(camera1) ? GL_COLOR_BUFFER_BIT : 0) | GL_DEPTH_BUFFER_BIT | (stencilshadow && hasstencil && stencilbits >= 8 ? GL_STENCIL_BUFFER_BIT : 0));

    glEnable(GL_TEXTURE_2D);

    resetcubes();

    render_world(camera1, changelod, dynfov(), fovy, w, h);

    setupstrips();

    renderstripssky();

    glLoadIdentity();
    glRotatef(camera1->viewAngles.x, -1, 0, 0);
    glRotatef(camera1->viewAngles.y,   0, 1, 0);
    glRotatef(90, 1, 0, 0);
    glColor3f(1, 1, 1);
    glDisable(GL_FOG);
    glDepthFunc(GL_GREATER);
    g_Skybox.draw(fog*4/3);
    glDepthFunc(GL_LESS);
    fixresizedscreen();
    glEnable(GL_FOG);

    transplayer();

    setuptmu(0, "T * P x 2");

    renderstrips();

    xtraverts = 0;

    g_ModelRender.startModelBatches();
    rendermapmodels();
    g_ModelRender.endModelBatches();

    if (stencilshadow && hasstencil && stencilbits >= 8) {
        drawstencilshadows();
    }

    g_ModelRender.startModelBatches();
    renderentities();
    g_ModelRender.endModelBatches();

    readdepth(w, h, worldpos);

    g_ModelRender.startModelBatches();
    renderclients();
    g_ModelRender.endModelBatches();

    g_ModelRender.startModelBatches();
    renderbounceents();
    g_ModelRender.endModelBatches();

    // Added by Rick: Need todo here because of drawing the waypoints
    WaypointClass.Think();
    // end add

    drawhudgun(w, h, aspect, farplane);

    resettmu(0);

    glDisable(GL_CULL_FACE);

    render_particles(curtime, PT_DECAL_MASK);

    int nquads = renderwater(hf, !waterreflect || underwater ? 0 : reflecttex, !waterreflect || !waterrefract || underwater ? 0 : refracttex);

    render_particles(curtime, ~PT_DECAL_MASK);

    glDisable(GL_FOG);
    glDisable(GL_TEXTURE_2D);

    if(editmode) {
        if(cursordepth==1.0f) worldpos = camera1->origin;
        enablepolygonoffset(GL_POLYGON_OFFSET_LINE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glDepthMask(GL_FALSE);
        cursorupdate();
        glDepthMask(GL_TRUE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        disablepolygonoffset(GL_POLYGON_OFFSET_LINE, false);
    }

    extern vector<vertex> verts;
    gl_drawhud(w, h, (int)round(curfps), nquads, verts.length(), underwater);

    glEnable(GL_CULL_FACE);
    glEnable(GL_FOG);

    undodynlights();
}

/*
* ==========
* render pass
* ==========
*/
VARP(popdeadplayers, 0, 0, 1);

void loadskin(const char *dir, const char *altdir, Texture *&skin) // model skin sharing
{
    #define ifnoload if((skin = g_TextureMgr.load(path))==notexture)
    defformatstring(path)("bin_unix/data/packages/models/%s/skin.jpg", dir);
    ifnoload
    {
        strcpy(path+strlen(path)-3, "png");
        ifnoload
        {
            formatstring(path)("bin_unix/data/packages/models/%s/skin.jpg", altdir);
            ifnoload
            {
                strcpy(path+strlen(path)-3, "png");
                ifnoload return;
            }
        }
    }
}

void preload_playermodels()
{
    Model* playermdl = LoadModel("playermodels");
    if(dynshadow && playermdl) {
        playermdl->genshadows(8.0f, 4.0f);
    }
    for (int i = 0; i < NUMGUNS; i++) {
        if (i==GUN_CPISTOL) {
            continue; //RR 18/12/12 - Remove when cpistol is added.
        }
        defformatstring(widn)("modmdlvwep%d", i);
        defformatstring(vwep)("weapons/%s/world", identexists(widn)?getalias(widn):guns[i].modelname);
        Model* vwepmdl = LoadModel(vwep);
        if(dynshadow && vwepmdl) {
            vwepmdl->genshadows(8.0f, 4.0f);
        }
    }
}

void preload_entmodels()
{
    string buf;

    extern const char *entmdlnames[];
    loopi(I_AKIMBO-I_CLIPS+1)
    {
        strcpy(buf, "pickups/");

        defformatstring(widn)("modmdlpickup%d", i-3);

        if (identexists(widn))
        strcat(buf, getalias(widn));
        else
        strcat(buf, entmdlnames[i]);

        Model* mdl = LoadModel(buf);

        if(dynshadow && mdl) mdl->genshadows(8.0f, 2.0f);
    }
    static const char *bouncemdlnames[] = { "misc/gib01", "misc/gib02", "misc/gib03", "weapons/grenade/static" };
    loopi(sizeof(bouncemdlnames)/sizeof(bouncemdlnames[0]))
    {
        Model* mdl = NULL;
        defformatstring(widn)("modmdlbounce%d", i);

        if (identexists(widn))
        mdl = LoadModel(getalias(widn));
        else
        mdl = LoadModel(bouncemdlnames[i]);

        if(dynshadow && mdl) mdl->genshadows(8.0f, 2.0f);
    }
}

void preload_mapmodels(bool trydl)
{
    loopv(ents) {
        entity &e = ents[i];
        if (e.type!=MAPMODEL || g_ModelMgr.getModelByIndex(e.attr2) == nullptr) {
            continue;
        }
        LoadModel(NULL, e.attr2, trydl);
        if(e.attr4) {
            g_TextureMgr.getDelayedLoadTexture(e.attr4);
        }
    }
}

inline void renderhboxpart(playerent *d, vec top, vec bottom, vec up)
{
    if(d->state==CS_ALIVE && d->head.x >= 0)
    {
        glBegin(GL_LINE_LOOP);
        loopi(8)
        {
            vec pos(g_Camera3D.getRight());
            pos.rotate(2*M_PI*i/8.0f, g_Camera3D.getDirection()).mul(HEADSIZE).add(d->head);
            glVertex3fv(&pos.x);
        }
        glEnd();

        glBegin(GL_LINES);
        glVertex3fv(&bottom.x);
        glVertex3fv(&d->head.x);
        glEnd();
    }

    vec spoke;
    spoke.orthogonal(up);
    spoke.normalize().mul(d->radius);

    glBegin(GL_LINE_LOOP);
    loopi(8)
    {
        vec pos(spoke);
        pos.rotate(2*M_PI*i/8.0f, up).add(top);
        glVertex3fv(&pos.x);
    }
    glEnd();
    glBegin(GL_LINE_LOOP);
    loopi(8)
    {
        vec pos(spoke);
        pos.rotate(2*M_PI*i/8.0f, up).add(bottom);
        glVertex3fv(&pos.x);
    }
    glEnd();
    glBegin(GL_LINES);
    loopi(8)
    {
        vec pos(spoke);
        pos.rotate(2*M_PI*i/8.0f, up).add(bottom);
        glVertex3fv(&pos.x);
        pos.sub(bottom).add(top);
        glVertex3fv(&pos.x);
    }
    glEnd();
}

void renderclient(playerent *d, const char *mdlname, const char *vwepname, int tex)
{
    // int varseed = (int)(size_t)d;
    int anim = ANIM_IDLE|ANIM_LOOP;
    float speed = 0.0;
    Vector3 o(d->origin);
    o.z -= d->eyeheight;
    int basetime = -((int)(size_t)d&0xFFF);
    if(d->state==CS_DEAD)
    {
        if(d==player1 && d->allowmove()) return;
        loopv(bounceents) if(bounceents[i]->bouncetype==BT_GIB && bounceents[i]->owner==d) return;
        d->viewAngles.x = 0.1f;
        anim = ANIM_DEATH;
        // varseed += d->lastpain;
        basetime = d->lastpain;
        int t = lastmillis-d->lastpain;
        if(t<0 || t>20000) return;
        if(t>2000)
        {
            anim = ANIM_LYING_DEAD|ANIM_NOINTERP|ANIM_LOOP;
            basetime += 2000;
            t -= 2000;
            o.z -= t*t/10000000000.0f*t;
        }
    }
    else if(d->state==CS_EDITING)                   { anim = ANIM_JUMP|ANIM_END; }
    else if(d->state==CS_LAGGED)                    { anim = ANIM_SALUTE|ANIM_LOOP|ANIM_TRANSLUCENT; }
    else if(lastmillis-d->lastpain<300)             { anim = d->crouching ? ANIM_CROUCH_PAIN : ANIM_PAIN; speed = 300.0f/4; /*varseed += d->lastpain;*/ basetime = d->lastpain; }
//     else if(!d->onfloor && d->timeinair>50)         { anim = ANIM_JUMP|ANIM_END; }
    else if(!d->onfloor && d->timeinair>50)         { anim = (d->crouching ? ANIM_CROUCH_WALK : ANIM_JUMP)|ANIM_END; }
    else if(d->weaponsel==d->lastattackweapon && lastmillis-d->lastaction<300 && d->lastpain < d->lastaction) { anim = d->crouching ? ANIM_CROUCH_ATTACK : ANIM_ATTACK; speed = 300.0f/8; basetime = d->lastaction; }
    else if(!d->move && !d->strafe)                 { anim = (d->crouching ? ANIM_CROUCH_IDLE : ANIM_IDLE)|ANIM_LOOP; }
    else                                            { anim = (d->crouching ? ANIM_CROUCH_WALK : ANIM_RUN)|ANIM_LOOP; speed = 1860/d->maxspeed; }
    if(d->move < 0) anim |= ANIM_REVERSE;
    modelattach a[3];
    int numattach = 0;
    if(vwepname)
    {
        a[numattach].name = vwepname;
        a[numattach].tag = "tag_weapon";
        numattach++;
    }

    if(!stenciling && !reflecting && !refracting)
    {
        if(d->weaponsel==d->lastattackweapon && lastmillis-d->lastaction < d->weaponsel->flashtime())
            anim |= ANIM_PARTICLE;
        if(d != player1 && d->state==CS_ALIVE)
        {
            d->head = vec(-1, -1, -1);
            a[numattach].tag = "tag_head";
            a[numattach].pos = &d->head;
            numattach++;
        }
    }
    if(player1->isspectating() && d->clientnum == player1->followplayercn && player1->spectatemode == SM_FOLLOW3RD_TRANSPARENT)
    {
        anim |= ANIM_TRANSLUCENT; // see through followed player
        if(stenciling) return;
    }
    g_ModelRender.renderModel(mdlname, anim|ANIM_DYNALLOC, tex, 1.5f, o, d->viewAngles.y+90, d->viewAngles.x/4, speed, basetime, d, a);
    if(!stenciling && !reflecting && !refracting)
    {
        if(isteam(player1->team, d->team)) renderaboveheadicon(d);
    }
}

VARP(teamdisplaymode, 0, 1, 2);

#define SKINBASE "bin_unix/data/packages/models/playermodels"
VARP(hidecustomskins, 0, 0, 2);
static vector<char*> playerskinlist;

const char *getclientskin(const char *name, const char *suf)
{
    static string tmp;
    int suflen = (int)strlen(suf), namelen = (int)strlen(name);
    const char *s, *r = NULL;
    loopv(playerskinlist)
    {
        s = playerskinlist[i];
        int sl = (int)strlen(s) - suflen;
        if(sl > 0 && !strcmp(s + sl, suf))
        {
            if(namelen == sl && !strncmp(name, s, namelen)) return s; // exact match
            if(s[sl - 1] == '_')
            {
                copystring(tmp, s);
                tmp[sl - 1] = '\0';
                if(strstr(name, tmp)) r = s; // partial match
            }
        }
    }
    return r;
}

void updateclientname(playerent *d)
{
    static bool gotlist = false;
    if(!gotlist) listfiles(SKINBASE "/custom", "jpg", playerskinlist);
    gotlist = true;
    if(!d || !playerskinlist.length()) return;
    d->skin_noteam = getclientskin(d->name, "_ffa");
    d->skin_cla = getclientskin(d->name, "_cla");
    d->skin_rvsf = getclientskin(d->name, "_rvsf");
}

void renderclient(playerent *d)
{
    if(!d) return;
    int team = team_base(d->team);
    const char *cs = NULL, *skinbase = SKINBASE, *teamname = team_basestring(team);
    int skinid = 1 + d->skin();
    string skin;
    if(hidecustomskins == 0 || (hidecustomskins == 1 && !m_teammode))
    {
        cs = team ? d->skin_rvsf : d->skin_cla;
        if(!m_teammode && d->skin_noteam) cs = d->skin_noteam;
    }
    if(cs)
        formatstring(skin)("%s/custom/%s.jpg", skinbase, cs);
    else
    {
        if(!m_teammode || !teamdisplaymode) formatstring(skin)("%s/%s/%02i.jpg", skinbase, teamname, skinid);
        else switch(teamdisplaymode)
        {
            case 1: formatstring(skin)("%s/%s/%02i_%svest.jpg", skinbase, teamname, skinid, team ? "blue" : "red"); break;
            case 2: default: formatstring(skin)("%s/%s/%s.jpg", skinbase, teamname, team ? "blue" : "red"); break;
        }
    }
    string vwep;
    defformatstring(widn)("modmdlvwep%d", d->weaponsel->type);
    if(d->weaponsel) formatstring(vwep)("weapons/%s/world", identexists(widn)?getalias(widn):d->weaponsel->m_pInfo->modelname);
    else vwep[0] = 0;
    renderclient(d, "playermodels", vwep[0] ? vwep : NULL, -(int)g_TextureMgr.load(skin)->getId());
}

void renderclients()
{
    playerent *d;
    loopv(players) if((d = players[i]) && d->state!=CS_SPAWNING && d->state!=CS_SPECTATE && (!player1->isspectating() || player1->spectatemode != SM_FOLLOW1ST || player1->followplayercn != i)) renderclient(d);
    if(player1->state==CS_DEAD || (reflecting && !refracting)) renderclient(player1);
}
