#include "common/Address.h"
#include "common/constants.h"
#include "common/util.hpp"

#include <array>
#include <cstdint>
#include <string>

namespace constants
{

std::array<std::array<int8_t, 3>, 27> const trit_table
{{
    {-1, -1, -1}, {0, -1, -1}, {1, -1, -1},
    {-1, 0, -1}, {0, 0, -1}, {1, 0, -1},
    {-1, 1, -1}, {0, 1, -1}, {1, 1, -1},
    {-1, -1, 0}, {0, -1, 0}, {1, -1, 0},
    {-1, 0, 0}, {0, 0, 0}, {1, 0, 0},
    {-1, 1, 0}, {0, 1, 0}, {1, 1, 0},
    {-1, -1, 1}, {0, -1, 1}, {1, -1, 1},
    {-1, 0, 1}, {0, 0, 1}, {1, 0, 1},
    {-1, 1, 1}, {0, 1, 1}, {1, 1, 1}
}};

namespace Addr
{
    Address const ROM_START{"00MMMM"};
    Address const STACK_START{"00KMMM"};
    Address const PPU_STATUS{"00JMGM"};
    Address const FRAME_COUNTER{"00JMGL"};
    Address const TILE_LAYER_0_OFFSET_X{"00JMG0"};
    Address const TILE_LAYER_0_OFFSET_Y{"00JMGa"};
    Address const DEVICE_STATUS{"00JMDM"};
    Address const DISK_CONTROL{"00JMdM"};
    Address const DISK_PAGE{"00JMdL"};
    Address const PALETTES{"00JGMM"};
    Address const TILE_BUFFER_0{"00JFMM"};
    Address const TILE_BUFFER_1 = TILE_BUFFER_0 + constants::PPU::TILE_BUFFER_TILE_SIZE;
    Address const TILE_BUFFER_2 = TILE_BUFFER_1 + constants::PPU::TILE_BUFFER_TILE_SIZE;
    Address const AUDIO_CHANNELS{"00JAMM"};
    Address const DISK_INFO{"00JdMM"};
    Address const SPRITE_BUFFER{"00JgMM"};
    Address const JUMP_TABLE_START{"00JlMM"};
    Address const JUMP_TABLE_MID{JUMP_TABLE_START + 2*364};
    Address const DEVICE_BUFFERS{"00IMMM"};
    Address const DISK_BUFFER{"00HMMM"};
    Address const TILEMAP{"00GMMM"};
    Address const SPRITEMAP{"00FMMM"};
    Address const SPRITEMAP_MID{"00F000"};
    Address const TRITMAP{"00GMMM"};
    Address const SYSTEM{"00EMMM"};
    Address const WORK_RAM{"00DMMM"};
    Address const WORK_RAM_END{"00mmmm"};
}

namespace APU
{

std::array<double, 27> const volume_values
{{   32767.0 * 0.0 / 26.0, 32767.0 * 1.0 / 26.0, 32767.0 * 2.0 / 26.0,
    32767.0 * 3.0 / 26.0, 32767.0 * 4.0 / 26.0, 32767.0 * 5.0 / 26.0,
    32767.0 * 6.0 / 26.0, 32767.0 * 7.0 / 26.0, 32767.0 * 8.0 / 26.0,
    32767.0 * 9.0 / 26.0, 32767.0 * 10.0 / 26.0, 32767.0 * 11.0 / 26.0,
    32767.0 * 12.0 / 26.0, 32767.0 * 13.0 / 26.0, 32767.0 * 14.0 / 26.0,
    32767.0 * 15.0 / 26.0, 32767.0 * 16.0 / 26.0, 32767.0 * 17.0 / 26.0,
    32767.0 * 18.0 / 26.0, 32767.0 * 19.0 / 26.0, 32767.0 * 20.0 / 26.0,
    32767.0 * 21.0 / 26.0, 32767.0 * 22.0 / 26.0, 32767.0 * 23.0 / 26.0,
    32767.0 * 24.0 / 26.0, 32767.0 * 25.0 / 26.0, 32767.0 * 26.0 / 26.0,
}};
}

namespace PPU
{
std::array<uint32_t, 27> const colour_values(
    {0, 10, 20, 29, 39, 49, 59, 69, 78, 88, 98, 108, 118,
    128, 137, 147, 157, 167, 177, 186, 196, 206, 216, 226,
    235, 245, 255}
);
}

namespace tas
{
std::map<std::string, int8_t> const short_regs
{
    {"MH", -13},
    {"LH", -12},
    {"KH", -11},
    {"JH", -10},
    {"IH", -9},
    {"HH", -8},
    {"GH", -7},
    {"FH", -6},
    {"EH", -5},
    {"DH", -4},
    {"CH", -3},
    {"BH", -2},
    {"AH", -1},
    {"AL", 1},
    {"BL", 2},
    {"CL", 3},
    {"DL", 4},
    {"EL", 5},
    {"FL", 6},
    {"GL", 7},
    {"HL", 8},
    {"IL", 9},
    {"JL", 10},
    {"KL", 11},
    {"LL", 12},
    {"ML", 13}
};

std::map<std::string, int8_t> const long_regs
{
    {"A", 1},
    {"B", 2},
    {"C", 3},
    {"D", 4},
    {"E", 5},
    {"F", 6},
    {"G", 7},
    {"H", 8},
    {"I", 9},
    {"J", 10},
    {"K", 11},
    {"L", 12},
    {"M", 13}
};

std::string const reg_chars = "ZABCDEFGHIJKLM";
}
}