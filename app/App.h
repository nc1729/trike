#pragma once

#include "app/AppSettings.h"
#include "app/devices/TrikeConsole.h"
#include "app/devices/TrikeKeyboard.h"
#include "common/constants.h"
#include "trike/Computer.h"
#include "trike/Disk.h"
#include <SDL3/SDL.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class AppWindow;
class ConsoleWindow;
class DebuggerWindow;
class DisassemblerWindow;
class DiskManagerWindow;
class MemoryWindow;
class TrikeWindow;


class App
{
public:
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_AudioStream* stream = nullptr;

    // placeholder data for trike window
    std::vector<uint32_t> blue_screen{constants::PPU::SCREEN_PIXEL_HEIGHT * constants::PPU::SCREEN_PIXEL_WIDTH, 0xffff0000};

    // windows
    std::vector<std::unique_ptr<AppWindow>> windows;
    ConsoleWindow* console_window;
    TrikeWindow* trike_window;
    MemoryWindow* memory_window;
    DebuggerWindow* debugger_window;
    DisassemblerWindow* disassembler_window;
    DiskManagerWindow* disk_manager_window;

    trike::Computer trike;

    std::string ROM_string;
    std::array<trike::Disk*, 3> disks = {{nullptr, nullptr, nullptr}};
    int disk_number_to_load = 0;

    // devices
    TrikeConsole console;
    TrikeKeyboard keyboard;

    std::string disk_err;
    std::string ROM_err;

    // settings saved in settings.json file
    AppSettings settings;
    std::filesystem::path settings_file_path{"settings.json"};

    uint64_t this_tick_start = 0;
    uint64_t last_tick_start = 0;

    App();
    ~App();
    void tick();
    float time_since_last_trike_tick = 0.0f;

    void start_trike(bool debugger_on = false);
    void stop_trike();

    bool trike_window_is_focused() const;

    // trike image data
    SDL_Surface* trike_surface = nullptr;
    SDL_Texture* trike_texture = nullptr;
    uint32_t* image_data = nullptr;
    // image placeholder data
    // show placeholder image when trike is off
    std::vector<uint32_t> m_blue_screen;

    // main menu bar at top of screen
    void draw_main_menu_bar();
    void draw_start_menu();
    void draw_view_menu();
    void draw_tools_menu();
    void draw_settings_menu();

    void set_window_aspect_ratio();

    // SDL_ShowOpenFileDialog requires a callback to be triggered when the OS dialog box is closed
    // reads what it can from given settings file and updates app.settings accordingly
    static void settings_file_SDL_callback(void* app_ptr, const char* const* filelist, int filter);
    // filter for SDL settings dialog (only want to select .json files)
    SDL_DialogFileFilter m_settings_filters[1] = { {"JSON file", "json"} };

    // SDL_ShowOpenFileDialog requires a callback to be triggered when the OS dialog box is closed
    // reads from ROM file and verifies it is valid
    static void SDLCALL ROM_file_SDL_callback(void* app_ptr, const char* const* filelist, int filter);
    // filter for SDL ROM dialog (only want to select .tri files)
    SDL_DialogFileFilter m_ROM_filters[1] = { {"ternary file", "tri"} };

    // SDL_ShowOpenFileDialog requires a callback to be triggered when the OS dialog box is closed
    // creates a Disk object if it can and adds the new Disk to app's Disk array
    static void SDLCALL disk_file_SDL_callback(void* app_ptr, const char* const* filelist, int filter);
    // filter for SDL disk dialog (only want to select .td files)
    SDL_DialogFileFilter m_disk_filters[1] = { {"trike disk file", "td"} };


};