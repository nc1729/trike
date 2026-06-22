#pragma once

#include <string>
#include <vector>

#include "tas/Node.h"
#include "tas/Token.h"

class t9;

namespace tas
{

class Parser
{
public:
    Parser(std::vector<Token> const& file_tokens, std::string const& filename) :
        m_file_tokens{file_tokens}, m_filename{filename} {}

    // walk the token list and create a tree structure encoding syntax
    FileNode* create_tree();

    // simplify arithmetic that can be simplified and expand any macros
    FileNode* clean_tree();

    FileNode* parse();

private:
    // input token list from Lexer
    // Parser walks through this list and generates a syntax tree
    std::vector<Token> const& m_file_tokens;
    std::string m_filename;

    FileNode* m_tree = nullptr;

    // internal Parser state
    // current position in token list
    int64_t m_index = 0;
    // get next token in token list and increment index
    Token const* next_token();

    // current Node (for passing to children)
    Node* m_current = nullptr;

    /*
    helper functions for parsing
    call these recursively
    */
    
    // file := (const|dest|instr|macro|value|string)*
    FileNode* parse_file();

    // const := KEYWORD_CONST LABEL value
    ConstNode* parse_const();

    // instr := INSTR (short_reg|long_reg|value)* STATEMENT_END|NEWLINE
    InstrNode* parse_instr();

    // macro := MACRO (short_reg|long_reg|value)* STATEMENT_END|NEWLINE
    MacroNode* parse_macro();

    // value := (paren|binary|unary|short|long|int|label|string)
    // binary flag to toggle binary parsing; set to false inside binary first arg
    Node* parse_value(bool binary_parse);

    // paren := PAREN_START value PAREN_END
    ParenNode* parse_paren();

    // binary := (paren|unary|short|long|int|label|string) (PLUS_SIGN|MINUS_SIGN|ASTERISK|FORWARD_SLASH) value
    // - can't have binary nodes as first arg of binary, as this is left-recursive
    // - resolve these at end of BinaryNode construction
    BinaryNode* parse_binary();

    // unary := (PLUS|MINUS) value
    UnaryNode* parse_unary();

    // short := SHORT
    ValNode* parse_short();

    // long := LONG
    ValNode* parse_long();

    // int := INT
    ValNode* parse_int();

    // short_reg := SHORT_REG
    ShortRegNode* parse_short_reg();

    // long_reg := LONG_REG
    LongRegNode* parse_long_reg();

    // label := LABEL
    LabelNode* parse_label();

    // dest := LABEL:
    DestNode* parse_dest();

    // string := STRING
    StringNode* parse_string();

    // char := SHORT
    ValNode* parse_char();

    // jump_placeholder := ASTERISK
    JumpPlaceholderNode* parse_jump_placeholder();

    /*
    misc methods
    */
    // parsing "a * b + c" makes
    // BinaryNode(*, a, BinaryNode(+, b, c))
    // where inner = BinaryNode(+, b, c), outer = BinaryNode(*, ...)
    // convert this to
    // BinaryNode(+, BinaryNode(*, a, b), c)
    void sort_binary_ops(BinaryNode* inner, BinaryNode* outer);

    // StringNodes not at root level are replaced with labels
    // these point to DestNodes appended to the end of file
    void clean_strings();

    // any arithmetic nodes (Unary, Binary, Paren nodes) get simplified into ValNodes
    void clean_arith();

    // any MacroNodes should be expanded into one or more InstrNodes
    void expand_macros();

    std::vector<InstrNode*> expand_macro_CALL(MacroNode* macro);
    std::vector<InstrNode*> expand_macro_RET(MacroNode* macro);
    std::vector<InstrNode*> expand_macro_FLIP(MacroNode* macro);
};
}