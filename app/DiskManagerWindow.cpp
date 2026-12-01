#include "app/App.h"
#include "app/AppSettings.h"
#include "app/DiskManagerWindow.h"
#include "trike/Disk.h"
#include "lib/imgui/imgui.h"

#include <filesystem>

DiskManagerWindow::DiskManagerWindow(App& app) : AppWindow(app)
{

}

DiskManagerWindow::~DiskManagerWindow()
{

}

void DiskManagerWindow::draw()
{
    ImGui::Begin("Disk manager", &m_open, ImGuiWindowFlags_None);

    ImGui::Text("Loaded disks:");

    if (ImGui::BeginTable("DiskTable", 4, ImGuiTableFlags_Borders))
    {
        ImGui::TableSetupColumn("Disk number");
        ImGui::TableSetupColumn("Disk name");
        ImGui::TableSetupColumn("Disk size");
        ImGui::TableSetupColumn("");
        ImGui::TableHeadersRow();

        for (int disk_num = 0; disk_num < 3; ++disk_num)
        {
            ImGui::TableNextRow();
            trike::Disk* disk = m_app.disks[disk_num];

            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%d", disk_num);

            ImGui::TableSetColumnIndex(1);
            if (disk)
            {
                if (disk->get_name().length() != 0)
                {
                    ImGui::Text("%s", disk->get_name().c_str());
                }
                else
                {
                    ImGui::Text("[NO NAME]");
                }
            }
            else
            {
                ImGui::Text("[NO DISK]");
            }

            ImGui::TableSetColumnIndex(2);
            if (disk)
            {
                ImGui::Text("%d", disk->get_disk_size());
            }

            ImGui::TableSetColumnIndex(3);

            ImGui::PushID(std::format("DiskManagerWindow::LoadButton{0}", disk_num).c_str());
            if (ImGui::Button("Load"))
            {
                // pass disk number to main App object so SDL callback can access it through there
                m_app.disk_number_to_load = disk_num;
                SDL_ShowOpenFileDialog(DiskManagerWindow::sdl_dialog_file_callback, 
                    &m_app, m_app.window, m_filters, 1, nullptr, false);
            }
            ImGui::PopID();

            ImGui::SameLine();
            ImGui::PushID(std::format("DiskManagerWindow::UnloadButton{0}", disk_num).c_str());
            if (ImGui::Button("Unload"))
            {
                // delete the disk
                if (m_app.disks[disk_num])
                {
                    delete m_app.disks[disk_num];
                    m_app.disks[disk_num] = nullptr;
                    m_app.settings.disk_paths[disk_num] = "";
                }
            }
            ImGui::PopID();
        }

        ImGui::EndTable();
    }

    ImGui::End();
}

void SDLCALL DiskManagerWindow::sdl_dialog_file_callback(void* app_ptr, const char* const* filelist, int filter)
{
    App* app = static_cast<App*>(app_ptr);
    (void)filter;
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
            app->settings.disk_paths[disk_number] = selected_disk_path;
        }
        catch(trike::DiskError const& e)
        {
            app->disk_err = std::string(e.what());
            app->disks[disk_number] = nullptr;
            app->settings.disk_paths[disk_number] = "";
        }
    }
}