#pragma once

#include <iostream>
#include <string>
#include <string_view>

namespace tas
{

enum class TokenType
{
    // default value
    INVALID,

    // keywords
    // .const [LABEL] [SHORT]
    KEYWORD_CONST,

    // ADD, SET etc
    INSTR,
    // CALL, FLIP
    MACRO,

    // code structure
    // ; - allows more than one statement per line
    STATEMENT_END,
    // \n - count as end of statement
    NEWLINE,

    // arithmetic
    // +
    PLUS_SIGN,
    // -
    MINUS_SIGN,
    // * - for multiplication and placeholder for no jump in TJMP instructions
    ASTERISK,
    // / - for division
    FORWARD_SLASH,
    // (
    PAREN_START,
    // )
    PAREN_END,
    // <
    LESS_THAN,
    // >
    GREATER_THAN,
    // <<
    TRIT_SHIFT_LEFT,
    // >>
    TRIT_SHIFT_RIGHT,

    // registers and constants
    // [A-M]
    SHORT_REG,
    // [A-M][LH]
    LONG_REG,
    // -?[0-9]+ - can become long or short depending on context
    INTEGER,
    // \$[a-m|0|A-M]{3} - 9-trit short septavingtesmal constant
    SHORT_SEP,
    // \$[a-m|0|A-M]{6} - 18-trit long septavingtesmal constant
    LONG_SEP,
    // anything in unescaped "" chars is a string
    // these are replaced with pointers to their contents
    // and are treated as long constants
    STRING,
    // single character in '' chars is a character
    // converted into their ASCII equivalents and converted to short
    CHAR,
    // [A-Z|a-z|_](::|[A-Z|a-z|0-9|_]*)*:?
    // label that ends in a colon is a jump label - mark it as a destination for linking
    LABEL,
    JUMP_LABEL
};

struct Token
{
    // raw token contents
    std::string str;
    TokenType type;
    int64_t line_number;
    // for error printing
    int64_t col_number;

    Token() = delete;
    Token(std::string_view str, TokenType type,
        int64_t line_number, int64_t col_number) :
        str{str}, type{type},
        line_number{line_number},
        col_number{col_number} {}

};
}

std::ostream& operator<<(std::ostream& os, tas::TokenType type);
std::ostream& operator<<(std::ostream& os, tas::Token const& token);

