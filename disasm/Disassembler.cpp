#include "common/Address.h"
#include "common/opcodes.h"
#include "common/constants.h"
#include "common/t9.h"
#include "common/util.hpp"
#include "disasm/Disassembler.h"
#include "disasm/DisasmError.h"

#include <format>
#include <optional>
#include <sstream>
#include <string_view>

namespace disasm
{

Disassembler::Disassembler(t9* start, int size, Address const& start_addr) :
    m_start{ start }, m_size{ size }, m_start_addr{ start_addr }
{

}

std::vector<Instr> Disassembler::disassemble()
{
    // make list of disassmebled instructions
    m_output.clear();

    while (m_index < m_size)
    {
        std::optional<t9> next_op = next();
        if (next_op)
        {
            m_opcode = *next_op;
            int family = m_opcode.get_high();
            int arg1 = m_opcode.get_mid();
            int arg2 = m_opcode.get_low();

            switch (family)
            {
                case opcodes::MISC_LONG:
                    misc_long(arg1, arg2);
                    break;
                case opcodes::SET_LONG:
                    set_long(arg1, arg2);
                    break;
                case opcodes::TRIT_ADD:
                    trit_add(arg1, arg2);
                    break;
                case opcodes::JPH:
                    jump_and_push(arg1, arg2);
                    break;
                case opcodes::TRIT_NAND:
                    trit_nand(arg1, arg2);
                    break;
                case opcodes::TOP_CONST_OP:
                    top_const_op(arg1, arg2);
                    break;
                case opcodes::SAVE_LONG:
                    save_long(arg1, arg2);
                    break;
                case opcodes::SAVE_SHORT:
                    save_short(arg1, arg2);
                    break;
                case opcodes::CMP_LONG:
                    cmp_long(arg1, arg2);
                    break;
                case opcodes::SUB_WITH_CARRY:
                    sub_with_carry(arg1, arg2);
                    break;
                case opcodes::SUB:
                    sub(arg1, arg2);
                    break;
                case opcodes::MISC:
                    misc(arg1, arg2);
                    break;
                case opcodes::ADD:
                    add(arg1, arg2);
                    break;
                case opcodes::ADD_WITH_CARRY:
                    add_with_carry(arg1, arg2);
                    break;
                case opcodes::CMP_SHORT:
                    cmp_short(arg1, arg2);
                    break;
                case opcodes::LOAD_SHORT:
                    load_short(arg1, arg2);
                    break;
                case opcodes::LOAD_LONG:
                    load_long(arg1, arg2);
                    break;
                case opcodes::TOP_VAR_OP:
                    top_var_op(arg1, arg2);
                    break;
                case opcodes::TRIT_AND:
                    trit_and(arg1, arg2);
                    break;
                case opcodes::TRIT_OR:
                    trit_or(arg1, arg2);
                    break;
                case opcodes::JUMP:
                    jump(arg1, arg2);
                    break;
                case opcodes::TRIT_MUL:
                    trit_mul(arg1, arg2);
                    break;
                case opcodes::SET_SHORT:
                    set_short(arg1, arg2);
                    break;
                case opcodes::MISC_SHORT:
                    misc_short(arg1, arg2);
                    break;
                default:
                    m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, m_index, 1);
                    break;
            }
        }
    }

    return m_output;
}

