#include "Input.h"
#include "Client.h"
#include "physics.h"
#include "world/WorldEditing.h"
#include <stdexcept>
#include "menus.h"
#include "renderer/render3D/Camera3D.h"

// sound
#include "sound/Sound.h"

void CInput::handleEvent(SDL_Event& event, CWindow* pWindow)
{
    if (!m_pWindow) {
        m_pWindow = pWindow;
        if (m_pWindow) {
            m_centerMousePosition[0] = m_pWindow->getWinInfo().iWidth / 2;
            m_centerMousePosition[1] = m_pWindow->getWinInfo().iHeight / 2;
            lockInput(true);
        }
    }

    int tdx = 0, tdy = 0;

    SDL_Window* window = pWindow->getSDLSurface();
    m_mouseWheel = 0;
    m_mouseXDelta = 0;
    m_mouseYDelta = 0;
    
    switch (event.type) {
    case SDL_QUIT:{
        lockInput(false);
        return;
    }
    case SDL_KEYDOWN:{
        uint keycode = event.key.keysym.scancode;
        if(keycode <= MAX_KEYS) {
            if (m_kStates[keycode] == KeyState_t::KEY_UP) {
                m_kStates[keycode] = KeyState_t::KEY_DOWN;
                // printf("key down!\n");
                break;
            }
            else if(m_kStates[keycode] == KeyState_t::KEY_DOWN) {
                m_kStates[keycode] = KeyState_t::KEY_HELD;
                // printf("key held\n");
            }
        }
        // printf("keycode: %d\n", keycode);
        break;
    }
    case SDL_KEYUP: {
        uint keycode = event.key.keysym.scancode;
        if(keycode <= MAX_KEYS) {
            m_kStates[keycode] = KeyState_t::KEY_UP;
            m_kStatesPrev[keycode] = KeyState_t::KEY_UP;
            // printf("key up!\n");
        }
        break;
    }
    
    case SDL_WINDOWEVENT_ENTER:
    case SDL_WINDOWEVENT_FOCUS_GAINED: {
        lockInput(grabinput = true);
        break;
    }
    case SDL_WINDOWEVENT_FOCUS_LOST: {
        lockInput(grabinput = false);
        break;
    }
    case SDL_MOUSEMOTION: {
        if (m_inputLocked) {
            m_mouseXDelta += event.motion.xrel;
            m_mouseYDelta += event.motion.yrel;
        }
        break;
    }
    case SDL_MOUSEBUTTONDOWN: {
        Uint8 btn = event.button.button;
        if (btn <= MAX_BTNS) {
            if (m_bStates[btn] == ButtonState_t::BTN_UP) {
                m_bStates[btn] = ButtonState_t::BTN_DOWN;
                // printf("btn down!\n");
                break;
            }
            else if(m_bStates[btn] == ButtonState_t::BTN_DOWN) {
                m_bStates[btn] = ButtonState_t::BTN_HELD;
                // printf("btn held\n");
            }
        }
        break;
    }
    case SDL_MOUSEBUTTONUP: {
        Uint8 btn = event.button.button;
        if (btn <= MAX_BTNS) {
            m_bStates[btn] = ButtonState_t::BTN_UP;
            m_bStatesPrev[btn] = ButtonState_t::BTN_UP;
            // printf("btn up!\n");
        }
        break;
    }
    case SDL_MOUSEWHEEL: {
        m_mouseWheel += event.wheel.y;
        break;
    }
    default: { break; }
    }

    // process local player input here
    if (!intermission) {
        extern void togglespect();
        extern bool tryrespawn();
        extern void selectweapon(Weapon* w);

        bool bMenuOpen = IsMenuOpen();

        // menu input
        HandleMenuInput(this);

        // player input
        extern Camera3D g_Camera3D;
        
        if (!bMenuOpen) {

            if (!player1->isspectating()) {
                MouseInput(m_mouseXDelta, m_mouseYDelta);
                // g_Camera3D.followPosition(camera1->origin);
                // g_Camera3D.getViewAngles().y += (m_mouseXDelta) * 0.1f;
                // g_Camera3D.getViewAngles().x -= (m_mouseYDelta) * 0.1f;
                // camera1->viewAngles = g_Camera3D.getViewAngles(); // set clamped angles
            }
            player1->move = 0;
            player1->strafe = 0;
            // player1->jumpnext = false;
            player1->attacking = false;
            // player1->trycrouch = false;

            if (isKeyDown(getKeyFromKeyBindName("forward"))) { // forward
                player1->k_up = true; 
                player1->move = true ? 1 : (player1->k_down ? -(1) : 0); 
                player1->lastmove = lastmillis;
            }

            if (isKeyDown(getKeyFromKeyBindName("backward"))) { // backward
                player1->k_down = true; 
                player1->move = true ? -1 : (player1->k_up ? -(-1) : 0); 
                player1->lastmove = lastmillis;
            }

            if (isKeyDown(getKeyFromKeyBindName("left"))) { // left
                player1->k_down = true; 
                player1->strafe = 1; 
                player1->lastmove = lastmillis;
            }

            if (isKeyDown(getKeyFromKeyBindName("right"))) { // right
                player1->k_down = true; 
                player1->strafe = -1; 
                player1->lastmove = lastmillis;
            }

            if (isKeyPressed(getKeyFromKeyBindName("jump"))) { // jump
                if (player1->isspectating()) {
                    // if(lastmillis - player1->respawnoffset > 1000 && on) {
                    //     togglespect();
                    // }
                }
                else if(!player1->crouching) {
                    if (player1->jumpnext == true) {
                        if (player1->lastjump != SDL_GetTicks()) {
                            player1->jumpnext = false;
                        }
                    }
                    else {
                        player1->jumpnext = true;
                        player1->lastjump = SDL_GetTicks();
                    }
                }
            }

            if (isButtonDown(SDL_BUTTON_LEFT)) {
                if(editmode) editdrag(true);
                else if (player1->state == CS_DEAD) {
                    tryrespawn();
                }
                else {
                    player1->attacking = true;
                }
            }

            if (isKeyDown(getKeyFromKeyBindName("crouch"))) { // crouch
                player1->trycrouch = true;

                if(player1->crouching == true) {
                    return;
                }
                if(player1->state == CS_EDITING) return; // don't apply regular crouch physics in editfly
                const float crouchspeed = 0.6f;
                player1->crouching = true;
                player1->eyeheightvel = true ? -crouchspeed : crouchspeed;
                audiomgr.playsoundc(true ? S_CROUCH : S_UNCROUCH);
            }
            else {
                player1->trycrouch = false;
            }
        
            // weapon scroll
            int mWheelState = getWheelState();
            if (mWheelState != 0) {
                if(player1->state == CS_ALIVE) {
                    if (!player1->weaponsel->deselectable()) {
                        return;
                    }
                    int wepSel = ((mWheelState < 0) ? -1 : 1);

                    Weapon* curweapon = player1->weaponsel;
                    Weapon* akimbo = player1->weapons[GUN_AKIMBO];

                    // collect available weapons
                    vector<Weapon*> availweapons;
                    for (int i = 0; i < NUMGUNS; i++) {
                        Weapon* w = player1->weapons[i];
                        if (!w) {
                            continue;
                        }
                        if (w->selectable() || w==curweapon || (w->type==GUN_PISTOL && player1->akimbo)) {
                            availweapons.add(w);
                        }
                    }

                    // replace pistol by akimbo
                    if(player1->akimbo) {
                        availweapons.removeobj(akimbo); // and remove initial akimbo
                        int pistolidx = availweapons.find(player1->weapons[GUN_PISTOL]);
                        if (pistolidx >= 0) availweapons[pistolidx] = akimbo; // insert at pistols position
                        if (curweapon->type==GUN_PISTOL) curweapon = akimbo; // fix selection
                    }

                    // detect the next weapon
                    int num = availweapons.length();
                    int curidx = availweapons.find(curweapon);
                    if (!num || curidx<0) {
                        return;
                    }
                    int idx = (curidx + wepSel) % num;
                    if (idx<0) {
                        idx += num;
                    }

                    Weapon* next = availweapons[idx];
                    if (next->type!=player1->weaponsel->type) { // different weapon
                        selectweapon(next);
                    }
                }
                // else if(player1->isspectating()) updatefollowplayer(*s);
            }
        
        }
    }

}

