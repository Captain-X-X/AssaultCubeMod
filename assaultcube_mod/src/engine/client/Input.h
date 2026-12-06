#ifndef INPUT_H
#define INPUT_H
#include "Window.h"

typedef unsigned int keyindex;

#define INVALID_KEYINDEX    0xFFFFFFFF
#define MAX_KEYS            512
#define MAX_BTNS            8

/*
* ==========
* SDL_Scancode renamed to fit this.
* ==========
*/
enum CubeKeys {
    CKEY_UNKNOWN = 0,
    CKEY_A = 4,
    CKEY_B = 5,
    CKEY_C = 6,
    CKEY_D = 7,
    CKEY_E = 8,
    CKEY_F = 9,
    CKEY_G = 10,
    CKEY_H = 11,
    CKEY_I = 12,
    CKEY_J = 13,
    CKEY_K = 14,
    CKEY_L = 15,
    CKEY_M = 16,
    CKEY_N = 17,
    CKEY_O = 18,
    CKEY_P = 19,
    CKEY_Q = 20,
    CKEY_R = 21,
    CKEY_S = 22,
    CKEY_T = 23,
    CKEY_U = 24,
    CKEY_V = 25,
    CKEY_W = 26,
    CKEY_X = 27,
    CKEY_Y = 28,
    CKEY_Z = 29,
    CKEY_1 = 30,
    CKEY_2 = 31,
    CKEY_3 = 32,
    CKEY_4 = 33,
    CKEY_5 = 34,
    CKEY_6 = 35,
    CKEY_7 = 36,
    CKEY_8 = 37,
    CKEY_9 = 38,
    CKEY_0 = 39,
    CKEY_RETURN = 40,
    CKEY_ESCAPE = 41,
    CKEY_BACKSPACE = 42,
    CKEY_TAB = 43,
    CKEY_SPACE = 44,
    CKEY_MINUS = 45,
    CKEY_EQUALS = 46,
    CKEY_LEFTBRACKET = 47,
    CKEY_RIGHTBRACKET = 48,
    CKEY_BACKSLASH = 49, 
    CKEY_NONUSHASH = 50, 
    CKEY_SEMICOLON = 51,
    CKEY_APOSTROPHE = 52,
    CKEY_GRAVE = 53,
    CKEY_COMMA = 54,
    CKEY_PERIOD = 55,
    CKEY_SLASH = 56,
    CKEY_CAPSLOCK = 57,
    CKEY_F1 = 58,
    CKEY_F2 = 59,
    CKEY_F3 = 60,
    CKEY_F4 = 61,
    CKEY_F5 = 62,
    CKEY_F6 = 63,
    CKEY_F7 = 64,
    CKEY_F8 = 65,
    CKEY_F9 = 66,
    CKEY_F10 = 67,
    CKEY_F11 = 68,
    CKEY_F12 = 69,
    CKEY_PRINTSCREEN = 70,
    CKEY_SCROLLLOCK = 71,
    CKEY_PAUSE = 72,
    CKEY_INSERT = 73,
    CKEY_HOME = 74,
    CKEY_PAGEUP = 75,
    CKEY_DELETE = 76,
    CKEY_END = 77,
    CKEY_PAGEDOWN = 78,
    CKEY_RIGHT = 79,
    CKEY_LEFT = 80,
    CKEY_DOWN = 81,
    CKEY_UP = 82,
    CKEY_NUMLOCKCLEAR = 83, 
    CKEY_KP_DIVIDE = 84,
    CKEY_KP_MULTIPLY = 85,
    CKEY_KP_MINUS = 86,
    CKEY_KP_PLUS = 87,
    CKEY_KP_ENTER = 88,
    CKEY_NONUSBACKSLASH = 100, 
    CKEY_APPLICATION = 101, 
    CKEY_POWER = 102, 
    CKEY_KP_EQUALS = 103,
    CKEY_EXECUTE = 116,
    CKEY_HELP = 117,
    CKEY_MENU = 118,
    CKEY_SELECT = 119,
    CKEY_STOP = 120,
    CKEY_AGAIN = 121,
    CKEY_UNDO = 122,
    CKEY_CUT = 123,
    CKEY_COPY = 124,
    CKEY_PASTE = 125,
    CKEY_FIND = 126,
    CKEY_MUTE = 127,
    CKEY_VOLUMEUP = 128,
    CKEY_VOLUMEDOWN = 129,
    CKEY_LCTRL = 224,
    CKEY_LSHIFT = 225,
    CKEY_LALT = 226,
    CKEY_LGUI = 227,
    CKEY_RCTRL = 228,
    CKEY_RSHIFT = 229,
    CKEY_RALT = 230,
    CKEY_RGUI = 231,
    CKEY_MODE = 257,
    CKEY_COMPUTER = 267,
    CKEY_AC_SEARCH = 268,       /**< AC Search */
    CKEY_AC_HOME = 269,         /**< AC Home */
    CKEY_AC_BACK = 270,         /**< AC Back */
    CKEY_AC_FORWARD = 271,      /**< AC Forward */
    CKEY_AC_STOP = 272,         /**< AC Stop */
    CKEY_MAX = 512 
};

/*
* ==========
* input states
* ==========
*/
enum class KeyState_t : char {
    KEY_UP,
    KEY_DOWN,
    KEY_PRESSED,
    KEY_HELD,
};

enum class ButtonState_t : char {
    BTN_UP,
    BTN_DOWN,
    BTN_PRESSED,
    BTN_HELD,
};

/*
* ==========
* main input manager
* ==========
*/
struct KeyBind
{
    int key;
    std::string name;
};

class CInput : public iEventRecv
{
public:
    void handleEvent(SDL_Event& event, CWindow* pWindow) override;

private:
    std::vector<KeyBind> m_keybinds;

    KeyState_t      m_kStates[MAX_KEYS];
    KeyState_t      m_kStatesPrev[MAX_KEYS];
    ButtonState_t   m_bStates[MAX_BTNS];
    ButtonState_t   m_bStatesPrev[MAX_BTNS];
    int             m_mouseX;
    int             m_mouseY;
    int             m_mouseXDelta;
    int             m_mouseYDelta;
    int             m_mouseWheel;
    CWindow*        m_pWindow;
    bool            m_inputLocked;

    int             m_centerMousePosition[2];

    int getKeyFromKeyBindName(const std::string& name);

public:
    CInput();
    ~CInput();
    
    bool loadKeyBinds(const std::string& file);
    bool saveKeyBinds(const std::string& file);

    void setMousePosition(int x, int y);
    void lockInput(bool state);
    // void keyRepeat(bool state);
    void showCursor(bool state);
    
    // getters
    void getMouse(int* mX, int* mY);
    void getMouseDelta(int* mdX, int* mdY);
    
    // button getters
    bool isButtonPressed(keyindex button);
    bool isButtonDown(keyindex button);
    bool isButtonHeld(keyindex button);

    // mouse wheel
    int getWheelState() const;
    bool isWheelUp() const;
    bool isWheelDown() const;
    
    // key getters
    bool isKeyPressed(keyindex key);
    bool isKeyDown(keyindex key);
    bool isKeyHeld(keyindex key);

};

#endif