void Disassembler::misc_long(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    switch (arg1)
    {
        case opcodes::SHR_LONG:
            m_output.emplace_back(std::format("SHR {0}", 
                get_long_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::POP_LONG:
            m_output.emplace_back(std::format("POP {0}", 
                get_long_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::PEEK_LONG:
            m_output.emplace_back(std::format("PEEK {0}", 
                get_long_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::SET_STACK:
            if (arg2 == 0)
            {
                t9 arg_low;
                t9 arg_high;
                if (next_i18(opcode_index, arg_low, arg_high))
                {
                    m_output.emplace_back(std::format("SSTK ${1}{0}", 
                        arg_low.get_str(), arg_high.get_str()),
                        Instr::Type::CODE, opcode_index, 3);
                }
            }
            else
            {
                m_output.emplace_back(std::format("SSTK {0}", 
                    get_long_reg(arg2)),
                    Instr::Type::CODE, opcode_index, 1);
            }
            break;
        case opcodes::NOT_LONG:
            m_output.emplace_back(std::format("NOT {0}", 
                get_long_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::PREV_LONG:
            m_output.emplace_back(std::format("PREV {0}", 
                get_long_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::DEC_LONG:
            m_output.emplace_back(std::format("DEC {0}", 
                get_long_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::ZERO_LONG:
            m_output.emplace_back(std::format("ZERO {0}", 
                get_long_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::INC_LONG:
            m_output.emplace_back(std::format("INC {0}", 
                get_long_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::NEXT_LONG:
            m_output.emplace_back(std::format("NEXT {0}", 
                get_long_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::CPZ_LONG:
            m_output.emplace_back(std::format("CPZ {0}", 
                get_long_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::GET_STACK:
            m_output.emplace_back(std::format("GSTK {0}", 
                get_long_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::GET_PC:
            m_output.emplace_back(std::format("GPC {0}", 
                get_long_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::PUSH_LONG:
            if (arg2 == 0)
            {
                t9 arg_low;
                t9 arg_high;
                if (next_i18(opcode_index, arg_low, arg_high))
                {
                    m_output.emplace_back(std::format("PUSH ${1}{0}", 
                        arg_low.get_str(), arg_high.get_str()),
                        Instr::Type::CODE, opcode_index, 3);
                }
            }
            else
            {
                m_output.emplace_back(std::format("PUSH {0}", 
                    get_long_reg(arg2)),
                    Instr::Type::CODE, opcode_index, 1);
            }
            break;
        case opcodes::SHL_LONG:
            m_output.emplace_back(std::format("SHL {0}", 
                get_long_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        default:
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            break;
    }
}

void Disassembler::set_long(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        t9 arg_low;
        t9 arg_high;
        if (next_i18(opcode_index, arg_low, arg_high))
        {
            m_output.emplace_back(std::format("SET {0}, ${2}{1}", 
                get_long_reg(arg1), arg_low.get_str(), arg_high.get_str()),
                Instr::Type::CODE, opcode_index, 3);
        }
    }
    else
    {
        m_output.emplace_back(std::format("SET {0}, {1}",
            get_long_reg(arg1), get_long_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::trit_add(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        std::optional<t9> arg = next();
        if (!arg)
        {
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            return;
        }

        m_output.emplace_back(std::format("TADD {0}, ${1}",
            get_short_reg(arg1), arg->get_str()),
            Instr::Type::CODE, opcode_index, 2);
    }
    else
    {
        m_output.emplace_back(std::format("TADD {0}, {1}",
            get_short_reg(arg1), get_short_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::jump_and_push(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    std::string cond;
    try
    {
        cond = opcodes::codes_to_cond_strings.at(arg1);
        if (!cond.empty())
        {
            cond = "." + cond;
        }
    }
    catch (std::out_of_range&)
    {
        m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
        return;
    }

    if (arg2 == 0)
    {
        t9 arg_low;
        t9 arg_high;
        if (next_i18(opcode_index, arg_low, arg_high))
        {
            m_output.emplace_back(std::format("JPH{0} ${2}{1}",
                cond, arg_low.get_str(), arg_high.get_str()), 
                Instr::Type::CODE, opcode_index, 3);
        }
    }
    else
    {
        m_output.emplace_back(std::format("JPH{0} {1}",
            cond, get_long_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::trit_nor(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        std::optional<t9> arg = next();
        if (!arg)
        {
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            return;
        }

        m_output.emplace_back(std::format("NOR {0}, ${1}",
            get_short_reg(arg1), arg->get_str()),
            Instr::Type::CODE, opcode_index, 2);
    }
    else
    {
        m_output.emplace_back(std::format("NOR {0}, {1}",
            get_short_reg(arg1), get_short_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::trit_nand(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        std::optional<t9> arg = next();
        if (!arg)
        {
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            return;
        }

        m_output.emplace_back(std::format("NAND {0}, ${1}",
            get_short_reg(arg1), arg->get_str()),
            Instr::Type::CODE, opcode_index, 2);
    }
    else
    {
        m_output.emplace_back(std::format("NAND {0}, {1}",
            get_short_reg(arg1), get_short_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::top_const_op(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        t9 first_arg;
        t9 second_arg;
        if (next_i18(opcode_index, first_arg, second_arg))
        {
            // TOP XL, i9, i9
            m_output.emplace_back(std::format("TOP {0}, ${1}, ${2}",
                get_short_reg(arg1), first_arg.get_str(), second_arg.get_str()),
                Instr::Type::CODE, opcode_index, 3);
        }
    }
    else
    {
        // TOP XL, YH, i9
        std::optional<t9> arg = next();
        if (arg)
        {
            m_output.emplace_back(std::format("TOP {0}, {1}, ${2}",
                get_short_reg(arg1), get_short_reg(arg2), arg->get_str()),
                Instr::Type::CODE, opcode_index, 2);
        }
        else
        {
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
        }
    }
}

void Disassembler::save_long(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        // SAVE X, i18
        t9 arg_low;
        t9 arg_high;
        if (next_i18(opcode_index, arg_low, arg_high))
        {
            m_output.emplace_back(std::format("SAVE {0}, ${2}{1}",
                get_long_reg(arg1), arg_low.get_str(), arg_high.get_str()),
                Instr::Type::CODE, opcode_index, 3);
        }
    }
    else
    {
        // SAVE X, Y
        m_output.emplace_back(std::format("SAVE {0}, {1}",
            get_long_reg(arg1), get_long_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::save_short(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        // SAVE XL, i18
        t9 arg_low;
        t9 arg_high;
        if (next_i18(opcode_index, arg_low, arg_high))
        {
            m_output.emplace_back(std::format("SAVE {0}, ${2}{1}",
                get_short_reg(arg1), arg_low.get_str(), arg_high.get_str()),
                Instr::Type::CODE, opcode_index, 3);
        }
    }
    else
    {
        // SAVE XH, Y
        m_output.emplace_back(std::format("SAVE {0}, {1}",
            get_short_reg(arg1), get_long_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::cmp_long(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        t9 arg_low;
        t9 arg_high;
        if (next_i18(opcode_index, arg_low, arg_high))
        {
            m_output.emplace_back(std::format("CMP {0}, ${2}{1}", 
                get_long_reg(arg1), arg_low.get_str(), arg_high.get_str()),
                Instr::Type::CODE, opcode_index, 3);
        }
    }
    else
    {
        m_output.emplace_back(std::format("CMP {0}, {1}",
            get_long_reg(arg1), get_long_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::sub_with_carry(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        std::optional<t9> arg = next();
        if (!arg)
        {
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            return;
        }

        m_output.emplace_back(std::format("SUBC {0}, ${1}",
            get_short_reg(arg1), arg->get_str()),
            Instr::Type::CODE, opcode_index, 2);
    }
    else
    {
        m_output.emplace_back(std::format("SUBC {0}, {1}",
            get_short_reg(arg1), get_short_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::sub(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        std::optional<t9> arg = next();
        if (!arg)
        {
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            return;
        }

        m_output.emplace_back(std::format("SUB {0}, ${1}",
            get_short_reg(arg1), arg->get_str()),
            Instr::Type::CODE, opcode_index, 2);
    }
    else
    {
        m_output.emplace_back(std::format("SUB {0}, {1}",
            get_short_reg(arg1), get_short_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::misc(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    switch (arg1)
    {
        case opcodes::POP_AND_JUMP:
            try
            {
                std::string cond = opcodes::codes_to_cond_strings.at(arg2);
                if (!cond.empty())
                {
                    cond = "." + cond;
                }
                m_output.emplace_back(std::format("PJP{0}", cond),
                    Instr::Type::CODE, opcode_index, 1);
            }
            catch (std::out_of_range&)
            {
                m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
                return;
            }
            break;
        case opcodes::RETURN_FROM_INTERRUPT:
            try
            {
                std::string cond = opcodes::codes_to_cond_strings.at(arg2);
                if (!cond.empty())
                {
                    cond = "." + cond;
                }
                m_output.emplace_back(std::format("RFI{0}", cond),
                    Instr::Type::CODE, opcode_index, 1);
            }
            catch (std::out_of_range&)
            {
                m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
                return;
            }
            break;
        case opcodes::PRI:
            m_output.emplace_back(std::format("PRI {0}", arg2),
                Instr::Type::CODE, opcode_index, 1);
                break;
        case 0:
            switch (arg2)
            {
                case opcodes::POP_FLAGS:
                    m_output.emplace_back("PPF", Instr::Type::CODE, opcode_index, 1);
                    break;
                case opcodes::SLEEP:
                    m_output.emplace_back("SLEEP", Instr::Type::CODE, opcode_index, 1);
                    break;
                case opcodes::HALT:
                    m_output.emplace_back("HALT", Instr::Type::CODE, opcode_index, 1);
                    break;
                case opcodes::NOP:
                    m_output.emplace_back("NOP", Instr::Type::CODE, opcode_index, 1);
                    break;
                case opcodes::DEBUG:
                    m_output.emplace_back("DEBUG", Instr::Type::CODE, opcode_index, 1);
                    break;
                case opcodes::PUSH_FLAGS:
                    m_output.emplace_back("PHF", Instr::Type::CODE, opcode_index, 1);
                    break;
                default:
                    m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
                    break;
            }
            break;
        case 6:
            switch (arg2)
            {
                case opcodes::SKN:
                    m_output.emplace_back("SKN", Instr::Type::CODE, opcode_index, 1);
                    break;
                case opcodes::SKZ:
                    m_output.emplace_back("SKZ", Instr::Type::CODE, opcode_index, 1);
                    break;
                case opcodes::SKP:
                    m_output.emplace_back("SKP", Instr::Type::CODE, opcode_index, 1);
                    break;
                case opcodes::SSN:
                    m_output.emplace_back("SSN", Instr::Type::CODE, opcode_index, 1);
                    break;
                case opcodes::SSZ:
                    m_output.emplace_back("SSZ", Instr::Type::CODE, opcode_index, 1);
                    break;
                case opcodes::SSP:
                    m_output.emplace_back("SSP", Instr::Type::CODE, opcode_index, 1);
                    break;
                case opcodes::SCN:
                    m_output.emplace_back("SCN", Instr::Type::CODE, opcode_index, 1);
                    break;
                case opcodes::SCZ:
                    m_output.emplace_back("SCZ", Instr::Type::CODE, opcode_index, 1);
                    break;
                case opcodes::SCP:
                    m_output.emplace_back("SCP", Instr::Type::CODE, opcode_index, 1);
                    break;
                default:
                    m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
                    break;
            }
            break;
        case opcodes::BRK:
            if (arg2 == 0)
            {
                std::optional<t9> arg = next();
                if (!arg)
                {
                    m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
                    return;
                }

                m_output.emplace_back(std::format("BRK ${0}",
                    arg->get_str()),
                    Instr::Type::CODE, opcode_index, 2);
            }
            else
            {
                m_output.emplace_back(std::format("BRK {0}",
                    get_short_reg(arg2)),
                    Instr::Type::CODE, opcode_index, 1);
            }
            break;
        case opcodes::TERNARY_JUMP:
            ternary_jump(arg2);
            break;
        case opcodes::TOP_THREE_REG:
            {
                std::optional<t9> arg = next();
                if (!arg)
                {
                    m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
                    return;
                }

                std::array<int, 3> regs = arg->get_trifles();
                m_output.emplace_back(std::format("TOP {2}, {1}, {0}",
                    get_short_reg(regs[0]), get_short_reg(regs[1]), get_short_reg(regs[2])),
                        Instr::Type::CODE, opcode_index, 2);
            }
            break;
        default:
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            break;
    }
}

void Disassembler::ternary_jump(int arg2)
{
    
    int opcode_index = m_prev_index;

    // handle all 27 possibilities...
    switch (arg2)
    {
    case -13:
    {
        // --- : TJMP i18, i18, i18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 6, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP ${1}{0}, ${3}{2}, ${5}{4}",
            arg_trytes[0].get_str(), arg_trytes[1].get_str(), arg_trytes[2].get_str(),
            arg_trytes[3].get_str(), arg_trytes[4].get_str(), arg_trytes[5].get_str()),
            Instr::Type::CODE, opcode_index, 7);
        }
    }
    break;
    case -12:
    {
        // --0 : TJMP i18, i18, *
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 4, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP ${1}{0}, *, ${3}{2}",
                arg_trytes[0].get_str(), arg_trytes[1].get_str(),
                arg_trytes[2].get_str(), arg_trytes[3].get_str()),
                Instr::Type::CODE, opcode_index, 5);
        }
    }
    break;
    case -11:
    {
        // --+ : TJMP i18, i18, r18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 5, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP ${1}{0}, ${3}{2}, {4}",
                arg_trytes[1].get_str(), arg_trytes[2].get_str(),
                arg_trytes[3].get_str(), arg_trytes[4].get_str(),
                get_long_reg(arg_trytes[0].get_low())),
                Instr::Type::CODE, opcode_index, 6);
        }
    }
    break;
    case -10:
    {
        // -0- : TJMP i18, *, i18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 4, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP ${1}{0}, *, ${3}{2}",
                arg_trytes[0].get_str(), arg_trytes[1].get_str(),
                arg_trytes[2].get_str(), arg_trytes[3].get_str()),
                Instr::Type::CODE, opcode_index, 5);
        }
    }
    break;
    case -9:
    {
        // -00 : TJMP i18, *, *
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 2, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP ${1}{0}, *, *",
                arg_trytes[0].get_str(), arg_trytes[1].get_str()),
                Instr::Type::CODE, opcode_index, 3);
        }
    }
    break;
    case -8:
    {
        // -0+ : TJMP i18, *, r18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 3, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP ${1}{0}, *, {2}",
                arg_trytes[1].get_str(), arg_trytes[2].get_str(),
                get_long_reg(arg_trytes[0].get_low())),
                Instr::Type::CODE, opcode_index, 4);
        }
    }
    break;
    case -7:
    {
        // -+- : TJMP i18, r18, i18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 5, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP ${1}{0}, {2}, ${4}{3}",
                arg_trytes[1].get_str(), arg_trytes[2].get_str(),
                get_long_reg(arg_trytes[0].get_mid()),
                arg_trytes[3].get_str(), arg_trytes[4].get_str()),
                Instr::Type::CODE, opcode_index, 6);
        }
    }
    break;
    case -6:
    {
        // -+0 : TJMP i18, r18, *
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 3, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP ${1}{0}, {2}, *",
                arg_trytes[1].get_str(), arg_trytes[2].get_str(),
                get_long_reg(arg_trytes[0].get_mid())),
                Instr::Type::CODE, opcode_index, 4);
        }
    }
    break;
    case -5:
    {
        // -++ : TJMP i18, r18, r18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 3, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP ${1}{0}, {2}, {3}",
                arg_trytes[1].get_str(), arg_trytes[2].get_str(),
                get_long_reg(arg_trytes[0].get_mid()),
                get_long_reg(arg_trytes[0].get_low())),
                Instr::Type::CODE, opcode_index, 4);
        }
    }
    break;
    case -4:
    {
        // 0-- : TJMP *, i18, i18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 4, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP *, ${1}{0}, *, ${3}{2}",
                arg_trytes[0].get_str(), arg_trytes[1].get_str(),
                arg_trytes[2].get_str(), arg_trytes[3].get_str()),
                Instr::Type::CODE, opcode_index, 5);
        }
    }
    break;
    case -3:
    {
        // 0-0 : TJMP *, i18, *
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 2, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP *, ${1}{0}, *",
                arg_trytes[0].get_str(), arg_trytes[1].get_str()),
                Instr::Type::CODE, opcode_index, 3);
        }
    }
    break;
    case -2:
    {
        // 0-+ : TJMP *, i18, r18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 3, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP *, ${1}{0}, {2}",
                arg_trytes[1].get_str(), arg_trytes[2].get_str(),
                get_long_reg(arg_trytes[0].get_low())),
                Instr::Type::CODE, opcode_index, 4);
        }
    }
    break;
    case -1:
    {
        // 00- : TJMP *, *, i18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 2, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP *, *, ${1}{0}",
                arg_trytes[0].get_str(), arg_trytes[1].get_str()),
                Instr::Type::CODE, opcode_index, 3);
        }
    }
    break;
    case 0:
    {
        // 000 : TJMP *, *, *
        m_output.emplace_back("TJMP *, *, *", Instr::Type::CODE, opcode_index, 1);
    }
    break;
    case 1:
    {
        // 00+ : TJMP *, *, r18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 1, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP *, *, {0}",
                get_long_reg(arg_trytes[0].get_low())),
                Instr::Type::CODE, opcode_index, 2);
        }
    }
    break;
    case 2:
    {
        // 0+- : TJMP *, r18, i18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 3, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP *, {2}, ${1}{0}",
                arg_trytes[1].get_str(), arg_trytes[2].get_str(),
                get_long_reg(arg_trytes[0].get_mid())),
                Instr::Type::CODE, opcode_index, 4);
        }
    }
    break;
    case 3:
    {
        // 0+0 : TJMP *, r18, *
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 1, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP *, {0}, *",
                get_long_reg(arg_trytes[0].get_mid())),
                Instr::Type::CODE, opcode_index, 2);
        }
    }
    break;
    case 4:
    {
        // 0++ : TJMP *, r18, r18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 1, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP *, {0}, {1}",
                get_long_reg(arg_trytes[0].get_mid()),
                get_long_reg(arg_trytes[0].get_low())),
                Instr::Type::CODE, opcode_index, 2);
        }
    }
    break;
    case 5:
    {
        // +-- : TJMP r18, i18, i18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 5, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP {4}, ${1}{0}, ${3}{2}",
                arg_trytes[1].get_str(), arg_trytes[2].get_str(),
                arg_trytes[3].get_str(), arg_trytes[4].get_str(),
                get_long_reg(arg_trytes[0].get_high())),
                Instr::Type::CODE, opcode_index, 6);
        }
    }
    break;
    case 6:
    {
        // +-0 : TJMP r18, i18, *
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 3, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP {2}, ${1}{0}, *",
                arg_trytes[1].get_str(), arg_trytes[2].get_str(),
                get_long_reg(arg_trytes[0].get_high())),
                Instr::Type::CODE, opcode_index, 4);
        }
    }
    break;
    case 7:
    {
        // +-+ : TJMP r18, i18, r18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 3, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP {2}, ${1}{0}, {3}",
                arg_trytes[1].get_str(), arg_trytes[2].get_str(),
                get_long_reg(arg_trytes[0].get_high()),
                get_long_reg(arg_trytes[0].get_low())),
                Instr::Type::CODE, opcode_index, 4);
        }
    }
    break;
    case 8:
    {
        // +0- : TJMP r18, *, i18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 3, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP {2}, *, ${1}{0}",
                arg_trytes[1].get_str(), arg_trytes[2].get_str(),
                get_long_reg(arg_trytes[0].get_high())),
                Instr::Type::CODE, opcode_index, 4);
        }
    }
    break;
    case 9:
    {
        // +00 : TJMP r18, *, *
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 1, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP {0}, *, *",
                get_long_reg(arg_trytes[0].get_high())),
                Instr::Type::CODE, opcode_index, 2);
        }
    }
    break;
    case 10:
    {
        // +0+ : TJMP r18, *, r18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 1, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP {0}, *, {1}",
                get_long_reg(arg_trytes[0].get_high()),
                get_long_reg(arg_trytes[0].get_low())),
                Instr::Type::CODE, opcode_index, 2);
        }
    }
    break;
    case 11:
    {
        // ++- : TJMP r18, r18, i18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 3, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP {2}, {3}, ${1}{0}",
                arg_trytes[1].get_str(), arg_trytes[2].get_str(),
                get_long_reg(arg_trytes[0].get_high()),
                get_long_reg(arg_trytes[0].get_mid())),
                Instr::Type::CODE, opcode_index, 4);
        }
    }
    break;
    case 12:
    {
        // ++0 : TJMP r18, r18, *
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 1, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP {0}, {1}, *",
                get_long_reg(arg_trytes[0].get_high()),
                get_long_reg(arg_trytes[0].get_mid())),
                Instr::Type::CODE, opcode_index, 2);
        }
    }
    break;
    case 13:
    {
        // +++ : TJMP r18, r18, r18
        std::vector<t9> arg_trytes;
        if (next_trytes(opcode_index, 1, arg_trytes))
        {
            m_output.emplace_back(std::format("TJMP {0}, {1}, {2}",
                get_long_reg(arg_trytes[0].get_high()),
                get_long_reg(arg_trytes[0].get_mid()),
                get_long_reg(arg_trytes[0].get_low())),
                Instr::Type::CODE, opcode_index, 2);
        }
    }
    break;
    default:
        m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
        break;
    }
}

