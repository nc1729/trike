#pragma once

#include "common/Address.h"

#include <string>

namespace disasm
{

/*
Instr

data structure for disassembled trike instruction
*/
struct Instr
{
    // string representation of disassmebled trike instruction
    std::string str;

    // type of instruction
    enum class Type
    {
        CODE,
        DATA // any invalid instructions are classed as data trytes
    };
    Type type = Type::CODE;

    // location in memory (offset from disassembler start address)
    int offset = 0;

    // length of instruction
    int length = 0;

    Instr(std::string_view instr_str, Type type, int offset, int length) :
        str{instr_str}, type{type}, offset{offset}, length{length} {}
};

}