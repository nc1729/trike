#include <iostream>
#include <string>
#include <vector>

#include "common/util.hpp"
#define CLI11_HAS_CODECVT 0
#include "lib/CLI11/CLI11.hpp"
#include "disasm/Disassembler.h"
#include "disasm/DisasmError.h"
#include "disasm/Options.h"

int main(int argc, char** argv)
{
    CLI::App app{ "Convert a ternary file (.tri) into  \
        into ternary object files (.to), ready for linking."};
    
    std::string input_filename;
    disasm::Options options;

    // input files
    app.add_option("-i,--input_files,input", input_filename, "Input file (relative to current directory)");

    app.add_option("-o", options.output_filename, "Name of output file; if none given, ternary output will be written to stdout");

    try
    {
        app.add_option("--addr", options.start_addr, "Address in memory of start of ternary - a six char septavingt string");
    }
    catch(std::runtime_error const&)
    {
        CLI::Error err("Bad start address", "Bad start address");
        return app.exit(err);
    }

    // parse command line arguments, populating options
    CLI11_PARSE(app, argc, argv);

    // read file contents
    std::string input_str;
    try
    {
        input_str = util::read_file(input_filename);
    }
    catch (util::FileReadError& err)
    {
        if (input_filename.empty())
        {
            CLI::Error cli_error("No input file", "No input file given");
            return app.exit(cli_error);
        }

        CLI::Error cli_error(err.what(), err.what());
        return app.exit(cli_error);
    }

    Address start_addr = options.start_addr;

    std::vector<t9> input_trytes;
    if (util::string_is_trytes(input_str))
    {
        input_trytes = util::string_to_trytes(input_str);
    }
    else
    {
        CLI::Error cli_error("Bad string", 
            "String input must be a valid string of trytes");
        return app.exit(cli_error);
    }

    std::vector<disasm::Instr> disassembly;
    std::string disasm_string;
    try
    {
        disasm::Disassembler disassembler(input_trytes.data(), input_trytes.size(), start_addr);
        disassembly = disassembler.disassemble();
        disasm_string = disassembler.print();
    }
    catch(disasm::DisasmError& disasm_err)
    {
        CLI::Error cli_error(disasm_err.what(), disasm_err.what());
        return app.exit(cli_error);
    }

    try
    {
        util::write_file(options.output_filename, disasm_string);
    }
    catch (util::FileWriteError& err)
    {
        CLI::Error cli_error(err.what(), err.what());
        return app.exit(cli_error);
    }

    return 0;
}