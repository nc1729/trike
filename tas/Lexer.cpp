#include <regex>
#include <string>
#include <vector>

#include "common/constants.h"
#include "common/util.hpp"
#include "tas/InstrType.h"
#include "tas/Lexer.h"
#include "tas/TASError.h"
#include "tas/Token.h"

namespace tas
{

std::vector<Token> Lexer::tokenize()
{
    remove_comments();
    std::vector<Token> tokens = make_tokens();
    clean_strings(tokens);

    return tokens;
}

void Lexer::remove_comments()
{
    std::string new_str;
    State state;

    for (char c : m_file_str)
    {
        switch (state.flag)
        {
            case State::Flag::NORMAL:
                // search for comments or strings
                if (c == '*' && state.prev_char == '/')
                {
                    // found a block comment
                    state.flag = State::Flag::IN_BLOCK_COMMENT;
                    new_str.back() = ' '; // replace * with whitespace
                    new_str += ' ';
                }
                else if (c == '/' && state.prev_char == '/')
                {
                    // found a line comment
                    state.flag = State::Flag::IN_LINE_COMMENT;
                    new_str.back() = ' '; // replace / with whitespace
                    new_str += ' ';
                }
                else if (c == '\"')
                {
                    // found a string
                    state.flag = State::Flag::IN_STRING;
                    new_str += c;
                }
                else
                {
                    new_str += c;
                }
                break;
            case State::Flag::IN_BLOCK_COMMENT:
                // search for end of block comment
                if (c == '/' && state.prev_char == '*')
                {
                    state.flag = State::Flag::NORMAL;
                    new_str += ' ';
                }
                else if (c == '\n')
                {
                    // retain newlines in block comments
                    new_str += '\n';
                }
                else
                {
                    // replace chars in comments with whitespace
                    new_str += ' ';
                }
                break;
            case State::Flag::IN_LINE_COMMENT:
                // search for end of line comment
                if (c == '\n')
                {
                    state.flag = State::Flag::NORMAL;
                    new_str += '\n';
                }
                else
                {
                    new_str += ' ';
                }
                break;
            case State::Flag::IN_STRING:
                // search for end of string
                if (c == '\"' && state.prev_char != '\\')
                {
                    // found the end of the string
                    state.flag = State::Flag::NORMAL;
                    new_str += c;
                }
                else if (c == '\n')
                {
                    // don't allow unescaped newlines in strings
                    throw TASError("Tokenizer: unexpected EOL in string", state.line_number, state.col_number);
                }
                else
                {
                    new_str += c;
                }
                break;
            case State::Flag::IN_CHAR:
                // search for end of char
                if (c == '\'' && state.prev_char != '\\')
                {
                    // found the end of the char
                    state.flag = State::Flag::NORMAL;
                    new_str += c;
                }
                else if (c == '\n')
                {
                    // don't allow unescaped newlines in chars
                    throw TASError("Tokenizer: unexpected EOL in chars", state.line_number, state.col_number);
                }
                else
                {
                    new_str += c;
                }
                break;
            default:
                break;
        }

        state.update_pos(c);
    }

    // check for unterminated strings and comments
    switch (state.flag)
    {
        case State::Flag::IN_BLOCK_COMMENT:
            throw TASError("Tokenizer: unexpected EOF in block comment", state.line_number, state.col_number);
            break;
        case State::Flag::IN_CHAR:
            throw TASError("Tokenizer: unexpected EOF in char", state.line_number, state.col_number);
        case State::Flag::IN_STRING:
            throw TASError("Tokenizer: unexpected EOF in string", state.line_number, state.col_number);
            break;
        default:
            // no action necessary
            break;
    }

    m_file_str = new_str;
}

std::vector<Token> Lexer::make_tokens()
{
    std::vector<Token> tokens;
    State state;

    for (char c : m_file_str)
    {
        switch (state.flag)
        {
            case State::Flag::IN_STRING:
                state.token_str += c;
                // search for the end of the string
                if (c == '\"' && state.prev_char != '\\')
                {
                    state.flag = State::Flag::NORMAL;
                    tokens.emplace_back(state.token_str, TokenType::STRING,
                        state.token_line_number, state.token_col_number);
                }
                break;
            case State::Flag::IN_CHAR:
                // search for the end of the char
                state.token_str += c;
                if (c == '\'' && state.prev_char != '\\')
                {
                    state.flag = State::Flag::NORMAL;
                    tokens.emplace_back(state.token_str, TokenType::CHAR,
                        state.token_line_number, state.token_col_number);
                }
                break;
            case State::Flag::IN_TOKEN:
                switch (c)
                {
                    case ' ':
                    case '\r':
                    case '\t':
                    case ',':
                        // general whitespace, end token
                        state.flag = State::Flag::NORMAL;
                        tokens.emplace_back(state.make_token());
                        break;
                    case '\n':
                        state.flag = State::Flag::NORMAL;
                        tokens.emplace_back(state.make_token());
                        tokens.emplace_back("", TokenType::NEWLINE, state.line_number, state.col_number);
                        break;
                    case ';':
                        state.flag = State::Flag::NORMAL;
                        tokens.emplace_back(state.make_token());
                        tokens.emplace_back("", TokenType::STATEMENT_END, state.line_number, state.col_number);
                        break;
                    case '+':
                        state.flag = State::Flag::NORMAL;
                        tokens.emplace_back(state.make_token());
                        tokens.emplace_back("", TokenType::PLUS_SIGN, state.line_number, state.col_number);
                        break;
                    case '-':
                        state.flag = State::Flag::NORMAL;
                        tokens.emplace_back(state.make_token());
                        tokens.emplace_back("", TokenType::MINUS_SIGN, state.line_number, state.col_number);
                        break;
                    case '*':
                        state.flag = State::Flag::NORMAL;
                        tokens.emplace_back(state.make_token());
                        tokens.emplace_back("", TokenType::ASTERISK, state.line_number, state.col_number);
                        break;
                    case '/':
                        state.flag = State::Flag::NORMAL;
                        tokens.emplace_back(state.make_token());
                        tokens.emplace_back("", TokenType::FORWARD_SLASH, state.line_number, state.col_number);
                        break;
                    case '(':
                        state.flag = State::Flag::NORMAL;
                        tokens.emplace_back(state.make_token());
                        tokens.emplace_back("", TokenType::PAREN_START, state.line_number, state.col_number);
                        break;
                    case ')':
                        state.flag = State::Flag::NORMAL;
                        tokens.emplace_back(state.make_token());
                        tokens.emplace_back("", TokenType::PAREN_END, state.line_number, state.col_number);
                        break;
                    case '<':
                        state.flag = State::Flag::NORMAL;
                        tokens.emplace_back(state.make_token());
                        tokens.emplace_back("", TokenType::LESS_THAN, state.line_number, state.col_number);
                        break;
                    case '>':
                        state.flag = State::Flag::NORMAL;
                        tokens.emplace_back(state.make_token());
                        tokens.emplace_back("", TokenType::GREATER_THAN, state.line_number, state.col_number);
                        break;
                    case '\"':
                        state.flag = State::Flag::IN_STRING;
                        tokens.emplace_back(state.make_token());
                        state.start_new_token(c);
                        break;
                    case '\'':
                        state.flag = State::Flag::IN_CHAR;
                        tokens.emplace_back(state.make_token());
                        state.start_new_token(c);
                        break;
                    case '{':
                    case '}':
                    case '[':
                    case ']':
                        // disallow these chars from being used - interferes with linker
                        throw TASError("Invalid char", state.line_number, state.col_number);
                        break;
                    default:
                        // carry on with current token
                        state.token_str += c;
                }
                break;
            default:
                // outside of string, char or token
                switch (c)
                {
                    case ' ':
                    case '\r':
                    case '\t':
                    case ',':
                        // whitespace outside of token - ignore
                        break;
                    case '\n':
                        tokens.emplace_back("", TokenType::NEWLINE, state.line_number, state.col_number);
                        break;
                    case ';':
                        tokens.emplace_back("", TokenType::STATEMENT_END, state.line_number, state.col_number);
                        break;
                    case '+':
                        tokens.emplace_back("", TokenType::PLUS_SIGN, state.line_number, state.col_number);
                        break;
                    case '-':
                        tokens.emplace_back("", TokenType::MINUS_SIGN, state.line_number, state.col_number);
                        break;
                    case '*':
                        tokens.emplace_back("", TokenType::ASTERISK, state.line_number, state.col_number);
                        break;
                    case '/':
                        tokens.emplace_back("", TokenType::FORWARD_SLASH, state.line_number, state.col_number);
                        break;
                    case '(':
                        tokens.emplace_back("", TokenType::PAREN_START, state.line_number, state.col_number);
                        break;
                    case ')':
                        tokens.emplace_back("", TokenType::PAREN_END, state.line_number, state.col_number);
                        break;
                    case '<':
                        if (!tokens.empty() && tokens.back().type == TokenType::LESS_THAN)
                        {
                            // replace previous token '<' with '<<'
                            tokens.back().type = TokenType::TRIT_SHIFT_LEFT;
                        }
                        else
                        {
                            tokens.emplace_back("", TokenType::LESS_THAN, state.line_number, state.col_number);
                        }
                        break;
                    case '>':
                        if (!tokens.empty() && tokens.back().type == TokenType::GREATER_THAN)
                        {
                            // replace previous token '>' with '>>'
                            tokens.back().type = TokenType::TRIT_SHIFT_RIGHT;
                        }
                        else
                        {
                            tokens.emplace_back("", TokenType::GREATER_THAN, state.line_number, state.col_number);
                        }
                        break;
                    case '\"':
                        // found a string
                        state.flag = State::Flag::IN_STRING;
                        state.start_new_token(c);
                        break;
                    case '\'':
                        // found a char
                        state.flag = State::Flag::IN_CHAR;
                        state.start_new_token(c);
                        break;
                    case '{':
                    case '}':
                    case '[':
                    case ']':
                        // disallow these chars from being used - interferes with linker
                        throw TASError("Invalid char", state.line_number, state.col_number);
                        break;
                    default:
                        // new token start
                        state.flag = State::Flag::IN_TOKEN;
                        state.start_new_token(c);
                        break;
                }
                break;
        }

        state.update_pos(c);
    }

    // if we're still in a token at EOF, add the last token to token list
    if (state.flag == State::Flag::IN_TOKEN)
    {
        tokens.emplace_back(state.make_token()); 
    }
    
    return tokens;
}

void Lexer::clean_strings(std::vector<Token>& tokens)
{
    for (Token& token : tokens)
    {
        if (token.type == TokenType::STRING)
        {
            std::string cleaned_str;
            char prev = '\0';
            for (char c : token.str)
            {
                if (prev == '\\')
                {
                    if (c == 'n')
                    {
                        cleaned_str.back() = '\n';
                    }
                    else if (c == 'b')
                    {
                        cleaned_str.back() = '\b';
                    }
                    else if (c == 't')
                    {
                        cleaned_str.back() = '\t';
                    }
                    else if (c == 'r')
                    {
                        cleaned_str.back() = '\r';
                    }
                    else if (c == '\"')
                    {
                        cleaned_str.back() = '\"';
                    }
                    else if (c == '\\')
                    {
                        // no need to replace previous character
                    }
                    else
                    {
                        std::string err_msg = "Tokenizer: unsupported control char in string: ";
                        err_msg += token.str;
                        throw TASError(err_msg, token.line_number, token.col_number);
                    }
                }
                else
                {
                    // remove front and end " chars (there shouldn't be any others)
                    if (c != '\"')
                    {
                        cleaned_str += c;
                    }
                }
                prev = c;
            }

            token.str = cleaned_str;
        }
        else if (token.type == TokenType::CHAR)
        {
            std::string cleaned_str;
            char prev = '\0';
            for (char c : token.str)
            {
                if (prev == '\\')
                {
                    if (c == 'n')
                    {
                        cleaned_str.back() = '\n';
                    }
                    else if (c == 'b')
                    {
                        cleaned_str.back() = '\b';
                    }
                    else if (c == 't')
                    {
                        cleaned_str.back() = '\t';
                    }
                    else if (c == 'r')
                    {
                        cleaned_str.back() = '\r';
                    }
                    else if (c == '\"')
                    {
                        cleaned_str.back() = '\"';
                    }
                    else if (c == '\'')
                    {
                        cleaned_str.back() = '\'';
                    }
                    else if (c == '\\')
                    {
                        // no need to replace previous character
                    }
                    else
                    {
                        std::string err_msg = "Tokenizer: unsupported control char in string: ";
                        err_msg += token.str;
                        throw TASError(err_msg, token.line_number, token.col_number);
                    }
                }
                else
                {
                    // remove front and end ' chars (there shouldn't be any others)
                    if (c != '\'')
                    {
                        cleaned_str += c;
                    }
                }
                prev = c;

                if (cleaned_str.size() > 1)
                {
                    throw TASError("Tokenizer: chars must contain only a single character",
                        token.line_number, token.col_number);
                }
            }

            token.str = cleaned_str;
        }
    }
}

void Lexer::State::update_pos(char this_char)
{
    if (this_char == '\n')
    {
        ++line_number;
        col_number = 1;
    }
    else
    {
        ++col_number;
    }
    prev_char = this_char;
}

void Lexer::State::start_new_token(char first)
{
    token_str.clear();
    token_str += first;
    token_line_number = line_number;
    token_col_number = col_number;
}

Token Lexer::State::make_token()
{
    // derive new token's type from its string

    if (util::is_in(constants::tas::short_regs, token_str) 
        || util::is_in(constants::tas::short_regs, util::string_to_upper(token_str)))
    {
        // found a short reg
        return Token(util::string_to_upper(token_str), TokenType::SHORT_REG, 
            token_line_number, token_col_number);
    }

    if (util::is_in(constants::tas::long_regs, token_str) 
        || util::is_in(constants::tas::long_regs, util::string_to_upper(token_str)))
    {
        // found a long reg
        return Token(util::string_to_upper(token_str), TokenType::LONG_REG, 
            token_line_number, token_col_number);
    }

    std::regex int_regex{"-?[0-9]+"};
    if (std::regex_match(token_str, int_regex))
    {
        return Token(token_str, TokenType::INTEGER,
            token_line_number, token_col_number);
    }

    std::regex short_sep_regex{"\\$[a-m|0|A-M]{3}"};
    if (std::regex_match(token_str, short_sep_regex))
    {
        // remove the $ sign from the string, no need for it now
        return Token(token_str.substr(1), TokenType::SHORT_SEP,
            token_line_number, token_col_number);
    }

    std::regex long_sep_regex{"\\$[a-m|0|A-M]{4,6}"};
    if (std::regex_match(token_str, long_sep_regex))
    {
        // remove the $ sign from the string, no need for it now
        return Token(token_str.substr(1), TokenType::LONG_SEP,
            token_line_number, token_col_number);
    }
    
    if (util::is_in(tas::instrs, token_str) 
        || util::is_in(tas::instrs, util::string_to_upper(token_str)))
    {
        // found an instruction
        return Token(util::string_to_upper(token_str), TokenType::INSTR, 
            token_line_number, token_col_number);
    }

    if (util::is_in(tas::macros, token_str) 
        || util::is_in(tas::macros, util::string_to_upper(token_str)))
    {
        // found a macro
        return Token(util::string_to_upper(token_str), TokenType::MACRO, 
            token_line_number, token_col_number);
    }

    if (token_str == ".const" || token_str == ".CONST")
    {
        return Token("", TokenType::KEYWORD_CONST, token_line_number, token_col_number);
    }

    std::regex label_regex{"[A-Z|a-z|_](::|[A-Z|a-z|0-9|_]*)*:?"};
    if (std::regex_match(token_str, label_regex))
    {
        if (token_str.back() == ':')
        {
            token_str.pop_back();
            return Token(token_str, TokenType::JUMP_LABEL,
                token_line_number, token_col_number);
        }
        else
        {
            return Token(token_str, TokenType::LABEL,
                token_line_number, token_col_number);
        }
    }

    // special magic labels

    // __start__ is a special label assmebling to the memory location of 
    // the start of the file in the assembled ternary
    if (token_str == "__start__")
    {
        return Token(token_str, TokenType::LABEL,
            token_line_number, token_col_number);
    }
    
    // __here__ assembles to static memory location of current line of code
    if (token_str == "__here__")
    {
        return Token(token_str, TokenType::LABEL,
            token_line_number, token_col_number);
    }

    // if we got here, token was invalid somehow... throw an error
    std::string err_msg = "Tokenizer: unrecognised Token ";
    err_msg += token_str;
    throw TASError(err_msg, token_line_number, token_col_number);

    // appease the compiler as this method must return a Token
    return Token("", TokenType::INVALID, token_line_number, token_col_number);
}

}