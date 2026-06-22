#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "lib/nlohmann/json.hpp"

struct InputFile
{
    std::string filename;
    // length of file in trytes
    int64_t length;
    // raw contents of file
    std::string contents;
};

bool writer(std::vector<std::string> const& input_filenames,
    std::string const& disk_name,
    std::string const& diskmap_filename);

std::vector<InputFile> read_input_files(std::vector<std::string> const& input_filenames);

bool parse_diskmap(std::string const& diskmap_filename,
    std::vector<InputFile> const& input_files,
    nlohmann::json& diskmap);

std::string write_disk_header(int disk_size, std::string const& disk_name);

bool output_disk(std::string const& disk_name,
    std::vector<InputFile> const& input_files, nlohmann::json const& diskmap);