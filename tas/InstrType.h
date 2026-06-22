#pragma once

#include <cstdint>
#include <map>
#include <string>

namespace tas
{

enum class InstrType
{
    SHIFT_RIGHT,
    POP,
    PEEK,
    SET_STACK_PTR,
    NOT,
    PREV,
    DEC,
    ZERO,
    INC,
    NEXT,
    COMPARE_WITH_ZERO,
    GET_STACK_PTR,
    GET_PROGRAM_COUNTER,
    PUSH,
    SHIFT_LEFT,
    SET,
    TRIT_ADD,
    JUMP_AND_PUSH,
    TRIT_NOR,
    TRIT_NAND,
    TERNARY_OP,
    SAVE,
    COMPARE,
    SUB_WITH_CARRY,
    SUB,
    POP_AND_JUMP,
    RETURN_FROM_INTERRUPT,
    SET_PRIORITY,
    POP_FLAGS,
    SLEEP,
    HALT,
    NOP,
    DEBUG,
    PUSH_FLAGS,
    SET_STACK_NEG,
    SET_STACK_ZERO,
    SET_STACK_POS,
    SET_SIGN_NEG,
    SET_SIGN_ZERO,
    SET_SIGN_POS,
    SET_CARRY_NEG,
    SET_CARRY_ZERO,
    SET_CARRY_POS,
    BREAK,
    TERNARY_JUMP,
    ADD,
    ADD_WITH_CARRY,
    LOAD,
    TRIT_AND,
    TRIT_OR,
    JUMP,
    TRIT_MUL,
    SET_FLAGS,
    GET_FLAGS
};

enum class MacroType
{
    CALL, // CALL func arg1, arg2, ... => PHL r1; PHL r2; ..., STL r1, arg1; STL r2, arg2; JPH func; ... PPL r2; PPL r1;
    RET, // PJP
    FLIP // NOT
};

std::map<std::string, InstrType> extern const instrs;
std::map<std::string, MacroType> extern const macros;
}