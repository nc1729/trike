#include <map>
#include <sstream>
#include <string>

#include "common/constants.h"
#include "common/opcodes.h"
#include "common/t9.h"
#include "common/util.hpp"
#include "lib/nlohmann/json.hpp"
#include "tas/TASObjectFile.h"
#include "tas/Assembler.h"
#include "tas/Node.h"
#include "tas/TASError.h"

namespace tas
{

TASObjectFile Assembler::assemble()
{
    m_assembled_file = TASObjectFile();

    // loop through nodes in file tree, append to internal data
    for (Node* node : m_file_tree->children)
    {
        switch (node->type)
        {
            case NodeType::CONSTANT:
                assemble_const(node);
                break;
            case NodeType::DEST:
                assemble_dest(node);
                break;
            case NodeType::INSTR:
                assemble_instr(node);
                break;
            case NodeType::STRING:
                assemble_string(node);
                break;
            case NodeType::VALUE:
                assemble_value(node);
                break;
            default:
                // shouldn't encounter anything else by this point
                {
                    std::stringstream err;
                    err << "Assembler: unexpected node of type " << node->type;
                    throw TASError(err.str(), node->line_number, node->col_number);
                }
                break;
        }
    }
    
    m_assembled_file.filename = m_file_tree->filename;
    m_assembled_file.length = m_offset;
    return m_assembled_file;
}

void Assembler::assemble_const(Node* cnode)
{
    ConstNode* const_node = dynamic_cast<ConstNode*>(cnode);
    std::string const_defn;
    if (!util::is_in(m_assembled_file.consts, const_node->label))
    {
        // have a const we've not seen before - get its value
        Node* val = const_node->children[0];
        if (val->type == NodeType::LABEL)
        {
            LabelNode* lnode = dynamic_cast<LabelNode*>(val);
            if (lnode->is_here_label)
            {
                const_defn = lnode->get_here_string(m_offset);
            }
            else
            {
                const_defn = lnode->label;
            }
        }
        else if (val->type == NodeType::VALUE)
        {
            ValNode* vnode = dynamic_cast<ValNode*>(val);
            const_defn = std::to_string(vnode->value);
        }

        m_assembled_file.consts[const_node->label] = const_defn;
    }
    else
    {
        // already encountered this const
        std::string err_msg = "Assembler: redefinition of const ";
        err_msg += const_node->label;
        throw TASError(err_msg, const_node->line_number, const_node->col_number);
    }
}

void Assembler::assemble_dest(Node* dnode)
{
    DestNode* dest = dynamic_cast<DestNode*>(dnode);
    if (!util::is_in(m_assembled_file.dests, dest->label))
    {
        m_assembled_file.dests[dest->label] = m_offset;
    }
    else
    {
        std::string err_msg = "Assembler: redefinition of jump label ";
        err_msg += dest->label;
        throw TASError(err_msg, dest->line_number, dest->col_number);
    }
}

void Assembler::assemble_value(Node* vnode)
{
    ValNode* val = dynamic_cast<ValNode*>(vnode);
    if (val->size == SizeType::SHORT)
    {
        m_assembled_file.assembly += t9(val->value).get_str();
        ++m_offset;
    }
    else if (val->size == SizeType::LONG)
    {
        m_assembled_file.assembly += util::int_to_le_str(val->value);
        m_offset += 2;
    }
    else
    {
        m_assembled_file.assembly += util::int_to_le_str(val->value);
        m_offset += 2;
    }
}

void Assembler::assemble_string(Node* snode)
{
    StringNode* str = dynamic_cast<StringNode*>(snode);
    for (char c : str->str)
    {
        m_assembled_file.assembly += t9(static_cast<int>(c)).get_str();
    }
    // end all strings with \0 char as tryte
    m_assembled_file.assembly += "000";
    m_offset += (str->str.length() + 1);
}

void Assembler::assemble_instr(Node* inode)
{
    InstrNode* instr = dynamic_cast<InstrNode*>(inode);
    switch (instr->instr_type)
    {
        case InstrType::ADD_WITH_CARRY:
            assemble_ADC(instr);
            break;
        case InstrType::ADD:
            assemble_ADD(instr);
            break;
        case InstrType::TRIT_AND:
            assemble_AND(instr);
            break;
        case InstrType::BREAK:
            assemble_BREAK(instr);
            break;
        case InstrType::COMPARE:
            assemble_CMP(instr);
            break;
        case InstrType::COMPARE_WITH_ZERO:
            assemble_CPZ(instr);
            break;
        case InstrType::DEBUG:
            assemble_DBG(instr);
            break;
        case InstrType::DEC:
            assemble_DEC(instr);
            break;
        case InstrType::GET_FLAGS:
            assemble_GFL(instr);
            break;
        case InstrType::GET_PROGRAM_COUNTER:
            assemble_GPC(instr);
            break;
        case InstrType::GET_STACK_PTR:
            assemble_GSTK(instr);
            break;
        case InstrType::HALT:
            assemble_HLT(instr);
            break;
        case InstrType::INC:
            assemble_INC(instr);
            break;
        case InstrType::JUMP:
            assemble_JMP(instr);
            break;
        case InstrType::JUMP_AND_PUSH:
            assemble_JPH(instr);
            break;
        case InstrType::LOAD:
            assemble_LOAD(instr);
            break;
        case InstrType::TRIT_NAND:
            assemble_NAND(instr);
            break;
        case InstrType::NEXT:
            assemble_NEXT(instr);
            break;
        case InstrType::NOP:
            assemble_NOP(instr);
            break;
        case InstrType::TRIT_NOR:
            assemble_NOR(instr);
            break;
        case InstrType::NOT:
            assemble_NOT(instr);
            break;
        case InstrType::TRIT_OR:
            assemble_OR(instr);
            break;
        case InstrType::PEEK:
            assemble_PEEK(instr);
            break;
        case InstrType::PUSH_FLAGS:
            assemble_PHF(instr);
            break;
        case InstrType::POP_AND_JUMP:
            assemble_PJP(instr);
            break;
        case InstrType::POP:
            assemble_POP(instr);
            break;
        case InstrType::POP_FLAGS:
            assemble_PPF(instr);
            break;
        case InstrType::PREV:
            assemble_PREV(instr);
            break;
        case InstrType::SET_PRIORITY:
            assemble_PRI(instr);
            break;
        case InstrType::PUSH:
            assemble_PUSH(instr);
            break;
        case InstrType::RETURN_FROM_INTERRUPT:
            assemble_RFI(instr);
            break;
        case InstrType::SAVE:
            assemble_SAVE(instr);
            break;
        case InstrType::SUB_WITH_CARRY:
            assemble_SBC(instr);
            break;
        case InstrType::SET_CARRY_NEG:
            assemble_SCN(instr);
            break;
        case InstrType::SET_CARRY_POS:
            assemble_SCP(instr);
            break;
        case InstrType::SET_CARRY_ZERO:
            assemble_SCZ(instr);
            break;
        case InstrType::SET:
            assemble_SET(instr);
            break;
        case InstrType::SET_FLAGS:
            assemble_SFL(instr);
            break;
        case InstrType::SHIFT_LEFT:
            assemble_SHL(instr);
            break;
        case InstrType::SHIFT_RIGHT:
            assemble_SHR(instr);
            break;
        case InstrType::SLEEP:
            assemble_SLEEP(instr);
            break;
        case InstrType::SET_STACK_NEG:
            assemble_SKN(instr);
            break;
        case InstrType::SET_STACK_POS:
            assemble_SKP(instr);
            break;
        case InstrType::SET_STACK_ZERO:
            assemble_SKZ(instr);
            break;
        case InstrType::SET_SIGN_NEG:
            assemble_SSN(instr);
            break;
        case InstrType::SET_SIGN_POS:
            assemble_SSP(instr);
            break;
        case InstrType::SET_STACK_PTR:
            assemble_SSTK(instr);
            break;
        case InstrType::SET_SIGN_ZERO:
            assemble_SSZ(instr);
            break;
        case InstrType::SUB:
            assemble_SUB(instr);
            break;
        case InstrType::TRIT_ADD:
            assemble_TADD(instr);
            break;
        case InstrType::TERNARY_JUMP:
            assemble_TJMP(instr);
            break;
        case InstrType::TRIT_MUL:
            assemble_TMUL(instr);
            break;
        case InstrType::TERNARY_OP:
            assemble_TOP(instr);
            break;
        case InstrType::ZERO:
            assemble_ZERO(instr);
            break;
        default:
            throw TASError("Assembler: unknown instruction",
                instr->line_number, instr->col_number);
    }
}

void Assembler::assemble_ADC(InstrNode* inode)
{
    assemble_two_short_arg_instr(inode, opcodes::ADD_WITH_CARRY);
}

void Assembler::assemble_ADD(InstrNode* inode)
{
    assemble_two_short_arg_instr(inode, opcodes::ADD);
}

void Assembler::assemble_AND(InstrNode* inode)
{
    assemble_two_short_arg_instr(inode, opcodes::TRIT_AND);
}

void Assembler::assemble_BREAK(InstrNode* inode)
{
    assemble_one_short_arg_instr(inode, opcodes::BRK);
}

void Assembler::assemble_CMP(InstrNode* inode)
{
    // safety check that we have the right number of arguments
    // further arg_checks done later
    if (inode->children.size() != 2)
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects 2 args, found ";
        err_msg << inode->children.size();

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }

    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::SHORT_REG)
    {
        // CMP XL, YH/i9
        assemble_two_short_arg_instr(inode, opcodes::CMP_SHORT);
    }
    else if (arg_type == NodeType::LONG_REG)
    {
        // CMP X, Y/i18
        assemble_two_long_arg_instr(inode, opcodes::CMP_LONG);
    }
    else
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects first arg ";
        err_msg << "to be a long or short register";

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }
}

