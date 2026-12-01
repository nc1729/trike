#include <iostream>
#include <string>
#include <vector>

#include "common/constants.h"
#define CLI11_HAS_CODECVT 0
#include "lib/CLI11/CLI11.hpp"
#include "lib/nlohmann/json.hpp"

bool writer(std::vector<std::string> const& input_filenames,
    std::string const& disk_name,
    std::string const& diskmap_filename);

int main(int argc, char** argv)
{
    CLI::App app{ "Writes a collection of ternary (.tri) files \
         to a trike disk file (.td)."};
    
    std::vector<std::string> input_filenames;
    std::string disk_name;
    std::string diskmap_filename;

    // input files
    app.add_option("-i,--input_files,input", input_filenames, "One or more input files (relative to current directory)");

    app.add_option("--diskname", disk_name, "If printing a disk, can specify an ASCII 62-char name which can be read by trike");
    app.add_option("--diskmap", diskmap_filename, "If printing a disk, can point to a .json file that maps ternary blobs to required disk pages");

    // parse command line arguments, populating options
    CLI11_PARSE(app, argc, argv);

    bool success = writer(input_filenames, disk_name, diskmap_filename);

    return success ? 0 : 1;
}
