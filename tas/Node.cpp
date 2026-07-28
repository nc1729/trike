#include <cassert>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "common/constants.h"
#include "common/util.hpp"
#include "tas/Node.h"
#include "tas/TASError.h"

namespace tas
{

Node::Node(NodeType type, Node* parent, int64_t line_number, int64_t col_number) :
    type{type}, parent{parent}, line_number{line_number}, col_number{col_number}
{
    if (parent)
    {
        depth = parent->depth + 1;
    }
    else
    {
        depth = 0;
    }
}

Node::~Node()
{
    for (Node* child : children)
    {
        delete child;
    }
}

bool Node::add(Node* child)
{
    bool out = false;
    auto it = std::find(children.begin(), children.end(), child);
    // only add node if it's not a child already
    if (it == children.end())
    {
        out = true;
        children.push_back(child);
        child->parent = this;
        child->depth = depth + 1;
    }
    
    return out;
}

bool Node::remove(Node* child)
{
    bool out = false;
    auto it = std::find(children.begin(), children.end(), child);
    if (it != children.end())
    {
        out = true;
        children.erase(it);
        // child will still point to its parent
    }

    return out;
}

bool Node::replace(Node* old_child, Node* new_child)
{
    bool out = false;
    auto it = std::find(children.begin(), children.end(), old_child);
    if (it != children.end())
    {
        // old_child is in children list, replace it
        out = true;
        *it = new_child;
        old_child->parent = nullptr;
        old_child->depth = 0;
        new_child->parent = this;
        new_child->depth = depth + 1;
    }

    return out;
}

bool Node::replace_and_destroy(Node* old_child, Node* new_child)
{
    bool out = false;
    if (old_child != new_child)
    {
        out = replace(old_child, new_child);
        delete old_child;
    }

    return out;
}

std::vector<Node*> Node::flatten()
{
    std::vector<Node*> out;
    for (Node* child : children)
    {
        out.push_back(child);
        std::vector<Node*> const& child_nodes = child->flatten();
        out.insert(out.end(), child_nodes.begin(), child_nodes.end());
    }

    return out;
}

Node* Node::simplify()
{
    for (Node* child : children)
    {
        Node* new_child = child->simplify();
        replace_and_destroy(child, new_child);
    }

    return this;
}

std::string FileNode::print()
{
    std::stringstream out;
    std::string padding(depth, '\t');
    out << padding << '[' << type << ", ";
    out << filename << ", " << line_number << ']';
    for (tas::Node* child : children)
    {
        out << '\n' << child->print();
    }

    return out.str();
}

std::string ConstNode::print()
{
    std::stringstream out;
    std::string padding(depth, '\t'); 
    out << padding << '[' << type << ", ";
    out << label << ", " << line_number << ']';
    for (tas::Node* child : children)
    {
        out << '\n' << child->print();
    }

    return out.str();
}

InstrNode::InstrNode(Node* parent, int64_t line_number, int64_t col_number, std::string const& str) :
    Node(NodeType::INSTR, parent, line_number, col_number)
{
    try
    {
        instr_type = tas::instrs.at(str);
        size_t cond_mark = str.find('.');
        instr_str = str;
        if (cond_mark != std::string::npos)
        {
            cond = str.substr(cond_mark + 1);
        }
    }
    catch (std::out_of_range&)
    {
        throw TASError("Parser: unknown instruction", line_number, col_number);
    }
}

std::string InstrNode::print()
{
    std::stringstream out;
    std::string padding(depth, '\t');
    out << padding << '[' << type << ", ";
    out << instr_str;
    if (!cond.empty())
    {
        out << '.' << cond;
    }
    out << ", " << line_number << ']';

    for (tas::Node* child : children)
    {
        out << '\n' << child->print();
    }

    return out.str();
}

MacroNode::MacroNode(Node* parent, int64_t line_number, int64_t col_number, std::string const& str) :
    Node(NodeType::MACRO, parent, line_number, col_number)
{
    try
    {
        macro_type = tas::macros.at(str);
    }
    catch (std::out_of_range&)
    {
        throw TASError("Parser: unknown instruction", line_number, col_number);
    }
}

std::string MacroNode::print()
{
    std::stringstream out;
    std::string padding(depth, '\t');
    out << padding << '[' << type << ", ";
    out << str;
    out << ", " << line_number << ']';

    for (tas::Node* child : children)
    {
        out << '\n' << child->print();
    }

    return out.str();
}

std::string DestNode::print()
{
    std::stringstream out;
    std::string padding(depth, '\t');
    out << padding << '[' << type << ", ";
    out << label << ", " << line_number << ']';

    return out.str();
}

std::string ShortRegNode::print()
{
    std::stringstream out;
    std::string padding(depth, '\t');
    out << padding << '[' << type << ", ";
    if (index < 0)
    {
        out << constants::tas::reg_chars[-index] << "H, " << line_number << ']';
    }
    else
    {
        out << constants::tas::reg_chars[index] << "L, " << line_number << ']';
    }

    return out.str();
}

Node* ShortRegNode::simplify()
{
    // do nothing
    return this;
}

std::string LongRegNode::print()
{
    std::stringstream out;
    std::string padding(depth, '\t');
    out << padding << '[' << type << ", ";
    out << constants::tas::reg_chars[index] << ", " << line_number << ']';

    return out.str();
}

Node* LongRegNode::simplify()
{
    // do nothing
    return this;
}

std::string ValNode::print()
{
    std::stringstream out;
    std::string padding(depth, '\t');
    out << padding << '[' << type << ", ";
    if (size == SizeType::SHORT)
    {
        out << "SHORT, ";
    }
    else if (size == SizeType::LONG)
    {
        out << "LONG, ";
    }
    else
    {
        out << "INT, ";
    }
    out << value << ", " << line_number << ']';

    return out.str();
}

Node* ValNode::simplify()
{
    // do nothing
    return this;
}

std::string StringNode::print()
{
    std::stringstream out;
    std::string padding(depth, '\t');
    out << padding << '[' << type << ", ";
    out << str << ", " << line_number << ']';
    
    return out.str();
}

Node* StringNode::simplify()
{
    // do nothing
    return this;
}

std::string UnaryNode::print()
{
    std::stringstream out;
    std::string padding(depth, '\t');
    out << padding << '[' << type << ", ";
    switch (arith_type)
    {
        case tas::ArithType::PLUS:
            out << "PLUS";
            break;
        case tas::ArithType::MINUS:
            out << "MINUS";
            break;
        default:
            break;
    }
    out << ", " << line_number << ']';

    return out.str();
}

Node* UnaryNode::simplify()
{
    assert(children.size() == 1);
    Node* child = children[0];
    Node* value_or_label = child->simplify();

    Node* out = nullptr;
    if (value_or_label->type == NodeType::LABEL)
    {
        LabelNode* lnode = dynamic_cast<LabelNode*>(value_or_label);
        if (arith_type == ArithType::PLUS)
        {
            out = new LabelNode(parent, line_number, col_number, lnode->label);
        }
        else if (arith_type == ArithType::MINUS)
        {
            std::string new_label = "-";
            new_label += lnode->label;
            out = new LabelNode(parent, line_number, col_number, new_label);
        }
    }
    else if (value_or_label->type == NodeType::VALUE)
    {
        ValNode* vnode = dynamic_cast<ValNode*>(value_or_label);
        if (arith_type == ArithType::PLUS)
        {
            out = new ValNode(parent, line_number, col_number, vnode->value, vnode->size);
        }
        else if (arith_type == ArithType::MINUS)
        {
            out = new ValNode(parent, line_number, col_number, -vnode->value, vnode->size);
        }
    }
    else
    {
        throw TASError("Parser: unexpected token after unary operator",
            line_number, col_number);
    }

    return out;
}

std::string BinaryNode::print()
{
    std::stringstream out;
    std::string padding(depth, '\t');
    out << padding << '[' << type << ", ";
    switch (arith_type)
    {
        case tas::ArithType::PLUS:
            out << "PLUS";
            break;
        case tas::ArithType::MINUS:
            out << "MINUS";
            break;
        case tas::ArithType::MULT:
            out << "MULT";
            break;
        case tas::ArithType::DIVIDE:
            out << "DIVIDE";
            break;
        case tas::ArithType::TRIT_SHIFT_LEFT:
            out << "TRIT_SHIFT_LEFT";
            break;
        case tas::ArithType::TRIT_SHIFT_RIGHT:
            out << "TRIT_SHIFT_RIGHT";
            break;
    }
    out << ", " << line_number << ']';

    for (Node* child : children)
    {
        out << '\n' << child->print();
    }

    return out.str();
}

Node* BinaryNode::simplify()
{
    assert(children.size() == 2);
    Node* left = children[0];
    Node* right = children[1];

    // these nodes should be either values or labels, once simplified
    Node* left_sim = left->simplify();
    Node* right_sim = right->simplify();

    // retrieve binary operation char
    std::string op_str;
    switch (arith_type)
    {
        case ArithType::PLUS:
            op_str = "+";
            break;
        case ArithType::MINUS:
            op_str = "-";
            break;
        case ArithType::MULT:
            op_str = "*";
            break;
        case ArithType::DIVIDE:
            op_str = "/";
            break;
        case ArithType::TRIT_SHIFT_LEFT:
            op_str = "<<";
            break;
        case ArithType::TRIT_SHIFT_RIGHT:
            op_str = ">>";
            break;
    }

    Node* out = nullptr;
    if (left_sim->type == NodeType::LABEL)
    {
        LabelNode* left_label = dynamic_cast<LabelNode*>(left_sim);
        std::string new_label_str = left_label->label;
        if (right_sim->type == NodeType::LABEL)
        {
            LabelNode* right_label = dynamic_cast<LabelNode*>(right_sim);
            new_label_str += op_str;
            new_label_str += right_label->label;
            out = new LabelNode(parent, line_number, col_number, new_label_str);
        }
        else if (right_sim->type == NodeType::VALUE)
        {
            ValNode* right_value = dynamic_cast<ValNode*>(right_sim);
            new_label_str += op_str;
            new_label_str += std::to_string(right_value->value);
            out = new LabelNode(parent, line_number, col_number, new_label_str);
        }
        else
        {
            throw TASError("Parser: unexpected token after binary operator",
                line_number, col_number);
        }
    }
    else if (left_sim->type == NodeType::VALUE)
    {
        if (right_sim->type == NodeType::LABEL)
        {
            std::string new_label_str;
            ValNode* left_value = dynamic_cast<ValNode*>(left_sim);
            LabelNode* right_label = dynamic_cast<LabelNode*>(right_sim);
            new_label_str += std::to_string(left_value->value);
            new_label_str += op_str;
            new_label_str += right_label->label;
            out = new LabelNode(parent, line_number, col_number, new_label_str);
        }
        else if (right_sim->type == NodeType::VALUE)
        {
            ValNode* left_value = dynamic_cast<ValNode*>(left_sim);
            ValNode* right_value = dynamic_cast<ValNode*>(right_sim);
            int64_t new_value = 0;
            switch (arith_type)
            {
                case ArithType::PLUS:
                    new_value = left_value->value + right_value->value;
                    break;
                case ArithType::MINUS:
                    new_value = left_value->value - right_value->value;
                    break;
                case ArithType::MULT:
                    new_value = left_value->value * right_value->value;
                    break;
                case ArithType::DIVIDE:
                    if (right_value->value == 0)
                    {
                        throw TASError("Parser: division by zero", line_number, col_number);
                    }
                    new_value = left_value->value / right_value->value;
                    break;
                case ArithType::TRIT_SHIFT_LEFT:
                    if (right_value->value < 0)
                    {
                        throw TASError("Parser: trit shift count is negative", line_number, col_number);
                    }
                    else
                    {
                        std::array<t9, 2> left_trytes = util::int64_to_trytes(left_value->value);
                        if (left_value->size == SizeType::SHORT)
                        {
                            if (right_value->value > 8)
                            {
                                new_value = 0;
                            }
                            else
                            {
                                left_trytes[0].trit_shift(static_cast<int>(right_value->value));
                                new_value = left_trytes[0].get_value();
                            }
                        }
                        else
                        {
                            if (right_value->value > 17)
                            {
                                new_value = 0;
                            }
                            else
                            {
                                t9::trit_shift(left_trytes[0], left_trytes[1], static_cast<int>(right_value->value));
                                new_value = util::trytes_to_int(left_trytes[0], left_trytes[1]);
                            }
                            
                        }
                    }
                    break;
                case ArithType::TRIT_SHIFT_RIGHT:
                    if (right_value->value < 0)
                    {
                        throw TASError("Parser: trit shift count is negative", line_number, col_number);
                    }
                    else
                    {
                        std::array<t9, 2> left_trytes = util::int64_to_trytes(left_value->value);
                        if (left_value->size == SizeType::SHORT)
                        {
                            if (right_value->value > 8)
                            {
                                new_value = 0;
                            }
                            else
                            {
                                left_trytes[0].trit_shift(-static_cast<int>(right_value->value));
                                new_value = left_trytes[0].get_value();
                            }
                        }
                        else
                        {
                            if (right_value->value > 17)
                            {
                                new_value = 0;
                            }
                            else
                            {
                                t9::trit_shift(left_trytes[0], left_trytes[1], -static_cast<int>(right_value->value));
                                new_value = util::trytes_to_int(left_trytes[0], left_trytes[1]);
                            }
                        }
                    }
                    break;
            }

            SizeType new_size = SizeType::UNKNOWN;
            if (left_value->size >= right_value->size
                || arith_type == ArithType::TRIT_SHIFT_LEFT
                || arith_type == ArithType::TRIT_SHIFT_RIGHT)
            {
                new_size = left_value->size;
            }
            else
            {
                new_size = right_value->size;
            }

            out = new ValNode(parent, line_number, col_number, new_value, new_size);
        }
        else
        {
            throw TASError("Parser: unexpected token after binary operator",
                line_number, col_number);
        }
    }
    else
    {
        throw TASError("Parser: unexpected token after binary operator",
            line_number, col_number);
    }

    return out;
}

std::string ParenNode::print()
{
    std::stringstream out;
    std::string padding(depth, '\t');
    out << padding << '[' << type << ", " << line_number << ']';
    for (Node* child : children)
    {
        out << '\n' << child->print();
    }

    return out.str();
}

Node* ParenNode::simplify()
{
    assert(children.size() == 1);
    return children[0]->simplify();
}

LabelNode::LabelNode(Node* parent, int64_t line_number, int64_t col_number,
    std::string const& label) :
    Node(NodeType::LABEL, parent, line_number, col_number), label{ label }
{
    if (label == "__here__") is_here_label = true;
}

std::string LabelNode::print()
{
    std::stringstream out;
    std::string padding(depth, '\t');
    out << padding << '[' << type << ", ";
    out << label << ", " << line_number << ']';

    return out.str();
}

Node* LabelNode::simplify()
{
    return this;
}

std::string LabelNode::get_here_string(int64_t offset)
{
    std::string start_label = "__start__";
    if (offset > 0)
    {
        start_label += '+';
        start_label += std::to_string(offset);
    }
    else if (offset < 0)
    {
        start_label += '-';
        start_label += std::to_string(-offset);
    }

    return start_label;
}

std::string JumpPlaceholderNode::print()
{
    std::stringstream out;
    std::string padding(depth, '\t');
    out << padding << '[' << type << ", ";
    out << line_number << ']';

    return out.str();
}

Node* JumpPlaceholderNode::simplify()
{
    return this;
}

}

std::ostream& operator<<(std::ostream& os, tas::NodeType type)
{
    switch (type)
    {
        case tas::NodeType::ROOT:
            os << "ROOT";
            break;
        case tas::NodeType::CONSTANT:
            os << "CONST";
            break;
        case tas::NodeType::INSTR:
            os << "INSTR";
            break;
        case tas::NodeType::MACRO:
            os << "MACRO";
            break;
        case tas::NodeType::DEST:
            os << "DEST";
            break;
        case tas::NodeType::SHORT_REG:
            os << "SHORT_REG";
            break;
        case tas::NodeType::LONG_REG:
            os << "LONG_REG";
            break;
        case tas::NodeType::VALUE:
            os << "VALUE";
            break;
        case tas::NodeType::STRING:
            os << "STRING";
            break;
        case tas::NodeType::UNARY:
            os << "UNARY";
            break;
        case tas::NodeType::BINARY:
            os << "BINARY";
            break;
        case tas::NodeType::PAREN:
            os << "PAREN";
            break;
        case tas::NodeType::LABEL:
            os << "LABEL";
            break;
        case tas::NodeType::JUMP_PLACEHOLDER:
            os << "JUMP_PLACEHOLDER";
            break;
    }

    return os;
}
