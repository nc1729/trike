#include <cstdint>
#include <cmath> // std::lround

#include "common/Colour.h"
#include "common/constants.h"
#include "common/t9.h"

Colour::Colour(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    m_colour_bits = (static_cast<uint32_t>(alpha) << 24)
        | (static_cast<uint32_t>(blue) << 16)
        | (static_cast<uint32_t>(green) << 8)
        | (static_cast<uint32_t>(red));
}

Colour::Colour(t9 const& colour_tryte)
{
    // parse RGB colour from tryte
    // high three trits are red, then green, then blue
    // colours are unsigned - 0 means no colour, 26 is max colour
    // i.e. 00-000000 = A00 is red, 0A0 is green, 00A is blue
    // this convention ensures the zero tryte is black

    std::array<int, 3> trifles = colour_tryte.get_trifles();

    int high = trifles[2];
    int mid = trifles[1];
    int low = trifles[0];

    if (high < 0) high += 27;
    if (mid < 0) mid += 27;
    if (low < 0) low += 27;

    uint32_t red = static_cast<uint32_t>(high);
    uint32_t green = static_cast<uint32_t>(mid);
    uint32_t blue = static_cast<uint32_t>(low);

    using constants::PPU::colour_values;

    m_colour_bits = 0xFF000000 
        | (colour_values[blue] << 16) 
        | (colour_values[green] << 8) 
        | colour_values[red];
}

uint32_t Colour::get_bits() const
{
    return m_colour_bits;
}

uint32_t Colour::get_red() const
{
    uint32_t out = m_colour_bits & 0x000000FF;
    return out;
}

uint32_t Colour::get_green() const
{
    uint32_t out = m_colour_bits & 0x0000FF00;
    return out >> 8;
}

uint32_t Colour::get_blue() const
{
    uint32_t out = m_colour_bits & 0x00FF0000;
    return out >> 16;
}

uint32_t Colour::get_alpha() const
{
    uint32_t out = m_colour_bits & 0xFF000000;
    return out >> 24;
}

t9 Colour::get_tryte() const
{
    // map bits [0, 255] to value in [-13, 13] to determine colour trits
    uint32_t red_bits = get_red();
    double red_float = static_cast<double>(red_bits);
    int red_index = std::lround(red_float * (26.0 / 255));
    if (red_index > 13) red_index -= 27;

    uint32_t green_bits = get_green();
    double green_float = static_cast<double>(green_bits);
    int green_index = std::lround(green_float * (26.0 / 255));
    if (green_index > 13) green_index -= 27;

    uint32_t blue_bits = get_blue();
    double blue_float = static_cast<double>(blue_bits);
    int blue_index = std::lround(blue_float * (26.0 / 255));
    if (blue_index > 13) blue_index -= 27;

    // trit order is RGB - high trits are red
    return t9(729 * red_index + 27 * green_index + blue_index);
}