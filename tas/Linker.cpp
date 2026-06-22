#include <map>
#include <string>
#include <vector>

#include "common/constants.h"
#include "common/util.hpp"
#include "lib/nlohmann/json.hpp"
#include "tas/Linker.h"
#include "tas/Node.h"
#include "tas/Parser.h"
#include "tas/TASError.h"
#include "tas/Token.h"
#include "tas/Lexer.h"

namespace tas
{

bool Linker::link()
{
    // if nothing to link, do nothing
    if (m_obj_files.empty()) return true;

    // obj file containing "main" is sorted to be first
    sort_obj_files();
    // jump dests should be completely defined by their offsets from main jump label
    get_jump_dests();
    // consts will be strings - these may need further expansion
    get_consts();

    for (TASObjectFile& obj_file : m_obj_files)
    {
        link_obj(obj_file);
    }
    
    return true;
}
std::string Linker::link_to_ternary()
{
    // if nothing to link, do nothing
    if (m_obj_files.empty()) return "";

    sort_obj_files();
    // jump dests should be completely defined by their offsets from main jump label
    get_jump_dests();
    // consts will be strings - these may need further expansion
    get_consts();

    // now start linking
    std::string out;
    for (size_t i = 0; i < m_obj_files.size(); i++)
    {
        link_obj(m_obj_files[i]);
    }

    return out;
}

void Linker::sort_obj_files()
{
    int main_index = -1;
    for (int i = 0; i < m_obj_files.size(); ++i)
    {
        TASObjectFile& file = m_obj_files[i];
        auto it = file.dests.find("main");
        if (it != file.dests.end())
        {
            main_index = i;
        }
    }

    m_no_main_found = (main_index == -1);

    if (!m_no_main_found)
    {
        std::swap(m_obj_files[0], m_obj_files[main_index]);
    }

    // then sort the remaining asm files by assembly length (largest first)
    // this makes output ternary independent of file order given to linker
    std::sort(m_obj_files.begin() + 1, m_obj_files.end(),
        [](TASObjectFile& file1, TASObjectFile& file2) { return file1.length > file2.length;});
}

void Linker::get_jump_dests()
{
    // get offset of main inside file containing main
    int main_offset_inside_file = 0;
    TASObjectFile& main_file = m_obj_files[0];
    if (!m_no_main_found)
    {
        auto it = main_file.dests.find("main");
        main_offset_inside_file = it->second;
    }

    int file_start_addr = m_start_addr - main_offset_inside_file;
    for (TASObjectFile const& asm_file : m_obj_files)
    {
        m_local_dests[asm_file.filename]["__start__"] = file_start_addr;
        m_global_dests[asm_file.filename + "::__start__"] = file_start_addr;
        for (auto const& [label, dest] : asm_file.dests)
        {
            std::string global_label = asm_file.filename + "::" + label;
            if (!util::is_in(m_global_dests, global_label))
            {
                m_local_dests[asm_file.filename][label] = file_start_addr + dest;
                m_global_dests[global_label] = file_start_addr + dest;
            }
            else
            {
                std::string err_msg = "Linker: redefinition of jump label ";
                err_msg += global_label;
                throw TASLinkError(err_msg, asm_file.filename + ".to");
            }
        }

        // move to next file - make sure file start addr is at start of next file
        file_start_addr += asm_file.length;
    }
}

void Linker::get_consts()
{
    for (TASObjectFile const& asm_file : m_obj_files)
    {
        for (auto const& [label, const_val] : asm_file.consts)
        {
            std::string global_label = asm_file.filename + "::" + label;
            if (!util::is_in(m_global_consts, global_label))
            {
                m_local_consts[asm_file.filename][label] = const_val;
                m_global_consts[global_label] = const_val;
            }
            else
            {
                std::string err_msg = "Linker: redefinition of const ";
                err_msg += global_label;
                throw TASLinkError(err_msg, asm_file.filename);
            }
        }
    }
}

void Linker::link_obj(TASObjectFile& obj_file)
{
    // fetch raw output from assembler
    std::string const& raw_asm = obj_file.assembly;
    std::string const& filename = obj_file.filename;

    std::string ternary;
    std::string label;
    int label_val = 0;
    bool in_short = false;
    bool in_long = false;

    for (char c : obj_file.assembly)
    {
        switch (c)
        {
            case '[':
                in_short = true;
                break;
            case '{':
                in_long = true;
                break;
            case ']':
                in_short = false;
                label_val = parse_label(label, filename);
                ternary += t9(label_val).get_str();
                label.clear();
                break;
            case '}':
                in_long = false;
                label_val = parse_label(label, filename);
                ternary += util::int_to_le_str(label_val);
                label.clear();
                break;
            default:
                if (in_short || in_long)
                {
                    label += c;
                }
                else
                {
                    ternary += c;
                }
        }
    }

    obj_file.assembly = ternary;
}

int Linker::parse_label(std::string const& label, std::string const& filename)
{
    // convert label into Node tree
    FileNode* tree = nullptr;
    try
    {
        Lexer lexer{label};
        std::vector<Token> tokens = lexer.tokenize();
        Parser parser{tokens, ""};
        tree = parser.create_tree();
    }
    catch (TASError const& e)
    {
        asm_error_handler(filename, label, e);
        throw TASLinkError("Bad label", filename);
    }

    // expand this tree - we should expect only LabelNodes, UnaryNodes,
    // BinaryNodes and ValNodes by this stage
    int out = 0;
    for (Node* child : tree->children)
    {
        if (child->type == NodeType::LABEL)
        {
            LabelNode* lnode = dynamic_cast<LabelNode*>(child);
            out += expand_label(lnode, filename);
        }
        else if (child->type == NodeType::BINARY)
        {
            BinaryNode* bnode = dynamic_cast<BinaryNode*>(child);
            out += expand_binary(bnode, filename);
        }
        else if (child->type == NodeType::PAREN)
        {
            ParenNode* pnode = dynamic_cast<ParenNode*>(child);
            out += expand_paren(pnode, filename);
        }
        else if (child->type == NodeType::UNARY)
        {
            UnaryNode* unode = dynamic_cast<UnaryNode*>(child);
            out += expand_unary(unode, filename);
        }
        else if (child->type == NodeType::VALUE)
        {
            ValNode* vnode = dynamic_cast<ValNode*>(child);
            out = vnode->value;
        }
        else
        {
            // something has gone horribly wrong - throw an error...
            std::string err_msg = "Bad label: " + label;
            throw TASLinkError(err_msg, filename);
        }
    }

    delete tree;

    return out;
}

int Linker::expand_label(LabelNode* lnode, std::string const& filename)
{
    int out = 0;
    // first guard against circular references
    if (util::is_in(m_label_stack, lnode->label))
    {
        std::string err_msg = "Circular reference: " + lnode->label;
        throw TASLinkError(err_msg, filename);
    }

    m_label_stack.push_back(lnode->label);

    // search for this label in dests and consts list
    if (util::is_in(m_local_dests[filename], lnode->label))
    {
        out = m_local_dests[filename][lnode->label];
    }
    else if (util::is_in(m_global_dests, lnode->label))
    {
        out = m_global_dests[lnode->label];
    }
    else if (util::is_in(m_local_consts[filename], lnode->label))
    {
        // const defn might be an arithmetic expression, so needs parsing as well
        std::string const& const_def = m_local_consts[filename][lnode->label];
        out = parse_label(const_def, filename);
    }
    else if (util::is_in(m_global_consts, lnode->label))
    {
        std::string const& const_def = m_global_consts[lnode->label];
        out = parse_label(const_def, filename);
    }
    else
    {
        std::string err_msg = "Undefined label: " + lnode->label;
        throw TASLinkError(err_msg, filename);
    }

    m_label_stack.pop_back();
    return out;
}

int Linker::expand_binary(BinaryNode* bnode, std::string const& filename)
{
    int out = 0;
    // BinaryNode will have two children - check this
    if (bnode->children.size() != 2)
    {
        throw TASLinkError("Bad binary expression in label", filename);
    }

    Node* left = bnode->children[0];
    Node* right = bnode->children[1];

    int left_val = 0;
    if (left->type == NodeType::LABEL)
    {
        LabelNode* lnode = dynamic_cast<LabelNode*>(left);
        left_val = expand_label(lnode, filename);
    }
    else if (left->type == NodeType::BINARY)
    {
        BinaryNode* bnode = dynamic_cast<BinaryNode*>(left);
        left_val = expand_binary(bnode, filename);
    }
    else if (left->type == NodeType::PAREN)
    {
        ParenNode* pnode = dynamic_cast<ParenNode*>(left);
        left_val = expand_paren(pnode, filename);
    }
    else if (left->type == NodeType::UNARY)
    {
        UnaryNode* unode = dynamic_cast<UnaryNode*>(left);
        left_val = expand_unary(unode, filename);
    }
    else if (left->type == NodeType::VALUE)
    {
        ValNode* vnode = dynamic_cast<ValNode*>(left);
        left_val = vnode->value;
    }
    else
    {
        throw TASLinkError("Bad binary expression in label", filename);
    }

    int right_val = 0;
    if (right->type == NodeType::LABEL)
    {
        LabelNode* lnode = dynamic_cast<LabelNode*>(right);
        right_val = expand_label(lnode, filename);
    }
    else if (right->type == NodeType::BINARY)
    {
        BinaryNode* bnode = dynamic_cast<BinaryNode*>(right);
        right_val = expand_binary(bnode, filename);
    }
    else if (right->type == NodeType::PAREN)
    {
        ParenNode* pnode = dynamic_cast<ParenNode*>(right);
        right_val = expand_paren(pnode, filename);
    }
    else if (right->type == NodeType::UNARY)
    {
        UnaryNode* unode = dynamic_cast<UnaryNode*>(right);
        right_val = expand_unary(unode, filename);
    }
    else if (right->type == NodeType::VALUE)
    {
        ValNode* vnode = dynamic_cast<ValNode*>(right);
        right_val = vnode->value;
    }
    else
    {
        throw TASLinkError("Bad binary expression in label", filename);
    }

    switch (bnode->arith_type)
    {
        case ArithType::PLUS:
            out = left_val + right_val;
            break;
        case ArithType::MINUS:
            out = left_val - right_val;
            break;
        case ArithType::MULT:
            out = left_val * right_val;
            break;
        case ArithType::DIVIDE:
            if (right_val == 0)
            {
                throw TASLinkError("Divide by zero in binary expression", filename);
            }
            out = left_val / right_val;
            break;
        case ArithType::TRIT_SHIFT_LEFT:
            if (right_val < 0)
            {
                throw TASLinkError("Shift count negative in trit shift expression", filename);
            }
            else if (right_val > 17)
            {
                out = 0;
            }
            else
            {
                out = left_val;
                for (int64_t i = 0; i < right_val; ++i)
                {
                    out *= 3;
                }
            }
            break;
        case ArithType::TRIT_SHIFT_RIGHT:
            if (right_val < 0)
            {
                throw TASLinkError("Shift count negative in trit shift expression", filename);
            }
            else if (right_val > 17)
            {
                out = 0;
            }
            else
            {
                out = left_val;
                for (int64_t i = 0; i < right_val; ++i)
                {
                    out /= 3;
                }
            }
            break;
    }

    return out;
}

int Linker::expand_paren(ParenNode* pnode, std::string const& filename)
{
    int out = 0;
    // ParenNode will have one child - check this
    if (pnode->children.size() != 1)
    {
        throw TASLinkError("Bad arith expression in label", filename);
    }

    Node* child = pnode->children[0];

    if (child->type == NodeType::LABEL)
    {
        LabelNode* lnode = dynamic_cast<LabelNode*>(child);
        out = expand_label(lnode, filename);
    }
    else if (child->type == NodeType::BINARY)
    {
        BinaryNode* bnode = dynamic_cast<BinaryNode*>(child);
        out = expand_binary(bnode, filename);
    }
    else if (child->type == NodeType::PAREN)
    {
        ParenNode* pnode = dynamic_cast<ParenNode*>(child);
        out = expand_paren(pnode, filename);
    }
    else if (child->type == NodeType::UNARY)
    {
        UnaryNode* unode = dynamic_cast<UnaryNode*>(child);
        out = expand_unary(unode, filename);
    }
    else if (child->type == NodeType::VALUE)
    {
        ValNode* vnode = dynamic_cast<ValNode*>(child);
        out = vnode->value;
    }
    else
    {
        throw TASLinkError("Bad arith expression in label", filename);
    }

    return out;
}

int Linker::expand_unary(UnaryNode* unode, std::string const& filename)
{
    int out = 0;
    // UnaryNode will have one child - check this
    if (unode->children.size() != 1)
    {
        throw TASLinkError("Bad arith expression in label", filename);
    }

    Node* child = unode->children[0];

    if (child->type == NodeType::LABEL)
    {
        LabelNode* lnode = dynamic_cast<LabelNode*>(child);
        out = expand_label(lnode, filename);
    }
    else if (child->type == NodeType::BINARY)
    {
        BinaryNode* bnode = dynamic_cast<BinaryNode*>(child);
        out = expand_binary(bnode, filename);
    }
    else if (child->type == NodeType::PAREN)
    {
        ParenNode* pnode = dynamic_cast<ParenNode*>(child);
        out = expand_paren(pnode, filename);
    }
    else if (child->type == NodeType::UNARY)
    {
        UnaryNode* unode = dynamic_cast<UnaryNode*>(child);
        out = expand_unary(unode, filename);
    }
    else if (child->type == NodeType::VALUE)
    {
        ValNode* vnode = dynamic_cast<ValNode*>(child);
        out = vnode->value;
    }
    else
    {
        throw TASLinkError("Bad arith expression in label", filename);
    }

    if (unode->arith_type == ArithType::MINUS)
    {
        out = -out;
    }

    return out;
}

}