void Assembler::assemble_CPZ(InstrNode* inode)
{
    // safety check that we have the right number of arguments
    // further arg_checks done later
    if (inode->children.size() != 1)
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects 1 arg, found ";
        err_msg << inode->children.size();

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }

    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::SHORT_REG)
    {
        // CPZ XL
        assemble_one_short_reg_instr(inode, opcodes::CPZ_SHORT);
    }
    else if (arg_type == NodeType::LONG_REG)
    {
        // CPZ Y
        assemble_one_long_arg_instr(inode, opcodes::CPZ_LONG);
    }
    else
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects first arg ";
        err_msg << "to be a long or short register";

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }
}

void Assembler::assemble_DBG(InstrNode* inode)
{
    assemble_no_arg_instr(inode, opcodes::DEBUG);
}

void Assembler::assemble_DEC(InstrNode* inode)
{
    // safety check that we have the right number of arguments
    // further arg_checks done later
    if (inode->children.size() != 1)
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects 1 arg, found ";
        err_msg << inode->children.size();

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }

    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::SHORT_REG)
    {
        // DEC XL
        assemble_one_short_reg_instr(inode, opcodes::DEC_SHORT);
    }
    else if (arg_type == NodeType::LONG_REG)
    {
        // DEC Y
        assemble_one_long_arg_instr(inode, opcodes::DEC_LONG);
    }
    else
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects first arg ";
        err_msg << "to be a long or short register";

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }
}

void Assembler::assemble_GFL(InstrNode* inode)
{
    assemble_one_short_reg_instr(inode, opcodes::GET_FLAGS);
}

void Assembler::assemble_GPC(InstrNode* inode)
{
    assemble_one_long_reg_instr(inode, opcodes::GET_PC);
}

void Assembler::assemble_GSTK(InstrNode* inode)
{
    assemble_one_long_reg_instr(inode, opcodes::GET_STACK);
}

void Assembler::assemble_HLT(InstrNode* inode)
{
    assemble_no_arg_instr(inode, opcodes::HALT);
}

void Assembler::assemble_INC(InstrNode* inode)
{
    // safety check that we have the right number of arguments
    // further arg_checks done later
    if (inode->children.size() != 1)
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects 1 arg, found ";
        err_msg << inode->children.size();

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }

    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::SHORT_REG)
    {
        // INC XL
        assemble_one_short_reg_instr(inode, opcodes::INC_SHORT);
    }
    else if (arg_type == NodeType::LONG_REG)
    {
        // INC Y
        assemble_one_long_arg_instr(inode, opcodes::INC_LONG);
    }
    else
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects first arg ";
        err_msg << "to be a long or short register";

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }
}

void Assembler::assemble_JMP(InstrNode* inode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::LONG_REG, NodeType::VALUE, NodeType::LABEL}});
    arg_check(inode, expected);

    int8_t cond_code = opcodes::cond_strings_to_codes.at(inode->cond);
    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::LONG_REG)
    {
        // JMP.COND r18
        LongRegNode* reg1 = dynamic_cast<LongRegNode*>(inode->children[0]);
        ++m_offset;
        m_assembled_file.assembly += t9(reg1->index, cond_code, opcodes::JUMP).get_str();
    }
    else if (arg_type == NodeType::VALUE)
    {
        // JMP.COND i18
        ValNode* val = dynamic_cast<ValNode*>(inode->children[0]);
        m_offset += 3;
        m_assembled_file.assembly += t9(0, cond_code, opcodes::JUMP).get_str();
        m_assembled_file.assembly += util::int_to_le_str(val->value);
    }
    else if (arg_type == NodeType::LABEL)
    {
        // JMP.COND i18
        LabelNode* label = dynamic_cast<LabelNode*>(inode->children[0]);
        m_assembled_file.assembly += t9(0, cond_code, opcodes::JUMP).get_str();
        m_assembled_file.assembly += '{';
        if (label->is_here_label)
        {
            m_assembled_file.assembly += label->get_here_string(m_offset);
        }
        else
        {
            m_assembled_file.assembly += label->label;
        }
        m_assembled_file.assembly += '}';
        m_offset += 3;
    }
}

