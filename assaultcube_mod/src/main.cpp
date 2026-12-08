// main.cpp: initialisation & main loop
#include "cube.h"

// client
#include "engine/client/Client.h"
#include "engine/client/clientgame.h"
#include "engine/client/Window.h"

// server
#include "engine/server/ServerBrowser.h"

// renderer
#include "engine/renderer/api/gl/VertexBuffer.h"
#include "engine/renderer/api/gl/VertexArray.h"
#include "engine/renderer/api/gl/IndexBuffer.h"
#include "engine/renderer/api/gl/Shader.h"
#include "engine/renderer/api/gl/Texture.h"
#include "engine/renderer/render2D/Renderer2D.h"
#include "engine/renderer/render_text.h"

#include "engine/renderer/render3D/ShadowRender.h"
#include "engine/renderer/render3D/ModelRender.h"

#include "engine/renderer/render_text.h"
#include "engine/renderer/render_hud.h"
#include "engine/renderer/render_particles.h"
#include "engine/renderer/rendergl.h"
#include "engine/renderer/world_ocull.h"

// sound
#include "engine/sound/Sound.h"

//
#include "engine/physics.h"
// #include "engine/world/WorldEditing.h"
#include "engine/docs.h"
#include "engine/menus.h"
#include "engine/scoreboard.h"
#include "engine/hudgun.h"

VARP(compatibilitymode, 0, 1, 1); // FIXME : find a better place to put this ?

void LoadAllDefaultMaterials()
{
    Shader* pDefaultShader0 = g_ShaderMgr.load("bin_unix/data/shaders/gl_default2d.vert", "bin_unix/data/shaders/gl_default2d.frag", "default");
    // Shader* pSpriteShader0 = g_ShaderMgr.load("bin_unix/data/shaders/gl_sprite.vert", "bin_unix/data/shaders/gl_sprite.frag", "gl_sprite");

    Material spariteMaterial0;
    spariteMaterial0.setColour(Vector4(1.0f, 0.0f, 1.0f, 1.0f));
    spariteMaterial0.setShader(pDefaultShader0);

    Material spariteMaterial1;
    spariteMaterial1.setColour(Vector4(1.0f, 0.0f, 1.0f, 1.0f));
    spariteMaterial1.setShader(pDefaultShader0);
    
    // renderer notexture material
    spariteMaterial0.setName("notexture");
    notexture = noworldtexture = g_TextureMgr.load("packages/misc/notexture.jpg");
    spariteMaterial0.setTexture(notexture);
    g_MaterialMgr.addMaterial(spariteMaterial0);

    // hud item icons
    spariteMaterial0.setName("items");
    spariteMaterial0.setTexture(g_TextureMgr.load("packages/misc/items.png", 4));
    g_MaterialMgr.addMaterial(spariteMaterial0);

    // hud radar icons
    spariteMaterial0.setName("radaricons");
    spariteMaterial0.setTexture(g_TextureMgr.load("packages/misc/radaricons.png", 3));
    g_MaterialMgr.addMaterial(spariteMaterial0);

    // hud voteicons icons
    spariteMaterial0.setName("voteicons");
    spariteMaterial0.setTexture(g_TextureMgr.load("packages/misc/voteicons.png", 3));
    g_MaterialMgr.addMaterial(spariteMaterial0);

    // hud scope texture
    spariteMaterial1.setName("sniperscope");
    spariteMaterial1.setTexture(g_TextureMgr.load("packages/misc/scope.png", 3));
    g_MaterialMgr.addMaterial(spariteMaterial1);
}

