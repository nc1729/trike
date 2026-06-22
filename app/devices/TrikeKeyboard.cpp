#include <SDL3/SDL.h>
#include "app/devices/TrikeKeyboard.h"
#include "common/constants.h"
#include "common/util.hpp"

#include <vector>

void TrikeKeyboard::handle_keypress()
{
    if (!is_trike_ready())
    {
        return;
    }

    int number_of_keys = 0;
    bool const* keyboard_state = SDL_GetKeyboardState(&number_of_keys);
    bool state_changed = false;
    
    // set global value depending on whether caps lock and shift were pressed
    int trit_value = 0;
    if (keyboard_state[SDL_SCANCODE_CAPSLOCK])
    {
        m_caps_lock_on = !m_caps_lock_on;
    }
    m_shift_pressed = (keyboard_state[SDL_SCANCODE_LSHIFT] 
        || keyboard_state[SDL_SCANCODE_RSHIFT]);
    bool flip_value = m_caps_lock_on || m_shift_pressed;
    trit_value = flip_value ? -1 : 1;

    // now set trytes in buffer depending on whether key was pressed
    for (int i = 0; i < number_of_keys; ++i)
    {
        SDL_Scancode scancode = SDL_Scancode(i);
        if (util::is_in(TrikeKeyboard::scancode_to_keycode, scancode))
        {
            int keycode = TrikeKeyboard::scancode_to_keycode.at(scancode);
            int old_value = m_buffer[keycode].get_low();
            if (keyboard_state[i])
            {
                m_buffer[keycode].set_low(trit_value);
                if (trit_value != old_value)
                {
                    state_changed = true;
                }
            }
            else
            {
                m_buffer[keycode].set_low(0);
                if (old_value != 0)
                {
                    state_changed = true;
                }
            }
        }
    }

    // signal to trike's DeviceManager that we're ready for trike to read from device buffer
    if (state_changed)
    {
        send_read_request();
    }
    
}

#define MAP_ENTRY(key) {SDL_SCANCODE_##key, KEY_##key},

std::map<SDL_Scancode, int> const TrikeKeyboard::scancode_to_keycode =
{
    MAP_ENTRY(ESCAPE)
    MAP_ENTRY(LCTRL)
    MAP_ENTRY(RCTRL)
    MAP_ENTRY(LSHIFT)
    MAP_ENTRY(RSHIFT)
    MAP_ENTRY(LALT)
    MAP_ENTRY(RALT)
    MAP_ENTRY(INSERT)
    MAP_ENTRY(DELETE)
    MAP_ENTRY(HOME)
    MAP_ENTRY(END)
    MAP_ENTRY(PAGEUP)
    MAP_ENTRY(PAGEDOWN)
    MAP_ENTRY(CAPSLOCK)
    MAP_ENTRY(TAB)
    MAP_ENTRY(BACKSPACE)
    MAP_ENTRY(SPACE)
    MAP_ENTRY(RETURN)
    MAP_ENTRY(UP)
    MAP_ENTRY(DOWN)
    MAP_ENTRY(LEFT)
    MAP_ENTRY(RIGHT)
    MAP_ENTRY(0)
    MAP_ENTRY(1)
    MAP_ENTRY(2)
    MAP_ENTRY(3)
    MAP_ENTRY(4)
    MAP_ENTRY(5)
    MAP_ENTRY(6)
    MAP_ENTRY(7)
    MAP_ENTRY(8)
    MAP_ENTRY(9)
    MAP_ENTRY(A)
    MAP_ENTRY(B)
    MAP_ENTRY(C)
    MAP_ENTRY(D)
    MAP_ENTRY(E)
    MAP_ENTRY(F)
    MAP_ENTRY(G)
    MAP_ENTRY(H)
    MAP_ENTRY(I)
    MAP_ENTRY(J)
    MAP_ENTRY(K)
    MAP_ENTRY(L)
    MAP_ENTRY(M)
    MAP_ENTRY(N)
    MAP_ENTRY(O)
    MAP_ENTRY(P)
    MAP_ENTRY(Q)
    MAP_ENTRY(R)
    MAP_ENTRY(S)
    MAP_ENTRY(T)
    MAP_ENTRY(U)
    MAP_ENTRY(V)
    MAP_ENTRY(W)
    MAP_ENTRY(X)
    MAP_ENTRY(Y)
    MAP_ENTRY(Z)
    MAP_ENTRY(COMMA)
    MAP_ENTRY(PERIOD)
    MAP_ENTRY(SEMICOLON)
    MAP_ENTRY(APOSTROPHE)
    MAP_ENTRY(LEFTBRACKET)
    MAP_ENTRY(RIGHTBRACKET)
    MAP_ENTRY(BACKSLASH)
    MAP_ENTRY(GRAVE)
    MAP_ENTRY(EQUALS)
    MAP_ENTRY(MINUS)
    MAP_ENTRY(SLASH)
    MAP_ENTRY(F1)
    MAP_ENTRY(F2)
    MAP_ENTRY(F3)
    MAP_ENTRY(F4)
    MAP_ENTRY(F5)
    MAP_ENTRY(F6)
    MAP_ENTRY(F7)
    MAP_ENTRY(F8)
    MAP_ENTRY(F9)
    MAP_ENTRY(F10)
    MAP_ENTRY(F11)
    MAP_ENTRY(F12)
};

#undef MAP_ENTRY