void Assembler::assemble_JPH(InstrNode* inode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::LONG_REG, NodeType::VALUE, NodeType::LABEL}});
    arg_check(inode, expected);

    int8_t cond_code = opcodes::cond_strings_to_codes.at(inode->cond);
    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::LONG_REG)
    {
        // JPH.COND r18
        LongRegNode* reg1 = dynamic_cast<LongRegNode*>(inode->children[0]);
        ++m_offset;
        m_assembled_file.assembly += t9(reg1->index, cond_code, opcodes::JPH).get_str();
    }
    else if (arg_type == NodeType::VALUE)
    {
        // JPH.COND i18
        ValNode* val = dynamic_cast<ValNode*>(inode->children[0]);
        m_offset += 3;
        m_assembled_file.assembly += t9(0, cond_code, opcodes::JPH).get_str();
        m_assembled_file.assembly += util::int_to_le_str(val->value);
    }
    else if (arg_type == NodeType::LABEL)
    {
        // JPH.COND i18
        LabelNode* label = dynamic_cast<LabelNode*>(inode->children[0]);
        m_assembled_file.assembly += t9(0, cond_code, opcodes::JPH).get_str();
        m_assembled_file.assembly += '{';
        if (label->is_here_label)
        {
            m_assembled_file.assembly += label->get_here_string(m_offset);
        }
        else
        {
            m_assembled_file.assembly += label->label;
        }
        m_assembled_file.assembly += '}';
        m_offset += 3;
    }
}

void Assembler::assemble_LOAD(InstrNode* inode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::SHORT_REG, NodeType::LONG_REG},
        {NodeType::LONG_REG, NodeType::VALUE, NodeType::LABEL}});
    arg_check(inode, expected);

    NodeType reg_arg_type = inode->children[0]->type;
    NodeType addr_arg_type = inode->children[1]->type;

    if (reg_arg_type == NodeType::SHORT_REG)
    {
        ShortRegNode* reg1 = dynamic_cast<ShortRegNode*>(inode->children[0]);
        if (addr_arg_type == NodeType::LONG_REG)
        {
            LongRegNode* reg2 = dynamic_cast<LongRegNode*>(inode->children[1]);
            m_assembled_file.assembly += t9(reg2->index, reg1->index, opcodes::LOAD_SHORT).get_str();
            ++m_offset;
        }
        else if (addr_arg_type == NodeType::VALUE)
        {
            ValNode* val = dynamic_cast<ValNode*>(inode->children[1]);
            m_assembled_file.assembly += t9(0, reg1->index, opcodes::LOAD_SHORT).get_str();
            m_assembled_file.assembly += util::int_to_le_str(val->value);
            m_offset += 3;
        }
        else if (addr_arg_type == NodeType::LABEL)
        {
            LabelNode* label = dynamic_cast<LabelNode*>(inode->children[1]);
            m_assembled_file.assembly += t9(0, reg1->index, opcodes::LOAD_SHORT).get_str();
            m_assembled_file.assembly += '{';
            if (label->is_here_label)
            {
                m_assembled_file.assembly += label->get_here_string(m_offset);
            }
            else
            {
                m_assembled_file.assembly += label->label;
            }
            m_assembled_file.assembly += '}';
            m_offset += 3;
        }

    }
    else if (reg_arg_type == NodeType::LONG_REG)
    {
        LongRegNode* reg1 = dynamic_cast<LongRegNode*>(inode->children[0]);
        if (addr_arg_type == NodeType::LONG_REG)
        {
            LongRegNode* reg2 = dynamic_cast<LongRegNode*>(inode->children[1]);
            m_assembled_file.assembly += t9(reg2->index, reg1->index, opcodes::LOAD_LONG).get_str();
            ++m_offset;
        }
        else if (addr_arg_type == NodeType::VALUE)
        {
            ValNode* val = dynamic_cast<ValNode*>(inode->children[1]);
            m_assembled_file.assembly += t9(0, reg1->index, opcodes::LOAD_LONG).get_str();
            m_assembled_file.assembly += util::int_to_le_str(val->value);
            m_offset += 3;
        }
        else if (addr_arg_type == NodeType::LABEL)
        {
            LabelNode* label = dynamic_cast<LabelNode*>(inode->children[1]);
            m_assembled_file.assembly += t9(0, reg1->index, opcodes::LOAD_LONG).get_str();
            m_assembled_file.assembly += '{';
            if (label->is_here_label)
            {
                m_assembled_file.assembly += label->get_here_string(m_offset);
            }
            else
            {
                m_assembled_file.assembly += label->label;
            }
            m_assembled_file.assembly += '}';
            m_offset += 3;
        }
    }
}

void Assembler::assemble_NAND(InstrNode* inode)
{
    assemble_two_short_arg_instr(inode, opcodes::TRIT_NAND);
}

void Assembler::assemble_NEXT(InstrNode* inode)
{
    // safety check that we have the right number of arguments
    // further arg_checks done later
    if (inode->children.size() != 1)
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects 1 arg, found ";
        err_msg << inode->children.size();

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }

    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::SHORT_REG)
    {
        // NEXT XL
        assemble_one_short_reg_instr(inode, opcodes::NEXT_SHORT);
    }
    else if (arg_type == NodeType::LONG_REG)
    {
        // NEXT Y
        assemble_one_long_arg_instr(inode, opcodes::NEXT_LONG);
    }
    else
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects first arg ";
        err_msg << "to be a long or short register";

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }
}

void Assembler::assemble_NOP(InstrNode* inode)
{
    assemble_no_arg_instr(inode, opcodes::NOP);
}

void Assembler::assemble_NOR(InstrNode* inode)
{
    assemble_two_short_arg_instr(inode, opcodes::TRIT_NOR);
}

void Assembler::assemble_NOT(InstrNode* inode)
{
    // safety check that we have the right number of arguments
    // further arg_checks done later
    if (inode->children.size() != 1)
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects 1 arg, found ";
        err_msg << inode->children.size();

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }

    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::SHORT_REG)
    {
        // NOT XL
        assemble_one_short_reg_instr(inode, opcodes::NOT_SHORT);
    }
    else if (arg_type == NodeType::LONG_REG)
    {
        // NOT Y
        assemble_one_long_arg_instr(inode, opcodes::NOT_LONG);
    }
    else
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects first arg ";
        err_msg << "to be a long or short register";

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }
}

void Assembler::assemble_OR(InstrNode* inode)
{
    assemble_two_short_arg_instr(inode, opcodes::TRIT_OR);
}

