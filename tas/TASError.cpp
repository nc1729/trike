#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "tas/TASError.h"

namespace tas
{

void asm_error_handler(std::string const& input_filename, 
    std::string const& file_string, TASError const& err)
{
    // break file_string into lines
    std::vector<std::string> file_lines;
    std::string line;
    for (char c : file_string)
    {
        if (c == '\n')
        {
            file_lines.push_back(line);
            line = "";
        }
        else
        {
            line += c;
        }
    }

    file_lines.push_back(line);

    std::cerr << "File: " << input_filename << '\n';
    std::cerr << "Line: " << err.line_number << "\n\n";
    std::cerr << "\"" << file_lines[err.line_number - 1] << "\"\n\n";
    size_t count = 0;
    while (count < err.col_number)
    {
        std::cerr << "-";
        count++;
    }
    std::cerr << "-^\n\n";
    std::cerr << "Error: " << err.what() << "\n\n";
}
}