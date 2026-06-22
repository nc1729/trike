#pragma once
#include <string>
#include <vector>

#include "common/Address.h"
#include "common/t9.h"
#include "tas/TASObjectFile.h"
#include "tas/TASError.h"
#include "tas/TASOptions.h"

namespace tas
{
    int tas(std::vector<std::string> const& input_filenames,
        TASOptions& options);

    // for testing purposes - assemble and link a single string
    std::string tas(std::string const& input, 
        Address const& start_addr);

    TASObjectFile make_taslib();
}