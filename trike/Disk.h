#pragma once

#include <filesystem>
#include <stdexcept>

namespace trike
{

/*
Disk

helper class wrapping a file on the host computer to act as an emulated
system disk for trike

On construction, check disk file is a valid trike disk file
To be valid, a file must contain solely septavingt chars [A-M|0|a-m]
and be a whole number of pages (where a page is 3**9 = 19,683 trytes)
The shortest possible valid disk file is therefore 3*19683 = 59,049 chars

First page on disk should also have a short header with the following
structure:
trytes 0-5: string trike\0 (in tryte ASCII)
tryte 6: disk read/write status - 0 for OK, +1 for read-only, -1 for write-only
tryte 7-8: disk size (in pages) - unsigned 18-trit integer
tryte 9-17: unused (for future use?)
tryte 18-80: 62-char name for disk (with trailing \0)
*/
class Disk
{
public:
    Disk() = delete;
    Disk(std::filesystem::path const& path);

    std::filesystem::path const& get_path() const { return m_path; }
    int get_rw_status() const { return m_rw_status; }
    int get_disk_size() const { return m_disk_size; }
    std::string const& get_name() const { return m_disk_name; }
private:
    std::filesystem::path m_path;
    int m_rw_status = 0;
    int m_disk_size = 0;
    std::string m_disk_name;

};

/*
DiskError

helper error class - Disk constructor returns this on disk file read failure
*/
class DiskError : public std::runtime_error
{
public:
    std::filesystem::path path;
    DiskError(std::string const& err_msg, std::filesystem::path const& path)
        : std::runtime_error(err_msg.c_str()), path{path} {}
};
}