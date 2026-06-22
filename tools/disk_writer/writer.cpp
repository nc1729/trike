#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "common/constants.h"
#include "common/util.hpp"
#include "lib/nlohmann/json.hpp"
#include "tools/disk_writer/writer.h"

bool writer(std::vector<std::string> const& input_filenames,
    std::string const& disk_name,
    std::string const& diskmap_filename)
{
    std::vector<InputFile> input_files;
    try
    {
        input_files = read_input_files(input_filenames);
    }
    catch (std::runtime_error const& err)
    {
        std::cerr << err.what() << '\n';
        return false;
    }

    nlohmann::json diskmap;
    bool success = parse_diskmap(diskmap_filename, input_files, diskmap);
    if (!success)
    {
        return false;
    }

    output_disk(disk_name, input_files, diskmap);
    
    return true;
}

std::vector<InputFile> read_input_files(std::vector<std::string> const& input_filenames)
{
    std::vector<InputFile> input_files;
    for (std::string const& filename : input_filenames)
    {
        input_files.emplace_back();
        InputFile& input_file = input_files.back();
        std::filesystem::path file_path = filename;
        input_file.filename = file_path.stem().string();

        try
        {
            input_file.contents = util::read_file(file_path);
        }
        catch(util::FileReadError& file_err)
        {
            throw std::runtime_error(file_err.what());
        }
        
        // check input file is a valid ternary file
        // file length must divide 3 (as trytes are 3 chars long)
        // and all chars in file must be septavingt chars [0A-Ma-m]
        if (input_file.contents.size() % 3 != 0)
        {
            std::string err_msg = "Length of input file ";
            err_msg += input_file.filename;
            err_msg += " is not divisible by 3";
            throw std::runtime_error(err_msg);
        }
        else if (!util::string_is_septavingt(input_file.contents))
        {
            std::string err_msg = "Input file ";
            err_msg += input_file.filename;
            err_msg += " is an invalid ternary file";
            throw std::runtime_error(err_msg);
        }

        input_file.length = input_file.contents.size() / 3;
    }

    return input_files;
}

bool parse_diskmap(std::string const& diskmap_filename,
    std::vector<InputFile> const& input_files,
    nlohmann::json& diskmap)
{
    if (diskmap_filename.empty())
    {
        // no diskmap filename provided - make a diskmap from scratch
        // pack all obj files into 
        int current_page_length = 0;
        int page_number = 0;
        for (InputFile const& input_file : input_files)
        {
            diskmap[diskmap_filename] = page_number;
            current_page_length += input_file.length;
            if (current_page_length >= constants::Disk::TRIKE_PAGE_SIZE)
            {
                // gone over a page boundary
                page_number = current_page_length / constants::Disk::TRIKE_PAGE_SIZE;
                current_page_length = current_page_length % constants::Disk::TRIKE_PAGE_SIZE;
            }
        }

        return true;
    }

    // try reading from our diskmap file
    try
    {
        std::filesystem::path diskmap_path{diskmap_filename};
        std::ifstream file_stream{ diskmap_path };
        file_stream >> diskmap;
    }
    catch (nlohmann::json::parse_error const& json_err)
    {
        std::cerr << "Bad diskmap file " << diskmap_filename << ": " << json_err.what();
        return false;
    }
    catch (util::FileReadError const& file_err)
    {
        std::cerr << file_err.what() << '\n';
        return false;
    }

    // now make sure it's a good file
    for (InputFile const& input_file : input_files)
    {
        try
        {
            int page_number = diskmap.at(input_file.filename).get<int>();
            if (page_number < 0 || page_number > 19682)
            {
                // don't permit disks to be too large
                throw std::invalid_argument("Diskmap page numbers must be between 0 and 19682 inclusive.");
            }
        }
        catch (const std::exception& e)
        {
            // catch any and all exceptions
            std::cerr << "Bad diskmap file " << diskmap_filename << ": " << e.what();
            return false;
        }
    }

    return true;
}

std::string write_disk_header(int disk_size, std::string const& disk_name)
{
    std::string header;

    // all disks start with trike string followed by \0
    std::string trike_string{"trike"};
    for (char c : trike_string)
    {
        header += t9(static_cast<int>(c)).get_str();
    }
    header += "000";

    // next tryte is flags - currently just read/write status
    // currently fix trit 0 to 1 (READ_ONLY)
    header += "00a";

    // next 2 trytes is disk size - an 18-trit unsigned integer
    header += util::int_to_le_str(disk_size);

    // next 9 trytes are unused
    header += std::string(9 * 3, '0');

    // next 63 trytes are reserved for disk name - 62 chars then a '\0' terminator
    std::string disk_name_trytes;
    for (int i = 0; i < 63; ++i)
    {
        if (i + 1 > disk_name.size() || i == 62)
        {
            disk_name_trytes += "000";
        }
        else
        {
            disk_name_trytes += t9(static_cast<int>(disk_name[i])).get_str();
        }
    }
    header += disk_name_trytes;
    

    // remaining 648 trytes are unused (for now)
    header += std::string(648 * 3, '0');
    
    return header;
}

bool output_disk(std::string const& disk_name,
    std::vector<InputFile> const& input_files, nlohmann::json const& diskmap)
{
    std::string output_filename;
    if (disk_name.empty())
    {
        // use default
        output_filename = "out.td";
    }
    else
    {
        output_filename = disk_name + ".td";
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

    // get disk size from largest value in diskmap
    int max_page_number = 0;
    for (InputFile const& input_file : input_files)
    {
        int page_number = diskmap.at(input_file.filename);
        if (page_number > max_page_number)
        {
            max_page_number = page_number;
        }
    }
    int disk_size = max_page_number + 1;

    // populate disk pages
    std::map<int, std::string> pages;
    // first page contains header
    pages[0] = write_disk_header(disk_size, disk_name);

    for (InputFile const& input_file : input_files)
    {
        int page_number = diskmap.at(input_file.filename);
        auto it = pages.find(page_number);
        if (it != pages.end())
        {
            // already written to this page, so append to it
            std::string& page_contents = pages[page_number];
            page_contents += input_file.contents;
            if (page_contents.length() > constants::Disk::TRIKE_PAGE_SIZE * 3)
            {
                // our new page is too big - stop here
                std::string err_msg = "Page ";
                err_msg += std::to_string(page_number);
                err_msg += " overflow";
                std::cerr << err_msg;
                return false;
            }
        }
        else
        {
            pages[page_number] = input_file.contents;
            if (pages[page_number].length() > constants::Disk::TRIKE_PAGE_SIZE * 3)
            {
                // our new page is too big - stop here
                std::string err_msg = "Page ";
                err_msg += std::to_string(page_number);
                err_msg += " overflow";
                std::cerr << err_msg;
                return false;
            }
        }
    }

    // write pages to disk file
    int number_of_files = input_files.size();
    int pages_written = 0;
    for (int page_number = 0; page_number < 19683; ++page_number)
    {
        if (pages_written == pages.size()) break;

        if (util::is_in(pages, page_number))
        {
            output_file << pages[page_number];
            // fill rest of page with zeroes
            int disk_page_length = constants::Disk::TRIKE_PAGE_SIZE * 3;
            int current_length = pages[page_number].length();
            int padding_length = disk_page_length - current_length;

            std::string padding(padding_length, '0');
            output_file << padding;

            ++pages_written;
        }
        else
        {
            // fill entire page with padding
            std::string padding(constants::Disk::TRIKE_PAGE_SIZE * 3, '0');
            output_file << padding;
        }
    }

    return true;
}