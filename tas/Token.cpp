#include <iostream>

#include "tas/Token.h"

std::ostream& operator<<(std::ostream& os, tas::TokenType type)
{
    switch (type)
    {
        case tas::TokenType::INVALID:
            os << "INVALID";
            break;
        case tas::TokenType::KEYWORD_CONST:
            os << "KEYWORD_CONST";
            break;
        case tas::TokenType::INSTR:
            os << "INSTR";
            break;
        case tas::TokenType::MACRO:
            os << "MACRO";
            break;
        case tas::TokenType::STATEMENT_END:
            os << "STATEMENT_END";
            break;
        case tas::TokenType::NEWLINE:
            os << "NEWLINE";
            break;
        case tas::TokenType::PLUS_SIGN:
            os << "PLUS";
            break;
        case tas::TokenType::MINUS_SIGN:
            os << "MINUS";
            break;
        case tas::TokenType::ASTERISK:
            os << "ASTERISK";
            break;
        case tas::TokenType::FORWARD_SLASH:
            os << "FORWARD_SLASH";
            break;
        case tas::TokenType::PAREN_START:
            os << "PAREN_START";
            break;
        case tas::TokenType::PAREN_END:
            os << "PAREN_END";
            break;
        case tas::TokenType::LESS_THAN:
            os << "LESS_THAN";
            break;
        case tas::TokenType::GREATER_THAN:
            os << "GREATER_THAN";
            break;
        case tas::TokenType::SHORT_REG:
            os << "SHORT_REG";
            break;
        case tas::TokenType::LONG_REG:
            os << "LONG_REG";
            break;
        case tas::TokenType::INTEGER:
            os << "INTEGER";
            break;
        case tas::TokenType::SHORT_SEP:
            os << "SHORT_SEP";
            break;
        case tas::TokenType::LONG_SEP:
            os << "LONG_SEP";
            break;
        case tas::TokenType::STRING:
            os << "STRING";
            break;
        case tas::TokenType::CHAR:
            os << "CHAR";
            break;
        case tas::TokenType::LABEL:
            os << "LABEL";
            break;
        case tas::TokenType::JUMP_LABEL:
            os << "JUMP_LABEL";
            break;
        case tas::TokenType::TRIT_SHIFT_LEFT:
            os << "TRIT_SHIFT_LEFT";
            break;
        case tas::TokenType::TRIT_SHIFT_RIGHT:
            os << "TRIT_SHIFT_RIGHT";
            break;
    }

    return os;
}

std::ostream& operator<<(std::ostream& os, tas::Token const& token)
{
    os << '[' << token.type << ", " << token.line_number << ", " << token.str << ']';
    return os;
}
