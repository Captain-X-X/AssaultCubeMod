#ifndef MENUS_H
#define MENUS_H
#include "pch.h"
#include "cube.h"
#include "renderer/render_text.h"

extern bool needscoresreorder;

void rendermenu();
bool menuvisible();
void menureset(void *menu);
void menumanual(void *menu, char *text, char *action = NULL, Vector4* bgcolor = NULL, const char *desc = NULL);
void menuimagemanual(void *menu, const char *filename1, const char *filename2, char *text, char *action = NULL, Vector4* bgcolor = NULL, const char *desc = NULL);
void menutitle(void *menu, const char *title = NULL);
void menuheader(void *menu, char *header = NULL, char *footer = NULL);
// bool menukey(int code, bool isdown, int unicode, SDL_Keymod mod = KMOD_NONE);
void *addmenu(const char *name, const char *title = NULL, bool allowinput = true, void (__cdecl *refreshfunc)(void *, bool) = NULL, bool (__cdecl *keyfunc)(void *, int, bool, int) = NULL, bool hotkeys = false, bool forwardkeys = false);
void rendermenumdl();
void menuset(void *m, bool save = true);
void menuselect(void *menu, int sel);
void showmenu(const char *name, bool top = true);
void closemenu(const char *name);
void addchange(const char *desc, int type);
void clearchanges(int type);
void refreshapplymenu(void *menu, bool init);

/*
* ==========
*
* ==========
*/
class MenuOption
{
public:
    struct gmenu *parent;
    Vector4* bgcolor;

public:
    MenuOption(gmenu *parent, Vector4* bgcolor, int type) : parent(parent), bgcolor(bgcolor), type(type) {}
    virtual ~MenuOption() {}

    virtual void render(int x, int y, int w);
    virtual int width() = 0;
    virtual void select() {}
    virtual void focus(bool on) { }
    virtual void key(int code, bool isdown, int unicode) { }
    virtual void init() {}
    virtual const char *getdesc() { return NULL; }
    virtual const char *gettext() { return NULL; }
    virtual const char *getaction() { return NULL; }
    bool isselection();
    void renderbg(int x, int y, int w, Vector4* c);
    static Vector4 gray, white, whitepulse;
    int type;

    enum { TYPE_TEXTINPUT, TYPE_KEYINPUT, TYPE_CHECKBOX, TYPE_MANUAL, TYPE_SLIDER };
};

/*
* ==========
*
* ==========
*/
struct mitemmanual : public MenuOption
{
    const char *text, *action, *hoveraction, *desc;

    mitemmanual(gmenu *parent, char *text, char *action, char *hoveraction, Vector4* bgcolor, const char *desc);
    
    virtual int width();
    virtual void render(int x, int y, int w);
    virtual void focus(bool on);
    virtual void select();
    virtual const char *getdesc();
    virtual const char *gettext();
    virtual const char *getaction();
};

/*
* ==========
*
* ==========
*/
struct mitemtext : mitemmanual
{
    mitemtext(gmenu *parent, char *text, char *action, char *hoveraction, Vector4* bgcolor, const char *desc = NULL);
    virtual ~mitemtext();
};

/*
* ==========
*
* ==========
*/
struct mitemtextvar : mitemmanual
{
    string dtext;
    const char *textexp;
    mitemtextvar(gmenu *parent, const char *evalp, char *action, char *hoveraction);
    virtual ~mitemtextvar();

    virtual void init();
};

/*
* ==========
*
* ==========
*/
struct mitemimagemanual : mitemmanual
{
    const char *filename;
    Texture *image;
    font *altfont;

    mitemimagemanual(gmenu *parent, const char *filename, const char *altfontname, char *text, char *action, char *hoveraction, Vector4* bgcolor, const char *desc = NULL);
    virtual ~mitemimagemanual();

    virtual int width();
    virtual void render(int x, int y, int w);
};

/*
* ==========
*
* ==========
*/
struct mitemimage : mitemimagemanual
{
    mitemimage(gmenu *parent, const char *filename, char *text, char *action, char *hoveraction, Vector4* bgcolor, const char *desc = NULL);
    virtual ~mitemimage();
};

