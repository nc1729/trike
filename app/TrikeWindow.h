#pragma once

#include "app/App.h"
#include "app/AppWindow.h"
#include "common/constants.h"

#include <SDL3/SDL.h>

#include <cstdint>
#include <vector>

class TrikeWindow : public AppWindow
{
public:
    TrikeWindow(App& app);
    ~TrikeWindow() {};

    // make ImGui draw calls here
    void draw();
private:
    // trike image data
    uint32_t* m_image_data = nullptr;
    // show placeholder image when trike is off
    std::vector<uint32_t> m_blue_screen;
    SDL_Texture* m_image_texture = nullptr;

    // if trike is on, refresh 
    void fetch_image_data();
};