void Assembler::assemble_PEEK(InstrNode* inode)
{
    // safety check that we have the right number of arguments
    // further arg_checks done later
    if (inode->children.size() != 1)
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects 1 arg, found ";
        err_msg << inode->children.size();

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }

    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::SHORT_REG)
    {
        // PEEK XL
        assemble_one_short_reg_instr(inode, opcodes::PEEK_SHORT);
    }
    else if (arg_type == NodeType::LONG_REG)
    {
        // PEEK Y
        assemble_one_long_arg_instr(inode, opcodes::PEEK_LONG);
    }
    else
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects first arg ";
        err_msg << "to be a long or short register";

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }
}

void Assembler::assemble_PHF(InstrNode* inode)
{
    assemble_no_arg_instr(inode, opcodes::PUSH_FLAGS);
}

void Assembler::assemble_PJP(InstrNode* inode)
{
    std::vector<std::vector<NodeType>> expected;
    arg_check(inode, expected);

    int8_t cond_code = opcodes::cond_strings_to_codes.at(inode->cond);

    ++m_offset;
    m_assembled_file.assembly += t9(cond_code, opcodes::POP_AND_JUMP, 0).get_str();
}

void Assembler::assemble_POP(InstrNode* inode)
{
    // safety check that we have the right number of arguments
    // further arg_checks done later
    if (inode->children.size() != 1)
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects 1 arg, found ";
        err_msg << inode->children.size();

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }

    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::SHORT_REG)
    {
        // POP XL
        assemble_one_short_reg_instr(inode, opcodes::POP_SHORT);
    }
    else if (arg_type == NodeType::LONG_REG)
    {
        // POP Y
        assemble_one_long_arg_instr(inode, opcodes::POP_LONG);
    }
    else
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects first arg ";
        err_msg << "to be a long or short register";

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }
}

void Assembler::assemble_PPF(InstrNode* inode)
{
    assemble_no_arg_instr(inode, opcodes::POP_FLAGS);
}

void Assembler::assemble_PREV(InstrNode* inode)
{
    // safety check that we have the right number of arguments
    // further arg_checks done later
    if (inode->children.size() != 1)
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects 1 arg, found ";
        err_msg << inode->children.size();

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }

    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::SHORT_REG)
    {
        // PREV XL
        assemble_one_short_reg_instr(inode, opcodes::PREV_SHORT);
    }
    else if (arg_type == NodeType::LONG_REG)
    {
        // PREV Y
        assemble_one_long_arg_instr(inode, opcodes::PREV_LONG);
    }
    else
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects first arg ";
        err_msg << "to be a long or short register";

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }
}

void Assembler::assemble_PRI(InstrNode* inode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::VALUE}});
    arg_check(inode, expected);

    NodeType arg_type = inode->children[0]->type;
    if (arg_type == NodeType::VALUE)
    {
        ValNode* val = dynamic_cast<ValNode*>(inode->children[0]);
        int8_t priority = t9(val->value).get_low();
        m_assembled_file.assembly += t9(priority, opcodes::PRI, 0).get_str();
        ++m_offset;
    }
}

void Assembler::assemble_PUSH(InstrNode* inode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::SHORT_REG, NodeType::LONG_REG, NodeType::VALUE, NodeType::LABEL}});
    arg_check(inode, expected);

    NodeType arg_type = inode->children[0]->type;
    if (arg_type == NodeType::SHORT_REG)
    {
        assemble_one_short_reg_instr(inode, opcodes::PUSH_SHORT);
    }
    else if (arg_type == NodeType::LONG_REG)
    {
        assemble_one_long_reg_instr(inode, opcodes::PUSH_LONG);
    }
    else if (arg_type == NodeType::VALUE)
    {
        ValNode* val = dynamic_cast<ValNode*>(inode->children[0]);
        // which PUSH instruction depends on the size type of the value node...
        SizeType val_size = val->size;
        if (val_size == SizeType::SHORT)
        {
            assemble_one_short_arg_instr(inode, opcodes::PUSH_SHORT);
        }
        else if (val_size == SizeType::LONG)
        {
            assemble_one_long_arg_instr(inode, opcodes::PUSH_LONG);
        }
        else
        {
            // size hasn't been inferred yet - could be an integer literal
            // allow this, but treat as a LONG
            assemble_one_long_arg_instr(inode, opcodes::PUSH_LONG);
        }
    }
    else if (arg_type == NodeType::LABEL)
    {
        LabelNode* label = dynamic_cast<LabelNode*>(inode->children[0]);
        // unfortunately we can't determine at assembly time whether this label is a long or a short
        // we must assume it's a long, but this is a waste of stack.
        assemble_one_long_arg_instr(inode, opcodes::PUSH_LONG);
    }
}

void Assembler::assemble_RFI(InstrNode* inode)
{
    std::vector<std::vector<NodeType>> expected;
    arg_check(inode, expected);

    int8_t cond_code = opcodes::cond_strings_to_codes.at(inode->cond);

    ++m_offset;
    m_assembled_file.assembly += t9(cond_code, opcodes::RETURN_FROM_INTERRUPT, 0).get_str();
}

void Assembler::assemble_SAVE(InstrNode* inode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::SHORT_REG, NodeType::LONG_REG},
        {NodeType::LONG_REG, NodeType::VALUE, NodeType::LABEL}});
    arg_check(inode, expected);

    NodeType reg_arg_type = inode->children[0]->type;
    NodeType addr_arg_type = inode->children[1]->type;

    if (reg_arg_type == NodeType::SHORT_REG)
    {
        ShortRegNode* reg1 = dynamic_cast<ShortRegNode*>(inode->children[0]);
        if (addr_arg_type == NodeType::LONG_REG)
        {
            LongRegNode* reg2 = dynamic_cast<LongRegNode*>(inode->children[1]);
            m_assembled_file.assembly += t9(reg2->index, reg1->index, opcodes::SAVE_SHORT).get_str();
            ++m_offset;
        }
        else if (addr_arg_type == NodeType::VALUE)
        {
            ValNode* val = dynamic_cast<ValNode*>(inode->children[1]);
            m_assembled_file.assembly += t9(0, reg1->index, opcodes::SAVE_SHORT).get_str();
            m_assembled_file.assembly += util::int_to_le_str(val->value);
            m_offset += 3;
        }
        else if (addr_arg_type == NodeType::LABEL)
        {
            LabelNode* label = dynamic_cast<LabelNode*>(inode->children[1]);
            m_assembled_file.assembly += t9(0, reg1->index, opcodes::SAVE_SHORT).get_str();
            m_assembled_file.assembly += '{';
            if (label->is_here_label)
            {
                m_assembled_file.assembly += label->get_here_string(m_offset);
            }
            else
            {
                m_assembled_file.assembly += label->label;
            }
            m_assembled_file.assembly += '}';
            m_offset += 3;
        }

    }
    else if (reg_arg_type == NodeType::LONG_REG)
    {
        LongRegNode* reg1 = dynamic_cast<LongRegNode*>(inode->children[0]);
        if (addr_arg_type == NodeType::LONG_REG)
        {
            LongRegNode* reg2 = dynamic_cast<LongRegNode*>(inode->children[1]);
            m_assembled_file.assembly += t9(reg2->index, reg1->index, opcodes::SAVE_LONG).get_str();
            ++m_offset;
        }
        else if (addr_arg_type == NodeType::VALUE)
        {
            ValNode* val = dynamic_cast<ValNode*>(inode->children[1]);
            m_assembled_file.assembly += t9(0, reg1->index, opcodes::SAVE_LONG).get_str();
            m_assembled_file.assembly += util::int_to_le_str(val->value);
            m_offset += 3;
        }
        else if (addr_arg_type == NodeType::LABEL)
        {
            LabelNode* label = dynamic_cast<LabelNode*>(inode->children[1]);
            m_assembled_file.assembly += t9(0, reg1->index, opcodes::SAVE_LONG).get_str();
            m_assembled_file.assembly += '{';
            if (label->is_here_label)
            {
                m_assembled_file.assembly += label->get_here_string(m_offset);
            }
            else
            {
                m_assembled_file.assembly += label->label;
            }
            m_assembled_file.assembly += '}';
            m_offset += 3;
        }
    }
}

