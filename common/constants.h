#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <string_view>

class Address;

namespace constants
{

// lookup table for septavingt chars
inline std::string_view constexpr schars = "MLKJIHGFEDCBA0abcdefghijklm";

// trit lookup table - trits arranged low, mid, high
// for example, the 15th entry in this table corresponds to 1: 00+,
// so the corresponding entry is {1, 0, 0}
std::array<std::array<int8_t, 3>, 27> extern const trit_table;

/*
useful addresses
*/
namespace Addr
{
    // $MMMM-$Lmmm: ROM and trikelib
    // 39,366 trytes reserved for system ROM and inbuilt helper programs
    Address extern const ROM_START;

    // $KMMM-Kmmm: stack
    Address extern const STACK_START;

    // $JMMM-JMmm: status and control trytes
    Address extern const PPU_STATUS;
    Address extern const FRAME_COUNTER;
    Address extern const TILE_LAYER_0_OFFSET_X;
    Address extern const TILE_LAYER_0_OFFSET_Y;
    Address extern const DEVICE_STATUS;
    // disk control tryte
    // set trit 0 to send read/write request to disk 0
    // set trit 1 to send read/write request to disk 1
    // set trit 2 to send read/write request to disk 2
    // when a request is sent active disk changes to that disk and disk op is performed
    // disk 0 ops take priority over disk 1 which takes priority over disk 2
    Address extern const DISK_CONTROL;
    // disk page - set which page on requested disk should be read/written
    Address extern const DISK_PAGE;

    // $JGMM-JGmm: PPU palette data
    // 27 palettes (-13 to 13) of 27 colours each
    Address extern const PALETTES;

    // $JFMM-JCmm: tile buffers
    // 3 tile layers - each layer is 36*27 trytes - so 36*27*3 = 2,916 trytes total
    // in each tryte, the high 3 trits point to palette to be used,
    // the low 6 trits point to the tile offset in the tilemap
    Address extern const TILE_BUFFER_0;
    Address extern const TILE_BUFFER_1;
    Address extern const TILE_BUFFER_2;

    // $JAMM-$JAKm : audio channel control trytes
    // 9 trytes per channel, 9 channels
    Address extern const AUDIO_CHANNELS;

    // $JdMM-$JdKm: disk metadata
    // 81 trytes for each disk containing info on each disk - last accessed page, disk size,
    // disk read/write status, disk name
    Address extern const DISK_INFO;

    // $JgMM-Jgmm: sprite buffer
    // table of 81 9-tryte entries
    // 9 trytes are sprite metadata - status, offset in spritemap, size,
    // x and y positions, transforms etc
    Address extern const SPRITE_BUFFER;

    // $JlMM-$Jmmm: jump table
    // 729*2 trytes containing pointers to interrupt handlers
    // these should be set by user programs (some will be set by ROM for system use)
    // non-negative interrupt numbers are guaranteed free for user
    Address extern const JUMP_TABLE_START;
    // handy for offsets - points to interrupt $00
    Address extern const JUMP_TABLE_MID;

    // $IMMM-$Immm: device buffers
    Address extern const DEVICE_BUFFERS;

    // $HMMM-$Hmmm: disk buffer
    // 19,683 trytes containing copy of current page on active disk
    // send read request 
    Address extern const DISK_BUFFER;

    // $GMMM-Gmmm: tilemap
    // 729 9x9 tiles with 3-trit colour (colours defined by palettes)
    Address extern const TILEMAP;

    // $FMMM-Fmmm: spritemap
    // 19,683 trytes of sprite RAM
    // sprite buffer entries provide offsets into this data
    Address extern const SPRITEMAP;
    Address extern const SPRITEMAP_MID;

    // $GMMM-$Fmmm: framebuffer
    // 39,366 trytes encoding a 243x162 9-trit colour image
    // when PPU is set to tritmap mode, tiles and sprites are not used
    // instead, programs can draw directly to this memory
    Address extern const TRITMAP;

    // $EMMM-$Emmm: SYSTEM
    // reserved for trike internals - scratch for trikelib etc
    Address extern const SYSTEM;

    // $DMMM-$mmmm: WORK RAM
    // 354,294 trytes of free memory, guaranteed to be free for user programs
    Address extern const WORK_RAM;

    Address extern const WORK_RAM_END;
}

namespace CPU
{
    // aim for 12MHz clock speed
    int inline constexpr CYCLES_PER_SECOND = 12'000'000;

