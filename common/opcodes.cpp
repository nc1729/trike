#include "common/opcodes.h"

#include <cstdint>
#include <map>
#include <string>

namespace opcodes
{
std::map<std::string, int8_t> const cond_strings_to_codes
{
    {"KNN", opcodes::cond::KNN},
    {"KNZ", opcodes::cond::KNZ},
    {"KNP", opcodes::cond::KNP},
    {"KN", opcodes::cond::KN},
    {"KZ", opcodes::cond::KZ},
    {"KP", opcodes::cond::KP},
    {"NN", opcodes::cond::NN},
    {"NZ", opcodes::cond::NZ},
    {"NP", opcodes::cond::NP},
    {"NONE", opcodes::cond::NONE},
    {"", opcodes::cond::NONE},
    {"N", opcodes::cond::N},
    {"Z", opcodes::cond::Z},
    {"P", opcodes::cond::P},
    {"CNN", opcodes::cond::CNN},
    {"CNZ", opcodes::cond::CNZ},
    {"CNP", opcodes::cond::CNP},
    {"CN", opcodes::cond::CN},
    {"CZ", opcodes::cond::CZ},
    {"CP", opcodes::cond::CP},
};

std::map<int8_t, std::string> const codes_to_cond_strings
{
    {opcodes::cond::KNN, "KNN"},
    {opcodes::cond::KNZ, "KNZ"},
    {opcodes::cond::KNP, "KNP"},
    {opcodes::cond::KN, "KN"},
    {opcodes::cond::KZ, "KZ"},
    {opcodes::cond::KP, "KP"},
    {opcodes::cond::NN, "NN"},
    {opcodes::cond::NZ, "NZ"},
    {opcodes::cond::NP, "NP"},
    {opcodes::cond::NONE, ""},
    {opcodes::cond::N, "N"},
    {opcodes::cond::Z, "Z"},
    {opcodes::cond::P, "P"},
    {opcodes::cond::CNN, "CNN"},
    {opcodes::cond::CNZ, "CNZ"},
    {opcodes::cond::CNP, "CNP"},
    {opcodes::cond::CN, "CN"},
    {opcodes::cond::CZ, "CZ"},
    {opcodes::cond::CP, "CP"}
};

}