int CInput::getKeyFromKeyBindName(const std::string& name)
{
    for (size_t i = 0; i < m_keybinds.size(); i++) {
        if (m_keybinds[i].name == name) {
            return m_keybinds[i].key;
        }
    }
    return -1;
}

CInput::CInput()
{
    // testing
    loadKeyBinds("bin_unix/data/config/keybinds.scr");
    // saveKeyBinds("bin_unix/data/config/keybinds.scr_test");
    // for (size_t i = 0; i < m_keybinds.size(); i++) {
    //     printf("keybind: %d = %s\n", m_keybinds[i].key, m_keybinds[i].action1.c_str());
    // }
}

CInput::~CInput()
{
    
}

bool CInput::loadKeyBinds(const std::string& file)
{
    std::ifstream fileIn(file, std::ios::in);
    if (!fileIn.is_open()) {
        return false;
    }

    std::string btext;
    int keybind_key = 0;
    std::string action;

    while (fileIn >> btext) {
        if (btext[0] == ';') {
            continue;
        }

        if (btext == "keybind") {
            fileIn >> keybind_key >> action;

            KeyBind kb;
            kb.name.swap(action);
            kb.key = keybind_key;
            m_keybinds.push_back(kb);
            continue;
        }
    }
    fileIn.close();
    return true;
}

