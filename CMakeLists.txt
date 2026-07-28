# set minimum CMake version
cmake_minimum_required(VERSION 3.13)

# set project name
project(trike VERSION 1.0 DESCRIPTION "18-trit ternary computer emulator")

# require c++20
set(CMAKE_CXX_STANDARD 20)
set(CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# SDL3 library
if (NOT EMSCRIPTEN)
# use system package
find_package(SDL3 REQUIRED)
include_directories(${SDL3_INCLUDE_DIRS})
else()
# use local copy in web - see web/web.md
include_directories("web/include")
endif()

# compiler options
if (MSVC)
    # warning level 4
    add_compile_options(/W4)
else()
    # additional warnings
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# common - common helper code for all targets
add_library(common STATIC)
target_include_directories(common PUBLIC "${CMAKE_SOURCE_DIR}")
target_sources(common PRIVATE
    "common/Address.cpp"
    "common/Colour.cpp"
    "common/constants.cpp"
    "common/opcodes.cpp"
    "common/t9.cpp"
    "common/util.cpp"
)

# tas - trike assembler and linker
## tas-lib; library for integration into app and test executables
add_library(tas-lib STATIC)
target_include_directories(tas-lib PUBLIC "${CMAKE_SOURCE_DIR}")
target_link_libraries(tas-lib PUBLIC common)
target_sources(tas-lib PRIVATE
    "tas/Assembler.cpp"
    "tas/TASObjectFile.cpp"
    "tas/InstrType.cpp"
    "tas/Lexer.cpp"
    "tas/Linker.cpp"
    "tas/Node.cpp"
    "tas/tas.cpp"
    "tas/TASError.cpp"
    "tas/Token.cpp"
    "tas/Parser.cpp")

## tas - standalone tas executable to run on command line
add_executable(tas)
target_include_directories(tas PUBLIC "${CMAKE_SOURCE_DIR}")
target_link_libraries(tas PUBLIC tas-lib)
target_sources(tas PRIVATE
    "tas/main.cpp"
)

# test - test executable
add_executable(test)
target_include_directories(test PUBLIC "${CMAKE_SOURCE_DIR}")
target_link_libraries(test PUBLIC trike-lib tas-lib)
target_sources(test PRIVATE
    "test/main.cpp"
    "test/test.cpp"
    "test/common/t9Test.cpp"
    "test/tas/tasTest.cpp"
    "test/tas/arithTest.cpp"
)

# tools
## disk_writer - utility to convert .tri files to standard trike disk format
add_executable(disk_writer)
target_include_directories(disk_writer PUBLIC "${CMAKE_SOURCE_DIR}")
target_link_libraries(disk_writer PUBLIC common)
target_sources(disk_writer PRIVATE
    "tools/disk_writer/main.cpp"
    "tools/disk_writer/writer.cpp")

## trike - main trike core code
add_library(trike-lib STATIC)
target_include_directories(trike-lib PUBLIC "${CMAKE_SOURCE_DIR}")
target_link_libraries(trike-lib PUBLIC common)
target_sources(trike-lib PRIVATE
    "trike/APU.cpp"
    "trike/AudioChannel.cpp"
    "trike/Computer.cpp"
    "trike/CPU.cpp"
    "trike/CPUCycle.cpp"
    "trike/CPUInstructions.cpp"
    "trike/DiskManager.cpp"
    "trike/Debugger.cpp"
    "trike/Device.cpp"
    "trike/DeviceManager.cpp"
    "trike/Disk.cpp"
    "trike/Memory.cpp"
    "trike/PPU.cpp")

## tas_disasm - disassembler for tas output
add_executable(tas_disasm)
target_include_directories(tas_disasm PUBLIC "${CMAKE_SOURCE_DIR}")
target_link_libraries(tas_disasm PUBLIC common)
target_sources(tas_disasm PRIVATE
    "disasm/Disassembler.cpp"
    "disasm/main.cpp")

## tas-disasm-lib - tas disasm library for use in app executable
add_library(tas-disasm-lib STATIC)
target_include_directories(tas-disasm-lib PUBLIC "${CMAKE_SOURCE_DIR}")
target_link_libraries(tas-disasm-lib PUBLIC common)
target_sources(tas-disasm-lib PRIVATE
    "disasm/Disassembler.cpp")

## speed - demo for speed testing
#add_executable(speed_test)
#target_include_directories(speed_test PUBLIC "${CMAKE_SOURCE_DIR}")
#target_link_libraries(speed_test PUBLIC trike-lib)
#target_sources(speed_test PRIVATE
#    "test/speed/main.cpp")

## app test
add_executable(app)
target_include_directories(app PUBLIC "${CMAKE_SOURCE_DIR}")
if (MSVC)
target_link_libraries(app trike-lib tas-disasm-lib ${SDL3_LIBRARIES} "opengl32.lib")
target_link_options(app PUBLIC "/SUBSYSTEM:WINDOWS")
elseif (APPLE)
target_link_libraries(app trike-lib tas-disasm-lib ${SDL3_LIBRARIES} "-framework OPENGL")
elseif (EMSCRIPTEN)
# want a .html build out for testing
set(CMAKE_EXECUTABLE_SUFFIX ".html")
# make sure an emscripten build of SDL3 is in situ - see web/web.md
target_link_libraries(app trike-lib tas-disasm-lib ${CMAKE_SOURCE_DIR}/web/lib/libSDL3.a)
else()
target_link_libraries(app trike-lib tas-disasm-lib ${SDL3_LIBRARIES} "-ldl" "-lGL")
endif()
target_sources(app PRIVATE
    "app/App.cpp"
    "app/AppSettings.cpp"
    "app/ConsoleWindow.cpp"
    "app/DisassemblerWindow.cpp"
    "app/DebuggerWindow.cpp"
    "app/DiskManagerWindow.cpp"
    "app/MemoryWindow.cpp"
    "app/main.cpp"
    "app/devices/TrikeConsole.cpp"
    "app/devices/TrikeKeyboard.cpp"
    "app/TrikeWindow.cpp"
    "lib/imgui/imgui_demo.cpp"
    "lib/imgui/imgui_draw.cpp"
    "lib/imgui/imgui_impl_opengl3.cpp"
    "lib/imgui/imgui_impl_sdl3.cpp"
    "lib/imgui/imgui_impl_sdlrenderer3.cpp"
    "lib/imgui/imgui_tables.cpp"
    "lib/imgui/imgui_widgets.cpp"
    "lib/imgui/imgui.cpp")

# console test
add_executable(console_test)
target_include_directories(console_test PUBLIC "${CMAKE_SOURCE_DIR}")
target_link_libraries(console_test PUBLIC tas-lib trike-lib)
target_sources(console_test PRIVATE
    "app/devices/TrikeConsole.cpp"
    "test/console/main.cpp")