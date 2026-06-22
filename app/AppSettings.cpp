#include "app/AppSettings.h"
#include "common/util.hpp"
#include "lib/nlohmann/json.hpp"

#include <array>
#include <filesystem>
#include <fstream>
#include <stdexcept>

bool AppSettings::read_settings_file(std::filesystem::path const& file_path, AppSettings& settings)
{
    std::ifstream settings_file{file_path};

    if (!settings_file)
    {
        // couldn't open settings file
        return false;
    }

    // read from settings file
    nlohmann::json settings_json;
    try
    {
        settings_file >> settings_json;
    }
    catch (const std::exception& e)
    {
        // catch all exceptions json library might throw and give up
        return false;
    }

    if (settings_json.contains("ROM_path"))
    {
        settings.ROM_path = settings_json["ROM_path"].get<std::string>();
    }
    
    if (settings_json.contains("disk_path0"))
    {
        settings.disk_paths[0] = settings_json["disk_path0"].get<std::string>();
    }
    if (settings_json.contains("disk_path1"))
    {
        settings.disk_paths[1] = settings_json["disk_path1"].get<std::string>();
    }
    if (settings_json.contains("disk_path2"))
    {
        settings.disk_paths[2] = settings_json["disk_path2"].get<std::string>();
    }

    if (settings_json.contains("breakpoints"))
    {
        nlohmann::json breakpoints_json = settings_json["breakpoints"];
        for (auto const& [breakpoint_str_addr, value] : breakpoints_json.items())
        {
            if (util::string_is_addr(breakpoint_str_addr))
            {
                int raw_addr_int = util::septavingt_str_to_int(breakpoint_str_addr);
                std::array<t9, 2> addr_trytes = util::int_to_trytes(raw_addr_int);
                int addr_int = util::trytes_to_int_addr(addr_trytes[0], addr_trytes[1]);
                
                bool state = value.get<bool>();

                settings.breakpoints[addr_int] = state;
            }
        }
    }

    if (settings_json.contains("trike_window_width"))
    {
        settings.trike_window_width = settings_json["trike_window_width"].get<int>();
    }

    return true;
}

bool AppSettings::write_settings_file(std::filesystem::path const& file_path, AppSettings& settings)
{
    std::ofstream settings_file{file_path};

    if (!settings_file)
    {
        // can't write to settings file
        return false;
    }

    nlohmann::json settings_json;

    if (!settings.ROM_path.empty())
    {
        settings_json["ROM_path"] = settings.ROM_path.string();
    }

    if (!settings.disk_paths[0].empty())
    {
        settings_json["disk_path0"] = settings.disk_paths[0].string();
    }
    if (!settings.disk_paths[1].empty())
    {
        settings_json["disk_path1"] = settings.disk_paths[1].string();
    }
    if (!settings.disk_paths[2].empty())
    {
        settings_json["disk_path2"] = settings.disk_paths[2].string();
    }

    nlohmann::json breakpoints;
    for (auto const& [addr, state] : settings.breakpoints)
    {
        breakpoints[util::int_to_be_str(addr)] = state;
    }

    settings_json["breakpoints"] = breakpoints;

    settings_json["trike_window_width"] = settings.trike_window_width;

    try
    {
        settings_file << settings_json;
    }
    catch (const std::exception& e)
    {
        // catch all exceptions json library might throw and give up
        return false;
    }

    return true;
}