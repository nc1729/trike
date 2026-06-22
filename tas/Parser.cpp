#include <sstream>
#include <string>
#include <vector>

#include "common/constants.h"
#include "common/t9.h"
#include "common/util.hpp"
#include "tas/Node.h"
#include "tas/Parser.h"
#include "tas/TASError.h"
#include "tas/Token.h"

namespace tas
{

Token const* Parser::next_token()
{
    if (m_index < m_file_tokens.size())
    {
        Token const* next = &m_file_tokens[m_index];
        ++m_index;
        return next;
    }
    else
    {
        return nullptr;
    }
}

FileNode* Parser::create_tree()
{
    m_tree = parse_file();

    return m_tree;
}

FileNode* Parser::clean_tree()
{
    // replace strings that are args of nodes with label placeholders,
    // then append DestNodes and their strings to the end of file
    // this allows string literals to be used wherever labels would be
    clean_strings();
    // collapse any arithmetic expressions
    // any arithmetic expression involving a label gets converted to another label
    // with the arithmetic included (say hello + 7 -> hello+7)
    // these will be resolved at link time
    clean_arith();
    // expand any macros into one or more instructions before assembly
    expand_macros();

    return m_tree;
}

FileNode* Parser::parse()
{
    m_tree = create_tree();
    clean_tree();
    return m_tree;
}

FileNode* Parser::parse_file()
{
    // file := (const|dest|instr|macro|value|string)*
    FileNode* fnode = new FileNode(m_filename);
    m_current = fnode;

    bool in_file = true;
    while (in_file)
    {
        int64_t current_index = m_index;

        // check for end of file
        Token const* next = next_token();
        if (!next)
        {
            in_file = false;
            continue;
        }

        // check for STATEMENT_END or NEWLINE - ignore these
        if (next->type == TokenType::STATEMENT_END
            || next->type == TokenType::NEWLINE)
        {
            continue;
        }
        m_index = current_index;

        Node* node = parse_const();
        if (node)
        {
            fnode->add(node);
            continue;
        }

        node = parse_instr();
        if (node)
        {
            fnode->add(node);
            continue;
        }

        node = parse_macro();
        if (node)
        {
            fnode->add(node);
            continue;
        }

        node = parse_dest();
        if (node)
        {
            fnode->add(node);
            continue;
        }

        node = parse_value(true);
        if (node)
        {
            fnode->add(node);
            continue;
        }

        node = parse_string();
        if (node)
        {
            fnode->add(node);
            continue;
        }
    }

    return fnode;
}

ConstNode* Parser::parse_const()
{
    // const := KEYWORD_CONST LABEL value
    int64_t current_index = m_index;
    Node* parent = m_current;

    Token const* keyword = next_token();
    if (!keyword || keyword->type != TokenType::KEYWORD_CONST)
    {
        m_index = current_index;
        return nullptr;
    }

    Token const* label = next_token();
    if (!label || label->type != TokenType::LABEL)
    {
        m_index = current_index;
        return nullptr;
    }

    // have potential const node
    ConstNode* cnode = new ConstNode(m_current, keyword->line_number, 
        keyword->col_number, label->str);
    m_current = cnode;

    Node* child = parse_value(true);
    if (child)
    {
        cnode->add(child);
    }
    else
    {
        m_current = parent;
        m_index = current_index;
        delete cnode;
        Token const* next = next_token();
        std::stringstream err;
        if (!next)
        {
            err << "Parser: unexpected EOF in const statement";
            throw TASError(err.str(), parent->line_number, parent->col_number);
        }
        else
        {
            err << "Parser: unexpected token of type: " << next->type << " in const statement";
            throw TASError(err.str(), next->line_number, next->col_number);
        }
        
    }

    m_current = parent;
    return cnode;
}

InstrNode* Parser::parse_instr()
{
    // instr := INSTR (short_reg|long_reg|value|jump_placeholder)* STATEMENT_END|NEWLINE
    int64_t current_index = m_index;
    Node* parent = m_current;

    Token const* instr = next_token();
    if (!instr || instr->type != TokenType::INSTR)
    {
        m_index = current_index;
        return nullptr;
    }

    InstrNode* inode = new InstrNode(m_current, instr->line_number,
        instr->col_number, instr->str);
    m_current = inode;

    bool in_instr = true;
    while (in_instr)
    {
        int64_t store = m_index;
        Token const* next = next_token();
        if (!next)
        {
            // found end of file
            in_instr = false;
            break;
        }

        if (next->type == TokenType::STATEMENT_END
            || next->type == TokenType::NEWLINE)
        {
            // found end of instruction
            in_instr = false;
            break;
        }
        m_index = store;

        Node* child = parse_short_reg();
        if (child)
        {
            inode->add(child);
            continue;
        }

        child = parse_long_reg();
        if (child)
        {
            inode->add(child);
            continue;
        }

        child = parse_value(true);
        if (child)
        {
            inode->add(child);
            continue;
        }

        child = parse_jump_placeholder();
        if (child)
        {
            inode->add(child);
            continue;
        }

        // if we get here, found something unexpected
        m_current = parent;
        m_index = current_index;
        delete inode;
        std::stringstream err;
        err << "Parser: unexpected token of type: " << next->type << " in instr statement";
        throw TASError(err.str(), next->line_number, next->col_number);
    }

    m_current = parent;
    return inode;
}

MacroNode* Parser::parse_macro()
{
    // macro := MACRO (short_reg|long_reg|value|jump_placeholder)* STATEMENT_END|NEWLINE
    int64_t current_index = m_index;
    Node* parent = m_current;

    Token const* macro = next_token();
    if (!macro || macro->type != TokenType::MACRO)
    {
        m_index = current_index;
        return nullptr;
    }

    MacroNode* mnode = new MacroNode(m_current, macro->line_number,
        macro->col_number, macro->str);
    m_current = mnode;

    bool in_macro = true;
    while (in_macro)
    {
        int64_t store = m_index;
        Token const* next = next_token();
        if (!next)
        {
            // found end of file
            in_macro = false;
            break;
        }

        if (next->type == TokenType::STATEMENT_END
            || next->type == TokenType::NEWLINE)
        {
            // found end of instruction
            in_macro = false;
            break;
        }
        m_index = store;

        Node* child = parse_short_reg();
        if (child)
        {
            mnode->add(child);
            continue;
        }

        child = parse_long_reg();
        if (child)
        {
            mnode->add(child);
            continue;
        }

        child = parse_value(true);
        if (child)
        {
            mnode->add(child);
            continue;
        }

        child = parse_jump_placeholder();
        if (child)
        {
            mnode->add(child);
            continue;
        }

        // if we get here, found something unexpected
        m_current = parent;
        m_index = current_index;
        delete mnode;
        std::stringstream err;
        err << "Parser: unexpected token of type: " << next->type << " in instr statement";
        throw TASError(err.str(), next->line_number, next->col_number);
    }

    m_current = parent;
    return mnode;
}

Node* Parser::parse_value(bool binary_parse)
{
    Node* value = nullptr;
    if (!value && binary_parse) value = parse_binary();
    if (!value) value = parse_unary();
    if (!value) value = parse_paren();
    if (!value) value = parse_short();
    if (!value) value = parse_char();
    if (!value) value = parse_long();
    if (!value) value = parse_int();
    if (!value) value = parse_label();
    if (!value) value = parse_string();

    return value;
}

ParenNode* Parser::parse_paren()
{
    // paren := PAREN_START value PAREN_END
    int64_t current_index = m_index;
    Node* parent = m_current;

    Token const* paren_start = next_token();
    if (!paren_start || paren_start->type != TokenType::PAREN_START)
    {
        m_index = current_index;
        return nullptr;
    }

    ParenNode* pnode = new ParenNode(m_current, paren_start->line_number,
        paren_start->col_number);
    m_current = pnode;

    Node* child = parse_value(true);
    if (child)
    {
        pnode->add(child);
    }
    else
    {
        // found something unexpected
        m_current = parent;
        m_index = current_index;
        delete pnode;
        Token const* next = next_token();
        std::stringstream err;
        if (!next)
        {
            err << "Parser: unexpected EOF in paren expression";
            throw TASError(err.str(), parent->line_number, parent->col_number);
        }
        else
        {
            err << "Parser: unexpected token of type: " << next->type << " in paren expression";
            throw TASError(err.str(), next->line_number, next->col_number);
        }
    }

    Token const* paren_end = next_token();
    if (!paren_end || paren_end->type != TokenType::PAREN_END)
    {
        m_current = parent;
        m_index = current_index;
        delete pnode;
        std::stringstream err;
        if (!paren_end)
        {
            err << "Parser: unexpected EOF in paren expression";
            throw TASError(err.str(), parent->line_number, parent->col_number);
        }
        else
        {
            err << "Parser: expected ) but found token " << paren_end->type;
            throw TASError(err.str(), paren_end->line_number, paren_end->col_number);
        }
    }

    m_current = parent;
    return pnode;
}

BinaryNode* Parser::parse_binary()
{
    int64_t current_index = m_index;
    Node* parent = m_current;

    // make placeholder binary node to act as parent
    BinaryNode* bnode = new BinaryNode(m_current, 
        -1, -1, ArithType::PLUS);
    m_current = bnode;
    
    // check for first argument - to prevent infinite loops forbid binary nodes
    Node* left = parse_value(false);
    if (!left)
    {
        m_index = current_index;
        m_current = parent;
        delete bnode;
        return nullptr;
    }

    // check for binary operator
    Token const* op = next_token();
    if (!op)
    {
        m_index = current_index;
        m_current = parent;
        delete bnode;
        return nullptr;
    }
    ArithType atype = ArithType::PLUS;
    switch (op->type)
    {
        case TokenType::PLUS_SIGN:
            atype = ArithType::PLUS;
            break;
        case TokenType::MINUS_SIGN:
            atype = ArithType::MINUS;
            break;
        case TokenType::ASTERISK:
            atype = ArithType::MULT;
            break;
        case TokenType::FORWARD_SLASH:
            atype = ArithType::DIVIDE;
            break;
        case TokenType::TRIT_SHIFT_LEFT:
            atype = ArithType::TRIT_SHIFT_LEFT;
            break;
        case TokenType::TRIT_SHIFT_RIGHT:
            atype = ArithType::TRIT_SHIFT_RIGHT;
            break;
        default:
            // this isn't a binary, give up
            m_index = current_index;
            m_current = parent;
            delete bnode;
            return nullptr;
    }
    // set binary node args
    bnode->arith_type = atype;
    bnode->line_number = op->line_number;
    bnode->col_number = op->col_number;

    // check for second argument
    Node* right = parse_value(true);
    if (!right)
    {
        m_index = current_index;
        m_current = parent;
        delete bnode;
        return nullptr;
    }

    // if we got this far, we have a valid binary node - give it its two args
    bnode->add(left);
    bnode->add(right);

    // lastly, check for order of operations and reverse ops if necessary
    if (right->type == NodeType::BINARY)
    {
        BinaryNode* inner = dynamic_cast<BinaryNode*>(right);
        sort_binary_ops(inner, bnode);
    }

    m_current = parent;
    return bnode;
}

UnaryNode* Parser::parse_unary()
{
    int64_t current_index = m_index;

    Token const* op = next_token();
    if (!op)
    {
        m_index = current_index;
        return nullptr;
    }

    ArithType atype = ArithType::PLUS;
    switch (op->type)
    {
        case TokenType::PLUS_SIGN:
            atype = ArithType::PLUS;
            break;
        case TokenType::MINUS_SIGN:
            atype = ArithType::MINUS;
            break;
        default:
            // not a unary, give up
            m_index = current_index;
            return nullptr;
    }

    Node* arg = parse_value(true);
    if (!arg)
    {
        m_index = current_index;
        return nullptr;
    }

    UnaryNode* unode = new UnaryNode(m_current, op->line_number, op->col_number,
        atype);
    unode->add(arg);

    return unode;
}

ValNode* Parser::parse_short()
{
    int64_t current_index = m_index;

    Token const* next = next_token();
    if (!next || next->type != TokenType::SHORT_SEP)
    {
        m_index = current_index;
        return nullptr;
    }

    int64_t value = util::septavingt_str_to_int(next->str);
    ValNode* vnode = new ValNode(m_current, next->line_number,
        next->col_number, value, SizeType::SHORT);

    return vnode;
}

ValNode* Parser::parse_long()
{
    int64_t current_index = m_index;

    Token const* next = next_token();
    if (!next || next->type != TokenType::LONG_SEP)
    {
        m_index = current_index;
        return nullptr;
    }

    int64_t value = util::septavingt_str_to_int(next->str);
    ValNode* vnode = new ValNode(m_current, next->line_number,
        next->col_number, value, SizeType::LONG);

    return vnode;
}

ValNode* Parser::parse_int()
{
    int64_t current_index = m_index;

    Token const* next = next_token();
    if (!next || next->type != TokenType::INTEGER)
    {
        m_index = current_index;
        return nullptr;
    }

    int64_t value = std::stoll(next->str);
    ValNode* vnode = new ValNode(m_current, next->line_number,
        next->col_number, value);

    return vnode;
}

ShortRegNode* Parser::parse_short_reg()
{
    int64_t current_index = m_index;

    Token const* next = next_token();
    if (!next || next->type != TokenType::SHORT_REG)
    {
        m_index = current_index;
        return nullptr;
    }

    int64_t index = constants::tas::reg_chars.find(next->str[0]);
    if (next->str[1] == 'H')
    {
        index = -index;
    }

    ShortRegNode* rnode = new ShortRegNode(m_current, next->line_number,
        next->col_number, static_cast<int8_t>(index));
    
    return rnode;
}

LongRegNode* Parser::parse_long_reg()
{
    int64_t current_index = m_index;

    Token const* next = next_token();
    if (!next || next->type != TokenType::LONG_REG)
    {
        m_index = current_index;
        return nullptr;
    }

    int8_t index = constants::tas::reg_chars.find(next->str[0]);

    LongRegNode* rnode = new LongRegNode(m_current, next->line_number,
        next->col_number, index);
    
    return rnode;
}

LabelNode* Parser::parse_label()
{
    int64_t current_index = m_index;

    Token const* next = next_token();
    if (!next || next->type != TokenType::LABEL)
    {
        m_index = current_index;
        return nullptr;
    }

    LabelNode* lnode = new LabelNode(m_current, next->line_number, 
        next->col_number, next->str);
    
    return lnode;
}

DestNode* Parser::parse_dest()
{
    // dest := JUMP_LABEL
    int64_t current_index = m_index;
    Node* parent = m_current;

    Token const* jlabel = next_token();
    if (!jlabel || jlabel->type != TokenType::JUMP_LABEL)
    {
        m_index = current_index;
        return nullptr;
    }

    DestNode* dnode = new DestNode(m_current, jlabel->line_number,
        jlabel->col_number, jlabel->str);

    m_current = parent;
    return dnode;
}

StringNode* Parser::parse_string()
{
    int64_t current_index = m_index;

    Token const* next = next_token();
    if (!next || next->type != TokenType::STRING)
    {
        m_index = current_index;
        return nullptr;
    }

    StringNode* snode = new StringNode(m_current, next->line_number,
        next->col_number, next->str);
    
    return snode;
}

ValNode* Parser::parse_char()
{
    int64_t current_index = m_index;

    Token const* next = next_token();
    if (!next || next->type != TokenType::CHAR)
    {
        m_index = current_index;
        return nullptr;
    }

    int64_t value = static_cast<int64_t>(next->str[0]);
    ValNode* vnode = new ValNode(m_current, next->line_number,
        next->col_number, value, SizeType::SHORT);

    return vnode;
}

JumpPlaceholderNode* Parser::parse_jump_placeholder()
{
    int64_t current_index = m_index;

    Token const* next = next_token();
    if (!next || next->type != TokenType::ASTERISK)
    {
        m_index = current_index;
        return nullptr;
    }

    JumpPlaceholderNode* jnode = new JumpPlaceholderNode(m_current, 
        next->line_number, next->col_number);
    
    return jnode;
}

void Parser::sort_binary_ops(BinaryNode* inner, BinaryNode* outer)
{
    // collect variables
    auto it = inner->children.begin();
    Node* inner_left = *it;
    it++;
    Node* inner_right = *it;
    it = outer->children.begin();
    Node* outer_left = *it;
    it++;
    Node* outer_right = *it;
    ArithType inner_op = inner->arith_type;
    ArithType outer_op = outer->arith_type;

    // expect BinaryNode(outer_op, outer_left, inner)
    // where inner = BinaryNode(inner_op, inner_left, inner_right)
    if (outer_right != inner) return;

    // want BinaryNode(*, a, BinaryNode(+, b, c)) to become
    // BinaryNode(+, BinaryNode(*, a, b), c)
    // keep outer on the outside (so its relationship to parent is unchanged)

    // do nothing if inner operation is of higher priority
    if (inner->arith_type >= outer->arith_type) return;

    // swap operations
    inner->arith_type = outer_op;
    outer->arith_type = inner_op;

    outer->children.clear();
    inner->children.clear();
    inner->add(outer_left);
    inner->add(inner_left);
    outer->add(inner);
    outer->add(inner_right);
}

void Parser::clean_strings()
{
    std::vector<std::string> stored_strings;
    std::vector<Node*> stored_snodes;

    int64_t line_number = 1;
    if (m_file_tokens.size() > 0)
    {
        line_number = m_file_tokens.back().line_number + 1;
    }

    std::vector<Node*> nodes = m_tree->flatten();
    for (Node* node : nodes)
    {
        if (node->type == NodeType::STRING && node->depth != 1)
        {
            // replace string with label
            StringNode* snode = dynamic_cast<StringNode*>(node);
            size_t index = stored_strings.size();
            stored_strings.push_back(snode->str);
            std::string label = "__str__" + std::to_string(index);
            LabelNode* lnode = new LabelNode(snode->parent, 
                snode->line_number, snode->col_number, label);
            Node* parent = snode->parent;
            parent->replace(snode, lnode);
            stored_snodes.push_back(snode);
        }
    }

    // append stored strings to tree
    for (size_t i = 0; i < stored_strings.size(); i++)
    {
        std::string label = "__str__" + std::to_string(i);
        DestNode* dnode = new DestNode(m_tree,
            line_number, 0, label);
        m_tree->add(dnode);
        stored_snodes[i]->line_number = line_number;
        m_tree->add(stored_snodes[i]);
    }

}

void Parser::clean_arith()
{
    m_tree->simplify();
}

void Parser::expand_macros()
{
    // expand any MacroNodes in m_tree->children
    // create new expanded list of children
    std::vector<Node*> new_children;
    for (Node* child : m_tree->children)
    {
        if (child->type == NodeType::MACRO)
        {
            MacroNode* macro = dynamic_cast<MacroNode*>(child);
            std::vector<InstrNode*> expanded_macro;
            switch (macro->macro_type)
            {
                case MacroType::CALL:
                    expanded_macro = expand_macro_CALL(macro);
                    break;
                case MacroType::RET:
                    expanded_macro = expand_macro_RET(macro);
                    break;
                case MacroType::FLIP:
                    expanded_macro = expand_macro_FLIP(macro);
                    break;
                default:
                    throw TASError("Parser: unrecognised macro", macro->line_number,
                        macro->col_number);
            }
            new_children.insert(new_children.end(),
                expanded_macro.begin(), expanded_macro.end());
            delete macro;
        }
        else
        {
            new_children.push_back(child);
        }
    }

    m_tree->children = new_children;
}

std::vector<InstrNode*> Parser::expand_macro_CALL(MacroNode* macro)
{
    // CALL func arg1, arg2, ... => 
    // PUSH B; PUSH C; ..., 
    // SET B, arg1; SET C, arg2; JPH func; ... POP C; POP B;

    if (macro->children.size() == 0)
    {
        std::string err_msg = "Parser: ";
        err_msg += macro->str;
        err_msg += " macro expects at least 1 argument, found 0";
        throw TASError(err_msg, macro->line_number, macro->col_number);
    }
    else if (macro->children.size() > 13)
    {
        std::string err_msg = "Parser: ";
        err_msg += macro->str;
        err_msg += " macro can only accept 12 or fewer arguments";
        throw TASError(err_msg, macro->line_number, macro->col_number);
    }

    // check first argument is of correct type
    Node* func_node = macro->children[0];
    if (func_node->type != NodeType::LABEL)
    {
        std::string err_msg = "Parser: argument 1 of ";
        err_msg += macro->str;
        err_msg += " macro must be a label";
        throw TASError(err_msg, macro->line_number, macro->col_number);
    }

    LabelNode* func = dynamic_cast<LabelNode*>(func_node);
    size_t number_of_args = macro->children.size() - 1;
    std::vector<Node*> nodes_to_remove_from_macro;

    std::vector<InstrNode*> out;
    for (int64_t index = 0; index < number_of_args; ++index)
    {
        // PUSH X
        InstrNode* push = new InstrNode(macro->parent, macro->line_number,
            macro->col_number, "PUSH");
        LongRegNode* rnode = new LongRegNode(push, push->line_number,
            push->col_number, static_cast<int8_t>(index + 2)); // PUSH B, PUSH C, etc
        push->add(rnode);
        out.push_back(push);

        // SET X, argX
        InstrNode* set_node = new InstrNode(macro->parent, macro->line_number,
            macro->col_number, "SET");
        LongRegNode* rnode2 = new LongRegNode(set_node, set_node->line_number,
            set_node->col_number, static_cast<int8_t>(index + 2));
        set_node->add(rnode2);
        set_node->add(macro->children[index + 1]);
        nodes_to_remove_from_macro.push_back(macro->children[index + 1]);
        out.push_back(set_node);
    }

    // JPH func
    InstrNode* jmp = new InstrNode(macro->parent, macro->line_number,
        macro->col_number, "JPH");
    jmp->add(func);
    nodes_to_remove_from_macro.push_back(func);
    out.push_back(jmp);

    for (int64_t index = 0; index < number_of_args; ++index)
    {
        // POP X - go backwards (if we PUSH B, PUSH C ... need to ... POP C, POP B)
        InstrNode* pop = new InstrNode(macro->parent, macro->line_number,
            macro->col_number, "POP");
        LongRegNode* rnode = new LongRegNode(pop, pop->line_number,
            pop->col_number, static_cast<int8_t>(number_of_args - index + 1));
        pop->add(rnode);
        out.push_back(pop);
    }

    // unhook any used nodes from old MacroNode - this node will be destroyed,
    // and upon destruction will remove any children - including ones we might
    // still be using
    for (Node* node : nodes_to_remove_from_macro)
    {
        macro->remove(node);
    }

    return out;
}

std::vector<InstrNode*> Parser::expand_macro_RET(MacroNode* macro)
{
    if (macro->children.size() != 0)
    {
        std::string err_msg = "Parser: ";
        err_msg += macro->str;
        err_msg += " macro expects 0 arguments, found ";
        err_msg += std::to_string(macro->children.size());
        throw TASError(err_msg, macro->line_number, macro->col_number);
    }

    InstrNode* pjp = new InstrNode(macro->parent,
        macro->line_number, macro->col_number, "PJP");
    
    std::vector<InstrNode*> out;
    out.push_back(pjp);

    return out;
}

std::vector<InstrNode*> Parser::expand_macro_FLIP(MacroNode* macro)
{
    if (macro->children.size() != 1)
    {
        std::string err_msg = "Parser: ";
        err_msg += macro->str;
        err_msg += " macro expects 1 arguments, found ";
        err_msg += std::to_string(macro->children.size());
        throw TASError(err_msg, macro->line_number, macro->col_number);
    }

    InstrNode* flip_instr = new InstrNode(macro->parent,
        macro->line_number, macro->col_number, "NOT");

    Node* arg = macro->children[0];
    macro->remove(arg);
    arg->parent = nullptr;
    flip_instr->add(arg);
    
    std::vector<InstrNode*> out;
    out.push_back(flip_instr);

    return out;
}

}