#pragma once

#include "common/Address.h"

namespace disasm
{
/*
Options

command-line options for disasm executable
*/
struct Options
{
    std::string output_filename;
    Address start_addr;
};

}