void Assembler::assemble_SBC(InstrNode* inode)
{
    assemble_two_short_arg_instr(inode, opcodes::SUB_WITH_CARRY);
}

void Assembler::assemble_SCN(InstrNode* inode)
{
    int opcode = 27 * static_cast<int>(opcodes::FLAG_OPS) + static_cast<int>(opcodes::SCN);
    assemble_no_arg_instr(inode, opcode);
}

void Assembler::assemble_SCP(InstrNode* inode)
{
    int opcode = 27 * static_cast<int>(opcodes::FLAG_OPS) + static_cast<int>(opcodes::SCP);
    assemble_no_arg_instr(inode, opcode);
}

void Assembler::assemble_SCZ(InstrNode* inode)
{
    int opcode = 27 * static_cast<int>(opcodes::FLAG_OPS) + static_cast<int>(opcodes::SCZ);
    assemble_no_arg_instr(inode, opcode);
}

void Assembler::assemble_SET(InstrNode* inode)
{
    // safety check that we have the right number of arguments
    // further arg_checks done later
    if (inode->children.size() != 2)
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects 2 args, found ";
        err_msg << inode->children.size();

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }

    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::SHORT_REG)
    {
        // SET XL, YH/i9
        assemble_two_short_arg_instr(inode, opcodes::SET_SHORT);
    }
    else if (arg_type == NodeType::LONG_REG)
    {
        // SET X, Y/i18
        assemble_two_long_arg_instr(inode, opcodes::SET_LONG);
    }
    else
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects first arg ";
        err_msg << "to be a long or short register";

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }
}

void Assembler::assemble_SFL(InstrNode* inode)
{
    assemble_one_short_arg_instr(inode, opcodes::SET_FLAGS);
}

void Assembler::assemble_SHL(InstrNode* inode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::SHORT_REG, NodeType::LONG_REG}});
    arg_check(inode, expected);

    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::SHORT_REG)
    {
        ShortRegNode* reg = dynamic_cast<ShortRegNode*>(inode->children[0]);
        m_assembled_file.assembly += t9(reg->index, opcodes::SHL_SHORT, opcodes::MISC_SHORT).get_str();
        ++m_offset;
    }
    else if (arg_type == NodeType::LONG_REG)
    {
        LongRegNode* reg = dynamic_cast<LongRegNode*>(inode->children[0]);
        m_assembled_file.assembly += t9(reg->index, opcodes::SHL_LONG, opcodes::MISC_LONG).get_str();
        ++m_offset;
    }
}

void Assembler::assemble_SHR(InstrNode* inode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::SHORT_REG, NodeType::LONG_REG}});
    arg_check(inode, expected);

    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::SHORT_REG)
    {
        ShortRegNode* reg = dynamic_cast<ShortRegNode*>(inode->children[0]);
        m_assembled_file.assembly += t9(reg->index, opcodes::SHR_SHORT, opcodes::MISC_SHORT).get_str();
        ++m_offset;
    }
    else if (arg_type == NodeType::LONG_REG)
    {
        LongRegNode* reg = dynamic_cast<LongRegNode*>(inode->children[0]);
        m_assembled_file.assembly += t9(reg->index, opcodes::SHR_LONG, opcodes::MISC_LONG).get_str();
        ++m_offset;
    }
}

void Assembler::assemble_SLEEP(InstrNode* inode)
{
    assemble_no_arg_instr(inode, opcodes::SLEEP);
}

void Assembler::assemble_SKN(InstrNode* inode)
{
    int opcode = 27 * static_cast<int>(opcodes::FLAG_OPS) + static_cast<int>(opcodes::SKN);
    assemble_no_arg_instr(inode, opcode);
}

void Assembler::assemble_SKP(InstrNode* inode)
{
    int opcode = 27 * static_cast<int>(opcodes::FLAG_OPS) + static_cast<int>(opcodes::SKP);
    assemble_no_arg_instr(inode, opcode);
}

void Assembler::assemble_SKZ(InstrNode* inode)
{
    int opcode = 27 * static_cast<int>(opcodes::FLAG_OPS) + static_cast<int>(opcodes::SKZ);
    assemble_no_arg_instr(inode, opcode);
}

void Assembler::assemble_SSN(InstrNode* inode)
{
    int opcode = 27 * static_cast<int>(opcodes::FLAG_OPS) + static_cast<int>(opcodes::SSN);
    assemble_no_arg_instr(inode, opcode);
}

void Assembler::assemble_SSP(InstrNode* inode)
{
    int opcode = 27 * static_cast<int>(opcodes::FLAG_OPS) + static_cast<int>(opcodes::SSP);
    assemble_no_arg_instr(inode, opcode);
}

void Assembler::assemble_SSTK(InstrNode* inode)
{
    assemble_one_long_arg_instr(inode, opcodes::SET_STACK);
}

void Assembler::assemble_SSZ(InstrNode* inode)
{
    int opcode = 27 * static_cast<int>(opcodes::FLAG_OPS) + static_cast<int>(opcodes::SSZ);
    assemble_no_arg_instr(inode, opcode);
}

void Assembler::assemble_SUB(InstrNode* inode)
{
    assemble_two_short_arg_instr(inode, opcodes::SUB);
}

void Assembler::assemble_TADD(InstrNode* inode)
{
    assemble_two_short_arg_instr(inode, opcodes::TRIT_ADD);
}

