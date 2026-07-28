#include "app/App.h"
#include "app/AppWindow.h"
#include "app/ConsoleWindow.h"
#include "app/DebuggerWindow.h"
#include "app/DisassemblerWindow.h"
#include "app/DiskManagerWindow.h"
#include "app/MemoryWindow.h"
#include "app/TrikeWindow.h"
#include "common/util.hpp"
#include "trike/Disk.h"

#include "lib/imgui/imgui.h"
#include "lib/imgui/imgui_impl_sdl3.h"
#include "lib/imgui/imgui_impl_sdlrenderer3.h"

#include <memory>
#include <string>
#include <vector>

App::App()
{
    // set up windows
    windows.emplace_back(std::make_unique<TrikeWindow>(*this));
    trike_window = dynamic_cast<TrikeWindow*>(windows.back().get());
    windows.emplace_back(std::make_unique<ConsoleWindow>(*this));
    console_window = dynamic_cast<ConsoleWindow*>(windows.back().get());
    windows.emplace_back(std::make_unique<DebuggerWindow>(*this));
    debugger_window = dynamic_cast<DebuggerWindow*>(windows.back().get());
    windows.emplace_back(std::make_unique<DisassemblerWindow>(*this));
    disassembler_window = dynamic_cast<DisassemblerWindow*>(windows.back().get());
    windows.emplace_back(std::make_unique<DiskManagerWindow>(*this));
    disk_manager_window = dynamic_cast<DiskManagerWindow*>(windows.back().get());
    windows.emplace_back(std::make_unique<MemoryWindow>(*this));
    memory_window = dynamic_cast<MemoryWindow*>(windows.back().get());

    // read settings from file
    AppSettings::read_settings_file(settings_file_path, settings);

    // load disks pointed to from settings file
    for (int i = 0; i < 3; ++i)
    {
        if (settings.disk_paths[i].empty()) continue;

        try
        {
            trike::Disk* disk = new trike::Disk(settings.disk_paths[i]);
            disks[i] = disk;
        }
        catch (trike::DiskError const& e)
        {
            // do nothing if disk can't be loaded
        }
    }

    // load debugger breakpoints from settings file
    for (auto const& [addr, state] : settings.breakpoints)
    {
        trike.debugger.add_breakpoint(addr);
        if (!state)
        {
            trike.debugger.disable_breakpoint(addr);
        }
    }
}