#define initlog(s) clientlogf("init: " s)
int main(int argc, char **argv)
{
    pushscontext(IEXC_CFG);
    initing = INIT_RESET;

    sethomedir("bin_unix/data");
    execfile((char *)"config/init.cfg");
    restoredinits = true;
    i18nmanager i18n("AC", path("packages/locale", true));

#if defined(NATIVE_SERVER)
    bool dedicated = true;
#else 
    bool dedicated = false;
#endif
    const char* initmap = rndmapname();
    initing = NOT_INITING;

    initlog("net");
    if (enet_initialize() < 0) {
        fatal("Unable to initialise network module");
    }

    if (!dedicated) {
        initclient();
    }

    // FIXME the server executed in this way does not catch the SIGTERM or ^C
    initserver(dedicated, argc, argv); // never returns if dedicated

    initlog("world");
    empty_world(7, true);

    initlog("window: sdl");
    windowInfo_s winfo;
    winfo.bFullScreen = false;
    winfo.iWidth = scr_w;
    winfo.iHeight = scr_h;
    winfo.iColourBits = colorbits;
    winfo.iDepthBits = depthbits;
    winfo.iFSAA = fsaa;
    winfo.iSDLFlags = SDL_WINDOW_RESIZABLE;
    winfo.iStencilBits = stencilbits;
    winfo.iVSync = vsync;
    winfo.title = "Cube: Assault Cube";
    if (g_client.window.create(winfo) == false) {
        printf("failed to create sdl window!\n");
        return -1;
    }

    g_client.window.getWinEventHandler().registerRecver(&g_client.input);

    initlog("renderer: gl");
    gl_init(winfo);
    LoadAllDefaultMaterials();

    nomodel = LoadModel("misc/gib01", -1); // FIXME: need actual placeholder model
    if (!nomodel) {
        fatal("could not find core models");
    }

    initlog("console");
    per_idents = false;
    // Main font file, all other font files execute from here.
    if (!execfile("config/font.cfg")) {
        fatal("cannot find default font definitions");
    }
    // Check these 2 standard fonts have been executed.
    if (!setfont("mono")) {
        fatal("no mono font specified");
    }
    if (!setfont("default")) {
        fatal("no default font specified");
    }

    loadingscreen();

    particleinit();

    initlog("sound");
    audiomgr.initsound();

    initlog("cfg");
    extern void *scoremenu, *servmenu, *searchmenu, *serverinfomenu, *kickmenu, *banmenu, *forceteammenu, *giveadminmenu, *applymenu;
    scoremenu = addmenu("score", "columns", false, renderscores, NULL, false, true);
    servmenu = addmenu("server", NULL, true, refreshservers, serverskey);
    searchmenu = addmenu("search", NULL, true, refreshservers, serverskey);
    serverinfomenu = addmenu("serverinfo", NULL, true, refreshservers, serverinfokey);
    kickmenu = addmenu("kick player", NULL, true, refreshsopmenu);
    banmenu = addmenu("ban player", NULL, true, refreshsopmenu);
    forceteammenu = addmenu("force team", NULL, true, refreshsopmenu);
    giveadminmenu = addmenu("give admin", NULL, true, refreshsopmenu);
    // docmenu = addmenu("reference", NULL, true, renderdocmenu);
    applymenu = addmenu("apply", "apply changes now?", true, refreshapplymenu);

    exec("config/scontext.cfg");
    exec("config/locale.cfg");
    exec("config/keymap.cfg");
    exec("config/menus.cfg");
    exec("config/scripts.cfg");
    exec("config/prefabs.cfg");
    exec("config/sounds.cfg");
    exec("config/securemaps.cfg");
    exec("config/admin.cfg");
    execfile("config/servers.cfg");
    per_idents = true;

    static char resdata[] = {112, 97, 99, 107, 97, 103, 101, 115, 47, 116, 101, 120, 116, 117, 114, 101, 115, 47, 107, 117, 114, 116, 47, 107, 108, 105, 116, 101, 50, 46, 106, 112, 103, 0};
    stream *f = opengzfile(resdata, "rb");
    if (f) {
        int n = f->getlil<int>();
        for (int i = 0; i < n; i++) {
            string s;
            f->read(s, sizeof(string));
            enet_uint32 c = f->getlil<enet_uint32>();
            setresdata(s, c);
        }
        delete f;
    }

    initing = INIT_LOAD;
    if (!execfile("config/saved.cfg")) {
        exec("config/defaults.cfg");
        firstrun = true;
    }
    if (identexists("afterinit")) {
        execute("afterinit");
    }
    if (compatibilitymode) {
        per_idents = false;
        exec("config/compatibility.cfg"); // exec after saved.cfg to get "compatibilitymode", but before user scripts..
        per_idents = true;
    }
    execfile("config/autoexec.cfg");
    execfile("config/auth.cfg");
    execute("addallfavcatmenus"); // exec here, to add all categories (including those defined in autoexec.cfg)
    initing = NOT_INITING;
    uniformtexres = !hirestextures;

    initlog("models");
    preload_playermodels();
    preload_hudguns();
    preload_entmodels();

    initlog("localconnect");
    extern string clientmap;
    copystring(clientmap, initmap); // ac_complex for 1.0, ac_shine for 1.1, ..
    localconnect();

    initlog("mainloop");

    // setup input
    g_client.input.lockInput(true);
    g_client.input.showCursor(false);

    inmainloop = true;
    // g_TextureMgr.m_mloutput = true;

    Sprite HudTestSprite;
    HudTestSprite.setMaterial(g_MaterialMgr.getMaterial("white"));
    HudTestSprite.addRect(10.0f, 10.0f, 100.0f, 100.0f, Vector4(1.0f, 0.0f, 0.0f, 1.0f));
    HudTestSprite.addRect(20.0f, 20.0f, 80.0f, 80.0f, Vector4(0.0f, 1.0f, 0.0f, 1.0f));
    HudTestSprite.addRect(30.0f, 30.0f, 60.0f, 60.0f, Vector4(0.0f, 0.0f, 1.0f, 1.0f));
    HudTestSprite.addTriangle(30.0f, 30.0f, 60.0f, 60.0f, Vector4(1.0f, 0.0f, 1.0f, 1.0f));

    // extern vector<keym> keyms;
    // for (int i = 0; i < keyms.length(); i++) {
    //     // printf("name: %s, code: %d, action = %s, action2 = %s\n", keyms[i].name, keyms[i].code, keyms[i].actions[0], keyms[i].actions[1]);
    //     printf("name: %s, action1: %s, action3: %s\n", keyms[i].name, keyms[i].actions[0], keyms[i].actions[2]);
    // }

    extern Renderer2D g_Render2d;;

    g_FontMgr.load("bin_unix/data/config/defaultfont.scr");

    font* defaultFont = g_FontMgr.getFont("defaultfont");

    std::string TestText1 = "AssaultCube: Engine Upgrade!";
    int TestText1Width = GetTextWidth(TestText1, defaultFont);

    while (!g_client.window.shouldClose()) {
        g_client.window.update();

        // static int frames = 0;
        static float fps = 10.0f;
        int millis = SDL_GetTicks() - clockrealbase;
        if (clockfix) {
            millis = int(millis * (double(clockerror) / 1000000));
        }
        millis += clockvirtbase;
        if (millis < totalmillis) {
            millis = totalmillis;
        }
        limitfps(millis, totalmillis);
        int elapsed = millis - totalmillis;
        if (multiplayer(false)) {
            curtime = elapsed;
        }
        else {
            static int timeerr = 0;
            int scaledtime = elapsed * gamespeed + timeerr;
            curtime = scaledtime / 100;
            timeerr = scaledtime % 100;
            if (nextmillis && watchingdemo) {
                curtime += nextmillis;
                nextmillis = 0;
            }
            if (paused) {
                curtime = 0;
            }
        }
        lastmillis += curtime;
        totalmillis = millis;

        if (lastmillis) {
            updateworld(curtime, lastmillis);
        }

        serverslice(0);

        if (elapsed) {
            fps = (float)g_client.window.getFrames(); // avoid DIV-by-0
        }
        // frames++;

        audiomgr.updateaudio();

        computeraytable(camera1->origin.x, camera1->origin.y, dynfov());

        if (!minimized) {
            float clod = (fps < lowfps ? fps / lowfps : (fps > highfps ? fps / highfps : 1.0f));
            gl_drawframe(winfo.iWidth, winfo.iHeight, clod, fps);
        }

        // SubmitRectCMD(200.0f, 10.0f, 100.0f, 100.0f, 0.0f, Vector4(1.0f, 1.0f, 1.0f, 1.0f), g_MaterialMgr.getMaterial("default"));

        SubmitTextRectCMD("This is a test draw string!", TestText1Width * 0.4f, 0.0f, 0.4f, 0.4f, Vector4(1.0f, 0.0f, 1.0f, 1.0f), defaultFont);
        SubmitTextRectCMD("AssaultCube: Engine Upgrade!", 0.0f, (GetTextHeight(defaultFont) * 0.4f), 0.4f, 0.4f, Vector4(1.0f, 0.0f, 1.0f, 1.0f), defaultFont);


        g_Render2d.begin();
        // g_Render2d.submitMesh(HudTestSprite.getMesh(), g_MaterialMgr.getMaterial("white"));
        // g_Render2d.submitMesh(HudTestSprite.getMesh(), pSpriteMaterial1);
        SubmitRectCMD(200.0f, 10.0f, 100.0f, 100.0f, 0.0f, Vector4(1.0f, 0.0f, 1.0f, 1.0f), g_MaterialMgr.getMaterial("white"));
        // SubmitRectCMD(200.0f, 10.0f, 100.0f, 100.0f, 0.0f, Vector4(1.0f, 0.0f, 1.0f, 1.0f), pSpriteMaterial1);
        // SubmitRectCMD(200.0f, 110.0f, 100.0f, 100.0f, 0.0f, Vector4(0.0f, 1.0f, 1.0f, 1.0f), pSpriteMaterial1);
        // SubmitRectCMD(200.0f, 210.0f, 100.0f, 100.0f, 0.0f, Vector4(1.0f, 1.0f, 0.0f, 1.0f), pSpriteMaterial1);
        g_Render2d.end();
        g_Render2d.flush();

        
        g_client.window.swapBuffers();
    }
    
    g_TextureMgr.shutdown();
    g_MaterialMgr.shutdown();

    quit();
    // g_client.window.destroy();
    return EXIT_SUCCESS;
}

VAR(version, 1, AC_VERSION, 0);
VAR(protocol, 1, PROTOCOL_VERSION, 0);