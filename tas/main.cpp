#include <iostream>
#include <string>
#include <vector>

#define CLI11_HAS_CODECVT 0
#include "lib/CLI11/CLI11.hpp"
#include "tas/TASOptions.h"
#include "tas/tas.h"

int main(int argc, char** argv)
{
    CLI::App app{ "Converts a collection of ternary assembly (.tas) files \
        into ternary object files (.to), which are then linked (if required) \
        to an output ternary file (.tri). Use the disk_writer tool to convert \
        .tri files into a trike disk."};
    
    std::vector<std::string> input_filenames;
    tas::TASOptions options;

    // input files
    app.add_option("-i,--input_files,input", input_filenames, "One or more input files (relative to current directory)");

    app.add_flag("-c", options.no_link, "Assemble, but don't link");
    app.add_option("-o", options.output_filename, "Name of output file; if none given, ternary output will be written to stdout");
    app.add_option("--addr", options.main_address, "Address in memory of main block; a six-char septavingt string");
    app.add_option("--notaslib", options.no_taslib, "Don't link built-in taslib definitions");

    // parse command line arguments, populating options
    CLI11_PARSE(app, argc, argv);

    // run assembler and linker
    return tas::tas(input_filenames, options);
}