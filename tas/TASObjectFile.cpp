#include <string>
#include <stdexcept>

#include "common/util.hpp"
#include "lib/nlohmann/json.hpp"
#include "tas/TASObjectFile.h"
#include "tas/TASError.h"

namespace tas
{

TASObjectFile::TASObjectFile(nlohmann::json const& input_json)
{
    bool valid = true;
    // check for valid asm string
    if (valid && input_json.contains("asm"))
    {
        if (input_json["asm"].is_string())
        {
            std::string const& asm_string = input_json["asm"];
            // check asm string is of correct form
            int brace_count = 0;
            int square_bracket_count = 0;
            for (char c : asm_string)
            {
                if (c == '{')
                {
                    ++brace_count;
                }
                else if (c == '}')
                {
                    --brace_count;
                }
                else if (c == '[')
                {
                    ++square_bracket_count;
                }
                else if (c == ']')
                {
                    --square_bracket_count;
                }
                else if (brace_count == 0 && square_bracket_count == 0)
                {
                    // outside of a label - this char must be a septavingt char
                    valid = util::is_septavingt_char(c);
                    if (!valid) break;
                }
                else if (brace_count < 0 || square_bracket_count < 0)
                {
                    valid = false;
                    break;
                }
            }

            valid = (brace_count == 0 && square_bracket_count == 0);
            if (valid)
            {
                this->assembly = asm_string;
            }
        }
        else
        {
            valid = false;
        }
    }

    // check for valid filename
    if (valid && input_json.contains("filename"))
    {
        valid = input_json["filename"].is_string();
        if (valid)
        {
            this->filename = input_json["filename"];
        }
    }
    else
    {
        valid = false;
    }

    // check for valid length
    if (valid && input_json.contains("length"))
    {
        valid = input_json["length"].is_number_integer();
        if (valid)
        {
            this->length = input_json["length"];
            // check length is a positive integer
            valid = this->length >= 0;
        }
    }
    else
    {
        valid = false;
    }

    // check for valid consts object
    if (valid && input_json.contains("consts"))
    {
        valid = input_json["consts"].is_object();
        if (valid)
        {
            // check each value in consts object is a string label
            for (auto const& [key, value] : input_json["consts"].items())
            {
                valid = value.is_string();
                if (!valid) break;
            }

            if (valid)
            {
                this->consts = input_json["consts"];
            }
        }
    }
    else
    {
        valid = false;
    }

    // check for valid dests object
    if (valid && input_json.contains("dests"))
    {
        valid = input_json["dests"].is_object();
        if (valid)
        {
            // check each value in dests object is an integer offset
            for (auto const& [key, value] : input_json["dests"].items())
            {
                valid = value.is_number_integer();
                if (!valid) break;
            }
        }

        if (valid)
        {
            this->dests = input_json["dests"];
        }
    }
    else
    {
        valid = false;
    }

    if (!valid)
    {
        throw std::runtime_error("Invalid object file");
    }
}

nlohmann::json TASObjectFile::output_to_json()
{
    nlohmann::json out;
    out["asm"] = assembly;
    out["consts"] = consts;
    out["dests"] = dests;
    out["filename"] = filename;
    out["length"] = length;

    return out;
}
}