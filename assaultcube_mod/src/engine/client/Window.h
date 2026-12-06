#ifndef CLWINDOW_H
#define CLWINDOW_H
// #include "cube.h"
#include "pch.h"
// #include <string>
// #include <vector>
// #include <memory>

class CInput;

/*
* ==========
* main window event system type
* ==========
*/
class CWindow;

class iEventRecv 
{
public:
    virtual ~iEventRecv() { };
    virtual void handleEvent(SDL_Event& event, CWindow* pWindow) { };
};

class CWindowEventHandler
{
private:
    std::vector<iEventRecv*> m_eventRecv;

public:
    ~CWindowEventHandler();
    bool registerRecver(iEventRecv* erecv);
    void sendEvent(SDL_Event& event, CWindow* pWindow);
};

/*
* ==========
* keep all needed info for a window (SDL1)
* ==========
*/
struct windowInfo_s
{
    int iWidth;
    int iHeight;
    std::string title;
    bool bFullScreen;
    bool bHasFocus;

    //
    int iColourBits;
    int iDepthBits;
    int iStencilBits;
    int iFSAA;
    int iVSync;
    int iSDLFlags; 
};

/*
* ==========
* main window engine subsystem
* ==========
*/
class CWindow 
{
private:
    windowInfo_s m_info;
    SDL_Window* m_pWindow;
    void* m_pGLContext;
    CWindowEventHandler m_eventHandler;
    bool m_shouldExit;
    bool m_created;

    unsigned int    m_iPrevTime;
    unsigned int    m_iCrntTime;
    float           m_fFrames;
    float           m_fDeltaTime;
    unsigned int    m_iFrameCount;

    bool createWindow(windowInfo_s& winfo);

public:
    CWindow();
    ~CWindow();

    bool create(windowInfo_s& winfo);
    bool reload(); // destroy and recreate window.
    void destroy();

    bool shouldClose();
    void update();
    void swapBuffers();

    void setFullscreen(bool state);
    void setWindowSize(int width, int height);
    void setWindowGamma(float brightScale, Uint16* r = NULL, Uint16* g = NULL, Uint16* b = NULL);

    // getters
    SDL_Window* getSDLSurface();
    CWindowEventHandler& getWinEventHandler();
    const windowInfo_s& getWinInfo() const;

    unsigned int getCurrTime();
    unsigned int getPrevTime();
    unsigned int getFrames() const;
    float getFrameCount() const;

};

#endif