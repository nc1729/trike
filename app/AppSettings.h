#pragma once

#include "common/constants.h"

#include <array>
#include <filesystem>
#include <map>
#include <utility> // for std::pair

/*
AppSettings

user can save options using a settings.json file located at the cwd
these are automatically loaded upon startup
*/
struct AppSettings
{
    std::filesystem::path ROM_path;
    // disk locations - if these are valid, disks will be automatically loaded on startup
    std::array<std::filesystem::path, 3> disk_paths;
    
    // state of debugger breakpoints
    std::map<int, bool> breakpoints;

    int trike_window_width = 1200;


    static bool read_settings_file(std::filesystem::path const& file_path, AppSettings& settings);
    static bool write_settings_file(std::filesystem::path const& file_path, AppSettings& settings);
};