    // STACK flag values - gives the status of the stack pointer
    int inline constexpr STACK_OVERFLOW = 1;
    int inline constexpr STACK_OK = 0;
    int inline constexpr STACK_UNDERFLOW = -1;
}

namespace APU
{
    // trike generates 48000Hz sound - so should generate a sample 48000 times a second
    int inline constexpr TICKS_PER_SECOND = 48000;
    // number of CPU cycles per tick
    int inline constexpr TICK_RATE = constants::CPU::CYCLES_PER_SECOND / TICKS_PER_SECOND;

	int inline constexpr SAMPLES_PER_MS = TICKS_PER_SECOND / 1000;

    // stereo sound, 16-bit samples for each channel
    int inline constexpr BYTES_PER_SAMPLE = 2 * sizeof(int16_t);

    // app requests audio data in packets of 1ms
    int inline constexpr PACKET_MS_SIZE = 1;
    int inline constexpr PACKET_CYCLE_SIZE = PACKET_MS_SIZE * constants::CPU::CYCLES_PER_SECOND / 1000;
    int inline constexpr PACKET_SAMPLE_SIZE = SAMPLES_PER_MS * PACKET_MS_SIZE;
    int inline constexpr PACKET_BYTE_SIZE = PACKET_SAMPLE_SIZE * BYTES_PER_SAMPLE;

    // ringbuffer contains 50 packets - 50ms of audio data
    int inline constexpr RINGBUFFER_PACKET_SIZE = 50;
	int inline constexpr RINGBUFFER_MS_SIZE = PACKET_MS_SIZE * RINGBUFFER_PACKET_SIZE;
    int inline constexpr RINGBUFFER_SAMPLE_SIZE = SAMPLES_PER_MS * RINGBUFFER_MS_SIZE;
	int inline constexpr RINGBUFFER_BYTE_SIZE = RINGBUFFER_SAMPLE_SIZE * BYTES_PER_SAMPLE;

    // size of trytes of channel control trytes
    int inline constexpr CHANNEL_SIZE = 9;

    int inline constexpr INTERRUPT_PRIORITY = 7;

    /*
    channel control tryte offsets
    */
    // overall channel control tryte
    // low 3 trits are set by user - command the channel to play or loop
    // mid 3 trits are read-only - status/phase of the channel
    // high 3 trits are read-only - what kind of channel is this (SQUARE, TRIANGLE etc)
    int inline constexpr CONTROL = 0;
    // playing sound is either in ATTACK, SUSTAIN or DECAY phase
    // at the beginning of a phase, the COUNTER tryte is written with the remaining
    // number of ms that phase will play - this is read-only
    int inline constexpr COUNTER = 1;
    // mid 3 trits are left channel volume (0-26), low 3 trits are right channel (0-26)
    int inline constexpr VOLUME = 2;
    // required frequency to play sound (unsigned t9 where 0 == 19683 Hz)
    int inline constexpr FREQUENCY = 3;
    // time (in ms) for ATTACK phase of sound envelope to play
    int inline constexpr ATTACK_TIME = 4;
    // time (in ms) for SUSTAIN phase of sound envelope to play
    int inline constexpr SUSTAIN_TIME = 5;
    // time (in ms) for DECAY phase of sound envelope to play
    int inline constexpr DECAY_TIME = 6;
    // used for miscellanous channel-specific data
    int inline constexpr DATA_LOW = 7;
    int inline constexpr DATA_HIGH = 8;

    /*
    control tryte low values
    user sets this to command the channel to play
    */
    int inline constexpr STOP = 0;
    // play note a single time, then revert to OFF
    int inline constexpr PLAY = 1;
    // play note over and over again
    int inline constexpr LOOP = -1;

    /*
    control tryte mid values - read only (regenerated on channel phase change)
    which phase is the channel in
    */
    // channel is not playing
    int inline constexpr QUIET = 0;
    // channel is playing with volume rising to desired volume
    int inline constexpr ATTACK = 1;
    // channel is playing at desired volume
    int inline constexpr SUSTAIN = 2;
    // channel is playing with volume falling from desired volume towards zero
    int inline constexpr DECAY = 3;

