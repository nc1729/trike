#define SDL_MAIN_USE_CALLBACKS 1

#include "app/App.h"
#include "app/AppWindow.h"
#include "app/TrikeWindow.h"
#include "common/util.hpp"
#include "lib/imgui/imgui.h"
#include "lib/imgui/imgui_impl_sdl3.h"
#include "lib/imgui/imgui_impl_sdlrenderer3.h"
#include "tas/tas.h"
#include "trike/Computer.h"
#include "trike/Disk.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <fstream>
#include <string>

// global state to pass between SDL calls (temp, rethink this)
struct AppState
{
    float rect_x = 200.0f;
    float rect_y = 200.0f;
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* trike_texture = nullptr;
    SDL_Surface* trike_surface = nullptr;

    std::vector<uint32_t> blue_screen{constants::PPU::SCREEN_PIXEL_HEIGHT * constants::PPU::SCREEN_PIXEL_WIDTH, 0xffff0000};

    bool show_demo_window = true;
    bool show_trike_window = true;

    trike::Computer* trike;
    trike::Disk* disk;
    std::string disk_err;
    std::string ROM_err;
};

SDL_AppResult SDL_AppInit(void** appstate, int argc, char* argv[])
{
    /*
    setup SDL
    */
    if (!SDL_SetAppMetadata("trike app", "1.0", "com.trike.app"))
    {
        return SDL_APP_FAILURE;
    }

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK))
    {
        SDL_Log("Couldn't initialise SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    /*
    setup Dear ImGui
    */
    // setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // setup Dear ImGui style
    ImGui::StyleColorsDark();

    // create app object
    App* app = new App();
    *appstate = app;
    if (!app)
    {
        return SDL_APP_FAILURE;
    }

    // set up SDL audio stream
    const SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, 48000 };  /* signed 16-bit data, stereo, 48000Hz. */
    app->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (!app->stream)
    {
        return SDL_APP_FAILURE;
    }

    int window_width = app->settings.trike_window_width;
    bool success = SDL_CreateWindowAndRenderer("trike", window_width, window_width, SDL_WINDOW_RESIZABLE, &(app->window), &(app->renderer));
    if (!success)
    {
        SDL_Log("Couldn't initialise SDL window and renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_SetRenderVSync(app->renderer, 1);

    // ensure trike window is set to 3:2 aspect ratio (this can be changed if the user likes while the app is running, but on startup enforce this)
    app->set_window_aspect_ratio();

    // setup platform/renderer backends
    ImGui_ImplSDL3_InitForSDLRenderer(app->window, app->renderer);
    ImGui_ImplSDLRenderer3_Init(app->renderer);

    // create texture for trike video data
    app->trike_texture = SDL_CreateTexture(app->renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, 243, 162);
    if (!app->trike_texture)
    {
        return SDL_APP_FAILURE;
    }
    success = SDL_SetTextureScaleMode(app->trike_texture, SDL_SCALEMODE_NEAREST);
    if (!success)
    {
        SDL_Log("%s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    return SDL_APP_CONTINUE;
}

// handle system events - quitting app, keyboard presses etc
SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event)
{
    App* app = static_cast<App*>(appstate);

    ImGui_ImplSDL3_ProcessEvent(event);
    
    switch (event->type)
    {
        case SDL_EVENT_QUIT:
            // user closed the app
            return SDL_APP_SUCCESS;
        /*
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            // user pressed a key - send it to trike
            if (app->trike.is_on() && app->trike_window_is_focused())
            {
                app->keyboard.handle_keypress(event->key);
            }
            break;
            */
        case SDL_EVENT_WINDOW_RESIZED:
            SDL_GetWindowSize(app->window, &app->settings.trike_window_width, NULL);
            break;
        default:
            break;
    }

    return SDL_APP_CONTINUE;
}

// main loop body - runs every frame
SDL_AppResult SDL_AppIterate(void* appstate)
{
    App* app = static_cast<App*>(appstate);

    app->tick();

    return SDL_APP_CONTINUE;
}

// quit method ensures everything is cleaned up properly
void SDL_AppQuit(void* appstate, SDL_AppResult result)
{
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    if (appstate != nullptr)
    {
        App* app = static_cast<App*>(appstate);
        if (app)
        {
            // save settings on shutdown
            AppSettings::write_settings_file(app->settings_file_path, app->settings);
            SDL_DestroyTexture(app->trike_texture);
            delete app;
        }
    }
}