#pragma once

#include <string>
#include <vector>
#include <stdexcept>

// TASError
// inherits from std::runtime_error, but passes the line number the error occurred on back up too
class TASError : public std::runtime_error
{
public:
    size_t const line_number;
    size_t const col_number; // where does the error start on the line?
    TASError(std::string const& err_msg, size_t line_number, size_t col_number)
        : std::runtime_error(err_msg.c_str()), line_number{line_number}, col_number{col_number} {}
};

// helper error class - passes the filename along as well
class TASLinkError : public std::runtime_error
{
public:
    std::string filename;
    TASLinkError(std::string const& err_msg, std::string const& filename = "")
        : std::runtime_error(err_msg.c_str()), filename{ filename } {}
};

class TASDisasmError : public std::runtime_error
{
public:
    TASDisasmError(std::string const& err_msg) : std::runtime_error(err_msg.c_str()) {}
};

namespace tas
{
void asm_error_handler(std::string const& input_filename, 
    std::string const& file_string, TASError const& err);
}