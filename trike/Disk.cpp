#include <array>
#include <filesystem>
#include <fstream>
#include "common/constants.h"
#include "trike/Disk.h"
#include "common/util.hpp"

namespace trike
{

Disk::Disk(std::filesystem::path const& path) : m_path{path}
{
    // open disk file, perform disk checks
    std::ifstream disk_file{path};
    if (!disk_file)
    {
        throw DiskError("Couldn't open disk file", path);
    }

    // calculate disk size (in pages)
    disk_file.seekg(0, std::ios::end);
    int64_t disk_size_chars = disk_file.tellg();
    m_disk_size = static_cast<int>(disk_size_chars / ( 3 * constants::Disk::TRIKE_PAGE_SIZE));
    if (disk_size_chars % (3 * constants::Disk::TRIKE_PAGE_SIZE) != 0 || m_disk_size == 0)
    {
        throw DiskError("Disk file must have an integer number of pages", path);
    }

    // check all chars in file are septavingtesmal
    // TODO: make this more efficient if possible
    disk_file.clear();
    disk_file.seekg(0, std::ios::beg);
    char c = '\0';
    while (disk_file >> c)
    {
        if (!util::is_septavingt_char(c))
        {
            throw DiskError("Disk contains an invalid char", path);
        }
    }

    // read file header
    disk_file.clear();
    disk_file.seekg(0, std::ios::beg);
    std::array<t9, 81> header;
    for (int i = 0; i < 81; ++i)
    {
        disk_file >> header[i];
    }

    // check disk signature
    char valid_sig[6] = "trike";
    char disk_sig[6];
    for (int i = 0; i < 6; i++)
    {
        disk_sig[i] = static_cast<char>(header[i].get_value());
        if (disk_sig[i] != valid_sig[i])
        {
            throw DiskError("Invalid disk signature", path);
        }
    }

    // fetch disk read/write status
    m_rw_status = header[constants::Disk::Header::RW_STATUS].get_trit(0);

    // check size of disk file matches size on header
    int size_offset = constants::Disk::Header::SIZE;
    int header_disk_size = util::trytes_to_uint(header[size_offset], header[size_offset + 1]);
    if (m_disk_size != header_disk_size)
    {
        throw DiskError("Invalid disk size on header", path);
    }

    // fetch disk name
    int name_offset = constants::Disk::Header::NAME;
    char name_char = 'a';
    for (int i = name_offset; i < 81 && name_char != '\0'; i++)
    {
        name_char = static_cast<char>(header[i].get_value());
        m_disk_name += name_char;
    }
}

}