    /*
    control tryte high values - read only (regenerated on channel phase change)
    just helper trits to easily tell which channel type this is
    */
    int inline constexpr SQUARE = 0;
    int inline constexpr SAWTOOTH = 1;
    int inline constexpr TRIANGLE = 2;
    int inline constexpr WAVEFORM = 3;
    int inline constexpr NOISE = 4;

    /*
    square wave duty cycle values (set DATA_LOW lowest trit to one of these)
    */
    int inline constexpr DUTY_ONE_HALF = 0;
    int inline constexpr DUTY_ONE_THIRD = 1;
    int inline constexpr DUTY_ONE_QUART = -1;

    std::array<double, 27> extern const volume_values;
}



namespace Device
{
    // DeviceManager should read/write devices every millisecond
    int inline constexpr TICKS_PER_SECOND = 1000;
	// number of CPU cycles per tick
    int inline constexpr TICK_RATE = constants::CPU::CYCLES_PER_SECOND / TICKS_PER_SECOND;


    int inline constexpr BUF_SIZE = 729;
    // default priority for device interrupts
    int inline constexpr DEFAULT_INTERRUPT_PRIORITY = 6;

    // status tryte
    
    // trit 0: connection status
    size_t inline constexpr CONNECT_FLAG = 0;
    namespace ConnectFlag
    {
        int inline constexpr DISCONNECTED = 0;
        int inline constexpr CONNECTED = 1;
        int inline constexpr ERROR = -1;
    }

    // trit 3-5: status code
    // current device status
    namespace Status
    {
        int inline constexpr DEVICE_WRITE_REQ = -9 - 3 - 1;
        int inline constexpr DEVICE_WRITING = -9 - 3;
        int inline constexpr DEVICE_WRITE_COMPLETE = -9 - 3 + 1;

        int inline constexpr DEVICE_READ_REQ = -9 + 3 - 1;
        int inline constexpr DEVICE_READING = -9 + 3;
        int inline constexpr DEVICE_READ_COMPLETE = -9 + 3 + 1;

        int inline constexpr IDLE = 0;

        int inline constexpr TRIKE_WRITE_REQ = 9 - 3 - 1;
        int inline constexpr TRIKE_WRITING = 9 - 3;
        int inline constexpr TRIKE_WRITE_COMPLETE = 9 - 3 + 1;

        int inline constexpr TRIKE_READ_REQ = 9 + 3 - 1;
        int inline constexpr TRIKE_READING = 9 + 3;
        int inline constexpr TRIKE_READ_COMPLETE = 9 + 3 + 1;
    }

    // trit 6-8: information code
    // extra information about device state can be put here
    namespace Info
    {
        // device sent a read/write request, but trike could not be interrupted
        // device should respond by raising its priority and trying again, or waiting
        int inline constexpr TRIKE_BUSY = -13;

        // tried to connect device, but this port was full
        int inline constexpr PORT_FULL = -12;

        // nothing to report
        int inline constexpr NONE = 0;

        // trike/device sent a read request, but there was no data to send
        int inline constexpr NO_DATA = 1;
    }
}

namespace Disk
{
    // DiskManager should read/write disks every 100th of a second
    // disk operations are slow so do them less frequently
    int inline constexpr TICKS_PER_SECOND = 100;
    // number of CPU cycles per tick
    int inline constexpr TICK_RATE = constants::CPU::CYCLES_PER_SECOND / TICKS_PER_SECOND;

    // have to qualify this name as "PAGE_SIZE" macro is used in emscripten builds
    int inline constexpr TRIKE_PAGE_SIZE = 19683;

    namespace Control
    {
        // control trits
        // trit 0 : disk 0
        // trit 1 : disk 1
        // trit 2 : disk 2
        // values:
        // + : read requested, 0: complete/no request, -: write requested
        // DiskManager will set this to zero when a read/write is completed
        int inline constexpr READ_REQ = 1;
        int inline constexpr RW_COMPLETE = 0;
        int inline constexpr WRITE_REQ = -1;
    }

    namespace Header
    {
        int inline constexpr RW_STATUS = 6;
        int inline constexpr SIZE = 7;
        int inline constexpr NAME = 18;
    }