/*
* ==========
*
* ==========
*/
struct mitemmaploadmanual : mitemmanual
{
    const char *filename;
    string maptitle;
    string mapstats;
    Texture *image;

    mitemmaploadmanual(gmenu *parent, const char *filename, const char *altfontname, char *text, char *action, char *hoveraction, Vector4* bgcolor, const char *desc = NULL);
    virtual ~mitemmaploadmanual();

    virtual int width();
    virtual void render(int x, int y, int w);
};

/*
* ==========
*
* ==========
*/
struct mitemmapload : mitemmaploadmanual
{
    mitemmapload(gmenu *parent, const char *filename, char *text, char *action, char *hoveraction, Vector4* bgcolor, const char *desc = NULL);
    virtual ~mitemmapload();
};

/*
* ==========
*
* ==========
*/
struct mitemtextinput : mitemtext
{
    TextInputBuffer input;
    char *defaultvalueexp;
    bool modified, hideinput;

    mitemtextinput(gmenu *parent, char *text, char *value, char *action, char *hoveraction, Vector4* bgcolor, int maxchars, int maskinput);

    virtual int width();
    virtual void render(int x, int y, int w);
    virtual void focus(bool on);
    virtual void key(int code, bool isdown, int unicode);
    virtual void init();
    virtual void select();
    void setdefaultvalue();
};

/*
* ==========
*
* ==========
*/
struct mitemslider : public MenuOption
{
    int min_, max_, step, value, maxvaluewidth;
    char *text, *valueexp, *display, *action;
    string curval;
    static int sliderwidth;

    mitemslider(gmenu *parent, char *text, int min_, int max_, int step, char *value, char *display, char *action, Vector4* bgcolor);
    virtual ~mitemslider();

    virtual int width();
    virtual void render(int x, int y, int w);
    virtual void key(int code, bool isdown, int unicode);
    virtual void init();
    void slide(bool right);
    void displaycurvalue();
    void getmaxvaluewidth();
};

/*
* ==========
*
* ==========
*/
struct mitemkeyinput : public MenuOption
{
    char *text, *bindcmd;
    const char *keyname;
    static const char *unknown, *empty;
    bool capture;

    mitemkeyinput(gmenu *parent, char *text, char *bindcmd, Vector4* bgcolor);
    ~mitemkeyinput();

    virtual int width();
    virtual void render(int x, int y, int w);
    virtual void init();
    virtual void select();
    virtual void key(int code, bool isdown, int unicode);
    void displaycurrentbind();
};

/*
* ==========
*
* ==========
*/
struct mitemcheckbox : public MenuOption
{
    char *text, *valueexp, *action;
    bool checked;

    mitemcheckbox(gmenu *parent, char *text, char *value, char *action, Vector4* bgcolor);
    ~mitemcheckbox();

    virtual int width();
    virtual void select();
    virtual void init();
    virtual void render(int x, int y, int w);
};

/*
* ==========
*
* ==========
*/
struct mdirlist
{
    char *dir, *ext, *action;
    bool image;
    ~mdirlist()
    {
        DELETEA(dir);
        DELETEA(ext);
        DELETEA(action);
    }
};

struct gmenu
{
    const char *name, *title, *header, *footer;
    vector<MenuOption*> items;
    int mwidth;
    int menusel;
    bool allowinput, inited, hotkeys, forwardkeys;
    void (__cdecl *refreshfunc)(void *, bool);
    bool (__cdecl *keyfunc)(void *, int, bool, int);
    char *initaction;
    char *usefont;
    bool allowblink;
    const char *mdl;
    int anim, rotspeed, scale;
    int footlen;
    mdirlist *dirlist;

    gmenu() : name(0), title(0), header(0), footer(0), initaction(0), usefont(0), allowblink(0), mdl(0), footlen(0), dirlist(0) {}
    virtual ~gmenu()
    {
        DELETEA(name);
        DELETEA(mdl);
        DELETEP(dirlist);
        DELETEA(initaction);
        DELETEA(usefont);
        items.deletecontents();
    }

    void render();
    void renderbg(int x1, int y1, int x2, int y2, bool border);
    void conprintmenu();
    void refresh();
    void open();
    void close();
    void init();
};


void HandleMenuInput(class CInput* pInput);
bool IsMenuOpen();

#endif