#pragma once

#include <cstdint>

class t9;

/*
Colour

helper class for wrapping a u32 RGBA colour
contains methods for converting to and from tryte representations
*/
class Colour
{
private:
    uint32_t m_colour_bits;
public:
    Colour() : m_colour_bits{0} {}; // default 0x00000000 - black
    Colour(uint32_t colour) : m_colour_bits{colour} {};
    Colour(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 0xFF);
    // convert an RGB tryte (high - red, mid - green, low - blue) into a u32 RGBA colour
    Colour(t9 const& colour_tryte);

    uint32_t get_bits() const;

    uint32_t get_red() const;
    uint32_t get_green() const;
    uint32_t get_blue() const;
    uint32_t get_alpha() const;

    // get the nearest 9-trit colour to the given colour value
    t9 get_tryte() const;
};