void Disassembler::add(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        std::optional<t9> arg = next();
        if (!arg)
        {
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            return;
        }

        m_output.emplace_back(std::format("ADD {0}, ${1}",
            get_short_reg(arg1), arg->get_str()),
            Instr::Type::CODE, opcode_index, 2);
    }
    else
    {
        m_output.emplace_back(std::format("ADD {0}, {1}",
            get_short_reg(arg1), get_short_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::add_with_carry(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        std::optional<t9> arg = next();
        if (!arg)
        {
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            return;
        }

        m_output.emplace_back(std::format("ADDC {0}, ${1}",
            get_short_reg(arg1), arg->get_str()),
            Instr::Type::CODE, opcode_index, 2);
    }
    else
    {
        m_output.emplace_back(std::format("ADDC {0}, {1}",
            get_short_reg(arg1), get_short_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::cmp_short(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        std::optional<t9> arg = next();
        if (!arg)
        {
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            return;
        }

        m_output.emplace_back(std::format("CMP {0}, ${1}",
            get_short_reg(arg1), arg->get_str()),
            Instr::Type::CODE, opcode_index, 2);
    }
    else
    {
        m_output.emplace_back(std::format("CMP {0}, {1}",
            get_short_reg(arg1), get_short_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::load_short(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        // LOAD XL, i18
        t9 arg_low;
        t9 arg_high;
        if (next_i18(opcode_index, arg_low, arg_high))
        {
            m_output.emplace_back(std::format("LOAD {0}, ${2}{1}",
                get_short_reg(arg1), arg_low.get_str(), arg_high.get_str()),
                Instr::Type::CODE, opcode_index, 3);
        }
    }
    else
    {
        // LOAD XH, Y
        m_output.emplace_back(std::format("LOAD {0}, {1}",
            get_short_reg(arg1), get_long_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::load_long(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        // LOAD X, i18
        t9 arg_low;
        t9 arg_high;
        if (next_i18(opcode_index, arg_low, arg_high))
        {
            m_output.emplace_back(std::format("LOAD {0}, ${2}{1}",
                get_long_reg(arg1), arg_low.get_str(), arg_high.get_str()),
                Instr::Type::CODE, opcode_index, 3);
        }
    }
    else
    {
        // LOAD X, Y
        m_output.emplace_back(std::format("LOAD {0}, {1}",
            get_long_reg(arg1), get_long_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::top_var_op(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        t9 first_arg;
        t9 second_arg;
        if (next_i18(opcode_index, first_arg, second_arg))
        {
            // TOP XL, i9, i9
            m_output.emplace_back(std::format("TOP {0}, ${1}, ${2}",
                get_short_reg(arg1), first_arg.get_str(), second_arg.get_str()),
                Instr::Type::CODE, opcode_index, 3);
        }
    }
    else
    {
        // TOP XL, i9, YH
        std::optional<t9> arg = next();
        if (arg)
        {
            m_output.emplace_back(std::format("TOP {0}, ${2}, ${1}",
                get_short_reg(arg1), get_short_reg(arg2), arg->get_str()),
                Instr::Type::CODE, opcode_index, 2);
        }
        else
        {
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
        }
    }
}

void Disassembler::trit_and(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        std::optional<t9> arg = next();
        if (!arg)
        {
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            return;
        }

        m_output.emplace_back(std::format("AND {0}, ${1}",
            get_short_reg(arg1), arg->get_str()),
            Instr::Type::CODE, opcode_index, 2);
    }
    else
    {
        m_output.emplace_back(std::format("AND {0}, {1}",
            get_short_reg(arg1), get_short_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::trit_or(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        std::optional<t9> arg = next();
        if (!arg)
        {
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            return;
        }

        m_output.emplace_back(std::format("OR {0}, ${1}",
            get_short_reg(arg1), arg->get_str()),
            Instr::Type::CODE, opcode_index, 2);
    }
    else
    {
        m_output.emplace_back(std::format("OR {0}, {1}",
            get_short_reg(arg1), get_short_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::jump(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    std::string cond;
    try
    {
        cond = opcodes::codes_to_cond_strings.at(arg1);
        if (!cond.empty())
        {
            cond = "." + cond;
        }
    }
    catch (std::out_of_range&)
    {
        m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
        return;
    }

    if (arg2 == 0)
    {
        t9 arg_low;
        t9 arg_high;
        if (next_i18(opcode_index, arg_low, arg_high))
        {
            m_output.emplace_back(std::format("JMP{0} ${2}{1}",
                cond, arg_low.get_str(), arg_high.get_str()), 
                Instr::Type::CODE, opcode_index, 3);
        }
    }
    else
    {
        m_output.emplace_back(std::format("JMP{0} {1}",
            cond, get_long_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::trit_mul(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        std::optional<t9> arg = next();
        if (!arg)
        {
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            return;
        }

        m_output.emplace_back(std::format("TMUL {0}, ${1}",
            get_short_reg(arg1), arg->get_str()),
            Instr::Type::CODE, opcode_index, 2);
    }
    else
    {
        m_output.emplace_back(std::format("TMUL {0}, {1}",
            get_short_reg(arg1), get_short_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::set_short(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    if (arg2 == 0)
    {
        std::optional<t9> arg = next();
        if (!arg)
        {
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            return;
        }

        m_output.emplace_back(std::format("SET {0}, ${1}",
            get_short_reg(arg1), arg->get_str()),
            Instr::Type::CODE, opcode_index, 2);
    }
    else
    {
        m_output.emplace_back(std::format("SET {0}, {1}",
            get_short_reg(arg1), get_short_reg(arg2)),
            Instr::Type::CODE, opcode_index, 1);
    }
}

void Disassembler::misc_short(int arg1, int arg2)
{
    int opcode_index = m_prev_index;
    switch (arg1)
    {
        case opcodes::SHR_SHORT:
            m_output.emplace_back(std::format("SHR {0}", 
                get_short_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::POP_SHORT:
            m_output.emplace_back(std::format("POP {0}", 
                get_short_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::PEEK_SHORT:
            m_output.emplace_back(std::format("PEEK {0}", 
                get_short_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::SET_FLAGS:
            if (arg2 == 0)
            {
                std::optional<t9> arg = next();
                if (arg)
                {
                    m_output.emplace_back(std::format("SFL ${0}", 
                        arg->get_str()),
                        Instr::Type::CODE, opcode_index, 2);
                }
            }
            else
            {
                m_output.emplace_back(std::format("SFL {0}", 
                    get_short_reg(arg2)),
                    Instr::Type::CODE, opcode_index, 1);
            }
            break;
        case opcodes::NOT_SHORT:
            m_output.emplace_back(std::format("NOT {0}", 
                get_short_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::PREV_SHORT:
            m_output.emplace_back(std::format("PREV {0}", 
                get_short_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::DEC_SHORT:
            m_output.emplace_back(std::format("DEC {0}", 
                get_short_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::ZERO_SHORT:
            m_output.emplace_back(std::format("ZERO {0}", 
                get_short_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::INC_SHORT:
            m_output.emplace_back(std::format("INC {0}", 
                get_short_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::NEXT_SHORT:
            m_output.emplace_back(std::format("NEXT {0}", 
                get_short_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::CPZ_SHORT:
            m_output.emplace_back(std::format("CPZ {0}", 
                get_short_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::GET_FLAGS:
            m_output.emplace_back(std::format("GFL {0}", 
                get_short_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        case opcodes::PUSH_SHORT:
            if (arg2 == 0)
            {
                std::optional<t9> arg = next();
                if (arg)
                {
                    m_output.emplace_back(std::format("PUSH ${0}", 
                        arg->get_str()),
                        Instr::Type::CODE, opcode_index, 2);
                }
            }
            else
            {
                m_output.emplace_back(std::format("PUSH {0}", 
                    get_short_reg(arg2)),
                    Instr::Type::CODE, opcode_index, 1);
            }
            break;
        case opcodes::SHL_SHORT:
            m_output.emplace_back(std::format("SHL {0}", 
                get_short_reg(arg2)),
                Instr::Type::CODE, opcode_index, 1);
            break;
        default:
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, opcode_index, 1);
            break;
    }
}

std::optional<t9> Disassembler::next()
{
    if (m_index < m_size)
    {
        m_prev_index = m_index;
        std::optional<t9> out = *(m_start + m_index);
        ++m_index;
        return out;
    }
    else
    {
        return std::nullopt;
    }
}

bool Disassembler::next_i18(int index, t9& low, t9& high)
{
    std::optional<t9> arg_low = next();
    if (!arg_low)
    {
        // instruction incomplete, make DATA instrs
        m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, index, 1);
        return false;
    }

    std::optional<t9> arg_high = next();
    if (!arg_high)
    {
        // instruction incomplete, make DATA instrs
        m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, index, 1);
        m_output.emplace_back(arg_low->get_str(), Instr::Type::DATA, index + 1, 1);
        return false;
    }

    low = *arg_low;
    high = *arg_high;

    return true;
}

bool Disassembler::next_trytes(int index, int number_of_trytes, std::vector<t9>& trytes)
{
    trytes.resize(number_of_trytes);
    for (int i = 0; i < number_of_trytes; ++i)
    {
        std::optional<t9> tryte = next();
        if (!tryte)
        {
            // no more trytes, make DATA instrs
            m_output.emplace_back(m_opcode.get_str(), Instr::Type::DATA, index, 1);
            for (int j = 0; j < i; ++j)
            {
                m_output.emplace_back(trytes[j].get_str(), Instr::Type::DATA, index + j + 1, 1);
            }
            return false;
        }
        else
        {
            trytes[i] = *tryte;
        }
    }

    return true;
}

std::string Disassembler::get_long_reg(int index)
{
    std::string out;
    if (index < 0) index = -index;
    out += constants::tas::reg_chars[index];

    return out;
}

std::string Disassembler::get_short_reg(int index)
{
    std::string out;
    if (index < 0)
    {
        out += constants::tas::reg_chars[-index];
        out += 'H';
    }
    else
    {
        out += constants::tas::reg_chars[index];
        out += 'L';
    }

    return out;
}

std::string Disassembler::print()
{
    int total_offset = 0;
    int start_addr_int = m_start_addr;
    std::stringstream output;

    for (Instr const& instr : m_output)
    {
        Address instr_address = start_addr_int + total_offset;

        output << '$' << std::string(instr_address) << ": ";
        for (int i = 0; i < instr.length; ++i)
        {
            output << *(m_start + total_offset + i) << ' ';
        }
        output << ": " << instr.str << '\n';

        total_offset += instr.length;
    }

    return output.str();
}
}