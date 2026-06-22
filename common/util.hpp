#pragma once

#include "common/t9.h"
#include <algorithm>
#include <array>
#include <filesystem>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>



// general purpose utilities
namespace util
{
    // open a file and return its contents about a single string
    std::string read_file(std::filesystem::path const& file_path);

    class FileReadError : public std::runtime_error
    {
        public:
            FileReadError(std::filesystem::path const& path) :
                std::runtime_error("FileReadError: file " + path.string() + " could not be read.") {};
    };

    // write a string to a file
    void write_file(std::filesystem::path const& file_path, std::string_view contents);

    class FileWriteError : public std::runtime_error
    {
        public:
            FileWriteError(std::filesystem::path const& path) :
                std::runtime_error("FileWriteError: file " + path.string() + " could not be written to.") {};
    };

    // convert ASCII string to upper case
    std::string string_to_upper(std::string const& str);

    // helper function to convert an int into a pair of trytes (low, high)
    std::array<t9, 2> int_to_trytes(int val);
    std::array<t9, 2> int64_to_trytes(int64_t val);
    // convert int to big-endian string for human readability
    std::string int_to_be_str(int val);
    // convert int to little-endian string for assembly
    std::string int_to_le_str(int val);

    int inline trytes_to_int(t9 addr_low, t9 addr_high)
    {
        return addr_low.get_value() + 19683 * addr_high.get_value();
    }

    int inline trytes_to_int_addr(t9 addr_low, t9 addr_high)
    {
        return addr_low.get_value() + 19683 * addr_high.get_low();
    }

    int inline trytes_to_uint(t9 addr_low, t9 addr_high)
    {
        int out = trytes_to_int(addr_low, addr_high);
        if (out < 0)
        {
            out += 387420489;
        }
        return out;
    }

    int get_sign(t9 low, t9 high);
    
    bool is_septavingt_char(char c);
    // string only contains septavingt chars ([A-M]0[a-m])
    bool string_is_septavingt(std::string_view str);
    // string is a valid tryte (3 septavingt chars)
    bool string_is_tryte(std::string_view str);
    // string is a valid address (6 septavingt chars)
    bool string_is_addr(std::string_view str);
    // string is a valid sequence of trytes (length is multiple of 3 and all chars are septavingt)
    bool string_is_trytes(std::string_view str);

    int septavingt_str_to_int(std::string_view str);

    std::vector<t9> string_to_trytes(std::string_view str);

    template<typename T>
    bool is_in(std::vector<T> const& vec, T const& v)
    {
        return std::find(vec.cbegin(), vec.cend(), v) != vec.cend();
    };

    // C++20 has contains, probably replaces this (should research)
    template<typename Key, typename Value>
    bool is_in(std::map<Key, Value> const& map, Key const& k)
    {
        return map.find(k) != map.cend();
    };
}