App::~App()
{
    // destroy disk(s)
    for (int i = 0; i < 3; ++i)
    {
        if (disks[i]) delete disks[i];
        disks[i] = nullptr;
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_DestroyAudioStream(stream);
}

void App::tick()
{
    // Start the Dear ImGui frame
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    draw_main_menu_bar();

    // trike window is always open
    trike_window->open();
    // draw all windows
    for (std::unique_ptr<AppWindow> const& window : windows)
    {
        if (window->is_open())
        {
            window->draw();
        }
    }

    if (trike.is_on() && trike_window_is_focused())
    {
        keyboard.handle_keypress();
    }

    if (trike.is_on() 
        && (trike.debugger.get_cpu_state() == trike::CPU::State::RUNNING
            || trike.debugger.get_cpu_state() == trike::CPU::State::SLEEP)
        )
    {
		// work out how many cycles we should tick for this frame based on how much time has elapsed since last frame
        this_tick_start = SDL_GetTicks();
        uint64_t elapsed_time_in_ms = this_tick_start - last_tick_start;
        uint64_t cycles_to_tick = elapsed_time_in_ms * constants::CPU::CYCLES_PER_SECOND / 1000;
        if (cycles_to_tick > constants::CPU::CYCLES_PER_SECOND / 10)
        {
            // if we're trying to tick more than 1/10th of a second's worth of cycles,
            // something has gone wrong - probably a breakpoint in the host debugger
            // in this case, just tick for 1/10th of a second to keep things moving and avoid crashing
            cycles_to_tick = constants::CPU::CYCLES_PER_SECOND / 10;
        }

        for (uint64_t i = 0; i < cycles_to_tick; ++i)
        {
            trike.tick();
        }
        last_tick_start = this_tick_start;

        // put sound data into SDL audio stream
        // how many packets do we need to send?
        uint64_t packets_to_send = cycles_to_tick / constants::APU::PACKET_CYCLE_SIZE;
        for (uint64_t i = 0; i < packets_to_send; ++i)
        {
            int16_t const* ptr = trike.get_audiobuffer_ptr();
            SDL_PutAudioStreamData(stream, ptr, constants::APU::PACKET_BYTE_SIZE);
        }
    }

    // rendering
    ImGui::Render();
    SDL_RenderClear(renderer);
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
    SDL_RenderPresent(renderer);
}

void App::start_trike(bool debugger_on)
{
    if (trike.has_crashed())
    {
        trike.turn_off();
    }

    // read ROM file and load into trike memory
    std::string ROM_string;
    try
    {
        ROM_string = util::read_file(settings.ROM_path);
        if (!trike.load_program(ROM_string, constants::Addr::ROM_START))
        {
            ROM_err = "Invalid ROM file - ROM string must be a valid sequence of trytes (characters in set a-m, 0, A-M) and its length must be a multiple of 3.";
        }
    }
    catch (util::FileReadError& err)
    {
        ROM_err = err.what();
    }

    if (!ROM_err.empty())
    {
        // don't load trike if ROM is invalid
        return;
    }

    // connect keyboard on port 0
    trike.connect_device(&keyboard, 0);
    // connect console on port 1
    trike.connect_device(&console, 1);

    // insert disks
    for (int i = 0; i < 3; ++i)
    {
        if (disks[i])
        {
            // disks might have changed - remove what's already there
            trike.remove_disk(i);
            trike.insert_disk(disks[i], i);
        }
    }

    SDL_ResumeAudioStreamDevice(stream);

    trike.turn_on(constants::Addr::ROM_START, debugger_on);
    last_tick_start = SDL_GetTicks();
}

void App::stop_trike()
{
    trike.turn_off();
    SDL_PauseAudioStreamDevice(stream);
    this_tick_start = 0;
    last_tick_start = 0;
}

bool App::trike_window_is_focused() const
{
    if (trike_window)
    {
        return trike_window->is_focused();
    }
    else
    {
        return false;
    }
}

void App::draw_main_menu_bar()
{
    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("Start"))
        {
            draw_start_menu();
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View"))
        {
            draw_view_menu();
            ImGui::EndMenu();
        }
        

        if (ImGui::BeginMenu("Tools"))
        {
            draw_tools_menu();
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Settings"))
        {
            draw_settings_menu();
            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }
}

void App::draw_start_menu()
{
    
    if (trike.is_on())
    {
        if (ImGui::MenuItem("Stop trike"))
        {
            stop_trike();
        }
    }
    else
    {
        if (ImGui::MenuItem("Start trike"))
        {
            start_trike();
        }
    }

    ImGui::Separator();

    if (ImGui::MenuItem("Load ROM..."))
    {
        SDL_ShowOpenFileDialog(ROM_file_SDL_callback,
            this, window, m_ROM_filters, 1, nullptr, false);
    }

    ImGui::Separator();

    std::string ROM_menu_str = "ROM: ";
    if (!settings.ROM_path.empty())
    {
        ROM_menu_str += settings.ROM_path.filename().string();
    }
    else
    {
        ROM_menu_str += "[NO ROM]";
    }
    ImGui::MenuItem(ROM_menu_str.c_str());

    ImGui::Separator();

    if (ImGui::MenuItem("Load disks..."))
    {
        disk_manager_window->open();
    }

    ImGui::Separator();

    for (int disk_num = 0; disk_num < 3; ++disk_num)
    {
        std::string disk_menu_str = "Disk " + std::to_string(disk_num) + ": ";
        if (disks[disk_num])
        {
            disk_menu_str += disks[disk_num]->get_path().filename().string();
        }
        else
        {
            disk_menu_str += "[NO DISK]";
        }
        ImGui::MenuItem(disk_menu_str.c_str());
    }
}

void App::draw_view_menu()
{
    if (ImGui::MenuItem("Fix aspect ratio"))
    {
        set_window_aspect_ratio();
    }
    if (ImGui::IsItemHovered())
    {
        ImGui::SetTooltip("Fix the trike display to be in 3:2 ratio");
    }
}

void App::draw_tools_menu()
{
    if (ImGui::MenuItem("Console", NULL, console_window->is_open()))
    {
        if (console_window->is_open())
        {
            console_window->close();
        }
        else
        {
            console_window->open();
        }
    }

    if (ImGui::MenuItem("Disassembler", NULL, disassembler_window->is_open()))
    {
        if (disassembler_window->is_open())
        {
            disassembler_window->close();
        }
        else
        {
            disassembler_window->open();
        }
    }

    if (ImGui::MenuItem("Debugger", NULL, debugger_window->is_open()))
    {
        if (debugger_window->is_open())
        {
            debugger_window->close();
        }
        else
        {
            debugger_window->open();
        }
    }

    if (ImGui::MenuItem("Memory viewer", NULL, memory_window->is_open()))
    {
        if (memory_window->is_open())
        {
            memory_window->close();
        }
        else
        {
            memory_window->open();
        }
    }
}

void App::draw_settings_menu()
{
    if (ImGui::MenuItem("Load settings..."))
    {
        SDL_ShowOpenFileDialog(settings_file_SDL_callback,
            this, window, m_settings_filters, 1, nullptr, false);
    }

    if (ImGui::MenuItem("Save settings.json"))
    {
        AppSettings::write_settings_file(settings_file_path, settings);
    }
}

void App::set_window_aspect_ratio()
{
    int height = 0;
    int width = 0;
    SDL_GetWindowSize(window, &width, &height);
    int menu_bar_height = static_cast<int>(ImGui::GetFrameHeightWithSpacing());
    height = width * 2 / 3 + menu_bar_height;
    SDL_SetWindowSize(window, width, height);
    settings.trike_window_width = width;
}

void SDLCALL App::settings_file_SDL_callback(void* app_ptr, const char* const* filelist, int filter)
{
    App* app = static_cast<App*>(app_ptr);
    (void)filter; // appease Werror=unused_parameter
    if (!app) return;

    if (!filelist) return;
    if (filelist[0])
    {
        std::filesystem::path settings_path(filelist[0]);
        AppSettings::read_settings_file(settings_path, app->settings);
    }
}

void SDLCALL App::ROM_file_SDL_callback(void* app_ptr, const char* const* filelist, int filter)
{
    App* app = static_cast<App*>(app_ptr);
    (void)filter; // appease Werror=unused_parameter
    if (!app) return;

    if (!filelist) return;
    if (filelist[0])
    {
        std::filesystem::path ROM_path(filelist[0]);
        try
        {
            app->ROM_string = util::read_file(ROM_path);
            if (!util::string_is_trytes(app->ROM_string))
            {
                throw std::runtime_error("Invalid ROM file - ROM string must be a valid sequence of trytes (characters in set a-m, 0, A-M) and its length must be a multiple of 3.");
            }
        }
        catch (util::FileReadError const& file_err)
        {
            app->ROM_err = std::string(file_err.what());
            app->ROM_string = "";
        }
        catch (std::runtime_error const& runtime_err)
        {
            app->ROM_err = std::string(runtime_err.what());
            app->ROM_string = "";
        }

        app->settings.ROM_path = ROM_path;
        AppSettings::write_settings_file(app->settings_file_path, app->settings);
    }
}

void SDLCALL App::disk_file_SDL_callback(void* app_ptr, const char* const* filelist, int filter)
{
    App* app = static_cast<App*>(app_ptr);
    (void)filter; // appease Werror=unused_parameter
    if (!app) return;

    int disk_number = app->disk_number_to_load;

    if (!filelist) return;
    if (filelist[0])
    {
        std::filesystem::path selected_disk_path(filelist[0]);
        try
        {
            if (app->disks[disk_number])
            {
                // destroy old disk
                delete app->disks[disk_number];
                app->disks[disk_number] = nullptr;
            }

            // make new disk
            app->disks[disk_number] = new trike::Disk(selected_disk_path);
        }
        catch (trike::DiskError const& e)
        {
            app->disk_err = std::string(e.what());
            app->disks[disk_number] = nullptr;
        }

        app->settings.disk_paths[disk_number] = selected_disk_path;
        AppSettings::write_settings_file(app->settings_file_path, app->settings);
    }
}