    // status trytes
    namespace Info
    {
        // location of status flags - CPU reads/writes to these to begin disk read/write
        int inline constexpr FLAGS_OFFSET = 0;
        // names for disk flag access
        // + : disk connected and ready, 0 : disk disconnected, - : disk error
        size_t inline constexpr DISK_STATUS_FLAG = 0;
        int inline constexpr CONNECTED = 1;
        int inline constexpr DISCONNECTED = 0;
        int inline constexpr DISK_ERROR = -1;
        // + : read/write, 0: read-only, - : write-only
        size_t inline constexpr RW_STATUS_FLAG = 1;
        int inline constexpr WRITE_ONLY = -1;
        int inline constexpr READ_ONLY = 0;
        int inline constexpr OK = 1;

        // unsigned t18 indicating size of disk
        int inline constexpr SIZE_OFFSET = 3;
        // up to 63 trytes (with terminator 000) for disk name, accessible by CPU
        int inline constexpr NAME_OFFSET = 18;
    }

    int inline constexpr INFO_SIZE = 81;
    int inline constexpr INTERRUPT_PRIORITY = 3;
}

/*
interrupt constants
*/
namespace Interrupt
{
    // interrupt pin status
    int inline constexpr INTERRUPT_DISABLED = -1;
    int inline constexpr INTERRUPT_READY = 0;
    int inline constexpr INTERRUPT_RAISED = 1;

    // raise_interrupt return types
    int inline constexpr PIN_DISABLED = -1;
    int inline constexpr PIN_SUCCESS = 0;
    int inline constexpr PIN_BUSY = 1;

    namespace Pin
    {
        size_t inline constexpr RESET = 0; // hardware reset
        size_t inline constexpr CLOCK = 1; // write time to memory at regular intervals
        size_t inline constexpr CPU = 2; // CPU - software interrrupts
        size_t inline constexpr PPU = 3; // graphics
        size_t inline constexpr DISK = 4; // disk I/O
        size_t inline constexpr APU = 5; // audio
        size_t inline constexpr FPU = 6; // possible floating-point unit

        // top nine pins are for devices - any device can use any pin
        size_t inline constexpr DEV_PIN_0 = 9;
        size_t inline constexpr DEV_PIN_1 = 10;
        size_t inline constexpr DEV_PIN_2 = 11;
        size_t inline constexpr DEV_PIN_3 = 12;
        size_t inline constexpr DEV_PIN_4 = 13;
        size_t inline constexpr DEV_PIN_5 = 14;
        size_t inline constexpr DEV_PIN_6 = 15;
        size_t inline constexpr DEV_PIN_7 = 16;
        size_t inline constexpr DEV_PIN_8 = 17;
    }

    namespace Priority
    {
        int inline constexpr HIGHEST = 13;
        int inline constexpr LOWEST = -13;
    }

    namespace Type
    {
        // $MM-Mm - device connected
        int inline constexpr DEVICE_ZERO_CONNECTED = (27 * -13) - 13;
        int inline constexpr device_connected_interrupt_num(int device_num)
        {
            return DEVICE_ZERO_CONNECTED + device_num;
        }

        // $LM-Lm - device disconnected
        int inline constexpr DEVICE_ZERO_DISCONNECTED = (27 * -12) - 13;
        int inline constexpr device_disconnected_interrupt_num(int device_num)
        {
            return DEVICE_ZERO_DISCONNECTED + device_num;
        }

        // $KM-Km - device requesting data write from trike
        int inline constexpr DEVICE_ZERO_TRIKE_WRITE_REQUEST = (27 * -11) - 13;
        int inline constexpr device_trike_write_request_interrupt_num(int device_num)
        {
            return DEVICE_ZERO_TRIKE_WRITE_REQUEST + device_num;
        }

        // $JM-Jm - device has written to buffer, request trike read from it 
        int inline constexpr DEVICE_ZERO_TRIKE_READ_REQUEST = (27 * -10) - 13;
        int inline constexpr device_trike_read_request_interrupt_num(int device_num)
        {
            return DEVICE_ZERO_TRIKE_READ_REQUEST + device_num;
        }

        // $IM-Im - trike requested data from device, interrupt when complete
        int inline constexpr DEVICE_ZERO_WRITE_COMPLETE = (27 * -9) - 13;
        int inline constexpr device_write_complete_interrupt_num(int device_num)
        {
            return DEVICE_ZERO_WRITE_COMPLETE + device_num;
        }

        // $HM-Hm - trike requested device read buffer, interrupt when device finished
        int inline constexpr DEVICE_ZERO_READ_COMPLETE = (27 * -8) - 13;
        int inline constexpr device_read_complete_interrupt_num(int device_num)
        {
            return DEVICE_ZERO_READ_COMPLETE + device_num;
        }