void Assembler::assemble_TJMP(InstrNode* inode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::LONG_REG, NodeType::JUMP_PLACEHOLDER, NodeType::VALUE, NodeType::LABEL},
        {NodeType::LONG_REG, NodeType::JUMP_PLACEHOLDER, NodeType::VALUE, NodeType::LABEL},
        {NodeType::LONG_REG, NodeType::JUMP_PLACEHOLDER, NodeType::VALUE, NodeType::LABEL}});
    arg_check(inode, expected);

    /*
    some definitions
    */
    // shorthand...
    Node* arg1 = inode->children[0];
    Node* arg2 = inode->children[1];
    Node* arg3 = inode->children[2];

    // first tryte will be the opcode (with low trits depending on arg types)
    std::string opcode_str;
    // low trits depend on the type of the three arguments
    // e.g. +-0 => TJMP r18, i18, * (r18 => +, i18 => -, * => 0 in that order)
    // as we get types of arguments compute the opcode's low trits
    int8_t opcode_low_trits = 0;
    // second tryte will be the registers IF we have any, otherwise this will be empty
    std::string reg_tryte_str;
    // everything else will be the addresses/label placeholders
    std::string arg_str;
    // m_offset must be incremented, this will depend on the size of the instruction
    int op_length = 1;

    /*
    first determine if we have any register arguments
    if we do, initialise reg string
    */
    if (arg1->type == NodeType::LONG_REG || arg2->type == NodeType::LONG_REG || arg3->type == NodeType::LONG_REG)
    {
        reg_tryte_str = "000";
        ++op_length;
    }
    
    /*
    work through arguments one by one
    */
    if (arg1->type == NodeType::LONG_REG)
    {
        LongRegNode* reg1 = dynamic_cast<LongRegNode*>(arg1);
        opcode_low_trits += 9;
        reg_tryte_str[0] = constants::schars[reg1->index + 13];
    }
    else if (arg1->type == NodeType::JUMP_PLACEHOLDER)
    {
        // no need to do anything - contribution to opcode trits is 0
    }
    else if (arg1->type == NodeType::VALUE)
    {
        ValNode* val = dynamic_cast<ValNode*>(arg1);
        opcode_low_trits -= 9;
        arg_str += util::int_to_le_str(val->value);
        op_length += 2;
    }
    else if (arg1->type == NodeType::LABEL)
    {
        LabelNode* label = dynamic_cast<LabelNode*>(arg1);
        opcode_low_trits -= 9;
        arg_str += '{';
        if (label->is_here_label)
        {
            arg_str += label->get_here_string(m_offset);
        }
        else
        {
            arg_str += label->label;
        }
        arg_str += '}';
        op_length += 2;
    }

    if (arg2->type == NodeType::LONG_REG)
    {
        LongRegNode* reg2 = dynamic_cast<LongRegNode*>(arg2);
        opcode_low_trits += 3;
        reg_tryte_str[1] = constants::schars[reg2->index + 13];
    }
    else if (arg2->type == NodeType::JUMP_PLACEHOLDER)
    {
        // no need to do anything - contribution to opcode trits is 0
    }
    else if (arg2->type == NodeType::VALUE)
    {
        ValNode* val = dynamic_cast<ValNode*>(arg2);
        opcode_low_trits -= 3;
        arg_str += util::int_to_le_str(val->value);
        op_length += 2;
    }
    else if (arg2->type == NodeType::LABEL)
    {
        LabelNode* label = dynamic_cast<LabelNode*>(arg2);
        opcode_low_trits -= 3;
        arg_str += '{';
        if (label->is_here_label)
        {
            arg_str += label->get_here_string(m_offset);
        }
        else
        {
            arg_str += label->label;
        }
        arg_str += '}';
        op_length += 2;
    }

    if (arg3->type == NodeType::LONG_REG)
    {
        LongRegNode* reg3 = dynamic_cast<LongRegNode*>(arg3);
        opcode_low_trits += 1;
        reg_tryte_str[2] = constants::schars[reg3->index + 13];
    }
    else if (arg3->type == NodeType::JUMP_PLACEHOLDER)
    {
        // no need to do anything - contribution to opcode trits is 0
    }
    else if (arg3->type == NodeType::VALUE)
    {
        ValNode* val = dynamic_cast<ValNode*>(arg3);
        opcode_low_trits -= 1;
        arg_str += util::int_to_le_str(val->value);
        op_length += 2;
    }
    else if (arg3->type == NodeType::LABEL)
    {
        LabelNode* label = dynamic_cast<LabelNode*>(arg3);
        opcode_low_trits -= 1;
        arg_str += '{';
        if (label->is_here_label)
        {
            arg_str += label->get_here_string(m_offset);
        }
        else
        {
            arg_str += label->label;
        }
        arg_str += '}';
        op_length += 2;
    }

    /*
    put it all together
    */
    opcode_str += t9(opcode_low_trits, opcodes::TERNARY_JUMP, 0).get_str();
    m_assembled_file.assembly += (opcode_str + reg_tryte_str + arg_str);
    m_offset += op_length;
}

void Assembler::assemble_TMUL(InstrNode* inode)
{
    assemble_two_short_arg_instr(inode, opcodes::TRIT_MUL);
}

