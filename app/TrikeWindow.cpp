#include "app/App.h"
#include "app/TrikeWindow.h"
#include "common/constants.h"
#include "lib/imgui/imgui.h"

#include <algorithm>

TrikeWindow::TrikeWindow(App& app) : AppWindow(app)
{
    m_blue_screen.resize(constants::PPU::SCREEN_PIXEL_HEIGHT * constants::PPU::SCREEN_PIXEL_WIDTH);
    std::fill(m_blue_screen.begin(), m_blue_screen.end(), 0xffff0000);
}

void TrikeWindow::draw()
{
    fetch_image_data();

    float menu_bar_height = ImGui::GetFrameHeight();
    ImVec2 display_size = ImGui::GetIO().DisplaySize;
    ImVec2 trike_window_size = { display_size.x, display_size.y - menu_bar_height };

    ImGui::SetNextWindowPos({ 0, menu_bar_height });
    ImGui::SetNextWindowSize(trike_window_size); // fixed aspect ratio
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0f, 0.0f});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoTitleBar 
        | ImGuiWindowFlags_NoDocking 
        | ImGuiWindowFlags_NoResize 
        | ImGuiWindowFlags_NoMove
        | ImGuiWindowFlags_NoScrollbar
        | ImGuiWindowFlags_NoScrollWithMouse
        | ImGuiWindowFlags_NoBringToFrontOnFocus;
    ImGui::Begin("trike", &m_open, window_flags);

    // set flag if window is focused - app can use this to determine whether to send
    // keyboard input to trike
    m_focused = ImGui::IsWindowFocused();

    // ImGui overrides SDL_ScaleMode for textures
    // this is set in ImGui_ImplSDLRenderer3_SetupRenderState
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerFromTex);
    
    ImGui::Image((ImTextureID)(intptr_t)m_app.trike_texture, trike_window_size);
    ImGui::End();
    ImGui::PopStyleVar(2);
}

void TrikeWindow::fetch_image_data()
{
    m_image_data = m_blue_screen.data();
    if (m_app.trike.is_on())
    {
        m_image_data = m_app.trike.get_framebuffer_ptr();
    }

    // copy image data to SDL texture
    uint32_t* texture_pixels = nullptr;
    void* temp = nullptr;
    int pitch = 0;
    SDL_LockTexture(m_app.trike_texture, NULL, &temp, &pitch);
    texture_pixels = static_cast<uint32_t*>(temp);
    // copy image data pixels to texture
    for (int row = 0; row < constants::PPU::SCREEN_PIXEL_HEIGHT; ++row)
    {
        uint32_t* row_ptr = static_cast<uint32_t*>(texture_pixels + row * pitch / 4);
        for (int col = 0; col < constants::PPU::SCREEN_PIXEL_WIDTH; ++col)
        {
            row_ptr[col] = m_image_data[row * constants::PPU::SCREEN_PIXEL_WIDTH + col];
        }
    }
    SDL_UnlockTexture(m_app.trike_texture);
}