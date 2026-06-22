# trike - Quick reference

## Table of contents

- [Balanced septavingtesmal](#balanced-septavingtesmal)
- [Trits and trytes](#trits-and-trytes)
- [trike memory map](#trike-memory-map)
- [CPU opcodes](#cpu-opcodes)
- [CPU interrupts](#cpu-interrupts)
- [Device I/O](#device-io)
- [Disk operations](#disk-operations)
- [Graphics](#graphics)
- [Audio](#audio)
- [tas](#tas)

## Balanced septavingtesmal

| Decimal | Balanced ternary | Balanced septavingtesmal |
| ------- | ---------------- | ------------------------ |
| -13     | ---              | M                        |
| -12     | --0              | L                        |
| -11     | --+              | K                        |
| -10     | -0-              | J                        |
| -9      | -00              | I                        |
| -8      | -0+              | H                        |
| -7      | -+-              | G                        |
| -6      | -+0              | F                        |
| -5      | -++              | E                        |
| -4      | 0--              | D                        |
| -3      | 0-0              | C                        |
| -2      | 0-+              | B                        |
| -1      | 00-              | A                        |
| 0       | 000              | 0                        |
| 1       | 00+              | a                        |
| 2       | 0+-              | b                        |
| 3       | 0+0              | c                        |
| 4       | 0++              | d                        |
| 5       | +--              | e                        |
| 6       | +-0              | f                        |
| 7       | +-+              | g                        |
| 8       | +0-              | h                        |
| 9       | +00              | i                        |
| 10      | +0+              | j                        |
| 11      | ++-              | k                        |
| 12      | ++0              | l                        |
| 13      | +++              | m                        |

For example, 5000 = 7x729 - 4x27 + 5 = gDe.

## Trits and trytes

The fundamental unit of ternary computing is the trit, which takes one of 3 states, +, 0 or -. trike uses a 9-trit _tryte_ as its smallest addressable unit of memory, which can take up to 3^9 = 19,683 possible states. With the above balanced septavingtesmal notation, trytes take values between `$MMM = ---'---'--- = -9841` and `$mmm = +++'+++'+++ = 9841`.

Certain trike instructions take 18-trit arguments, like `LOAD` and `SAVE` instructions. trike is _little-endian_, and so in memory these 18-trit/2-tryte arguments are represented with the least significant tryte first, and then the most significant tryte. For example, the value 1,000,000 ($0bCEGa in balanced septavingtesmal) would be represented as $EGa the first tryte, and $0bC the second tryte.

## trike memory map

trike only has 531,441 = 3^12 trytes of accessible memory, so addresses are given in $XYZW form rather than $00XYZW.

| Addresses           | Name | Description                       |
| ------------------- | ----- | ---------------------------- |
| $MMMM-$Lmmm         | ROM_START | 39,366 trytes reserved for ROM. `.tri` file passed to trike as ROM program will be copied into memory here. |
| $KMMM-$Kmmm         | STACK_START | 19,683 trytes of system stack. When PUSH instruction is used, 9-trit stack pointer is incremented. STACK flag will be set if stack pointer overflows or underflows. |
| $JMGM               | PPU_STATUS | PPU status tryte. Set trit 0 to + to put PPU in tile mode. Set trit 0 to - to put PPU in tritmap mode. Set trit 0 to 0 to turn PPU off. Set trit 1 to + to signal to PPU that contents of video RAM should be drawn. While drawing, PPU sets trit 1 to -. Video RAM should not be touched until this is unset. |
| $JMGL               | FRAME_COUNTER | 18-trit unsigned integer which increments once per frame drawn by the PPU. Acts as a rudimentary timer (but could run slowly if PPU is overworked) |
| $JMG0               | TILE_LAYER_0_OFFSET_X | Set to a value between 0 and 81 inclusive to push the viewport into tile layer 0 to the right. Used for screen scrolling. |
| $JMGa               | TILE_LAYER_0_OFFSET_Y | Set to a value between 0 and 81 inclusive to push the viewport into tile layer 0 downwards. Used for screen scrolling. |
| $JMGb               | TILE_LAYER_1_OFFSET_Y | Set to a value between 0 and 81 inclusive to push the viewport into tile layer 1 downwards. Used for screen scrolling. |
| $JMGc               | TILE_LAYER_1_OFFSET_X | Set to a value between 0 and 81 inclusive to push the viewport into tile layer 1 to the right. Used for screen scrolling. |
| $JMGd               | TILE_LAYER_2_OFFSET_Y | Set to a value between 0 and 81 inclusive to push the viewport into tile layer 2 downwards. Used for screen scrolling. |
| $JMGe               | TILE_LAYER_2_OFFSET_Y | Set to a value between 0 and 81 inclusive to push the viewport into tile layer 2 downwards. Used for screen scrolling. |
| $JMDM-JMDm          | DEVICE_STATUS | Each of 27 possible devices has a device status tryte. Information about connection status, general status and error information is presented here. |
| $JMdM | DISK_CONTROL | High 3 trits indicate currently active disk. Low 3 trits give connection statuses for disk 0, 1 and 2 (in trits 0, 1 and 2 respectively). |
| $JMdL | DISK_PAGE | 18-trit unsigned integer - which page on the disk is currently being accessed (or which page to request) |
| $JGMM-$JGmm | PALETTES | 27 27-tryte palettes for 3-trit colour modes. |
| $JFMM-$JEEm | TILE_BUFFER_0 | 972 trytes for tile layer 0. Each tryte represents one tile in 36x27 tile layer. High 3 trits of each entry is the palette offset, low 6 trits is the offset into the tilemap (where 729 27-tryte tiles are loaded) |
| $JEDM-$JDdm | TILE_BUFFER_1 | 972 trytes for tile layer 1. Drawn above tile layer 0. Pixels with colour 0 are transparent. |
| $JDeM-$JCmm | TILE_BUFFER_2 | 972 trytes for tile layer 2. Drawn above tile layer 0 and 1. Pixels with colour 0 are transparent. |
| $JAMM-$JAEm | AUDIO_CHANNELS | State of each of the 9 audio channels reside here. |
| $JdMM-$JdEm | DISK_INFO | 81 tryte metadata for currently loaded disk. Things like the disk size, name, its read/write status are written here after every disk op. |
| $JgMM-$Jgmm | SPRITE_BUFFER | Sprite metadata table -  81 9-tryte entries. |
| $JlMM-$Jmmm | JUMP_TABLE | 1,458 tryte array of 729 pointers to interrupt handlers for each interrupt. If interrupts are required, these should be set to their handlers on startup (on a high priority thread) |
| $IMMM-$Immm | DEVICE_BUFFERS | Each of the devices gets 729 trytes of buffer here for input/output to and from the respective device. |
| $HMMM-$Hmmm | DISK_BUFFER | 19,683 trytes per disk page - requested disk page is loaded here upon a disk read, and the contents of this buffer is copied to disk upon a write. |
| $GMMM-$Gmmm | TILEMAP | 729 27-tryte tiles are loaded here. These are indexed in the tile buffers with their low 6 trytes $MM-mm. Each tile is 9x9 and is in 3-trit colour (with the colours given by the tile's chosen palette in the tile buffer). |
| $FMMM-$Fmmm | SPRITEMAP | Raw data for 81 sprites is loaded here and is referenced in sprite buffer using 1-tryte pointer into this memory. |
| $GMMM-$Fmmm | TRITMAP | In tritmap mode, TILEMAP and SPRITEMAP memory is used for a 243x162 9-trit colour frame buffer. |
| $EMMM-$Emmm | SYSTEM | Reserved memory for system. Could be used by ROM programs for storage or internal state. |
| $DMMM-$mmmm | WORK_RAM | 354,294 trytes of memory guaranteed to be available for user programs. |

trike is currently hardwired to only access memory in the range `$00MMMM-00mmmm`. If values are accessed out of this range, the high six trits are set to 00, so for example, `$abcDEF` is equivalent to the address `$00cDEF`.

## CPU opcodes

See [opcodes.md](opcodes.md) for full list. trike's CPU is capable of basic arithmetic and arbitrary binary tritwise operations, and conditional jumps. It is designed to have roughly similar capabilities as a 6502 processor (and in principle, 6502 programs could be one-to-one mapped to trike programs).

## CPU interrupts

Interrupts can be generated by internal trike components upon a hardware change or by software using the `BREAK` instruction. The `BREAK` instruction takes a single tryte argument, where the high 3 trits are the interrupt priority (from -13 the lowest to +13 the highest) and the low 6 trits are an offset into the interrupt jump table ($MM being the first entry in the table and $mm being the last).

CPU stores its current priority value (and on reset is set to +13, so no interrupts will succeed). When interrupted, the CPU compares the incoming interrupt's priority with its current priority. If the incoming interrupt priority is greater than the current priority, interrupt will succeed. The flags register and the program counter are pushed onto the stack (in that order), the CPU priority is set to the new interrupt priority, and control jumps to the pointer in the interrupt jump table.

If a particular interrupt is not used, its entry in the jump table should be set to a dummy handler which just returns from interrupt immediately. Otherwise, successfully interrupts of that kind will jump to wherever pointed to by uninitialised data in the jump table (if not set, usually $000000, although not guaranteed). See [demos/programs/ROM/interrupts.tas](demos/programs/ROM/interrupts.tas) for an example of filling the jump table with dummy handlers upon startup.

After setting up the interrupt jump table, the CPU priority should be set to a sufficiently low value using the `PRI n` instruction. This will allow subsequent interrupts to succeed.

Internal trike components send interrupts with the following numbers:

| Interrupt number  | Description |
| ----------------  | ----------- |
| $MM               | Device was connected on port 0 |
| $ML-$Mm           | Device was connected on port 1-26 |
| $LM-$Lm           | Device on port 0-26 was disconnected |
| $KM-$Km            | Device on port 0-26 requested data from trike |
| $JM-$Jm            | Device on port 0-26 has put data into device buffer, requested read |
| $IM-$Im           | trike requested data from device on port 0-26; this interrupt is triggered when device has finished writing to buffer |
| $HM-$Hm            | trike requested device on port 0-26 read from its buffer; this interrupt is triggered when device has finished reading from buffer |
| $Ga               | PPU has finished drawing, ready for new data |
| $DD               | Disk write failed; disk is read-only |
| $DC               | Disk write failed; disk error |
| $DB               | Disk write failed; requested page is not available |
| $DA               | Disk write was successful |
| $D0               | Generic disk interrupt |
| $Da               | Disk read was successful |
| $Db               | Disk read failed; requested page is not available |
| $Dc               | Disk read failed; disk error |
| $Dd               | Disk read failed; disk is write only |
| $CM-Cm            | Generic device interrupts |
| $AM-AE            | Audio channel 0-8 ready |

This list may be expanded in future. All positive interrupt numbers $0a-mm are reserved for user-defined interrupts.

The priority of hardware interrupts is currently fixed in source code (see [common/constants.h](common/constants.h)); these may be modifiable at runtime in the future. For now, they are:

| Hardware                      | Interrupt priority |
| ----------------------------- | ------------------ |
| Audio processing unit (APU)   | +7                 |
| Devices                       | +6 (can be set on a per-device basis using Device::set_priority) |
| Disk operations               | +3                 |
| Picture processing unit (PPU) | +9                 |

## Device I/O

trike can have up to 27 devices connected at once. Devices inherit from the trike::Device class - examples of these are in [app/devices](app/devices). Devices can send read or write requests to trike - they do this by sending special interrupts to trike's CPU. The user should write an interrupt handler for these requests, which should have trike read or write from the given device's buffer. Once trike is finished handling the data, it should set the middle 3 trits in the device's status tryte to +13 (TRIKE_READ_COMPLETE) or +7 (TRIKE_WRITE_COMPLETE).
trike's DeviceManager will then read this status, copy the trike device buffer to the device's own buffer and communicate to the device that more data can be read from/written to the device's own buffer.

Device operations are performed once every 12,000 CPU cycles (once per millisecond). The theoretical maximum transfer rate for data is therefore 729,000 trytes/second.

Device API is probably a little overcomplicated and should be refactored. For now, see the examples in the [demos](demos) folder, specifically [console_test](demos/disks/console_test), [keyboard_test](demos/disks/keyboard_test), and the [welcome](demos/disks/welcome) disk.

## Disk operations

trike can also have up to 3 disks connected at once. Disks are large ternary blob files (with `.td` extension) with a particular header format:
- trytes 0-5: file signature "TRIKE\0" in 9-trit ASCII (so, first tryte is always 'T' = 84 = $0cc).
- tryte 6: read/write status. Set to 0 for read-only, -1 for write-only, 1 for read and writes allowed. So, by default, disks are read-only.
- tryte 7: disk size. Unsigned 18-trit integer which should match the size of the disk in pages (sets of 19,683 trytes). The max disk size is therefore 3^18 - 1 = 387,420,488 pages, which is equal to 7,625,597,465,304 trytes. Storing this disk in the standard tryte format (3 ASCII chars per tryte) would be over 22 terabytes!
- tryte 18-80: disk name. A 63-char (with \0 terminator) string with the name of the disk.

When a disk operation is performed, this header data is written to the disk status buffer.

To perform a disk operation:
- Check whether the required disk is connected by checking the trit 0 in the disk's flags tryte which is tryte 0 in the disk status buffer. If trit is +, disk is connected. If 0, disconnected, if -, disk error.
- Also check that disk read/write status is valid, using trit 1 in disk's flags tryte.
- If disk n connected, and disk read is required, set the DISK_PAGE trytes to the desired page. Set the DISK_CONTROL trit n to read/write request (+1 for read request, -1 for write request, 0 for none)
- DiskManager will then handle the request, filling the disk buffer with the required page (in case of a read request) or writing the disk buffer to the page on disk (in case of a write request).
- DiskManager will tick every 120,000 CPU cycles (hundred times a second). The theoretical maximum disk transfer rate is therefore 100*19,683 = 1,968,300 trytes/second.

See [demos/programs/ROM](demos/programs/ROM) for an example of reading from disk 0. All the disk programs use this ROM to read page from disk 0, which contains the program data.

## Graphics

To draw a tile to the screen:
- Ensure the PPU_STATUS tryte trit 0 is set to +, tile mode
- Ensure the PPU_STATUS tryte trit 1 is set to 0; if it is set to +, PPU has already been sent a draw command and this is pending. If it is set to -, PPU is currently drawing and user should wait until PPU sets this trit to 0.
- Next, write 27 trytes of desired tile data to the tilemap. This is a 9x9 3-trit colour tile, and should be written into one of the 729 tilemap slots.
- If tile is to be on layer 1 or 2, note that colour 0 in the tile will not be rendered. Anything on lower layers drawn underneath these pixels will be visible.
- Write desired palette data into one of the 27 palette slots in the PALETTES area of memory. Each of these slots has 27 9-trit colours, one for each char M-m in the tile data.
- Write into the corresponding tryte in the required layer's tile buffer. For example, to draw a tile in the 10th row on the 5th column, the 36*9 + 5 = 329th tile should be written to. The high 3 trits indicates the offset of the palette to be used. The low 6 trits is the offset of the tile data in the tilemap.
- Each layer can be translated using the TILE_LAYER_OFFSET_X or Y trytes, which can be set to values between 0 to 81 inclusive. This allows the entire layer to be scrolled. Certain tiles will be offscreen at all times.
- When ready for PPU to draw frame, set PPU_STATUS trit 1 to +. When finished, PPU will set trit 1 to 0 and will send an interrupt to trike's CPU. User should set this to an interrupt handler that runs the logic for their application and draws the next frame to video RAM.

To draw a sprite to the screen:
- Ensure the PPU_STATUS tryte trit 0 is set to +, tile mode
- Ensure the PPU_STATUS tryte trit 1 is set to 0; if it is set to +, PPU has already been sent a draw command and this is pending. If it is set to -, PPU is currently drawing and user should wait until PPU sets this trit to 0.
- Write to an entry in the sprite buffer. Each entry is 9 trytes wide, and contains the following data:
    * tryte 0 - sprite status. High 3 trits are offset into palette table if required, low 3 trits are format code. Valid format codes are:
        - 0: NONE - sprite disabled
        - 1: BICHROME - 1-trit colour, with colours for -, 0, + derived from colour trytes in this sprite entry
        - -1: BICHROME_NO_ZERO - 1-trit colour as with BICHROME, except 0 is not drawn
        - 3: THREE_TRIT - 3-trit colour, use given palette offset
        - -3: THREE_TRIT_NO_ZERO - 3-trit colour as for THREE_TRIT, except 0 is not drawn
        - 9: NINE_TRIT - 9-trit colour, each tryte in spritemap corresponds to 1 pixel
        - -9: NINE_TRIT_NO_ZERO - 9-trit colour, but zero colour (tryte 7) is not drawn
    * tryte 1 - spritemap pointer. 9-trit pointer to the start of the sprite's data in spritemap.
    * tryte 2 - sprite size. Mid 3 trits are unsigned size in pixels in x direction, with 0 being interpreted as 27. Low 3 trits are unsigned size in pixels in y direction, with 0 being interpreted as 27. Max sprite size is therefore 27x27.
    * tryte 3 - position of top-left corner of sprite in x-axis. x = 0 is left-hand edge of screen. Any part of sprite out of bounds will not be drawn.
    * tryte 4 - position of top-left corner of sprite in y-axis. y = 0 is the top of the screen. Any part of sprite out of bounds will not be drawn.
    * tryte 5 - sprite transformations. Low 3 trits are unsigned scale transform along y-axis: x1 to x27 (set to 0 for x27 scale). Mid 3 trits are unsigned scale transform along x-axis: x1 to x27 (set to 0 for x27 scale).
    High 3 trits are transformation code. Supported transformations are:
        - 0: IDENTITY - no transformation
        - 1: FLIP_X - reflect sprite in x-axis about the sprite centre
        - 3: FLIP_Y - reflect sprite in y-axis about the sprite centre
        - 4: FLIP_X_AND_Y - reflect sprite in both x and y axes about the sprite centre.
    * tryte 6: negative colour for use by 1-trit sprites
    * tryte 7: zero colour for use by 1-trit sprites (and in NINE_TRIT_NO_ZERO mode if a tryte matches this colour it is not drawn)
    * tryte 8: positive colour for use by 1-trit sprites
- When ready for PPU to draw frame, set PPU_STATUS trit 1 to +. When finished, PPU will set trit 1 to 0 and will send an interrupt to trike's CPU. User should set this to an interrupt handler that runs the logic for their application and draws the next frame to video RAM.

To draw a tritmap to screen:
- Ensure the PPU_STATUS tryte trit 0 is set to -, tritmap mode.
- Draw 9-trit colours to trytes in tritmap memory.
- When ready for PPU to draw frame, set PPU_STATUS trit 1 to +. When finished, PPU will set trit 1 to 0 and will send an interrupt to trike's CPU. User should set this to an interrupt handler that runs the logic for their application and draws the next frame to video RAM.

## Audio

trike has 9 audio channels, each has a specific purpose:
- channels 0 and 1 are square wave generators
- channels 2 and 3 are sawtooth wave generators
- channels 4 and 5 are triangle wave generators
- channels 6 and 7 play from a user-defined waveform
- channel 8 plays noise

To play sound through a channel:
- Write data to desired channel trytes. Each entry in channel table (at memory address AUDIO_CHANNELS) has the following format:
    * tryte 0: control tryte
    * High 3 trits of control tryte are read-only, indicating the channel type. These never change:
        - 0: square wave
        - 1: sawtooth wave
        - 2: triangle wave
        - 3: user-defined waveform
        - 4: noise
    * Mid 3 trits of control tryte are read-only, indicating current status of channel:
        - 0: QUIET - channel is not playing
        - 1: ATTACK - channel is playing in attack phase, volume linearly increasing to given volume value
        - 2: SUSTAIN - channel is playing in sustain phase, volume set to given volume value
        - 3: DECAY - channel is playing in decay phase, volume linear decreasing from given volume value to zero
    * Low 3 trits of control tryte are user command - write to this to have the channel play sound:
        - 0: OFF - channel is off
        - 1: PLAY - channel should play its given sound envelope once, and then switch OFF
        - -1: LOOP - channel will play its given sound envelope until switched OFF manually
    * tryte 1: counter tryte
        - Read-only. APU writes to counter during phases, indicating time remaining for this phase
    * tryte 2: volume tryte
        - Mid 3 trits is volume of left channel (unsigned 3-trit integer from 0-26)
        - Low 3 trits is volume of right channel (unsigned 3-trit integer from 0-26)
    * tryte 3: frequency tryte
        - Set to desired frequency of sound wave. Unsigned 9-trit integer where 0 is treated as 19,683Hz (max frequency)
    * tryte 4: attack phase time
        - Set to desired length of attack phase in ms.
    * tryte 5: sustain phase time
        - Set to desired length of sustain phase in ms.
    * tryte 6: decay phase time
        - Set to desired length of decay phase in ms.
    * tryte 7, 8: data trytes
        - Extra metadata for channel
        - For a square wave channel, tryte 7 (low data tryte)'s lowest trit 0 determines duty cycle - 0 is 1/2, +1 is 1/3, -1 is 1/4.
        - For a waveform channel, the data trytes are a 18-trit pointer to 9 trytes of waveform data (27 3-trit signed samples).
- When ready to play the channel, set the low 3 trits of control tryte to PLAY (+1) or LOOP (-1).
- When sound finishes, channel will send an interrupt to CPU. This can be set to a handler to load more sound data continuously.

## tas

tas is trike's assembler, converting (almost) human readable trike assembly code into machine code that trike can run.
The following is a brief description of tas syntax. See the [demos](demos) folder for various examples of ternary assembly programs.

- tas programs are composed of statements, which can be separated by newlines or `:` chars.
- Most statements are of the form `INST reg, reg/arg`.
- Registers should be one of `AH, AL, BH, BL, ..., MH, ML` for short registers and `A, B, ..., M` for long registers. Certain instructions only take certain types of register. In particular, arithmetic instructions like `ADD` only operate on 9-trit registers, as trike has a 9-trit CPU.
- Immediate arguments for instructions can be one of the following:
    * Integers `42` are converted to 1 or 2 trytes depending on context
    * Septavingtesmal form `$abc` or `$bcdJHF`. Septavingtesmal constants must begin with a `$` char. If a long argument is expected but a short is given, the argument will be prepended with `000`. If a short argument is expected but a long is given, only the low tryte will be assembled.
    * Chars `'x'` are converted to their ASCII equivalent numbers and then to short tryte values.
    * Strings `"hello"` are converted to pointers, with the pointer pointing to the string data (in tryte ASCII) moved to the end of the file.
    * Jump labels can be used as long arguments.
- Jump labels are names satisfy the regex `[A-Z|a-z|_](::|[A-Z|a-z|0-9|_]*)*:?`. They should end with a semicolon and begin with a letter or underscore. User defined labels should not start with double underscore `__`, as these are used internally by the assembler.
- Labels from different `.tas` files can be used by prepending the label's filename to the label, then writing `::` between them. For example, if `my_label` is defined in `file1.tas`, code in `file2.tas` can point to this label using `file1::my_label`.
- `.const` declarations are of the form `.const NAME VALUE`. These can then be referenced using their names elsewhere in the code.
- `__start__` is a special token which always points to the start of the file.
- `__here__` is a special token which always points to the location of this line in the assembled file.
- Macros are defined for convenience:
    * `CALL func arg1, arg2, ..., argN` expands to `PUSH B; PUSH C; ...; SET JPH func; ...; POP C; POP B;`. Arguments are always long. A maximum of 12 arguments can be passed to a `CALL` macro.
    * `RET` expands to `PJP` as a handy synonym.
    * `FLIP` expands to `NOT`. It flips the sign of its argument (a long or short register).
- tas code tends to be one or more blocks with jump labels. Each block should end with a `RET` macro, which allows control flow to return to the `CALL` site of the block.
- A valid tas program MUST have a `main:` jump label. This label defines the entry point of the program in memory. All other code locations are defined relative to this main label.