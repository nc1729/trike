#pragma once

#include <cstdint>
#include <map>
#include <string>

namespace opcodes
{

/*
opcode families
*/
// M - misc one 18-trit argument instructions
int8_t constexpr MISC_LONG = -13;
// L - SET r18, r18/i18
int8_t constexpr SET_LONG = -12;
// K - TADD r9, r9/i9
int8_t constexpr TRIT_ADD = -11;
// J - JPH.COND r18/i18
int8_t constexpr JPH = -10;
// I - NOR r9, r9/i9
int8_t constexpr TRIT_NOR = -9;
// H - NAND r9, r9/i9
int8_t constexpr TRIT_NAND = -8;
// G - TOP r9, r9/i9, i9
int8_t constexpr TOP_CONST_OP = -7;
// F - UNUSED
int8_t constexpr UNUSED1 = -6;
// E - SAVE r18, r18/i18
int8_t constexpr SAVE_LONG = -5;
// D - SAVE r9, r18/i18
int8_t constexpr SAVE_SHORT = -4;
// C - CMP r18, r18/i18
int8_t constexpr CMP_LONG = -3;
// B - SBC r9, r9/i9
int8_t constexpr SUB_WITH_CARRY = -2;
// A - SUB r9, r9/i9
int8_t constexpr SUB = -1;
// 0 - misc
int8_t constexpr MISC = 0;
// a - ADD r9, r9/i9
int8_t constexpr ADD = 1;
// b - ADC r9, r9/i9
int8_t constexpr ADD_WITH_CARRY = 2;
// c - CMP r9, r9/i9
int8_t constexpr CMP_SHORT = 3;
// d - LOAD r9, r18/i18
int8_t constexpr LOAD_SHORT = 4;
// e - LOAD r18, r18/i18
int8_t constexpr LOAD_LONG = 5;
// f - UNUSED
int8_t constexpr UNUSED2 = 6;
// g - TOP r9, i9, r9/i9
int8_t constexpr TOP_VAR_OP = 7;
// h - AND r9, r9/i9
int8_t constexpr TRIT_AND = 8;
// i - OR r9, r9/i9
int8_t constexpr TRIT_OR = 9;
// j - JUMP.COND r18/i18
int8_t constexpr JUMP = 10;
// k - TMUL r9, r9/i9
int8_t constexpr TRIT_MUL = 11;
// l - SET r9, r9/i9
int8_t constexpr SET_SHORT = 12;
// m - misc one 9-trit argument instructions
int8_t constexpr MISC_SHORT = 13;

/*
condition codes for jump instructions
*/
namespace cond
{
    int8_t constexpr KNN = -9 - 3 - 1;
    int8_t constexpr KNZ = -9 - 3;
    int8_t constexpr KNP = -9 - 3 + 1;
    int8_t constexpr KN  = -9 + 3 - 1;
    int8_t constexpr KZ  = -9 + 3;
    int8_t constexpr KP  = -9 + 3 + 1;
    int8_t constexpr NN  =    - 3 - 1;
    int8_t constexpr NZ  =    - 3;
    int8_t constexpr NP  =    - 3 + 1;
    int8_t constexpr NONE = 0;
    int8_t constexpr N   =    + 3 - 1;
    int8_t constexpr Z   =    + 3;
    int8_t constexpr P   =    + 3 + 1;
    int8_t constexpr CNN =  9 - 3 - 1;
    int8_t constexpr CNZ =  9 - 3;
    int8_t constexpr CNP =  9 - 3 + 1;
    int8_t constexpr CN  =  9 + 3 - 1;
    int8_t constexpr CZ  =  9 + 3;
    int8_t constexpr CP  =  9 + 3 + 1;
}
std::map<std::string, int8_t> extern const cond_strings_to_codes;
std::map<int8_t, std::string> extern const codes_to_cond_strings;

/*
M - misc one 18-trit argument instruction subcodes
*/
int8_t inline constexpr SHR_LONG = -12;
int8_t inline constexpr POP_LONG = -11;
int8_t inline constexpr PEEK_LONG = -10;
int8_t inline constexpr SET_STACK = -9;

int8_t inline constexpr NOT_LONG = -3;
int8_t inline constexpr PREV_LONG = -2;
int8_t inline constexpr DEC_LONG = -1;
int8_t inline constexpr ZERO_LONG = 0;
int8_t inline constexpr INC_LONG = 1;
int8_t inline constexpr NEXT_LONG = 2;
int8_t inline constexpr CPZ_LONG = 3;

int8_t inline constexpr GET_STACK = 9;
int8_t inline constexpr GET_PC = 10;
int8_t inline constexpr PUSH_LONG = 11;
int8_t inline constexpr SHL_LONG = 12;

/*
0 - misc system related subcodes
*/
int8_t constexpr POP_AND_JUMP = -10;
int8_t constexpr RETURN_FROM_INTERRUPT = -9;
int8_t constexpr BRK = 9;
int8_t constexpr TERNARY_JUMP = 10;
int8_t constexpr HALT = 0;
int8_t constexpr NOP = 1;
int8_t constexpr SLEEP = -4;
int8_t constexpr DEBUG = 4;
int8_t constexpr PUSH_FLAGS = 6;
int8_t constexpr POP_FLAGS = -6;
int8_t constexpr PRI = -6;
int8_t constexpr TOP_THREE_REG = 13;

int8_t constexpr FLAG_OPS = 6;
int8_t constexpr SKN = -4;
int8_t constexpr SKZ = -3;
int8_t constexpr SKP = -2;
int8_t constexpr SSN = -1;
int8_t constexpr SSZ = 0;
int8_t constexpr SSP = 1;
int8_t constexpr SCN = 2;
int8_t constexpr SCZ = 3;
int8_t constexpr SCP = 4;

/*
m - misc one 9-trit argument instruction subcodes
*/
int8_t inline constexpr SHR_SHORT = -12;
int8_t inline constexpr POP_SHORT = -11;
int8_t inline constexpr PEEK_SHORT = -10;

int8_t inline constexpr SET_FLAGS = -6;

int8_t inline constexpr NOT_SHORT = -3;
int8_t inline constexpr PREV_SHORT = -2;
int8_t inline constexpr DEC_SHORT = -1;
int8_t inline constexpr ZERO_SHORT = 0;
int8_t inline constexpr INC_SHORT = 1;
int8_t inline constexpr NEXT_SHORT = 2;
int8_t inline constexpr CPZ_SHORT = 3;

int8_t inline constexpr GET_FLAGS = 6;

int8_t inline constexpr PUSH_SHORT = 11;
int8_t inline constexpr SHL_SHORT = 12;

}