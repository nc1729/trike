#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "tas/Token.h"

namespace tas
{

class Lexer
{
public:
    Lexer(std::string_view file_str) : m_file_str{file_str} {};

    std::vector<Token> tokenize();

private:
    std::string m_file_str;

    // filter out line comments and block comments from file_str
    void remove_comments();

    // run through file_str and create a list of Tokens
    std::vector<Token> make_tokens();

    // handle escaped special characters in string literals
    // strings will be moved to EOF under certain conditions by parser
    void clean_strings(std::vector<Token>& tokens);

    // Lexer temporary state
    // construct these when iterating through file string
    struct State
    {
        // Lexer position
        int64_t line_number;
        int64_t col_number;

        // stored information about next Token
        std::string token_str;
        int64_t token_line_number;
        int64_t token_col_number;

        // behaviour flag
        enum class Flag
        {
            NORMAL,
            IN_BLOCK_COMMENT,
            IN_LINE_COMMENT,
            IN_CHAR,
            IN_STRING,
            IN_TOKEN
        };
        Flag flag;

        // previous char - used for detecting comments and strings
        char prev_char;

        State() :
            line_number{1},
            col_number{1},
            token_line_number{1},
            token_col_number{1},
            flag{Flag::NORMAL},
            prev_char{'\0'} {};

        void update_pos(char this_char);

        // clear any stored information about next Token
        void start_new_token(char first);
        // make a new Token with the current token_str
        Token make_token();
    };
};

}