void Assembler::assemble_TOP(InstrNode* inode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::SHORT_REG},
        {NodeType::SHORT_REG, NodeType::VALUE, NodeType::LABEL},
        {NodeType::SHORT_REG, NodeType::VALUE, NodeType::LABEL}});
    arg_check(inode, expected);

    Node* arg1 = inode->children[0];
    Node* arg2 = inode->children[1];
    Node* arg3 = inode->children[2];

    ShortRegNode* reg1 = dynamic_cast<ShortRegNode*>(arg1);
    if (arg2->type == NodeType::SHORT_REG)
    {
        ShortRegNode* reg2 = dynamic_cast<ShortRegNode*>(arg2);
        if (arg3->type == NodeType::SHORT_REG)
        {
            // TOP XL, YL, ZH - 0m0 XYZ
            ShortRegNode* reg3 = dynamic_cast<ShortRegNode*>(arg3);
            m_assembled_file.assembly += t9(0, opcodes::TOP_THREE_REG, 0).get_str();
            m_assembled_file.assembly += t9(reg3->index, reg2->index, reg1->index).get_str();
            m_offset += 2;
        }
        if (arg3->type == NodeType::VALUE)
        {
            // TOP XL, YH, i9 - GXY i9
            ValNode* val = dynamic_cast<ValNode*>(arg3);
            m_assembled_file.assembly += t9(reg2->index, reg1->index, opcodes::TOP_CONST_OP).get_str();
            m_assembled_file.assembly += t9(val->value).get_str();
            m_offset += 2;
        }
        else if (arg3->type == NodeType::LABEL)
        {
            // TOP XL, YH, i9 - GXY i9
            LabelNode* label = dynamic_cast<LabelNode*>(arg3);
            m_assembled_file.assembly += t9(reg2->index, reg1->index, opcodes::TOP_CONST_OP).get_str();
            m_assembled_file.assembly += '[';
            if (label->is_here_label)
            {
                m_assembled_file.assembly += label->get_here_string(m_offset);
            }
            else
            {
                m_assembled_file.assembly += label->label;
            }
            m_assembled_file.assembly += ']';
            m_offset += 2;
        }
    }
    else if (arg2->type == NodeType::VALUE)
    {
        ValNode* val1 = dynamic_cast<ValNode*>(arg2);
        if (arg3->type == NodeType::SHORT_REG)
        {
            // TOP XL, i9, YH - gXY i9
            ShortRegNode* reg3 = dynamic_cast<ShortRegNode*>(arg3);
            m_assembled_file.assembly += t9(reg3->index, reg1->index, opcodes::TOP_VAR_OP).get_str();
            m_assembled_file.assembly += t9(val1->value).get_str();
            m_offset += 2;
        }
        else if (arg3->type == NodeType::VALUE)
        {
            // TOP XL, i9, i9 - gX0 i9 i9
            ValNode* val2 = dynamic_cast<ValNode*>(arg3);
            m_assembled_file.assembly += t9(0, reg1->index, opcodes::TOP_VAR_OP).get_str();
            m_assembled_file.assembly += t9(val1->value).get_str();
            m_assembled_file.assembly += t9(val2->value).get_str();
            m_offset += 3;
        }
        else if (arg3->type == NodeType::LABEL)
        {
            // TOP XL, i9, i9 - gX0 i9 i9
            LabelNode* label = dynamic_cast<LabelNode*>(arg3);
            m_assembled_file.assembly += t9(0, reg1->index, opcodes::TOP_VAR_OP).get_str();
            m_assembled_file.assembly += t9(val1->value).get_str();
            m_assembled_file.assembly += '[';
            if (label->is_here_label)
            {
                m_assembled_file.assembly += label->get_here_string(m_offset);
            }
            else
            {
                m_assembled_file.assembly += label->label;
            }
            m_assembled_file.assembly += ']';
            m_offset += 3;
        }
    }
    else if (arg2->type == NodeType::LABEL)
    {
        LabelNode* label1 = dynamic_cast<LabelNode*>(arg2);
        if (arg3->type == NodeType::SHORT_REG)
        {
            // TOP XL, i9, YH - gXY i9
            ShortRegNode* reg3 = dynamic_cast<ShortRegNode*>(arg3);
            m_assembled_file.assembly += t9(reg3->index, reg1->index, opcodes::TOP_VAR_OP).get_str();
            m_assembled_file.assembly += '[';
            if (label1->is_here_label)
            {
                m_assembled_file.assembly += label1->get_here_string(m_offset);
            }
            else
            {
                m_assembled_file.assembly += label1->label;
            }
            m_assembled_file.assembly += ']';
            m_offset += 2;
        }
        else if (arg3->type == NodeType::VALUE)
        {
            // TOP XL, i9, i9 - gX0 i9 i9
            ValNode* val = dynamic_cast<ValNode*>(arg3);
            m_assembled_file.assembly += t9(0, reg1->index, opcodes::TOP_VAR_OP).get_str();
            m_assembled_file.assembly += '[';
            if (label1->is_here_label)
            {
                m_assembled_file.assembly += label1->get_here_string(m_offset);
            }
            else
            {
                m_assembled_file.assembly += label1->label;
            }
            m_assembled_file.assembly += ']';
            m_assembled_file.assembly += t9(val->value).get_str();
            m_offset += 3;
        }
        else if (arg3->type == NodeType::LABEL)
        {
            // TOP XL, i9, i9 - gX0 i9 i9
            LabelNode* label2 = dynamic_cast<LabelNode*>(arg3);
            m_assembled_file.assembly += t9(0, reg1->index, opcodes::TOP_VAR_OP).get_str();
            m_assembled_file.assembly += '[';
            if (label1->is_here_label)
            {
                m_assembled_file.assembly += label1->get_here_string(m_offset);
            }
            else
            {
                m_assembled_file.assembly += label1->label;
            }
            m_assembled_file.assembly += ']';
            m_assembled_file.assembly += '[';
            if (label2->is_here_label)
            {
                m_assembled_file.assembly += label2->get_here_string(m_offset);
            }
            else
            {
                m_assembled_file.assembly += label2->label;
            }
            m_assembled_file.assembly += ']';
            m_offset += 3;
        }
    }
}

void Assembler::assemble_ZERO(InstrNode* inode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::SHORT_REG, NodeType::LONG_REG}});
    arg_check(inode, expected);

    NodeType arg_type = inode->children[0]->type;

    if (arg_type == NodeType::SHORT_REG)
    {
        ShortRegNode* reg = dynamic_cast<ShortRegNode*>(inode->children[0]);
        m_assembled_file.assembly += t9(reg->index, opcodes::ZERO_SHORT, opcodes::MISC_SHORT).get_str();
        ++m_offset;
    }
    else if (arg_type == NodeType::LONG_REG)
    {
        LongRegNode* reg = dynamic_cast<LongRegNode*>(inode->children[0]);
        m_assembled_file.assembly += t9(reg->index, opcodes::ZERO_LONG, opcodes::MISC_LONG).get_str();
        ++m_offset;
    }
}

/*
auxillary functions
*/

void Assembler::arg_check(InstrNode* inode, std::vector<std::vector<NodeType>> const& expected)
{
    if (inode->children.size() != expected.size())
    {
        std::stringstream err_msg;
        err_msg << "Assembler: " << inode->instr_str << " instruction expects " << expected.size();
        err_msg << " args, found " << inode->children.size();

        throw TASError(err_msg.str(), inode->line_number, inode->col_number);
    }

    size_t index = 0;
    for (Node* child : inode->children)
    {
        if (!util::is_in(expected[index], child->type))
        {
            std::stringstream err_msg;
            err_msg << "Assembler: argument " << index + 1 << " of " << inode->instr_str;
            err_msg << " instruction must be ";
            for (int i = 0; i < expected[index].size(); i++)
            {
                NodeType ntype = expected[index][i];
                err_msg << ntype;
                if (i == expected[index].size() - 1)
                {
                    err_msg << " type";
                }
                else
                {
                    err_msg << " or ";
                }
            }

            throw TASError(err_msg.str(), inode->line_number, inode->col_number);
        }
        index++;
    }
}

void Assembler::assemble_no_arg_instr(InstrNode* inode, int opcode)
{
    std::vector<std::vector<NodeType>> expected;
    arg_check(inode, expected);

    ++m_offset;
    m_assembled_file.assembly += t9(opcode).get_str();
}

void Assembler::assemble_one_short_reg_instr(InstrNode* inode, int8_t subcode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::SHORT_REG}});
    arg_check(inode, expected);

    NodeType arg_type = inode->children[0]->type;
    if (arg_type == NodeType::SHORT_REG)
    {
        ShortRegNode* reg1 = dynamic_cast<ShortRegNode*>(inode->children[0]);
        ++m_offset;
        m_assembled_file.assembly += t9(reg1->index, subcode, opcodes::MISC_SHORT).get_str();
    }
}