        // $GM-Gm : PPU interrupts
        int inline constexpr PPU = -7;
        // $Ga : PPU has finished drawing frame, ready for writing
        int inline constexpr PPU_READY = 27 * PPU + 1;

        // $DM-Dm : disk interrupts
        int inline constexpr DISK_WRITE_FAIL_READ_ONLY = (27 * -4) - 4;
        int inline constexpr DISK_WRITE_FAIL_BAD_DISK = (27 * -4) - 3;
        int inline constexpr DISK_WRITE_FAIL_BAD_PAGE = (27 * -4) - 2;
        int inline constexpr DISK_WRITE_SUCCESS = (27 * -4) - 1;
        // $D0 - generic disk interrupt
        int inline constexpr DISK_INTERRUPT = (27 * -4);
        int inline constexpr DISK_READ_SUCCESS = (27 * -4) + 1;
        int inline constexpr DISK_READ_FAIL_BAD_PAGE = (27 * -4) + 2;
        int inline constexpr DISK_READ_FAIL_BAD_DISK = (27 * -4) + 3;
        int inline constexpr DISK_READ_FAIL_WRITE_ONLY = (27 * -4) + 4;
        // $Dk - disk 0 connected
        int inline constexpr DISK_ZERO_CONNECTED = (27 * -4) + 11;
        // $Dl, $Dm - disk 1, 2 connected
        // $DK - disk 0 disconnected
        int inline constexpr DISK_ZERO_DISCONNECTED = (27 * -4) - 11;

        // $CM-Cm : generic device interrupts
        int inline constexpr DEVICE_ZERO_GENERAL = (27 * -3) - 13;
        int inline constexpr device_general_interrupt_num(int device_num)
        {
            return DEVICE_ZERO_GENERAL + device_num;
        }

        // $AM-AE : audio channel interrupts - channels 0 to 8
        int inline constexpr APU = -1;
        int inline constexpr AUDIO_CHANNEL_READY = 27 * APU - 13;
        int inline constexpr audio_channel_ready_interrupt_num(int channel_num)
        {
            return AUDIO_CHANNEL_READY + channel_num;
        }
    }
}

namespace PPU
{
    // PPU should draw frames at 60Hz
    int inline constexpr TICKS_PER_SECOND = 60;
    // number of CPU cycles per tick
    int inline constexpr TICK_RATE = constants::CPU::CYCLES_PER_SECOND / TICKS_PER_SECOND;

    /*
    general constants
    */
    int inline constexpr SCREEN_PIXEL_HEIGHT = 162;
    int inline constexpr SCREEN_PIXEL_WIDTH = 243;
    int inline constexpr SCREEN_SIZE = SCREEN_PIXEL_HEIGHT * SCREEN_PIXEL_WIDTH;

    int inline constexpr PALETTE_COUNT = 27;
    int inline constexpr COLOURS_PER_PALETTE = 27;

    int inline constexpr SCREEN_TILE_HEIGHT = 18;
    int inline constexpr SCREEN_TILE_WIDTH = 27;
    int inline constexpr PIXELS_PER_TILE = 9;
    int inline constexpr TILE_BUFFER_TILE_HEIGHT = 27;
    int inline constexpr TILE_BUFFER_TILE_WIDTH = 36;
    int inline constexpr TILE_BUFFER_TILE_SIZE = TILE_BUFFER_TILE_HEIGHT * TILE_BUFFER_TILE_WIDTH;
    int inline constexpr TILE_BUFFER_PIXEL_HEIGHT = TILE_BUFFER_TILE_HEIGHT * PIXELS_PER_TILE;
    int inline constexpr TILE_BUFFER_PIXEL_WIDTH = TILE_BUFFER_TILE_WIDTH * PIXELS_PER_TILE;
    int inline constexpr TILE_BUFFER_SIZE = TILE_BUFFER_PIXEL_HEIGHT * TILE_BUFFER_PIXEL_WIDTH;
    
    int inline constexpr SPRITE_COUNT = 81;

    int inline constexpr INTERRUPT_PRIORITY = 9;

