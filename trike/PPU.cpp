#include "common/Address.h"
#include "common/Colour.h"
#include "common/constants.h"
#include "common/t9.h"
#include "trike/CPU.h"
#include "trike/Memory.h"
#include "trike/PPU.h"

#include <array>
#include <cstdint>
#include <vector>

namespace trike
{

PPU::PPU(Memory& memory, CPU& cpu) : m_memory{memory}, m_cpu{cpu}
{
    m_output_framebuffer.resize(constants::PPU::SCREEN_SIZE, 0);
    m_tile_framebuffers[0].resize(constants::PPU::TILE_BUFFER_SIZE, 0);
    m_tile_framebuffers[1].resize(constants::PPU::TILE_BUFFER_SIZE, 0);
    m_tile_framebuffers[2].resize(constants::PPU::TILE_BUFFER_SIZE, 0);
    m_palette_cache.resize(constants::PPU::PALETTE_COUNT * constants::PPU::COLOURS_PER_PALETTE);
    // max sprite size is 27x27
    m_sprite_temp.resize(729);
}

void PPU::init()
{
    // zero the frame counter
    m_memory[constants::Addr::FRAME_COUNTER].zero();
    m_memory[constants::Addr::FRAME_COUNTER + 1].zero();

    // clear byte framebuffers
    std::fill(m_output_framebuffer.begin(), m_output_framebuffer.end(), 0x00000000);
    for (auto& tile_framebuffer : m_tile_framebuffers)
    {
        std::fill(tile_framebuffer.begin(), tile_framebuffer.end(), 0x00000000);
    }

    // start tick count at a different value to offset this tick from all other devices
    m_tick_count = 2;
}

void PPU::tick()
{
    ++m_tick_count;
    if (m_tick_count == constants::PPU::TICK_RATE)
    {
		[[unlikely]] // this only happens once every 200,000 calls, so hint to compiler that this is unlikely to be taken
        draw();
        m_tick_count = 0;
    }
}

void PPU::draw()
{
    bool should_draw = m_memory[constants::Addr::PPU_STATUS].get_trit(constants::PPU::STATUS_FLAG) == constants::PPU::READY;

    if (should_draw)
    {
        // OK, we're drawing - but what mode are we in?
        int mode = m_memory[constants::Addr::PPU_STATUS].get_trit(constants::PPU::MODE_FLAG);
        if (mode == constants::PPU::TILE_MODE)
        {
            draw_tiles_and_sprites();
        }
        else if (mode == constants::PPU::TRITMAP_MODE)
        {
            draw_tritmap();
        }

        // send interrupt to CPU indicating new frame is ready
        int8_t const priority = constants::PPU::INTERRUPT_PRIORITY;
        m_cpu.raise_interrupt(constants::Interrupt::Type::PPU_READY, priority, constants::Interrupt::Pin::PPU);
    }

    // increment frame counter no matter what
    increment_frame_counter();
}

void PPU::draw_tritmap()
{
    int tritmap_addr = constants::Addr::TRITMAP;

    for (int i = 0; i < constants::PPU::SCREEN_SIZE; ++i)
    {
        Colour colour{m_memory[tritmap_addr + i]};
        m_output_framebuffer[i] = colour.get_bits();
    }
}

void PPU::draw_tiles_and_sprites()
{
    // first update palette cache
    refresh_palettes();

    // draw tile layers
    for (int layer = 0; layer < 3; ++layer)
    {
        int tile_buf_addr = constants::Addr::TILE_BUFFER_0 + (layer * constants::PPU::TILE_BUFFER_TILE_SIZE);
        int offset = tile_buf_addr;
        for (int row = 0; row < constants::PPU::TILE_BUFFER_TILE_HEIGHT; ++row)
        {
            for (int col = 0; col < constants::PPU::TILE_BUFFER_TILE_WIDTH; ++col)
            {
                t9 tile = m_memory[offset];
                int palette_offset = tile.get_high() + 13;
                int tilemap_offset = tile.get_low() + (27 * tile.get_mid()) + 364;
                
                draw_tile(layer, row, col, palette_offset, tilemap_offset);
                ++offset;
            }
        }

        // clip tile framebuffer to screen viewport
        int layer_offset_x = m_memory[constants::Addr::TILE_LAYER_0_OFFSET_X + 2*layer].get_unsigned_value();
        if (layer_offset_x > 81) layer_offset_x = 0;
        int layer_offset_y = m_memory[constants::Addr::TILE_LAYER_0_OFFSET_Y + 2*layer].get_unsigned_value();
        if (layer_offset_y > 81) layer_offset_y = 0;
        for (int row = 0; row < constants::PPU::SCREEN_PIXEL_HEIGHT; ++row)
        {
            for (int col = 0; col < constants::PPU::SCREEN_PIXEL_WIDTH; ++col)
            {
                size_t pixel_offset = (row + layer_offset_y) * constants::PPU::TILE_BUFFER_PIXEL_WIDTH + (col + layer_offset_x);
                uint32_t pixel = m_tile_framebuffers[layer][pixel_offset];
                if (pixel != 0x00000000)
                {
                    m_output_framebuffer[row * constants::PPU::SCREEN_PIXEL_WIDTH + col] = pixel;
                }
            }
        }
    }


    // then draw sprites on top
    for (int i = 0; i < constants::PPU::SPRITE_COUNT; ++i)
    {
        draw_sprite(i);
    }
}

void PPU::refresh_palettes()
{
    int palette_size = constants::PPU::PALETTE_COUNT * constants::PPU::COLOURS_PER_PALETTE;
    int palette_addr = constants::Addr::PALETTES;

    for (int i = 0; i < palette_size; ++i)
    {
        m_palette_cache[i] = Colour(m_memory[palette_addr + i]);
    }
}

void PPU::draw_tile(int layer, int row, int col, int palette_offset, int tilemap_offset)
{
    using namespace constants::PPU;
    int tile_addr = constants::Addr::TILEMAP + 27 * tilemap_offset;
    
    int tile_pos_x = PIXELS_PER_TILE * col;
    int tile_pos_y = PIXELS_PER_TILE * row;
    int pixel_offset_x = 0;
    int pixel_offset_y = 0;
    bool zero_transparent = (layer != 0); // in layer 0, colour 0 in palette is valid colour, but it is not drawn in layers 1 and 2
    // 27 trytes per tile (3 trits per pixel, 9x9 pixels)
    for (int tryte_index = 0; tryte_index < 27; ++tryte_index)
    {
        std::array<int, 3> pixels = m_memory[tile_addr + tryte_index].get_trifles();
        // tilemap trytes encode tiles in "reading" order - first high trifle is top left pixel
        // we therefore count backwards
        for (int i = 0; i < 3; ++i)
        {
            uint32_t colour = 0x00000000;
            // for layers 1 and 2, colour 0 is not drawn
            if (layer == 0 || pixels[2 - i] != 0)
            {
                colour = m_palette_cache[27 * palette_offset + pixels[2 - i] + 13].get_bits();
            }

            int byte_index = TILE_BUFFER_PIXEL_WIDTH * (tile_pos_y + pixel_offset_y) + (tile_pos_x + pixel_offset_x);
            m_tile_framebuffers[layer][byte_index] = colour;

            ++pixel_offset_x;
        }

        if (pixel_offset_x == 9)
        {
            pixel_offset_x = 0;
            ++pixel_offset_y;
        }
    }
}

void PPU::draw_sprite(int sprite_index)
{
    // fetch sprite metadata from sprite buffer
    int sprite_data_addr = constants::Addr::SPRITE_BUFFER + 9 * sprite_index;
    t9 const& status = m_memory[sprite_data_addr + constants::PPU::SPRITE_STATUS];
    t9 const& offset = m_memory[sprite_data_addr + constants::PPU::SPRITE_OFFSET];
    t9 const& size = m_memory[sprite_data_addr + constants::PPU::SPRITE_SIZE];
    t9 const& pos_x = m_memory[sprite_data_addr + constants::PPU::SPRITE_X_POS];
    t9 const& pos_y = m_memory[sprite_data_addr + constants::PPU::SPRITE_Y_POS];
    t9 const& transform = m_memory[sprite_data_addr + constants::PPU::SPRITE_TRANSFORM];
    t9 const& neg_colour = m_memory[sprite_data_addr + constants::PPU::SPRITE_NEG_COLOUR];
    t9 const& zero_colour = m_memory[sprite_data_addr + constants::PPU::SPRITE_ZERO_COLOUR];
    t9 const& pos_colour = m_memory[sprite_data_addr + constants::PPU::SPRITE_POS_COLOUR];
    SpriteData sprite{status, offset, size, pos_x, pos_y, transform, 
        neg_colour, zero_colour, pos_colour};

    // if sprite inactive return immediately
    if (sprite.format == constants::PPU::FORMAT_NONE) return;

    // if sprite offscreen return immediately
    int right = sprite.pos_x + sprite.size_x * sprite.scale_x;
    if (sprite.pos_x >= constants::PPU::SCREEN_PIXEL_WIDTH || right < 0)
    {
        // sprite is horizontially offscreen
        return;
    }

    int bottom = sprite.pos_y + sprite.size_y * sprite.scale_y;
    if (sprite.pos_y >= constants::PPU::SCREEN_PIXEL_HEIGHT || bottom < 0)
    {
        // sprite is vertically offscreen
        return;
    }

    switch (sprite.format)
    {
        case constants::PPU::FORMAT_BICHROME:
        case constants::PPU::FORMAT_BICHROME_NO_ZERO:
            load_1_trit_sprite_into_temp(sprite);
            break;
        case constants::PPU::FORMAT_THREE_TRIT:
        case constants::PPU::FORMAT_THREE_TRIT_NO_ZERO:
            load_3_trit_sprite_into_temp(sprite);
            break;
        case constants::PPU::FORMAT_NINE_TRIT:
        case constants::PPU::FORMAT_NINE_TRIT_NO_ZERO:
            load_9_trit_sprite_into_temp(sprite);
            break;
        default:
            // unknown sprite format, stop
            return;
    }

    apply_transform_to_temp(sprite);

    copy_sprite_temp(sprite);
}

void PPU::load_1_trit_sprite_into_temp(SpriteData const& sprite)
{
    bool zero_transparent = (sprite.format == constants::PPU::FORMAT_BICHROME_NO_ZERO);

    int size_in_pixels = sprite.size_x * sprite.size_y;
    int size_in_trytes = size_in_pixels / 9;
    // trits might overflow into next tryte - account for these at the end
    int remaining_trits = size_in_pixels % 9;

    for (int i = 0; i < size_in_trytes; ++i)
    {
        int tryte_offset = sprite.offset + i;
        if (tryte_offset > 9841) tryte_offset -= 19683;

        t9 data = m_memory[constants::Addr::SPRITEMAP_MID + tryte_offset];
        // get trits
        std::array<int8_t, 9> pixel_trits = data.get_trit_array();
        // convert trits into colours - work backwards
        for (int j = 0; j < 9; ++j)
        {
            int8_t trit = pixel_trits[8 - j];
            uint32_t colour = 0x00000000;
            if (trit == -1)
            {
                colour = sprite.neg_colour.get_bits();
            }
            else if (trit == 0 && !zero_transparent)
            {
                colour = sprite.zero_colour.get_bits();
            }
            else if (trit == 1)
            {
                colour = sprite.pos_colour.get_bits();
            }
            m_sprite_temp[9 * i + j] = colour;
        }
    }

    // fetch remaining trits, if any
    if (remaining_trits > 0)
    {
        int tryte_offset = sprite.offset + size_in_trytes;
        if (tryte_offset > 9841) tryte_offset -= 19683;

        t9 data = m_memory[constants::Addr::SPRITEMAP_MID + tryte_offset];
        // get trits
        std::array<int8_t, 9> pixels = data.get_trit_array();
        // convert pixel trits into colours - work backwards
        for (int j = 0; j < remaining_trits; ++j)
        {
            int8_t trit = pixels[8 - j];
            uint32_t colour = 0x00000000;
            if (trit == -1)
            {
                colour = sprite.neg_colour.get_bits();
            }
            else if (trit == 0 && !zero_transparent)
            {
                colour = sprite.zero_colour.get_bits();
            }
            else if (trit == 1)
            {
                colour = sprite.pos_colour.get_bits();
            }
            m_sprite_temp[9 * size_in_trytes + j] = colour;
        }
    }
}

void PPU::load_3_trit_sprite_into_temp(SpriteData const& sprite)
{
    bool zero_transparent = (sprite.format == constants::PPU::FORMAT_THREE_TRIT_NO_ZERO);

    // convert trifles in sprite map into colours in temp cache
    
    int size_in_pixels = sprite.size_x * sprite.size_y;
    int size_in_trytes = size_in_pixels / 3;
    int remaining_trifles = size_in_trytes % 3;
    int palette_cache_offset = 27 * sprite.palette + 364;

    for (int i = 0; i < size_in_trytes; ++i)
    {
        int tryte_offset = sprite.offset + size_in_trytes;
        if (tryte_offset > 9841) tryte_offset -= 19683;

        t9 data = m_memory[constants::Addr::SPRITEMAP_MID + tryte_offset];
        std::array<int, 3> pixels = data.get_trifles();
        // convert pixel trifles into colours - work backwards
        for (int j = 0; j < 3; ++j)
        {
            int trifle = pixels[2 - j];
            uint32_t colour = m_palette_cache[palette_cache_offset + trifle].get_bits();
            if (trifle == 0 && zero_transparent)
            {
                // don't draw pixels pointing to palette colour 0 if zeros are transparent
                colour = 0x00000000;
            }
            m_sprite_temp[3 * i + j] = colour;
        }
    }

    // fetch remaining trifles, if any
    if (remaining_trifles > 0)
    {
        int tryte_offset = sprite.offset + size_in_trytes;
        if (tryte_offset > 9841) tryte_offset -= 19683;

        t9 data = m_memory[constants::Addr::SPRITEMAP_MID + tryte_offset];
        std::array<int, 3> pixels = data.get_trifles();
        // convert pixel trifles into colours - work backwards
        for (int j = 0; j < remaining_trifles; ++j)
        {
            int trifle = pixels[2 - j];
            uint32_t colour = m_palette_cache[palette_cache_offset + trifle].get_bits();
            if (trifle == 0 && zero_transparent)
            {
                // don't draw pixels pointing to palette colour 0 if zeros are transparent
                colour = 0x00000000;
            }
            m_sprite_temp[3 * size_in_trytes + j] = colour;
        }
    }
}

void PPU::load_9_trit_sprite_into_temp(SpriteData const& sprite)
{
    bool zero_transparent = (sprite.format == constants::PPU::FORMAT_NINE_TRIT_NO_ZERO);
    uint32_t zero_colour_bits = sprite.zero_colour.get_bits();

    int size = sprite.size_x * sprite.size_y;
    for (int i = 0; i < size; ++i)
    {
        // get offset into sprite map - sprite memory wraps around
        int tryte_offset = sprite.offset + i;
        if (tryte_offset > 9841) tryte_offset -= 19683;

        t9 data = m_memory[constants::Addr::SPRITEMAP_MID + tryte_offset];
        uint32_t colour = Colour(data).get_bits();
        if (zero_transparent && colour == zero_colour_bits)
        {
            // don't draw pixels matching set zero colour if in "NO_ZERO" format
            colour = 0x00000000;
        }

        m_sprite_temp[i] = colour;
    }
}

void PPU::apply_transform_to_temp(SpriteData const& sprite)
{
    switch (sprite.transform)
    {
        case constants::PPU::TRANSFORM_IDENTITY:
            // nothing to be done
            break;
        case constants::PPU::TRANSFORM_FLIP_X:
            for (int col = 0; col < sprite.size_x; ++col)
            {
                int temp = 0;
                for (int row = 0; row < sprite.size_y / 2; ++row)
                {
                    temp = m_sprite_temp[(row * sprite.size_x) + col];
                    m_sprite_temp[(row * sprite.size_x) + col] = m_sprite_temp[(sprite.size_y - 1 - row) * sprite.size_x + col];
                    m_sprite_temp[(sprite.size_y - 1 - row) * sprite.size_x + col] = temp;
                }
            }
            break;
        case constants::PPU::TRANSFORM_FLIP_Y:
            for (int row = 0; row < sprite.size_y; ++row)
            {
                int temp = 0;
                int row_start = row * sprite.size_x;
                for (int col = 0; col < sprite.size_x / 2; ++col)
                {
                    temp = m_sprite_temp[row_start + col];
                    m_sprite_temp[row_start + col] = m_sprite_temp[row_start + (sprite.size_x - 1 - col)];
                    m_sprite_temp[row_start + (sprite.size_x - 1 - col)] = temp;
                }
            }
            break;
        case constants::PPU::TRANSFORM_FLIP_X_AND_Y:
            // flip in x
            for (int row = 0; row < sprite.size_y; ++row)
            {
                int temp = 0;
                int row_start = row * sprite.size_x;
                for (int col = 0; col < sprite.size_x / 2; ++col)
                {
                    temp = m_sprite_temp[row_start + col];
                    m_sprite_temp[row_start + col] = m_sprite_temp[row_start + (sprite.size_x - 1 - col)];
                    m_sprite_temp[row_start + (sprite.size_x - 1 - col)] = temp;
                }
            }
            // then flip in y
            for (int col = 0; col < sprite.size_x; ++col)
            {
                int temp = 0;
                for (int row = 0; row < sprite.size_y / 2; ++row)
                {
                    temp = m_sprite_temp[(row * sprite.size_x) + col];
                    m_sprite_temp[(row * sprite.size_x) + col] = m_sprite_temp[(sprite.size_y - 1 - row) * sprite.size_x + col];
                    m_sprite_temp[(sprite.size_y - 1 - row) * sprite.size_x + col] = temp;
                }
            }
            break;
        default:
            // unknown transform, do nothing
            break;
    }
}

void PPU::copy_sprite_temp(SpriteData const& sprite)
{
    int framebuf_start = (constants::PPU::SCREEN_PIXEL_WIDTH * sprite.pos_y) + sprite.pos_x;
    int sub_pixel_x = 0; // each "big" pixel in sprite is (x_scale)*(y_scale) - keep track of sub-pixels
    int sub_pixel_y = 0;
    int sprite_row = 0; // big pixels in sprite (x_size)*(y_size)
    int sprite_col = 0;
    // draw sprite on screen, row by row
    for (int pixel_row = 0; pixel_row < sprite.size_x * sprite.scale_y; ++pixel_row)
    {
        int row_start = framebuf_start + (constants::PPU::SCREEN_PIXEL_WIDTH * pixel_row);
        sub_pixel_x = 0;
        sprite_col = 0;
        for (int pixel_col = 0; pixel_col < sprite.size_x * sprite.scale_x; ++pixel_col)
        {
            uint32_t colour = m_sprite_temp[sprite.size_x * sprite_row + sprite_col];

            // final check - is pixel onscreen and not transparent?
            // if both true, copy it to output framebuffer
            int pixel_offset = row_start + pixel_col;
            bool pixel_onscreen = pixel_offset >= 0 && pixel_offset < m_output_framebuffer.size();
            bool pixel_visible = (colour != 0x00000000);

            if (pixel_onscreen && pixel_visible)
            {
                m_output_framebuffer[row_start + pixel_col] = colour;
            }

            // increment sprite col
            ++sub_pixel_x;
            if (sub_pixel_x == sprite.scale_x)
            {
                sub_pixel_x = 0;
                ++sprite_col;
            }
        }

        // increment sprite row
        ++sub_pixel_y;
        if (sub_pixel_y == sprite.scale_y)
        {
            sub_pixel_y = 0;
            ++sprite_row;
        }
    }
}

void PPU::increment_frame_counter()
{
    t9& frame_counter_low = m_memory[constants::Addr::FRAME_COUNTER];
    ++frame_counter_low;
    if (frame_counter_low.get_value() == -9841)
    {
        // overflow
        t9& frame_counter_high = m_memory[constants::Addr::FRAME_COUNTER + 1];
        ++frame_counter_high;
    }
}

}