bool CInput::saveKeyBinds(const std::string& file)
{
    std::ofstream fileIn(file, std::ios::out);
    fileIn << "; scr = script ...\n";
    for (size_t i = 0; i < m_keybinds.size(); i++) {
        fileIn << "keybind " << m_keybinds[i].key << ' ' << m_keybinds[i].name.c_str() << '\n';
    }
    // fileIn.write(file);
    fileIn.close();
    return true;
}

void CInput::setMousePosition(int x, int y)
{
    if (m_pWindow) {
        SDL_WarpMouseInWindow(m_pWindow->getSDLSurface(), x, y);
    }
}

void CInput::lockInput(bool state)
{
    m_inputLocked = state;
    if (m_pWindow) {
        SDL_bool lockState = (m_inputLocked == true?SDL_bool::SDL_TRUE:SDL_bool::SDL_FALSE);
        SDL_SetWindowGrab(m_pWindow->getSDLSurface(), lockState);
        SDL_SetRelativeMouseMode(lockState);
        printf("input locked!\n");
    }
}

void CInput::showCursor(bool state)
{
    SDL_ShowCursor((state == true) ? SDL_ENABLE : SDL_DISABLE);
}

// getters
void CInput::getMouse(int* mX, int* mY)
{
    if (mX) {
        mX = &m_mouseX;
    }
    if (mY) {
        mY = &m_mouseY;
    }
}

void CInput::getMouseDelta(int* mdX, int* mdY)
{
    if (mdX) {
        mdX = &m_mouseXDelta;
    }
    if (mdY) {
        mdY = &m_mouseYDelta;
    }
}

bool CInput::isButtonPressed(keyindex button)
{
    if (button >= MAX_BTNS) {
        return false;
    }
    if (m_bStates[button] == ButtonState_t::BTN_PRESSED) {
        return true;
    }
    return false;
}

bool CInput::isButtonDown(keyindex button)
{
    if (button >= MAX_BTNS) {
        return false;
    }
    if (m_bStates[button] != ButtonState_t::BTN_UP) {
        return true;
    }
    return false;
}

bool CInput::isButtonHeld(keyindex button)
{
    if (button >= MAX_BTNS) {
        return false;
    }

    if (m_bStates[button] == ButtonState_t::BTN_HELD) {
        return true;
    }
    return false;
}

// mouse wheel
int CInput::getWheelState() const 
{
    return m_mouseWheel;
};

bool CInput::isWheelUp() const 
{
    if (m_mouseWheel <= -1) {
        return true;
    }
    return false;
}

bool CInput::isWheelDown() const 
{
    if (m_mouseWheel >= 1) {
        return true;
    }
    return false;
}

bool CInput::isKeyPressed(keyindex key)
{
    if (key >= MAX_KEYS) {
        return false;
    }

    if (m_kStates[key] != KeyState_t::KEY_UP) {
        if (m_kStates[key] != KeyState_t::KEY_HELD) {
            if (m_kStatesPrev[key] == KeyState_t::KEY_DOWN) {
                return false;
            }
            m_kStatesPrev[key] = m_kStates[key];
            return true;
        }
    }
    return false;
}

bool CInput::isKeyDown(keyindex key)
{
    if (key >= MAX_KEYS) {
        return false;
    }
    return (m_kStates[key] != KeyState_t::KEY_UP);
}

bool CInput::isKeyHeld(keyindex key)
{
    if (key >= MAX_KEYS) {
        return false;
    }

    if (m_kStates[key] == KeyState_t::KEY_HELD) {
        return true;
    }
    return false;
}
