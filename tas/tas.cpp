#include "common/Address.h"
#include "common/constants.h"
#include "common/util.hpp"
#include "lib/nlohmann/json.hpp"
#include "tas/TASObjectFile.h"
#include "tas/Assembler.h"
#include "tas/Lexer.h"
#include "tas/Linker.h"
#include "tas/Node.h"
#include "tas/Parser.h"
#include "tas/TASError.h"
#include "tas/TASOptions.h"
#include "tas/tas.h"
#include "tas/Token.h"

#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace tas
{

bool assemble_files(std::vector<std::string> const& input_filenames,
    int start_address, std::vector<TASObjectFile>& obj_files)
{
    // assemble files in turn
    for (auto const& input_filename : input_filenames)
    {
        std::filesystem::path input_filepath{input_filename};

        // if input file is marked as a ternary object file (with .to) extension
        // skip lexer/parser/assembly steps
        if (input_filepath.extension().string() == ".to")
        {
            // read .to file (in JSON format)
            try
            {
                std::ifstream file_stream{ input_filepath };
                nlohmann::json file_json;
                file_stream >> file_json;
                obj_files.emplace_back(file_json);
            }
            catch (nlohmann::json::parse_error const& json_err)
            {
                std::cerr << "Bad .to file " << input_filename << ": " << json_err.what();
                return false;
            }
            catch (util::FileReadError const& file_err)
            {
                std::cerr << file_err.what() << '\n';
                return false;
            }

            continue;
        }

        // begin full assembly process - start by reading the file
        std::string file_string;
        try
        {
            file_string = util::read_file(input_filepath);
        }
        catch (util::FileReadError const& e)
        {
            std::cerr << e.what() << '\n';
            return false;
        }

        // then assemble file
        try
        {
            // break file into tokens
            Lexer lexer{file_string};
            std::vector<Token> file_tokens = lexer.tokenize();

            // parse the file
            Parser parser{file_tokens, input_filepath.stem().string()};
            FileNode* fnode = parser.parse();

            // assemble the file
            std::filesystem::path output_filepath{input_filepath};
            output_filepath.replace_extension(".to");
            Assembler assembler{fnode};
            obj_files.emplace_back(assembler.assemble());
            std::ofstream output_file{output_filepath};
            if (output_file)
            {
                output_file << obj_files.back().output_to_json().dump(4);
            }
        }
        catch (TASError const& e)
        {
            asm_error_handler(input_filename, file_string, e);
            return false;
        }
    }

    return true;
}

TASObjectFile make_taslib()
{
    TASObjectFile taslib;
    taslib.filename = "taslib";

    // useful addresses (subject to change)
    std::string dollar_str = "$";
    taslib.consts["ROM_START"] = dollar_str + std::string(constants::Addr::ROM_START);
    taslib.consts["STACK_START"] = dollar_str + std::string(constants::Addr::STACK_START);
    taslib.consts["PPU_STATUS"] = dollar_str + std::string(constants::Addr::PPU_STATUS);
    taslib.consts["FRAME_COUNTER"] = dollar_str + std::string(constants::Addr::FRAME_COUNTER);
    taslib.consts["TILE_LAYER_0_OFFSET_X"] = dollar_str + std::string(constants::Addr::TILE_LAYER_0_OFFSET_X);
    taslib.consts["TILE_LAYER_0_OFFSET_Y"] = dollar_str + std::string(constants::Addr::TILE_LAYER_0_OFFSET_Y);
    taslib.consts["DEVICE_STATUS"] = dollar_str + std::string(constants::Addr::DEVICE_STATUS);
    taslib.consts["DISK_CONTROL"] = dollar_str + std::string(constants::Addr::DISK_CONTROL);
    taslib.consts["AUDIO_CHANNELS"] = dollar_str + std::string(constants::Addr::AUDIO_CHANNELS);
    taslib.consts["DISK_PAGE"] = dollar_str + std::string(constants::Addr::DISK_PAGE);
    taslib.consts["PALETTES"] = dollar_str + std::string(constants::Addr::PALETTES);
    taslib.consts["TILE_BUFFER_0"] = dollar_str + std::string(constants::Addr::TILE_BUFFER_0);
    taslib.consts["TILE_BUFFER_1"] = dollar_str + std::string(constants::Addr::TILE_BUFFER_1);
    taslib.consts["TILE_BUFFER_2"] = dollar_str + std::string(constants::Addr::TILE_BUFFER_2);
    taslib.consts["SPRITE_BUFFER"] = dollar_str + std::string(constants::Addr::SPRITE_BUFFER);
    taslib.consts["DISK_INFO"] = dollar_str + std::string(constants::Addr::DISK_INFO);
    taslib.consts["JUMP_TABLE_START"] = dollar_str + std::string(constants::Addr::JUMP_TABLE_START);
    taslib.consts["JUMP_TABLE_MID"] = dollar_str + std::string(constants::Addr::JUMP_TABLE_MID);
    taslib.consts["DEVICE_BUFFERS"] = dollar_str + std::string(constants::Addr::DEVICE_BUFFERS);
    taslib.consts["DISK_BUFFER"] = dollar_str + std::string(constants::Addr::DISK_BUFFER);
    taslib.consts["TILEMAP"] = dollar_str + std::string(constants::Addr::TILEMAP);
    taslib.consts["SPRITEMAP"] = dollar_str + std::string(constants::Addr::SPRITEMAP);
    taslib.consts["TRITMAP"] = dollar_str + std::string(constants::Addr::TRITMAP);
    taslib.consts["SYSTEM"] = dollar_str + std::string(constants::Addr::SYSTEM);
    taslib.consts["WORK_RAM"] = dollar_str + std::string(constants::Addr::WORK_RAM);

    // other constants
    taslib.consts["DEVICE_BUFFER_SIZE"] = std::to_string(constants::Device::BUF_SIZE);

    // interrupt numbers
    taslib.consts["PPU_READY"] = std::to_string(constants::Interrupt::Type::PPU_READY);
    taslib.consts["DISK_WRITE_FAIL_READ_ONLY"] = std::to_string(constants::Interrupt::Type::DISK_WRITE_FAIL_READ_ONLY);
    taslib.consts["DISK_WRITE_FAIL_BAD_DISK"] = std::to_string(constants::Interrupt::Type::DISK_WRITE_FAIL_BAD_DISK);
    taslib.consts["DISK_WRITE_FAIL_BAD_PAGE"] = std::to_string(constants::Interrupt::Type::DISK_WRITE_FAIL_BAD_PAGE);
    taslib.consts["DISK_WRITE_SUCCESS"] = std::to_string(constants::Interrupt::Type::DISK_WRITE_SUCCESS);
    taslib.consts["DISK_READ_FAIL_WRITE_ONLY"] = std::to_string(constants::Interrupt::Type::DISK_READ_FAIL_WRITE_ONLY);
    taslib.consts["DISK_READ_FAIL_BAD_DISK"] = std::to_string(constants::Interrupt::Type::DISK_READ_FAIL_BAD_DISK);
    taslib.consts["DISK_READ_FAIL_BAD_PAGE"] = std::to_string(constants::Interrupt::Type::DISK_READ_FAIL_BAD_PAGE);
    taslib.consts["DISK_READ_SUCCESS"] = std::to_string(constants::Interrupt::Type::DISK_READ_SUCCESS);
    taslib.consts["DISK_INTERRUPT"] = std::to_string(constants::Interrupt::Type::DISK_INTERRUPT);
    taslib.consts["DEVICE_ZERO_CONNECTED"] = std::to_string(constants::Interrupt::Type::DEVICE_ZERO_CONNECTED);
    taslib.consts["DEVICE_ZERO_DISCONNECTED"] = std::to_string(constants::Interrupt::Type::DEVICE_ZERO_DISCONNECTED);
    taslib.consts["DEVICE_ZERO_TRIKE_WRITE_REQUEST"] = std::to_string(constants::Interrupt::Type::DEVICE_ZERO_TRIKE_WRITE_REQUEST);
    taslib.consts["DEVICE_ZERO_TRIKE_READ_REQUEST"] = std::to_string(constants::Interrupt::Type::DEVICE_ZERO_TRIKE_READ_REQUEST);
    taslib.consts["DEVICE_ZERO_WRITE_COMPLETE"] = std::to_string(constants::Interrupt::Type::DEVICE_ZERO_WRITE_COMPLETE);
    taslib.consts["DEVICE_ZERO_READ_COMPLETE"] = std::to_string(constants::Interrupt::Type::DEVICE_ZERO_READ_COMPLETE);
    taslib.consts["DEVICE_ZERO_GENERAL"] = std::to_string(constants::Interrupt::Type::DEVICE_ZERO_GENERAL);
    

    return taslib;
}

bool link_files(int start_address, std::vector<TASObjectFile>& obj_files)
{
    Linker linker{obj_files, start_address};

    try
    {
        linker.link();
    }
    catch (TASLinkError const& link_err)
    {
        if (link_err.filename.empty())
        {
            std::cerr << "Linker error: " << link_err.what() << "\n\n";
        }
        else
        {
            std::cerr << "File: " << link_err.filename << '\n';
            std::cerr << "Linker error: " << link_err.what() << "\n\n";
        }
        return false;
    }

    return true;
}

bool output_ternary(std::string& output_filename, 
    std::vector<TASObjectFile> const& obj_files)
{
    // open output file
    if (output_filename.empty())
    {
        output_filename = "a.tri";
    }

    std::ofstream output_file{output_filename};
    if (!output_file)
    {
        std::string err_msg = "Cannot open file ";
        err_msg += output_filename;
        err_msg += " for writing";
        std::cerr << err_msg;
        return false;
    }

    for (TASObjectFile const& obj_file : obj_files)
    {
        output_file << obj_file.assembly;
    }

    return true;
}

int tas(std::vector<std::string> const& input_filenames,
    TASOptions& options)
{
    if (input_filenames.size() == 0)
    {
        std::cerr << "No input files found.\n";
        return 1;
    }

    // parse the start address option
    // by default, set to start of work RAM $DMMM
    int start_address = constants::Addr::WORK_RAM;
    if (!options.no_link)
    {
        if (!options.main_address.empty())
        {
            try
            {
                start_address = util::septavingt_str_to_int(options.main_address);
            }
            catch (const std::invalid_argument&)
            {
                std::string err_msg = "Invalid start address ";
                err_msg += options.main_address;
                std::cerr << err_msg;
                return 1;
            }
        }
    }

    // assemble files in turn, and output .to files
    std::vector<TASObjectFile> obj_files;
    bool success = assemble_files(input_filenames, start_address, obj_files);
    if (!success)
    {
        return 1;
    }

    // if we don't want to link, stop here
    if (options.no_link)
    {
        return 0;
    }

    // if required, add taslib
    if (!options.no_taslib)
    {
        obj_files.emplace_back(make_taslib());
    }

    // link object files
    success = link_files(start_address, obj_files);
    if (!success)
    {
        return 1;
    }

    // remove taslib from the object files, we don't need it anymore
    // order may have been changed by linker, so iterate through
    bool taslib_found = false;
    for (int i = 0; i < obj_files.size(); ++i)
    {
        if (taslib_found)
        {
            obj_files[i - 1] = obj_files[i];
        }
        else
        {
            taslib_found = (obj_files[i].filename == "taslib");
        }
    }
    obj_files.pop_back();

    // just combine the assembly strings together
    // linker has sorted obj files into correct order
    success = output_ternary(options.output_filename, obj_files);
    return success ? 0 : 1;
}

std::string tas(std::string const& input, 
        Address const& start_addr)
{
    int start_address_int = start_addr;

    Lexer lexer{input};
    std::vector<Token> tokens = lexer.tokenize();
    Parser parser{tokens, ""};
    FileNode* fnode = parser.parse();
    Assembler assembler{fnode};
    std::vector<TASObjectFile> assembled_files;
    assembled_files.emplace_back(assembler.assemble());
    Linker linker{assembled_files, start_address_int};
    linker.link();

    std::string out;
    for (TASObjectFile const& asm_file : assembled_files)
    {
        out += asm_file.assembly;
    }
    return out;
}



}