#pragma once

#include "common/Colour.h"
#include "common/t9.h"

#include <array>
#include <cstdint>
#include <vector>

namespace trike
{

class Memory;
class CPU;

class PPU
{
public:
    PPU() = delete;
    PPU(Memory& memory, CPU& cpu);

    // run on trike startup
    void init();
    // do work for this frame - convert contents of trike's RAM to an image
    void tick();

    // get current contents of byte framebuffer
    std::vector<uint32_t>& get_framebuffer() { return m_output_framebuffer; }

private:
    // access to trike memory
    Memory& m_memory;
    // CPU access for sending interrupts
    CPU& m_cpu;

    int m_tick_count = 0;

    // final output byte framebuffer
    std::vector<uint32_t> m_output_framebuffer;
    // temporary buffer for 3 layers of tile buffer data - tile buffers are 36*27 tiles in size (to a size of 324*243 pixels)
    // each layer can be translated individually and written to output framebuffer
    std::array<std::vector<uint32_t>, 3> m_tile_framebuffers;
    // each tick, convert palette trytes into Colour objects and cache them for fast access
    std::vector<Colour> m_palette_cache;

    // temporary storage for sprite byte data
    std::vector<uint32_t> m_sprite_temp;

    /*
    internal methods for work during tick
    */
    // draw everything that needs to be drawn
    void draw();
    // in tritmap mode, convert 39,366 trytes of RAM to 243x162 bitmap image
    void draw_tritmap();
    // draw tiles in tile buffer and sprites in sprite buffer to screen
    void draw_tiles_and_sprites();

    // read from palette memory and cache results
    void refresh_palettes();

    // draw tile in tilemap to tile framebuffer
    void draw_tile(int layer, int row, int col, int palette_offset, int tile_offset);
    // draw sprite to byte framebuffer
    void draw_sprite(int sprite_index);

    // internal sprite data representation
    struct SpriteData
    {
        int palette = 0;
        int format = constants::PPU::FORMAT_NONE;
        int offset = 0;
        int size_x = 1;
        int size_y = 1;
        int pos_x = 0;
        int pos_y = 0;
        int transform = constants::PPU::TRANSFORM_IDENTITY;
        int scale_x = 1;
        int scale_y = 1;
        Colour neg_colour;
        Colour zero_colour;
        Colour pos_colour;

        SpriteData() {};
        SpriteData(t9 const& status, t9 const& offset, t9 const& size,
            t9 const& pos_x, t9 const& pos_y, t9 const& transform,
            t9 const& neg_colour, t9 const& zero_colour, t9 const& pos_colour) :
        palette{status.get_high()},
        format{status.get_low()},
        offset{offset.get_value()},
        size_x{size.get_mid() <= 0 ? size.get_mid() + 27 : size.get_mid()},
        size_y{size.get_low() <= 0 ? size.get_low() + 27 : size.get_low()},
        pos_x{pos_x.get_value()},
        pos_y{pos_y.get_value()},
        transform{transform.get_high()},
        scale_x{transform.get_mid() <= 0 ? transform.get_mid() + 27 : transform.get_mid()},
        scale_y{transform.get_low() <= 0 ? transform.get_low() + 27 : transform.get_low()},
        neg_colour{neg_colour},
        zero_colour{zero_colour},
        pos_colour{pos_colour}
        {

        }
    };

    // collect bichrome sprite data from sprite map and write colours to temp cache
    void load_1_trit_sprite_into_temp(SpriteData const& sprite);
    // collect 3-trit sprite data from sprite map and write colours to temp cache
    void load_3_trit_sprite_into_temp(SpriteData const& sprite);
    // collect 9-trit sprite data from sprite map and write colours to temp cache
    void load_9_trit_sprite_into_temp(SpriteData const& sprite);

    // apply transform to temp cache, ready for copy to byte framebuffer
    void apply_transform_to_temp(SpriteData const& sprite);

    // copy sprite temp cache contents to byte framebuffer,
    // accounting for position and scale
    void copy_sprite_temp(SpriteData const& sprite);

    // fetch 18-trit unsigned frame counter from memory and increment
    // called once per tick
    // at 60 FPS will rollover after 3^18 / 60 seconds ~ 74.7 days,
    // so don't use this clock for too long.
    // also (obviously) dependent on frame rate, so not necessarily accurate
    void increment_frame_counter();

    friend class Debugger;
};
}