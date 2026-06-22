#pragma once

#include "app/App.h"
#include "app/AppWindow.h"

#include <SDL3/SDL.h>

class DiskManagerWindow : public AppWindow
{
public:
    DiskManagerWindow(App& app);
    ~DiskManagerWindow();

    // make ImGui draw calls here
    void draw();

private:
    // filter for SDL dialog (only want to select .td files)
    SDL_DialogFileFilter m_filters[1] = {{"trike disk file", "td"}};

    // SDL_ShowOpenFileDialog requires a callback to be triggered when the OS dialog box is closed
    // this creates the trike Disk object (if it can) and updates UI
    static void SDLCALL sdl_dialog_file_callback(void* app_ptr, const char* const* filelist, int filter);
};