void Assembler::assemble_one_short_arg_instr(InstrNode* inode, int8_t subcode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::SHORT_REG, NodeType::VALUE, NodeType::LABEL}});
    arg_check(inode, expected);

    NodeType arg_type = inode->children[0]->type;
    if (arg_type == NodeType::SHORT_REG)
    {
        ShortRegNode* reg1 = dynamic_cast<ShortRegNode*>(inode->children[0]);
        ++m_offset;
        m_assembled_file.assembly += t9(reg1->index, subcode, opcodes::MISC_SHORT).get_str();
    }
    else if (arg_type == NodeType::VALUE)
    {
        ValNode* val = dynamic_cast<ValNode*>(inode->children[0]);
        m_assembled_file.assembly += t9(0, subcode, opcodes::MISC_SHORT).get_str();
        m_assembled_file.assembly += t9(val->value).get_str();
        m_offset += 2;
    }
    else if (arg_type == NodeType::LABEL)
    {
        LabelNode* label = dynamic_cast<LabelNode*>(inode->children[0]);
        m_assembled_file.assembly += t9(0, subcode, opcodes::MISC_SHORT).get_str();
        m_assembled_file.assembly += '[';
        if (label->is_here_label)
        {
            m_assembled_file.assembly += label->get_here_string(m_offset);
        }
        else
        {
            m_assembled_file.assembly += label->label;
        }
        m_assembled_file.assembly += ']';
        m_offset += 2;
    }
}

void Assembler::assemble_one_long_reg_instr(InstrNode* inode, int8_t subcode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::LONG_REG}});
    arg_check(inode, expected);

    NodeType arg_type = inode->children[0]->type;
    if (arg_type == NodeType::LONG_REG)
    {
        LongRegNode* reg1 = dynamic_cast<LongRegNode*>(inode->children[0]);
        ++m_offset;
        m_assembled_file.assembly += t9(reg1->index, subcode, opcodes::MISC_LONG).get_str();
    }
}

void Assembler::assemble_one_long_arg_instr(InstrNode* inode, int8_t subcode)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::LONG_REG, NodeType::VALUE, NodeType::LABEL}});
    arg_check(inode, expected);

    NodeType arg_type = inode->children[0]->type;
    if (arg_type == NodeType::LONG_REG)
    {
        LongRegNode* reg1 = dynamic_cast<LongRegNode*>(inode->children[0]);
        ++m_offset;
        m_assembled_file.assembly += t9(reg1->index, subcode, opcodes::MISC_LONG).get_str();
    }
    else if (arg_type == NodeType::VALUE)
    {
        ValNode* val = dynamic_cast<ValNode*>(inode->children[0]);
        m_assembled_file.assembly += t9(0, subcode, opcodes::MISC_LONG).get_str();
        m_assembled_file.assembly += util::int_to_le_str(val->value);
        m_offset += 3;
    }
    else if (arg_type == NodeType::LABEL)
    {
        LabelNode* label = dynamic_cast<LabelNode*>(inode->children[0]);
        m_assembled_file.assembly += t9(0, subcode, opcodes::MISC_LONG).get_str();
        m_assembled_file.assembly += '{';
        if (label->is_here_label)
        {
            m_assembled_file.assembly += label->get_here_string(m_offset);
        }
        else
        {
            m_assembled_file.assembly += label->label;
        }
        m_assembled_file.assembly += '}';
        m_offset += 3;
    }
}

void Assembler::assemble_two_short_arg_instr(InstrNode* inode, int8_t family)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::SHORT_REG},
        {NodeType::SHORT_REG, NodeType::VALUE, NodeType::LABEL}});
    arg_check(inode, expected);

    NodeType arg_type = inode->children[1]->type;

    if (arg_type == NodeType::SHORT_REG)
    {
        ShortRegNode* reg1 = dynamic_cast<ShortRegNode*>(inode->children[0]);
        ShortRegNode* reg2 = dynamic_cast<ShortRegNode*>(inode->children[1]);
        m_assembled_file.assembly += t9(reg2->index, reg1->index, family).get_str();
        ++m_offset;
    }
    else if (arg_type == NodeType::VALUE)
    {
        ShortRegNode* reg1 = dynamic_cast<ShortRegNode*>(inode->children[0]);
        ValNode* val = dynamic_cast<ValNode*>(inode->children[1]);
        m_assembled_file.assembly += t9(0, reg1->index, family).get_str();
        m_assembled_file.assembly += t9(val->value).get_str();
        m_offset += 2;
    }
    else if (arg_type == NodeType::LABEL)
    {
        ShortRegNode* reg1 = dynamic_cast<ShortRegNode*>(inode->children[0]);
        LabelNode* label = dynamic_cast<LabelNode*>(inode->children[1]);
        m_assembled_file.assembly += t9(0, reg1->index, family).get_str();
        m_assembled_file.assembly += '[';
        if (label->is_here_label)
        {
            m_assembled_file.assembly += label->get_here_string(m_offset);
        }
        else
        {
            m_assembled_file.assembly += label->label;
        }
        m_assembled_file.assembly += ']';
        m_offset += 2;
    }
}

void Assembler::assemble_two_long_arg_instr(InstrNode* inode, int8_t family)
{
    std::vector<std::vector<NodeType>> expected({
        {NodeType::LONG_REG},
        {NodeType::LONG_REG, NodeType::VALUE, NodeType::LABEL}});
    arg_check(inode, expected);

    NodeType arg_type = inode->children[1]->type;

    if (arg_type == NodeType::LONG_REG)
    {
        LongRegNode* reg1 = dynamic_cast<LongRegNode*>(inode->children[0]);
        LongRegNode* reg2 = dynamic_cast<LongRegNode*>(inode->children[1]);
        m_assembled_file.assembly += t9(reg2->index, reg1->index, family).get_str();
        ++m_offset;
    }
    else if (arg_type == NodeType::VALUE)
    {
        LongRegNode* reg1 = dynamic_cast<LongRegNode*>(inode->children[0]);
        ValNode* val = dynamic_cast<ValNode*>(inode->children[1]);
        m_assembled_file.assembly += t9(0, reg1->index, family).get_str();
        m_assembled_file.assembly += util::int_to_le_str(val->value);
        m_offset += 3;
    }
    else if (arg_type == NodeType::LABEL)
    {
        LongRegNode* reg1 = dynamic_cast<LongRegNode*>(inode->children[0]);
        LabelNode* label = dynamic_cast<LabelNode*>(inode->children[1]);
        m_assembled_file.assembly += t9(0, reg1->index, family).get_str();
        m_assembled_file.assembly += '{';
        if (label->is_here_label)
        {
            m_assembled_file.assembly += label->get_here_string(m_offset);
        }
        else
        {
            m_assembled_file.assembly += label->label;
        }
        m_assembled_file.assembly += '}';
        m_offset += 3;
    }
}

}