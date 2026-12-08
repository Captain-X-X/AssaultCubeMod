/*
* ==========
* font rendering... needs some work doing
* ==========
*/
#ifndef RENDERTEXT_H
#define RENDERTEXT_H
#include "cube.h"
#include "types/Material.h"

struct font
{
    struct charinfo
    {
        short x, y, w, h;
        char code;
    };

    std::string name;
    Material* material;
    std::vector<charinfo> chars;
    int defaultw, defaulth;
    int offsetx, offsety, offsetw, offseth;
    int skip;

    int sizeMaxCache;
};

#define VIRTH 1800
#define FONTH (curfont->defaulth)
#define PIXELTAB (10*curfont->defaultw)

extern int VIRTW; // virtual screen size for text & HUD
extern bool ignoreblinkingbit;
extern font *curfont;

/*
* ==========
* 
* ==========
*/
class FontManager
{
private:
    std::unordered_map<std::string, font> m_fonts;

public:
    FontManager();
    ~FontManager();

    void initilize(); // loads default fonts
    void shutdown();

    font* addFont(const font& ffont, const std::string& name);
    font* getFont(const std::string& name);

    void load(const std::string& fontFile);
};
extern FontManager g_FontMgr;

/*
* ==========
* calculate the max char height and cache it in the font so it can be called in a hot loop with as little
*  over head as possible.
* ==========
*/
int GetTextHeight(font* ffont);

/*
* ==========
* calculate width of a string. this is a rather expensive function so cache where you can.
* ==========
*/
int GetTextWidth(const std::string& text, font* ffont);

/*
* ==========
* 
* ==========
*/
extern void initfont();
extern bool setfont(const char *name);
extern font *getfont(const char *name);
extern void pushfont(const char *name);
extern void popfont();
extern void draw_text(const char *str, int left, int top, int r = 255, int g = 255, int b = 255, int a = 255, int cursor = -1, int maxwidth = -1);
extern void draw_textf(const char *fstr, int left, int top, ...);
extern int text_width(const char *str);
extern int text_visible(const char *str, int max);
extern void text_bounds(const char *str, int &width, int &height, int maxwidth = -1);
extern int text_visible(const char *str, int hitx, int hity, int maxwidth);
extern void text_pos(const char *str, int cursor, int &cx, int &cy, int maxwidth);
extern void text_startcolumns();
extern void text_endcolumns();

#endif