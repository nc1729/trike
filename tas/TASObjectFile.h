#pragma once

#include <map>
#include <string>

#include "lib/nlohmann/json.hpp"

namespace tas
{
    class TASObjectFile
    {
    public:
        std::string filename;
        // length of assembled ternary machine code (in trytes)
        int length = 0;
        // output from assembler
        std::string assembly;
        // declared constants
        std::map<std::string, std::string> consts;
        // jump destination labels
        std::map<std::string, int> dests;

        TASObjectFile() {};
        // read from json file
        TASObjectFile(nlohmann::json const& input_json);

        nlohmann::json output_to_json();
    };
}