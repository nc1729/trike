#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

#include "common/constants.h"
#include "common/t9.h"
#include "common/util.hpp"

namespace util
{

std::string read_file(std::filesystem::path const& file_path)
{
    std::ifstream input_file(file_path);

    if (input_file)
    {
        std::stringstream file_contents;
        file_contents << input_file.rdbuf();
        return file_contents.str();
    }
    else
    {
        throw FileReadError(file_path);
    }
}

void write_file(std::filesystem::path const& file_path, std::string_view contents)
{
    std::ofstream output_file{file_path};

    if (output_file)
    {
        output_file << contents;
    }
    else
    {
        throw FileWriteError(file_path);
    }
}

std::string string_to_upper(std::string const& str)
{
    std::string out_str;
    int const diff = 'a' - 'A';
    for (char c : str)
    {
        if (c >= 'a' && c <= 'z')
        {
            out_str += (c - diff);
        }
        else
        {
            out_str += c;
        }
    }

    return out_str;
}

std::array<t9, 2> int_to_trytes(int val)
{
    std::array<int8_t, 6> trifles{{0, 0, 0, 0, 0, 0}};
    int8_t rem;
    for (size_t i = 0; i < 6 && val != 0; ++i)
    {
        rem = static_cast<int8_t>(val % 27);
        val /= 27;
        if (rem > 13)
        {
            rem -= 27;
            ++val;
        }
        else if (rem < -13)
        {
            rem += 27;
            --val;
        }

        trifles[i] = rem;
    }

    return {t9(trifles[0], trifles[1], trifles[2]), t9(trifles[3], trifles[4], trifles[5])};
}

std::array<t9, 2> int64_to_trytes(int64_t val)
{
    std::array<int8_t, 6> trifles{ {0, 0, 0, 0, 0, 0} };
    int8_t rem;
    for (size_t i = 0; i < 6 && val != 0; ++i)
    {
        rem = static_cast<int8_t>(val % 27);
        val /= 27;
        if (rem > 13)
        {
            rem -= 27;
            ++val;
        }
        else if (rem < -13)
        {
            rem += 27;
            --val;
        }

        trifles[i] = rem;
    }

    return { t9(trifles[0], trifles[1], trifles[2]), t9(trifles[3], trifles[4], trifles[5]) };
}

std::string int_to_be_str(int val)
{
    std::array<t9, 2> trytes = int_to_trytes(val);

    return trytes[1].get_str() + trytes[0].get_str();
}

std::string int_to_le_str(int val)
{
    std::array<t9, 2> trytes = int_to_trytes(val);

    return trytes[0].get_str() + trytes[1].get_str();
}

int get_sign(t9 low, t9 high)
{
    int sign = high.get_sign();
    if (sign == 0)
    {
        sign = low.get_sign();
    }

    return sign;
}

bool is_septavingt_char(char c)
{
    return constants::schars.find(c) != std::string::npos;
}

bool string_is_septavingt(std::string_view str)
{
    return std::all_of(str.cbegin(), str.cend(), 
        is_septavingt_char);
}

bool string_is_tryte(std::string_view str)
{
    return string_is_septavingt(str) && str.length() == 3;
}

bool string_is_addr(std::string_view str)
{
    return string_is_septavingt(str) && str.length() == 6;
}

bool string_is_trytes(std::string_view str)
{
    return string_is_septavingt(str) && str.length() % 3 == 0;
}

int septavingt_str_to_int(std::string_view str)
{
    int out = 0;
    int power_of_27 = 1;
    for (auto it = str.rbegin(); it != str.rend(); it++)
    {
        char c = *it;
        size_t c_index = constants::schars.find(c);
        if (c_index == std::string::npos)
        {
            // found an invalid char, return
            std::string err_str = "Invalid septavingt char ";
            err_str += c;
            throw std::invalid_argument(err_str);
        }

        out += (power_of_27 * (static_cast<int>(c_index) - 13));
        power_of_27 *= 27;
    }

    return out;
}

std::vector<t9> string_to_trytes(std::string_view str)
{
    // check string contains only septavingt chars
    if (!string_is_septavingt(str) || str.length() % 3 != 0)
    {
        throw std::invalid_argument("Invalid string");
    }

    std::vector<t9> out;
    int number_of_trytes = str.length() / 3;
    for (int i = 0; i < number_of_trytes; ++i)
    {
        out.emplace_back(str.substr(3*i, 3));
    }

    return out;
}

}
