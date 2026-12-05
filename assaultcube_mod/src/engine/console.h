#ifndef CONSOLE_H
#define CONSOLE_H
#include "cube.h"

typedef struct cline_s { 
    char *line; 
    int millis; 
} cline;

template<typename LINE> 
class ConsoleBuffer
{
public:
    int maxlines;
    vector<LINE> conlines;

public:
    ConsoleBuffer(int maxlines = 100) 
        : maxlines(maxlines)
    {

    }

    virtual ~ConsoleBuffer() 
    {
        while(conlines.length()) delete[] conlines.pop().line;
    }


    LINE &addline(const char *sf, int millis)        // add a line to the console buffer
    {
        LINE cl;
        cl.line = conlines.length()>maxlines ? conlines.pop().line : newstringbuf("");   // constrain the buffer size
        cl.millis = millis;                        // for how long to keep line on screen
        copystring(cl.line, sf);
        return conlines.insert(0, cl);
    }

    void setmaxlines(int numlines)
    {
        maxlines = numlines;
        while(conlines.length() > maxlines) delete[] conlines.pop().line;
    }

    virtual void render() = 0;
};

/** This is the 1.0.4 structure
    It will substituted by textinputbuffer_wip
    I am putting this temporarily here to fix the weird cursor behavior
    Please, read the comments in rendercommand::console.cpp : Brahma */
struct TextInputBuffer
{
    string buf;
    int pos, max;

    TextInputBuffer() 
        : pos(-1), max(0)
    {
        buf[0] = '\0';
    }

    bool key(int code, bool isdown, int unicode)
    {
        switch(code) {
        case SDLK_RETURN:
        case SDLK_KP_ENTER: break;
        case SDLK_HOME: {
            if(strlen(buf)) pos = 0; 
            break; 
        }
        case SDLK_END: {
            pos = -1; 
            break; 
        }
        case SDLK_DELETE: {
            int len = (int)strlen(buf);
            if(pos<0) break;
            memmove(&buf[pos], &buf[pos+1], len - pos);
            if(pos>=len-1) pos = -1;
            return true;
        }
        case SDLK_BACKSPACE: {
            int len = (int)strlen(buf), i = pos>=0 ? pos : len;
            if(i<1) break;
            memmove(&buf[i-1], &buf[i], len - i + 1);
            if(pos>0) pos--;
            else if(!pos && len<=1) pos = -1;
            return true;
        }
        case SDLK_LEFT: {
            if(pos > 0) pos--;
            else if(pos < 0) pos = (int)strlen(buf)-1;
            break;
        }
        case SDLK_RIGHT: {
            if(pos>=0 && ++pos>=(int)strlen(buf)) pos = -1;
            break;
        }
        case SDLK_v: {
            extern void pasteconsole(char *dst);
#ifdef __APPLE__
#define MOD_KEYS (KMOD_LMETA|KMOD_RMETA) 
#else
#define MOD_KEYS (KMOD_LCTRL|KMOD_RCTRL)
#endif
            if(SDL_GetModState()&MOD_KEYS) {
                pasteconsole(buf);
                return true;
            }
            // fall through
        }
        default: {
            if(unicode) {
                size_t len = strlen(buf);
                if (max && (int)len>=max) {
                    break;
                }
                if (len+1 < sizeof(buf)) {
                    if(pos < 0) buf[len] = unicode;
                    else  {
                        memmove(&buf[pos+1], &buf[pos], len - pos);
                        buf[pos++] = unicode;
                    }
                    buf[len+1] = '\0';
                    return true;
                }
            }
            break;
        }
        }
        return false;
    }
};

class hline
{
public:
    char* buf, *action, *prompt;

public:
    hline();
    ~hline();

    void restore();
    bool shouldsave();
    void save();
    void run();
};

class Console : public ConsoleBuffer<cline>
{
public:
    int conskip;
    static const int WORDWRAP = 80;
    int fullconsole;

public:
    Console();
    ~Console();

    void setconskip(int n);
    void toggleconsole();
    void addline(const char *sf);
    void render();
};

//
void keypress(int code, bool isdown, int cooked, SDL_Keymod mod = KMOD_NONE);
int rendercommand(int x, int y, int w);
void renderconsole();
char *getcurcommand();
char *addreleaseaction(const char *s);
void writebinds(stream *f);
void pasteconsole(char *dst);
void clientlogf(const char *s, ...);

struct keym
{
    int code;

    enum
    {
        ACTION_DEFAULT = 0,
        ACTION_SPECTATOR,
        ACTION_EDITING,
        NUMACTIONS
    };

    char *name, *actions[NUMACTIONS];
    bool pressed;

    keym() : code(-1), name(NULL), pressed(false) { loopi(NUMACTIONS) actions[i] = newstring(""); }
    ~keym() { DELETEA(name); loopi(NUMACTIONS) DELETEA(actions[i]); }
};

extern keym *keypressed;

bool bindkey(keym *km, const char *action, int state = keym::ACTION_DEFAULT);
keym *findbinda(const char *action, int type = keym::ACTION_DEFAULT);
bool bindc(int code, const char *action, int type = keym::ACTION_DEFAULT);



#endif