# trike

> A (ternary) computer ... is the equivalent of a tricycle for our minds. - _(not quite) Steve Jobs_

trike is an emulator for a fantasy ternary computer, which runs on balanced ternary logic rather than the conventional binary logic used by most computers. Rather than bits, a ternary computer uses _trits_ as the fundamental unit of information, which can be in one of three states: +, 0 or -.

![Screenshot of trike demo disk](trike_welcome.png) ![Screenshot of trike debugging tools](trike_debug_tools.png)

## Features

### CPU
- 12MHz RISC CPU with 26 9-trit general purpose registers, which can be used as long 18-trit registers by certain instructions (LOAD, SAVE etc)
- CPU also includes program counter, stack pointer and flags register, and can handle software and hardware interrupts; up to 729 interrupts can be set up, and can be triggered at 27 different priority levels
- Special TOP (Ternary OPerator) instruction allows for all 19,683 possible binary tritwise operations to be performed natively, so all ternary logic is possible
- TJMP instruction allows conditional jumps to three destinations depending on sign of SIGN flag (similar to Fortran's arithmetic IF statement)
- 531,441 9-trit trytes of accessible memory - this contains trike ROM, stack, PPU data and so on.

### Graphics
- 243x162 60Hz output display, capable of displaying three tile layers and a sprite layer, or alternatively a 243x162 9-trit (19,683) colour tritmap.
- Tiles are 9x9 3-trit colour tritmaps; up to 729 tiles can be loaded at once into tilemap memory, and then the three 36x27 tile buffers can reference these and one of 27 palettes defined in palette memory.
- Up to 81 sprites can be loaded at once, in several formats (1-trit, 3-trit, 9-trit colour), with a maximum size of 81x81 pixels. All sprite data must fit inside 19,683 tryte spritemap memory.
- trike's PPU can also run in tritmap mode - in this mode, tiles and sprites are not drawn, and instead 243x162 trytes of video memory are used as a 9-trit tritmap framebuffer, allowing for arbitrary graphics to be drawn to the screen (although similarly to the Game Boy Advance, trike cannot run quickly enough to allow for full screen redraws at 60fps).

### Audio
- 9 channels for audio - 2 square wave, 2 sawtooth, 2 triangle, 2 waveform and 1 noise channel.
- Channels have attack, sustain and decay timers for smoothly phasing notes in and out.

### I/O
- 27 device slots for I/O - currently a keyboard and console are implemented.
- trike can also read from and write to correctly formatted disk files - these are emulated disks, capable of storing 3^18 = 387,420,489 pages of data, where each page is 19,683 trytes. Up to 3 disks can be connected at once, but read/write operations can only be performed on one disk at a time.

### Tools
- Simple GUI app displays output from trike and provides rudimentary debugger, disassembler and live memory viewer.
- Ternary assembler tas, which converts trike assembly files into ternary `.tri` files that can be loaded into trike and run as programs.
- Disk writer utility for combining ternary `.tri` blobs into `.td` disk files.

## Building

trike is mainly a C++20 project, and its build system is CMake. Main external dependency is [SDL3](https://libsdl.org/), which can be installed on each of the supported platforms following their instructions. All other dependencies are included in the `lib` folder and are provided with their respective licenses.

### Windows

Visual Studio 2022 and above should be used. Pull the project, and Visual Studio should be able to configure and run CMake automatically. You may need to set the environment variable `SDL3_DIR` in `CMakePresets.json` (or `CMakeSettings.json`) so that MSVC can find the SDL3 installation on your system.

### Mac

SDL3 can be installed using [Homebrew](https://brew.sh/) - `brew install sdl3` should work. CMake should then be able to pick up the SDL3 package automatically and use it in its build. The XCode build tools are also required (to install the clang compiler etc) but XCode was not used in trike's development and is not currently supported for building the project.
The `build.sh` is a short script used for automating debug/release builds via the command line.

### Debian-based distributions

SDL3 is available in Ubuntu-26.04 via `apt install sdl3-dev`. Other distros may need to install SDL3 manually and use environment variables to tell CMake and your compiler where it is.
The `build.sh` is a short script used for automating debug/release builds via the command line.

## Documentation and getting started

Some example programs are given in `demos` folder. More specifics on trike internals are given in the (in-progress) [reference document](reference.md).

Have fun!

## One last thing...

All code in this repository, except for the `libs` folder containing third-party dependencies, is written by me. Aside from the occasional Visual Studio smart autocomplete, it is fully organic and free-range; I did not use AI prompting or similar tooling.