#include "pch.h"
#include "Window.h"
#include "Input.h"
#include "renderer/render_text.h"

/*
* ==========
* main window event system type
* ==========
*/
CWindowEventHandler::~CWindowEventHandler()
{

}

bool CWindowEventHandler::registerRecver(iEventRecv* erecv)
{
    m_eventRecv.push_back(erecv);
    return true;
}

void CWindowEventHandler::sendEvent(SDL_Event& event, CWindow* pWindow)
{
    for (size_t i = 0; i < m_eventRecv.size(); i++) {
        if (m_eventRecv[i] == nullptr) {
            continue;
        }
        m_eventRecv[i]->handleEvent(event, pWindow);
    }
}

/*
* ==========
* main window engine subsystem
* ==========
*/
bool CWindow::createWindow(windowInfo_s& winfo)
{
    if (m_created == true) {
        return true;
    }

    if (winfo.title.empty()) {
        printf("window has no title!\n");
    }

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("MWindow: failed to initilize SDL2.\n");
        return false;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    m_pWindow = SDL_CreateWindow(
        winfo.title.c_str(),
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        winfo.iWidth, winfo.iHeight,
        SDL_WINDOW_OPENGL | winfo.iSDLFlags
    );
    if (!m_pWindow) {
        printf("failed to create SDL2 window!\n");
        return false;
    }

    m_pGLContext = SDL_GL_CreateContext(m_pWindow);
    if(!m_pGLContext) {
        printf("failed to create OpenGL context!\n");
        destroy();
        return false;
    }
    SDL_GL_MakeCurrent(m_pWindow, m_pGLContext);

    if (!gladLoadGL()) {
        printf("failed to initilize GLAD!\n");
        destroy();
        return false;
    }

    setFullscreen(winfo.bFullScreen);
    SDL_GL_SetSwapInterval(winfo.iVSync);

    glViewport(0, 0, winfo.iWidth, winfo.iHeight);

    // SDL_WM_GrabInput(winfo.bFullScreen ? SDL_GRAB_ON : SDL_GRAB_OFF);
    // SDL_WM_SetCaption(winfo.title.c_str(), NULL);

    // winfo.iWidth = winfo.pWindow->w;
    // winfo.iHeight = winfo.pWindow->h;
    VIRTW = winfo.iWidth * VIRTH / winfo.iHeight;
    m_created = true;
    return true;
}

CWindow::CWindow()
    : m_pWindow(nullptr)
{
    m_info = windowInfo_s();
    m_shouldExit = false;
}

CWindow::~CWindow()
{
    destroy();
}

bool CWindow::create(windowInfo_s& winfo)
{
    if (createWindow(winfo)) {
        this->m_info = winfo;
        return true;
    }
    return false;
}

bool CWindow::reload()
{
    // this needs some work....
    return true;
}

void CWindow::destroy()
{
    if(m_created) {
        m_shouldExit = true;
        SDL_GL_DeleteContext(m_pGLContext);
        SDL_DestroyWindow(m_pWindow);
        SDL_Quit();
    }
}

bool CWindow::shouldClose()
{
    return m_shouldExit;
}

void CWindow::update()
{
    GLenum glerrer=glGetError();
    if(glerrer != GL_NO_ERROR) {
        printf("OpenGL error[%i]\n", glerrer);
    }

    SDL_Event evnt;
    while (SDL_PollEvent(&evnt)) {
        switch (evnt.type) {
        case SDL_QUIT:{
            printf("SDL QUIT!!!!!\n");       
            m_shouldExit = true;
            // we break here so the event handler can get the quit msg and shutdown subsystems that need it.
            break;
        }
        case SDL_WINDOWEVENT_SIZE_CHANGED: {
            m_info.iWidth = evnt.window.data1;
            m_info.iHeight = evnt.window.data2;
            VIRTW = m_info.iWidth * VIRTH / m_info.iHeight;
            break;
        }
        case SDL_WINDOWEVENT_FOCUS_LOST: {
            m_info.bHasFocus = false;
            break;
        }
        case SDL_WINDOWEVENT_FOCUS_GAINED: {
            m_info.bHasFocus = true;
            break;
        }
        default: { break; }
        }

        // send this evnt to the handler
        m_eventHandler.sendEvent(evnt, this);

        // NOW we break the loop to close the window and then exit main game/engine loop.
        if (m_shouldExit == true) {
            return;
        } 
    }

    // m_iCrntTime = SDL_GetTicks();

    // SDL_Delay(16);
    m_fDeltaTime = 0.16f;
    if (m_iCrntTime > m_iPrevTime + 1000) {
        m_iPrevTime = m_iCrntTime;
        m_iFrameCount = m_fFrames;
        m_fFrames = 0;
    }
}

void CWindow::swapBuffers()
{
    // glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    SDL_GL_SwapWindow(m_pWindow);
    // SDL_Delay(16);
    m_iCrntTime = SDL_GetTicks();
    m_fFrames++; 
}

void CWindow::setFullscreen(bool state)
{
    m_info.bFullScreen = state;
    if (state == true) {
        SDL_SetWindowFullscreen(m_pWindow, SDL_WINDOW_FULLSCREEN_DESKTOP);
    }
    SDL_SetWindowFullscreen(m_pWindow, 0);
}

void CWindow::setWindowSize(int width, int height)
{
    m_info.iWidth = width;
    m_info.iHeight = height;
    SDL_SetWindowSize(m_pWindow, width, height);
}

void CWindow::setWindowGamma(float brightScale, Uint16* r, Uint16* g, Uint16* b)
{
    SDL_SetWindowBrightness(m_pWindow, brightScale);
    SDL_SetWindowGammaRamp(m_pWindow, r, g, b);
}

const windowInfo_s& CWindow::getWinInfo() const
{
    return m_info;
}

SDL_Window* CWindow::getSDLSurface()
{
    return m_pWindow;
}

CWindowEventHandler& CWindow::getWinEventHandler()
{
    return m_eventHandler;
}

unsigned int CWindow::getCurrTime()
{ 
    m_iCrntTime = SDL_GetTicks();
    return m_iCrntTime;
}

unsigned int CWindow::getPrevTime()
{
    return m_iPrevTime;
}

unsigned int CWindow::getFrames() const
{
    return m_iFrameCount;
}

float CWindow::getFrameCount() const
{
    return m_fFrames;
}