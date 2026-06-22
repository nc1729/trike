#pragma once

#include <SDL3/SDL.h>
#include "trike/Device.h"

#include <map>

class TrikeKeyboard : public trike::Device
{
protected:
    bool m_key_pressed = false;
    bool m_shift_pressed = false;
    bool m_caps_lock_on = false;

    /*
    keyboard (like all devices) has a 729-tryte buffer it uses to communicate
        with trike - each key corresponds to a tryte in this buffer
        this is pretty wasteful but it's at least very straightforward for 
        trike programs to decipher (rather than trit-twiddling)
    */
    // 

    // control keys
    int static constexpr KEY_ESCAPE = 0;
    int static constexpr KEY_LCTRL = 1;
    int static constexpr KEY_RCTRL = 2;
    int static constexpr KEY_LSHIFT = 3;
    int static constexpr KEY_RSHIFT = 4;
    int static constexpr KEY_LALT = 5;
    int static constexpr KEY_RALT = 6;
    int static constexpr KEY_INSERT = 7;
    int static constexpr KEY_DELETE = 8;
    int static constexpr KEY_HOME = 9;
    int static constexpr KEY_END = 10;
    int static constexpr KEY_PAGEUP = 11;
    int static constexpr KEY_PAGEDOWN = 12;
    int static constexpr KEY_CAPSLOCK = 13;
    int static constexpr KEY_TAB = 14;
    int static constexpr KEY_BACKSPACE = 15;
    int static constexpr KEY_SPACE = 16;
    int static constexpr KEY_RETURN = 17;
    int static constexpr KEY_UP = 18;
    int static constexpr KEY_DOWN = 19;
    int static constexpr KEY_LEFT = 20;
    int static constexpr KEY_RIGHT = 21;
    // numbers
    int static constexpr KEY_0 = 27;
    int static constexpr KEY_1 = 28;
    int static constexpr KEY_2 = 29;
    int static constexpr KEY_3 = 30;
    int static constexpr KEY_4 = 31;
    int static constexpr KEY_5 = 32;
    int static constexpr KEY_6 = 33;
    int static constexpr KEY_7 = 34;
    int static constexpr KEY_8 = 35;
    int static constexpr KEY_9 = 36;
    // letters
    int static constexpr KEY_A = 54;
    int static constexpr KEY_B = 55;
    int static constexpr KEY_C = 56;
    int static constexpr KEY_D = 57;
    int static constexpr KEY_E = 58;
    int static constexpr KEY_F = 59;
    int static constexpr KEY_G = 60;
    int static constexpr KEY_H = 61;
    int static constexpr KEY_I = 62;
    int static constexpr KEY_J = 63;
    int static constexpr KEY_K = 64;
    int static constexpr KEY_L = 65;
    int static constexpr KEY_M = 66;
    int static constexpr KEY_N = 67;
    int static constexpr KEY_O = 68;
    int static constexpr KEY_P = 69;
    int static constexpr KEY_Q = 70;
    int static constexpr KEY_R = 71;
    int static constexpr KEY_S = 72;
    int static constexpr KEY_T = 73;
    int static constexpr KEY_U = 74;
    int static constexpr KEY_V = 75;
    int static constexpr KEY_W = 76;
    int static constexpr KEY_X = 77;
    int static constexpr KEY_Y = 78;
    int static constexpr KEY_Z = 79;
    // punctuation
    int static constexpr KEY_COMMA = 81;
    int static constexpr KEY_PERIOD = 82;
    int static constexpr KEY_SEMICOLON = 83;
    int static constexpr KEY_APOSTROPHE = 84;
    int static constexpr KEY_LEFTBRACKET = 85;
    int static constexpr KEY_RIGHTBRACKET = 86;
    int static constexpr KEY_BACKSLASH = 87;
    int static constexpr KEY_GRAVE = 88; // `
    int static constexpr KEY_EQUALS = 89;
    int static constexpr KEY_MINUS = 90;
    int static constexpr KEY_ASTERISK = 97; // *
    int static constexpr KEY_SLASH = 98; // /
    // function keys
    int static constexpr KEY_F1 = 135;
    int static constexpr KEY_F2 = 136;
    int static constexpr KEY_F3 = 137;
    int static constexpr KEY_F4 = 138;
    int static constexpr KEY_F5 = 139;
    int static constexpr KEY_F6 = 140;
    int static constexpr KEY_F7 = 141;
    int static constexpr KEY_F8 = 142;
    int static constexpr KEY_F9 = 143;
    int static constexpr KEY_F10 = 144;
    int static constexpr KEY_F11 = 145;
    int static constexpr KEY_F12 = 146;

    std::map<SDL_Scancode, int> static const scancode_to_keycode;

public:
    TrikeKeyboard() : Device("keyboard") {}
    void handle_keypress();
    
};