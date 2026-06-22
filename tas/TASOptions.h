#pragma once

#include "common/constants.h"

#include "lib/nlohmann/json.hpp"
#include <string>

namespace tas
{

struct TASOptions
{
    // if true, tas will assemble given files into ternary object files (with extension .to)
    // but will not attempt to link these into a single output
    bool no_link = false;

    // if true, built-in taslib definitions will not be linked
    bool no_taslib = false;

    // linker will search for a main block, and will put this at the given main address
    // linker will not succeed if main block does not exist
    std::string main_address;
    
    // linker will edit a single file as its output (either a .td disk or a .tri ternary blob)
    // this option determines its name
    std::string output_filename;
};

}