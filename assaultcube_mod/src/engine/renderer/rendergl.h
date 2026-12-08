#ifndef RENDERGL_H
#define RENDERGL_H
#include "cube.h"
#include "world/World.h"
#include "client/Window.h"

enum class RendererBackend_t : char {
    GL_LEGACY,
    GL_MODERN,
    // GL_VULKAN,
};
extern RendererBackend_t g_RenderBackend;

extern bool hasTE, hasMT, hasMDA, hasDRE, hasstencil, hasST2, hasSTW, hasSTS, hasAF;
extern float cursordepth;
extern Matrix4 projmatrix, mvpmatrix, invmvmatrix, invmvpmatrix;
extern Vector3 worldpos;
extern Matrix4 clipmatrix;

void resetcamera();

bool gl_init(const windowInfo_s& winfo);
void cleangl();

void SubmitRectCMD(float x, float y, float w, float h, float rot_noradians, const Vector4& tint, class Material* material);
void SubmitRectIconCMD(float x, float y, float s, float tx, float ty, float tsx, float tsy, const Vector4& tint, Material* material);
void SubmitTextRectCMD(const std::string& text, float x, float y, float scaleX, float scaleY, const Vector4& tint, struct font* ffont);

void enablepolygonoffset(GLenum type);
void disablepolygonoffset(GLenum type, bool restore = true);
void line(int x1, int y1, float z1, int x2, int y2, float z2);
void line(int x1, int y1, int x2, int y2, Vector4* c = NULL);
void box(block &b, float z1, float z2, float z3, float z4);
void dot(int x, int y, float z);
void linestyle(float width, int r, int g, int b);
void blendbox(int x1, int y1, int x2, int y2, bool border, int tex = -1, Vector4* c = NULL);
void quad(GLuint tex, float x, float y, float s, float tx, float ty, float tsx, float tsy = 0);
void quad(GLuint tex, Vector3& c1, Vector3& c2, float tx, float ty, float tsx, float tsy);
void circle(GLuint tex, float x, float y, float r, float tx, float ty, float tr, int subdiv = 32);
void SetPerspectiveMatrix(float fovy, float aspect, float nearplane, float farplane);
void sethudgunperspective(bool on);
void gl_drawframe(int w, int h, float changelod, float curfps);
void clearminimap();
void resetzones();
void rendercursor(int x, int y, int w);
void renderaboveheadicon(playerent *p);
void drawscope(bool preload = false);
float dynfov();
void damageblend(int n);

enum
{
    CROSSHAIR_DEFAULT = 0,
    CROSSHAIR_TEAMMATE,
    CROSSHAIR_SCOPE,
    CROSSHAIR_KNIFE,
    CROSSHAIR_PISTOL,
    CROSSHAIR_CARBINE,
    CROSSHAIR_SHOTGUN,
    CROSSHAIR_SMG,
    CROSSHAIR_SNIPER,
    CROSSHAIR_AR,
    CROSSHAIR_CPISTOL,
    CROSSHAIR_GRENADES,
    CROSSHAIR_AKIMBO,
    CROSSHAIR_NUM,
};

void drawcrosshair(playerent *p, int n, Vector4* c = NULL, float size = -1.0f);

/*
* ==========
* render pass
* ==========
*/
static const int dbgmbatch = 0;
extern int popdeadplayers;
extern int teamdisplaymode;
#define SKINBASE "bin_unix/data/packages/models/playermodels"

void loadskin(const char *dir, const char *altdir, Texture *&skin); // model skin sharing
void preload_playermodels();
void preload_entmodels();
void preload_mapmodels(bool trydl = false);
inline void renderhboxpart(playerent *d, vec top, vec bottom, vec up);
void renderclient(playerent *d, const char *mdlname, const char *vwepname, int tex);
const char *getclientskin(const char *name, const char *suf);
void updateclientname(playerent *d);
void renderclient(playerent *d);
void renderclients();
void updateclientname(playerent *d);
void renderclient(playerent *d);
void renderclients();

#endif