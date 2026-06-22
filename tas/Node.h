#pragma once

#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "tas/InstrType.h"

namespace tas
{

enum class NodeType
{
    ROOT,
    CONSTANT,
    INSTR,
    MACRO,
    DEST,
    SHORT_REG,
    LONG_REG,
    VALUE,
    STRING,
    UNARY, // unary arithmetic operator (+ or -)
    BINARY, // binary arithmetic operator (+, -, *, /)
    PAREN,
    LABEL,
    JUMP_PLACEHOLDER, // * char (that wasn't in a binary op already)
};

enum class ArithType
{
    PLUS,
    MINUS,
    MULT,
    DIVIDE,
    TRIT_SHIFT_LEFT,
    TRIT_SHIFT_RIGHT
};

enum class SizeType
{
    UNKNOWN,
    SHORT,
    LONG
};

struct Node
{
    NodeType type = NodeType::ROOT;
    Node* parent = nullptr;
    int64_t line_number = 1;
    int64_t col_number = 1;
    int64_t depth = 0;
    std::vector<Node*> children;

    Node(NodeType type, Node* parent, int64_t line_number, int64_t col_number);
    virtual ~Node();

    bool add(Node* child);
    bool remove(Node* child);
    bool replace(Node* old_child, Node* new_child);
    bool replace_and_destroy(Node* old_child, Node* new_child);

    // return a flat vector of all descendant nodes
    std::vector<Node*> flatten();

    virtual std::string print() = 0;

    // simplify any child arithmetic expressions in this node
    // returns a ValNode, LabelNode or just the same node unchanged
    virtual Node* simplify();
};

struct FileNode : public Node
{
    std::string filename;

    FileNode(std::string const& filename) : Node(NodeType::ROOT, nullptr, 1, 1),
        filename{filename} {};
    ~FileNode() {};

    std::string print() override;
};

struct ConstNode : public Node
{
    std::string label;
    std::string defn;
    enum class ConstType
    {
        SHORT,
        LONG
    };
    ConstType const_type = ConstType::LONG;

    // ConstType may depend on context - can't necessarily define upon construction
    ConstNode(Node* parent, int64_t line_number, int64_t col_number,
        std::string const& label) : 
        Node(NodeType::CONSTANT, parent, line_number, col_number), label{label} {};
    ~ConstNode() {};

    std::string print() override;
};

struct InstrNode : public Node
{
    std::string instr_str;
    // certain instructions have conditions separated by '.' chars
    std::string cond;
    InstrType instr_type;
    // used by assembler/linker
    int64_t length = 0;


    InstrNode(Node* parent, int64_t line_number, int64_t col_number, std::string const& str);
    ~InstrNode() {};

    std::string print() override;
};

struct MacroNode : public Node
{
    std::string str;
    MacroType macro_type;

    MacroNode(Node* parent, int64_t line_number, int64_t col_number, std::string const& str);
    ~MacroNode() {};

    std::string print() override;
};

// a label followed by a : char, indicating a jump destination
struct DestNode : public Node
{
    std::string label;
    // use Node::value for offset

    DestNode(Node* parent, int64_t line_number, int64_t col_number,
        std::string const& label) :
        Node(NodeType::DEST, parent, line_number, col_number), label{label} {}
    ~DestNode() {};

    std::string print() override;
};

struct ShortRegNode : public Node
{
    // index of register; -13 to 13 inclusive
    int8_t index;

    ShortRegNode(Node* parent, int64_t line_number, int64_t col_number, int8_t index) :
        Node(NodeType::SHORT_REG, parent, line_number, col_number), index{index} {};

    std::string print() override;
    Node* simplify() override;
};

struct LongRegNode : public Node
{
    // index of register; 1 to 13 inclusive
    int8_t index;

    LongRegNode(Node* parent, int64_t line_number, int64_t col_number, int8_t index) :
        Node(NodeType::LONG_REG, parent, line_number, col_number), index{index} {};

    std::string print() override;
    Node* simplify() override;
};

// encoding a value literal - any of INTEGER, SHORT, LONG
struct ValNode : public Node
{
    int64_t value = 0;
    SizeType size = SizeType::UNKNOWN;

    ValNode(Node* parent, int64_t line_number, int64_t col_number, int64_t value,
        SizeType size = SizeType::UNKNOWN) :
        Node(NodeType::VALUE, parent, line_number, col_number), 
        value{value}, size{size} {}
    ~ValNode() {};

    std::string print() override;
    Node* simplify() override;
};

struct StringNode : public Node
{
    // string literal, without its starting and ending ""
    std::string str;

    StringNode(Node* parent, int64_t line_number, int64_t col_number,
        std::string const& str) :
        Node(NodeType::STRING, parent, line_number, col_number), str{str} {}
    ~StringNode() {};

    std::string print() override;
    Node* simplify() override;
};

struct UnaryNode : public Node
{
    ArithType arith_type = ArithType::PLUS;

    UnaryNode(Node* parent, int64_t line_number, int64_t col_number, 
        ArithType arith_type) :
        Node(NodeType::UNARY, parent, line_number, col_number), 
        arith_type{arith_type} {}
    ~UnaryNode() {};

    std::string print() override;
    Node* simplify() override;
};

struct BinaryNode : public Node
{
    ArithType arith_type = ArithType::PLUS;

    BinaryNode(Node* parent, int64_t line_number, int64_t col_number, ArithType arith_type) :
        Node(NodeType::BINARY, parent, line_number, col_number), arith_type{arith_type} {}
    ~BinaryNode() {};

    std::string print() override;
    Node* simplify() override;
};

struct ParenNode : public Node
{   
    ParenNode(Node* parent, int64_t line_number, int64_t col_number) : 
        Node(NodeType::PAREN, parent, line_number, col_number) {}
    ~ParenNode() {};

    std::string print() override;
    Node* simplify() override;
};

struct LabelNode : public Node
{
    std::string label;
    // __here__ token is special
    // store this as a flag to save expensive string comparisons later
    bool is_here_label = false;

    LabelNode(Node* parent, int64_t line_number, int64_t col_number,
        std::string const& label);
    ~LabelNode() {};

    std::string print() override;
    Node* simplify() override;

    std::string get_here_string(int64_t offset);
};

struct JumpPlaceholderNode : public Node
{
    JumpPlaceholderNode(Node* parent, int64_t line_number, int64_t col_number) : 
        Node(NodeType::JUMP_PLACEHOLDER, parent, line_number, col_number) {}
    ~JumpPlaceholderNode() {};

    std::string print() override;
    Node* simplify() override;
};

}

std::ostream& operator<<(std::ostream& os, tas::NodeType type);
