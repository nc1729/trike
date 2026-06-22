#pragma once

#include "trike/Device.h"

#include <string>
#include <string_view>

class TrikeConsole : public trike::Device
{
public:
    TrikeConsole() : Device("console") {}

    bool write_input_to_buffer(std::string_view input);
    bool read_output_from_buffer(std::string& output);

protected:
};