    /*
    PPU_STATUS flags
    */
    // PPU mode flag - set to determine PPU's draw mode
    size_t inline constexpr MODE_FLAG = 0;
    // PPU will not draw to screen, use VRAM as free memory if required
    int inline constexpr PPU_OFF = 0;
    // PPU will draw using tilemaps, spritemaps and palettes
    // allows for faster drawing, but with constraints
    int inline constexpr TILE_MODE = 1;
    // use VRAM as 243x162 9-trit framebuffer
    // only limit is CPU speed - tough to render whole screen every frame!
    int inline constexpr TRITMAP_MODE = -1;

    // PPU status flag - trike can read this to determine what PPU is doing
    size_t inline constexpr STATUS_FLAG = 1;
    // PPU has finished its work - trike programs can edit VRAM
    int inline constexpr FINISHED = 0;
    // trike sets this to signal to PPU that contents of VRAM should be drawn
    int inline constexpr READY = 1;
    // PPU is working - should not touch VRAM or status trytes at this time
    int inline constexpr WORKING = -1;

    /*
    sprite metadata
    */
    // status tryte
    // high 3 trits are sprite's palette, if used (shared with tile palettes)
    // low 3 trits are format code
    int inline constexpr SPRITE_STATUS = 0;
    // don't draw anything - disable this sprite
    int inline constexpr FORMAT_NONE = 0;
    // 1-trit colour, use sprite metadata colours for positive, zero, negative trit colours
    int inline constexpr FORMAT_BICHROME = 1;
    // 1-trit colour, but zero is transparent
    int inline constexpr FORMAT_BICHROME_NO_ZERO = -1;
    // 3-trit colour, use given sprite palette to find colours
    int inline constexpr FORMAT_THREE_TRIT = 3;
    // 3-trit colour, but zero is transparent
    int inline constexpr FORMAT_THREE_TRIT_NO_ZERO = -3;
    // 9-trit colour - each tryte in sprite memory converts to unique colour
    int inline constexpr FORMAT_NINE_TRIT = 9;
    // 9-trit colour - but if pixel colour matches zero colour in metadata,
    // do not draw that pixel
    int inline constexpr FORMAT_NINE_TRIT_NO_ZERO = -9;

    // offset tryte
    // pointer to sprite's data in spritemap
    // spritemap pointers wrap around, so be careful sprite data doesn't overrun
    int inline constexpr SPRITE_OFFSET = 1;

    // sprite size - size of sprite in x and y
    // used to tell PPU how many trytes to read from sprite data
    // mid 3 trits are unsigned size in pixels in x
    // low 3 trits are unsigned size in pixels in y
    // a size of 0 wraps around to 27, so all sizes from 1x1 to 27x27 are possible
    // max size of a sprite in spritemap is therefore 729 trytes
    int inline constexpr SPRITE_SIZE = 2;

    // sprite position in x
    // can be out of bounds - any part of sprite out of bounds won't be drawn
    int inline constexpr SPRITE_X_POS = 3;
    // sprite position in y
    // can be out of bounds - any part of sprite out of bounds won't be drawn
    int inline constexpr SPRITE_Y_POS = 4;

    // sprite transformations
    // high 3 trits are transformation code - up to 27 built-in transformations
    // mid 3 trits are unsigned scale in x - x1 to x27 (0 for x27 scale)
    // low 3 trits are unsigned scale in y - x1 to x27 (0 for x27 scale)
    int inline constexpr SPRITE_TRANSFORM = 5;
    int inline constexpr TRANSFORM_IDENTITY = 0;
    int inline constexpr TRANSFORM_FLIP_X = 1;
    int inline constexpr TRANSFORM_FLIP_Y = 3;
    int inline constexpr TRANSFORM_FLIP_X_AND_Y = 4;

    // colours used by 1-trit sprites
    // zero colour is special - in FORMAT_NINE_TRIT_NO_ZERO mode if a pixel
    // colour matches the zero colour it is not drawn
    int inline constexpr SPRITE_NEG_COLOUR = 6;
    int inline constexpr SPRITE_ZERO_COLOUR = 7;
    int inline constexpr SPRITE_POS_COLOUR = 8;

    // colours are encoded by single trytes RGB, where R, G and B
    // can take values -13 to 13: the following array maps these values
    // to equally spaced values in 0-255
    std::array<uint32_t, 27> extern const colour_values;
}

namespace tas
{

std::map<std::string, int8_t> extern const short_regs;
std::map<std::string, int8_t> extern const long_regs;
std::string extern const reg_chars;

}

}