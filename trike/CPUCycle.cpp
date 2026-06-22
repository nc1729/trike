#include <array>
#include "common/opcodes.h"
#include "common/t9.h"
#include "common/util.hpp"
#include "trike/CPU.h"

namespace trike
{

void CPU::cycle()
{
    handle_interrupts();
    fetch_decode_execute();
}

void CPU::fetch_decode_execute()
{
    // fetch next opcode
    m_opcode = m_memory[m_PC];
    std::array<int, 3> subcodes = m_opcode.get_trifles();
    int family = subcodes[2];
    int arg1 = subcodes[1];
    int arg2 = subcodes[0];

    // decode opcode
    switch (family)
    {
        case opcodes::MISC_LONG:
            // M - misc one 18-trit arg instructions
            switch (arg1)
            {
                case opcodes::SHR_LONG:
                    shift_right(m_regs[13 + arg2], m_regs[13 - arg2]);
                    ++m_PC;
                    break;
                case opcodes::POP_LONG:
                    pop(m_regs[13 + arg2], m_regs[13 - arg2]);
                    ++m_PC;
                    break;
                case opcodes::PEEK_LONG:
                    peek(m_regs[13 + arg2], m_regs[13 - arg2]);
                    ++m_PC;
                    break;
                case opcodes::SET_STACK:
                    if (arg2 == 0)
                    {
                        set_stack_ptr(m_memory[m_PC + 1], m_memory[m_PC + 2]);
                        m_PC += 3;
                    }
                    else
                    {
                        set_stack_ptr(m_regs[13 + arg2], m_regs[13 - arg2]);
                        ++m_PC;
                    }
                    break;
                case opcodes::NOT_LONG:
                    trit_not(m_regs[13 + arg2], m_regs[13 - arg2]);
                    ++m_PC;
                    break;
                case opcodes::PREV_LONG:
                    prev(m_regs[13 + arg2], m_regs[13 - arg2]);
                    ++m_PC;
                    break;
                case opcodes::DEC_LONG:
                    dec(m_regs[13 + arg2], m_regs[13 - arg2]);
                    ++m_PC;
                    break;
                case opcodes::ZERO_LONG:
                    zero(m_regs[13 + arg2], m_regs[13 - arg2]);
                    ++m_PC;
                    break;
                case opcodes::INC_LONG:
                    inc(m_regs[13 + arg2], m_regs[13 - arg2]);
                    ++m_PC;
                    break;
                case opcodes::NEXT_LONG:
                    next(m_regs[13 + arg2], m_regs[13 - arg2]);
                    ++m_PC;
                    break;
                case opcodes::CPZ_LONG:
                    compare_with_zero(m_regs[13 + arg2], m_regs[13 - arg2]);
                    ++m_PC;
                    break;
                case opcodes::GET_STACK:
                    get_stack_ptr(m_regs[13 + arg2], m_regs[13 - arg2]);
                    ++m_PC;
                    break;
                case opcodes::GET_PC:
                    get_program_counter(m_regs[13 + arg2], m_regs[13 - arg2]);
                    ++m_PC;
                    break;
                case opcodes::PUSH_LONG:
                    // MKX - PUSH r18/i18
                    if (arg2 == 0)
                    {
                        push(m_memory[m_PC + 1], m_memory[m_PC + 2]);
                        m_PC += 3;
                    }
                    else
                    {
                        push(m_regs[13 + arg2], m_regs[13 - arg2]);
                        ++m_PC;
                    }
                    break;
                case opcodes::SHL_LONG:
                    shift_left(m_regs[13 + arg2], m_regs[13 - arg2]);
                    ++m_PC;
                    break;
                default:
                    bad_opcode();
                    break;
            }
            break;
        case opcodes::SET_LONG:
            // L - SET r18, r18/i18
            if (arg2 == 0)
            {
                // LX0 - SET r18, i18
                set(m_regs[13 + arg1], m_regs[13 - arg1], m_memory[m_PC + 1], m_memory[m_PC + 2]);
                m_PC += 3;
            }
            else
            {
                // LXY - SET r18, r18
                set(m_regs[13 + arg1], m_regs[13 - arg1], m_regs[13 + arg2], m_regs[13 - arg2]);
                ++m_PC;
            }
            break;
        case opcodes::TRIT_ADD:
            // K - TADD r9, r9/i9
            if (arg2 == 0)
            {
                // KX0 - TADD r9, i9
                trit_add(m_regs[13 + arg1], m_memory[m_PC + 1]);
                m_PC += 2;
            }
            else
            {
                // KXY - TADD r9, r9
                trit_add(m_regs[13 + arg1], m_regs[13 + arg2]);
                ++m_PC;
            }
            break;
        case opcodes::JPH:
            // J - JPH.COND r18/i18
            if (arg2 == 0)
            {
                // JX0 - JPH.COND i18
                switch (arg1)
                {
                    case opcodes::cond::KNN:
                        // JPH.KNN i18
                        jump_and_push(STACK_FLAG != -1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::KNZ:
                        // JPH.KNZ i18
                        jump_and_push(STACK_FLAG != 0, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::KNP:
                        // JPH.KNP i18
                        jump_and_push(STACK_FLAG != 1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::KN:
                        // JPH.KN i18
                        jump_and_push(STACK_FLAG == -1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::KZ:
                        // JPH.KZ i18
                        jump_and_push(STACK_FLAG == 0, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::KP:
                        // JPH.KP i18
                        jump_and_push(STACK_FLAG == 1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::NN:
                        // JPH.NN i18
                        jump_and_push(SIGN_FLAG != -1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::NZ:
                        // JPH.NZ i18
                        jump_and_push(SIGN_FLAG != 0, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::NP:
                        // JPH.NP i18
                        jump_and_push(SIGN_FLAG != 1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::NONE:
                        // JPH i18
                        jump_and_push(true, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::N:
                        // JPH.N i18
                        jump_and_push(SIGN_FLAG == -1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::Z:
                        // JPH.Z i18
                        jump_and_push(SIGN_FLAG == 0, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::P:
                        // JPH.P i18
                        jump_and_push(SIGN_FLAG == 1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::CNN:
                        // JPH.CNN i18
                        jump_and_push(CARRY_FLAG != -1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::CNZ:
                        // JPH.CNZ i18
                        jump_and_push(CARRY_FLAG != 0, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::CNP:
                        // JPH.CNP i18
                        jump_and_push(CARRY_FLAG != 1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::CN:
                        // JPH.CN i18
                        jump_and_push(CARRY_FLAG == -1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::CZ:
                        // JPH.CZ i18
                        jump_and_push(CARRY_FLAG == 0, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::CP:
                        // JPH.CP i18
                        jump_and_push(CARRY_FLAG == 1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    default:
                        // all others default to unconditional jump
                        jump_and_push(true, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                }
            }
            else
            {
                // JXY - JPH.COND r18
                switch (arg1)
                {
                    case opcodes::cond::KNN:
                        // JPH.KNN r18
                        jump_and_push(STACK_FLAG != -1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::KNZ:
                        // JPH.KNZ r18
                        jump_and_push(STACK_FLAG != 0, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::KNP:
                        // JPH.KNP r18
                        jump_and_push(STACK_FLAG != 1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::KN:
                        // JPH.KN r18
                        jump_and_push(STACK_FLAG == -1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::KZ:
                        // JPH.KZ r18
                        jump_and_push(STACK_FLAG == 0, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::KP:
                        // JPH.KP r18
                        jump_and_push(STACK_FLAG == 1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::NN:
                        // JPH.NN r18
                        jump_and_push(SIGN_FLAG != -1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::NZ:
                        // JPH.NZ r18
                        jump_and_push(SIGN_FLAG != 0, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::NP:
                        // JPH.NP r18
                        jump_and_push(SIGN_FLAG != 1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::NONE:
                        // JPH r18
                        jump_and_push(true, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::N:
                        // JPH.N r18
                        jump_and_push(SIGN_FLAG == -1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::Z:
                        // JPH.Z r18
                        jump_and_push(SIGN_FLAG == 0, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::P:
                        // JPH.P r18
                        jump_and_push(SIGN_FLAG == 1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::CNN:
                        // JPH.CNN r18
                        jump_and_push(CARRY_FLAG != -1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::CNZ:
                        // JPH.CNZ r18
                        jump_and_push(CARRY_FLAG != 0, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::CNP:
                        // JPH.CNP r18
                        jump_and_push(CARRY_FLAG != 1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::CN:
                        // JPH.CN r18
                        jump_and_push(CARRY_FLAG == -1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::CZ:
                        // JPH.CZ r18
                        jump_and_push(CARRY_FLAG == 0, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::CP:
                        // JPH.CP r18
                        jump_and_push(CARRY_FLAG == 1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    default:
                        // all others default to unconditional jump
                        jump_and_push(true, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                }
            }
            break;
        case opcodes::TRIT_NOR:
            // I - NOR r9, r9/i9
            if (arg2 == 0)
            {
                // IX0 - NOR r9, i9
                trit_nor(m_regs[13 + arg1], m_memory[m_PC + 1]);
                m_PC += 2;
            }
            else
            {
                // IXY - NOR r9, r9
                trit_nor(m_regs[13 + arg1], m_regs[13 + arg2]);
                ++m_PC;
            }
            break;
        case opcodes::TRIT_NAND:
            // H - NAND r9, r9/i9
            if (arg2 == 0)
            {
                // HX0 - NAND r9, i9
                trit_nand(m_regs[13 + arg1], m_memory[m_PC + 1]);
                m_PC += 2;
            }
            else
            {
                // HXY - NAND r9, r9
                trit_nand(m_regs[13 + arg1], m_regs[13 + arg2]);
                ++m_PC;
            }
            break;
        case opcodes::TOP_CONST_OP:
            // G - TOP r9, r9/i9, i9
            if (arg2 == 0)
            {
                // GX0 - TOP r9, i9, i9
                ternary_op(m_regs[13 + arg1], m_memory[m_PC + 1], m_memory[m_PC + 2]);
                m_PC += 3;
            }
            else
            {
                // GXY - TOP r9, r9, i9
                ternary_op(m_regs[13 + arg1], m_regs[13 + arg2], m_memory[m_PC + 1]);
                m_PC += 2;
            }
            break;
        case opcodes::UNUSED1:
            // F - UNUSED
            ++m_PC;
            break;
        case opcodes::SAVE_LONG:
            // E - SAVE r18, r18/i18
            if (arg2 == 0)
            {
                // EX0 - SAVE r18, i18
                save(m_regs[13 + arg1], m_regs[13 - arg1], m_memory[m_PC + 1], m_memory[m_PC + 2]);
                m_PC += 3;
            }
            else
            {
                // EXY - SAVE r18, r18
                save(m_regs[13 + arg1], m_regs[13 - arg1], m_regs[13 + arg2], m_regs[13 - arg2]);
                ++m_PC;
            }
            break;
        case opcodes::SAVE_SHORT:
            // D - SAVE r9, r18/i18
            if (arg2 == 0)
            {
                // DX0 - SAVE r9, i18
                save(m_regs[13 + arg1], m_memory[m_PC + 1], m_memory[m_PC + 2]);
                m_PC += 3;
            }
            else
            {
                // DXY - SAVE r9, r18
                save(m_regs[13 + arg1], m_regs[13 + arg2], m_regs[13 - arg2]);
                ++m_PC;
            }
            break;
        case opcodes::CMP_LONG:
            // C - CMP r18, r18/i18
            if (arg2 == 0)
            {
                // CX0 - CMP r18, i18
                compare(m_regs[13 + arg1], m_regs[13 - arg1], m_memory[m_PC + 1], m_memory[m_PC + 2]);
                m_PC += 3;
            }
            else
            {
                // CXY - CMP r18, r18
                compare(m_regs[13 + arg1], m_regs[13 - arg1], m_regs[13 + arg2], m_regs[13 - arg2]);
                ++m_PC;
            }
            break;
        case opcodes::SUB_WITH_CARRY:
            // B - SBC r9, r9/i9
            if (arg2 == 0)
            {
                // BX0 - SBC r9, i9
                sub_with_carry(m_regs[13 + arg1], m_memory[m_PC + 1]);
                m_PC += 2;
            }
            else
            {
                // BXY - SBC r9, r9
                sub_with_carry(m_regs[13 + arg1], m_regs[13 + arg2]);
                ++m_PC;
            }
            break;
        case opcodes::SUB:
            // A - SUB r9, r9/i9
            if (arg2 == 0)
            {
                // AX0 - SUB r9, i9
                sub(m_regs[13 + arg1], m_memory[m_PC + 1]);
                m_PC += 2;
            }
            else
            {
                // AXY - SUB r9, r9
                sub(m_regs[13 + arg1], m_regs[13 + arg2]);
                ++m_PC;
            }
            break;
        case opcodes::MISC:
            // 0 - MISC
            switch (arg1)
            {
                case opcodes::POP_AND_JUMP:
                    // 0JX - PJP.COND
                    switch (arg2)
                    {
                        case opcodes::cond::KNN:
                            // PJP.KNN
                            pop_and_jump(STACK_FLAG != -1);
                            break;
                        case opcodes::cond::KNZ:
                            // PJP.KNZ
                            pop_and_jump(STACK_FLAG != 0);
                            break;
                        case opcodes::cond::KNP:
                            // PJP.KNP
                            pop_and_jump(STACK_FLAG != 1);
                            break;
                        case opcodes::cond::KN:
                            // PJP.KN
                            pop_and_jump(STACK_FLAG == -1);
                            break;
                        case opcodes::cond::KZ:
                            // PJP.KZ
                            pop_and_jump(STACK_FLAG == 0);
                            break;
                        case opcodes::cond::KP:
                            // PJP.KP
                            pop_and_jump(STACK_FLAG == 1);
                            break;
                        case opcodes::cond::NN:
                            // PJP.NN
                            pop_and_jump(SIGN_FLAG != -1);
                            break;
                        case opcodes::cond::NZ:
                            // PJP.NZ
                            pop_and_jump(SIGN_FLAG != 0);
                            break;
                        case opcodes::cond::NP:
                            // PJP.NP
                            pop_and_jump(SIGN_FLAG != 1);
                            break;
                        case opcodes::cond::NONE:
                            // PJP
                            pop_and_jump(true);
                            break;
                        case opcodes::cond::N:
                            // PJP.N
                            pop_and_jump(SIGN_FLAG == -1);
                            break;
                        case opcodes::cond::Z:
                            // PJP.Z
                            pop_and_jump(SIGN_FLAG == 0);
                            break;
                        case opcodes::cond::P:
                            // PJP.P
                            pop_and_jump(SIGN_FLAG == 1);
                            break;
                        case opcodes::cond::CNN:
                            // PJP.CNN
                            pop_and_jump(CARRY_FLAG != -1);
                            break;
                        case opcodes::cond::CNZ:
                            // PJP.CNZ
                            pop_and_jump(CARRY_FLAG != 0);
                            break;
                        case opcodes::cond::CNP:
                            // PJP.CNP
                            pop_and_jump(CARRY_FLAG != 1);
                            break;
                        case opcodes::cond::CN:
                            // PJP.CN
                            pop_and_jump(CARRY_FLAG == -1);
                            break;
                        case opcodes::cond::CZ:
                            // PJP.CZ
                            pop_and_jump(CARRY_FLAG == 0);
                            break;
                        case opcodes::cond::CP:
                            // PJP.CP
                            pop_and_jump(CARRY_FLAG == 1);
                            break;
                        default:
                            // all others default to unconditional jump
                            pop_and_jump(true);
                            break;
                    }
                    break;
                case opcodes::RETURN_FROM_INTERRUPT:
                    // 0IX - RFI.COND
                    switch (arg2)
                    {
                        case opcodes::cond::KNN:
                            // RFI.KNN
                            return_from_interrupt(STACK_FLAG != -1);
                            break;
                        case opcodes::cond::KNZ:
                            // RFI.KNZ
                            return_from_interrupt(STACK_FLAG != 0);
                            break;
                        case opcodes::cond::KNP:
                            // RFI.KNP
                            return_from_interrupt(STACK_FLAG != 1);
                            break;
                        case opcodes::cond::KN:
                            // RFI.KN
                            return_from_interrupt(STACK_FLAG == -1);
                            break;
                        case opcodes::cond::KZ:
                            // RFI.KZ
                            return_from_interrupt(STACK_FLAG == 0);
                            break;
                        case opcodes::cond::KP:
                            // RFI.KP
                            return_from_interrupt(STACK_FLAG == 1);
                            break;
                        case opcodes::cond::NN:
                            // RFI.NN
                            return_from_interrupt(SIGN_FLAG != -1);
                            break;
                        case opcodes::cond::NZ:
                            // RFI.NZ
                            return_from_interrupt(SIGN_FLAG != 0);
                            break;
                        case opcodes::cond::NP:
                            // RFI.NP
                            return_from_interrupt(SIGN_FLAG != 1);
                            break;
                        case opcodes::cond::NONE:
                            // RFI
                            return_from_interrupt(true);
                            break;
                        case opcodes::cond::N:
                            // RFI.N
                            return_from_interrupt(SIGN_FLAG == -1);
                            break;
                        case opcodes::cond::Z:
                            // RFI.Z
                            return_from_interrupt(SIGN_FLAG == 0);
                            break;
                        case opcodes::cond::P:
                            // RFI.P
                            return_from_interrupt(SIGN_FLAG == 1);
                            break;
                        case opcodes::cond::CNN:
                            // RFI.CNN
                            return_from_interrupt(CARRY_FLAG != -1);
                            break;
                        case opcodes::cond::CNZ:
                            // RFI.CNZ
                            return_from_interrupt(CARRY_FLAG != 0);
                            break;
                        case opcodes::cond::CNP:
                            // RFI.CNP
                            return_from_interrupt(CARRY_FLAG != 1);
                            break;
                        case opcodes::cond::CN:
                            // RFI.CN
                            return_from_interrupt(CARRY_FLAG == -1);
                            break;
                        case opcodes::cond::CZ:
                            // RFI.CZ
                            return_from_interrupt(CARRY_FLAG == 0);
                            break;
                        case opcodes::cond::CP:
                            // RFI.CP
                            return_from_interrupt(CARRY_FLAG == 1);
                            break;
                        default:
                            // all others default to unconditional jump
                            return_from_interrupt(true);
                            break;
                    }
                    break;
                case opcodes::PRI:
                    // 0FX - PRI i3
                    set_priority_flag(arg2);
                    ++m_PC;
                    break;
                case 0:
                    // 00 - set CPU state
                    switch (arg2)
                    {
                        case opcodes::POP_FLAGS:
                            // 00F - PPF
                            pop_flags();
                            break;
                        case opcodes::SLEEP:
                            // 00D - SLEEP
                            sleep();
                            break;
                        case opcodes::HALT:
                            // 000 - HALT
                            halt();
                            break;
                        case opcodes::NOP:
                            // 00a - NOP
                            break;
                        case opcodes::DEBUG:
                            // 00d - DEBUG
                            debug();
                            break;
                        case opcodes::PUSH_FLAGS:
                            // 00f - PHF
                            push_flags();
                            break;
                        default:
                            bad_opcode();
                            break;
                    }
                    ++m_PC;
                    break;
                case 6:
                    switch (arg2)
                    {
                        case opcodes::SKN:
                            // 0fD - SKN
                            set_stack_flag(-1);
                            break;
                        case opcodes::SKZ:
                            // 0fC - SKZ
                            set_stack_flag(0);
                            break;
                        case opcodes::SKP:
                            // 0fB - SKP
                            set_stack_flag(1);
                            break;
                        case opcodes::SSN:
                            // 0fA - SSN
                            set_sign_flag(-1);
                            break;
                        case opcodes::SSZ:
                            // 0f0 - SSZ
                            set_sign_flag(0);
                            break;
                        case opcodes::SSP:
                            // 0fa - SSP
                            set_sign_flag(1);
                            break;
                        case opcodes::SCN:
                            // 0fb - SCN
                            set_carry_flag(-1);
                            break;
                        case opcodes::SCZ:
                            // 0fc - SCZ
                            set_carry_flag(0);
                            break;
                        case opcodes::SCP:
                            // 0fd - SCP
                            set_carry_flag(1);
                            break;
                        default:
                            bad_opcode();
                            break;
                    }
                    ++m_PC;
                    break;
                case opcodes::TERNARY_JUMP:
                    // 0jX - TJMP r18/i18/*, r18/i18/*, r18/i18/*
                    ternary_jump(arg2);
                    break;
                case opcodes::TOP_THREE_REG:
                    // 0m0 XYZ - TOP r9, r9, r9
                    {
                        std::array<int, 3> regs = m_memory[m_PC + 1].get_trifles();
                        ternary_op(m_regs[regs[2] + 13], m_regs[regs[1] + 13], m_regs[regs[0] + 13]);
                    }
                    m_PC += 2;
                    break;
                default:
                    bad_opcode();
                    break;
            }
            break;
        case opcodes::ADD:
            // a - ADD r9, r9/i9
            if (arg2 == 0)
            {
                // aX0 - ADD r9, i9
                add(m_regs[13 + arg1], m_memory[m_PC + 1]);
                m_PC += 2;
            }
            else
            {
                // aXY - ADD r9, r9
                add(m_regs[13 + arg1], m_regs[13 + arg2]);
                ++m_PC;
            }
            break;
        case opcodes::ADD_WITH_CARRY:
            // b - ADC r9, r9/i9
            if (arg2 == 0)
            {
                // bX0 - ADC r9, i9
                add_with_carry(m_regs[13 + arg1], m_memory[m_PC + 1]);
                m_PC += 2;
            }
            else
            {
                // bXY - ADC r9, r9
                add_with_carry(m_regs[13 + arg1], m_regs[13 + arg2]);
                ++m_PC;
            }
            break;
        case opcodes::CMP_SHORT:
            // c - CMP r9, r9/i9
            if (arg2 == 0)
            {
                // cX0 - CMP r9, i9
                compare(m_regs[13 + arg1], m_memory[m_PC + 1]);
                m_PC += 2;
            }
            else
            {
                // cXY - CMP r9, r9
                compare(m_regs[13 + arg1], m_regs[13 + arg2]);
                ++m_PC;
            }
            break;
        case opcodes::LOAD_SHORT:
            // d - LOAD r9, r18/i18
            if (arg2 == 0)
            {
                // dX0 - LOAD r9, i18
                load(m_regs[13 + arg1], m_memory[m_PC + 1], m_memory[m_PC + 2]);
                m_PC += 3;
            }
            else
            {
                // dXY - LOAD r9, r18
                load(m_regs[13 + arg1], m_regs[13 + arg2], m_regs[13 - arg2]);
                ++m_PC;
            }
            break;
        case opcodes::LOAD_LONG:
            // e - LOAD r18, r18/i18
            if (arg2 == 0)
            {
                // eX0 - LOAD r18, i18
                load(m_regs[13 + arg1], m_regs[13 - arg1], m_memory[m_PC + 1], m_memory[m_PC + 2]);
                m_PC += 3;
            }
            else
            {
                // eXY - LOAD r18, r18
                load(m_regs[13 + arg1], m_regs[13 - arg1], m_regs[13 + arg2], m_regs[13 - arg2]);
                ++m_PC;
            }
            break;
        case opcodes::UNUSED2:
            ++m_PC;
            break;
        case opcodes::TOP_VAR_OP:
            if (arg2 == 0)
            {
                // gX0 - TOP r9, i9, i9
                ternary_op(m_regs[13 + arg1], m_memory[m_PC + 1], m_memory[m_PC + 2]);
                m_PC += 3;
            }
            else
            {
                // gXY - TOP r9, i9, r9
                ternary_op(m_regs[13 + arg1], m_memory[m_PC + 1], m_regs[13 + arg2]);
                m_PC += 2;
            }
            break;
        case opcodes::TRIT_AND:
            // h - AND r9, r9/i9
            if (arg2 == 0)
            {
                // hX0 - AND r9, i9
                trit_and(m_regs[13 + arg1], m_memory[m_PC + 1]);
                m_PC += 2;
            }
            else
            {
                // hXY - AND r9, r9
                trit_and(m_regs[13 + arg1], m_regs[13 + arg2]);
                ++m_PC;
            }
            break;
        case opcodes::TRIT_OR:
            // i - OR r9, r9/i9
            if (arg2 == 0)
            {
                // iX0 - OR r9, i9
                trit_or(m_regs[13 + arg1], m_memory[m_PC + 1]);
                m_PC += 2;
            }
            else
            {
                // iXY - OR r9, r9
                trit_or(m_regs[13 + arg1], m_regs[13 + arg2]);
                ++m_PC;
            }
            break;
        case opcodes::JUMP:
            // j - JMP.COND r18/i18
            if (arg2 == 0)
            {
                // jX0 - JMP.COND i18
                switch (arg1)
                {
                    case opcodes::cond::KNN:
                        // JMP.KNN i18
                        jump(STACK_FLAG != -1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::KNZ:
                        // JMP.KNZ i18
                        jump(STACK_FLAG != 0, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::KNP:
                        // JMP.KNP i18
                        jump(STACK_FLAG != 1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::KN:
                        // JMP.KN i18
                        jump(STACK_FLAG == -1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::KZ:
                        // JMP.KZ i18
                        jump(STACK_FLAG == 0, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::KP:
                        // JMP.KP i18
                        jump(STACK_FLAG == 1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::NN:
                        // JMP.NN i18
                        jump(SIGN_FLAG != -1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::NZ:
                        // JMP.NZ i18
                        jump(SIGN_FLAG != 0, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::NP:
                        // JMP.NP i18
                        jump(SIGN_FLAG != 1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::NONE:
                        // JMP i18
                        jump(true, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::N:
                        // JMP.N i18
                        jump(SIGN_FLAG == -1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::Z:
                        // JMP.Z i18
                        jump(SIGN_FLAG == 0, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::P:
                        // JMP.P i18
                        jump(SIGN_FLAG == 1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::CNN:
                        // JMP.CNN i18
                        jump(CARRY_FLAG != -1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::CNZ:
                        // JMP.CNZ i18
                        jump(CARRY_FLAG != 0, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::CNP:
                        // JMP.CNP i18
                        jump(CARRY_FLAG != 1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::CN:
                        // JMP.CN i18
                        jump(CARRY_FLAG == -1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::CZ:
                        // JMP.CZ i18
                        jump(CARRY_FLAG == 0, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    case opcodes::cond::CP:
                        // JMP.CP i18
                        jump(CARRY_FLAG == 1, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                    default:
                        // all others default to unconditional jump
                        jump(true, m_memory[m_PC + 1], m_memory[m_PC + 2], 3);
                        break;
                }
            }
            else
            {
                // jXY - JMP.COND r18
                switch (arg1)
                {
                    case opcodes::cond::KNN:
                        // JMP.KNN r18
                        jump(STACK_FLAG != -1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::KNZ:
                        // JMP.KNZ r18
                        jump(STACK_FLAG != 0, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::KNP:
                        // JMP.KNP r18
                        jump(STACK_FLAG != 1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::KN:
                        // JMP.KN r18
                        jump(STACK_FLAG == -1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::KZ:
                        // JMP.KZ r18
                        jump(STACK_FLAG == 0, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::KP:
                        // JMP.KP r18
                        jump(STACK_FLAG == 1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::NN:
                        // JMP.NN r18
                        jump(SIGN_FLAG != -1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::NZ:
                        // JMP.NZ r18
                        jump(SIGN_FLAG != 0, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::NP:
                        // JMP.NP r18
                        jump(SIGN_FLAG != 1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::NONE:
                        // JMP r18
                        jump(true, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::N:
                        // JMP.N r18
                        jump(SIGN_FLAG == -1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::Z:
                        // JMP.Z r18
                        jump(SIGN_FLAG == 0, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::P:
                        // JMP.P r18
                        jump(SIGN_FLAG == 1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::CNN:
                        // JMP.CNN r18
                        jump(CARRY_FLAG != -1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::CNZ:
                        // JMP.CNZ r18
                        jump(CARRY_FLAG != 0, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::CNP:
                        // JMP.CNP r18
                        jump(CARRY_FLAG != 1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::CN:
                        // JMP.CN r18
                        jump(CARRY_FLAG == -1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::CZ:
                        // JMP.CZ r18
                        jump(CARRY_FLAG == 0, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    case opcodes::cond::CP:
                        // JMP.CP r18
                        jump(CARRY_FLAG == 1, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                    default:
                        // all others default to unconditional jump
                        jump(true, m_regs[13 + arg2], m_regs[13 - arg2], 1);
                        break;
                }
            }
            break;
        case opcodes::TRIT_MUL:
            // k - TMUL r9, r9/i9
            if (arg2 == 0)
            {
                // kX0 - TMUL r9, i9
                trit_mult(m_regs[13 + arg1], m_memory[m_PC + 1]);
                m_PC += 2;
            }
            else
            {
                // kXY - TMUL r9, r9
                trit_mult(m_regs[13 + arg1], m_regs[13 + arg2]);
                ++m_PC;
            }
            break;
        case opcodes::SET_SHORT:
            // l - SET r9, r9/i9
            if (arg2 == 0)
            {
                // lX0 - SET r9, i9
                set(m_regs[13 + arg1], m_memory[m_PC + 1]);
                m_PC += 2;
            }
            else
            {
                // lXY - TMUL r9, r9
                set(m_regs[13 + arg1], m_regs[13 + arg2]);
                ++m_PC;
            }
            break;
        case opcodes::MISC_SHORT:
            // m - misc one 9-trit arg instructions
            switch (arg1)
            {
                case opcodes::SHR_SHORT:
                    // mLX - SHR r9
                    shift_right(m_regs[13 + arg2]);
                    ++m_PC;
                    break;
                case opcodes::POP_SHORT:
                    // mKX - POP r9
                    pop(m_regs[13 + arg2]);
                    ++m_PC;
                    break;
                case opcodes::PEEK_SHORT:
                    // mJX - PEEK r9
                    peek(m_regs[13 + arg2]);
                    ++m_PC;
                    break;
                case opcodes::SET_FLAGS:
                    // mFX - SFL r9/i9
                    if (arg2 == 0)
                    {
                        set_flags(m_memory[m_PC + 1]);
                        m_PC += 2;
                    }
                    else
                    {
                        set_flags(m_regs[13 + arg2]);
                        ++m_PC;
                    }
                    break;
                case opcodes::NOT_SHORT:
                    // mCX - NOT r9
                    trit_not(m_regs[13 + arg2]);
                    ++m_PC;
                    break;
                case opcodes::PREV_SHORT:
                    // mBX - PREV r9
                    prev(m_regs[13 + arg2]);
                    ++m_PC;
                    break;
                case opcodes::DEC_SHORT:
                    // mAX - DEC r9
                    dec(m_regs[13 + arg2]);
                    ++m_PC;
                    break;
                case opcodes::ZERO_SHORT:
                    // m0X - ZERO r9
                    zero(m_regs[13 + arg2]);
                    ++m_PC;
                    break;
                case opcodes::INC_SHORT:
                    // maX - INC r9
                    inc(m_regs[13 + arg2]);
                    ++m_PC;
                    break;
                case opcodes::NEXT_SHORT:
                    // mbX - NEXT r9
                    next(m_regs[13 + arg2]);
                    ++m_PC;
                    break;
                case opcodes::CPZ_SHORT:
                    // mcX - CPZ r9
                    compare_with_zero(m_regs[13 + arg2]);
                    ++m_PC;
                    break;
                case opcodes::GET_FLAGS:
                    // mfX - GFL r9
                    get_flags(m_regs[13 + arg2]);
                    ++m_PC;
                    break;
                case opcodes::BRK:
                    // miX - BRK r9/i9
                    if (arg2 == 0)
                    {
                        // 0i0 - BRK i9
                        cpu_interrupt(m_memory[m_PC + 1]);
                        m_PC += 2;
                    }
                    else
                    {
                        // 0iX - BRK r9
                        cpu_interrupt(m_regs[13 + arg2]);
                        ++m_PC;
                    }
                    break;
                case opcodes::PUSH_SHORT:
                    // mkX - PUSH r9/i9
                    if (arg2 == 0)
                    {
                        push(m_memory[m_PC + 1]);
                        m_PC += 2;
                    }
                    else
                    {
                        push(m_regs[13 + arg2]);
                        ++m_PC;
                    }
                    break;
                case opcodes::SHL_SHORT:
                    // mlX - SHL r9
                    shift_left(m_regs[13 + arg2]);
                    ++m_PC;
                    break;
                default:
                    bad_opcode();
                    break;
            }
            break;
        default:
            bad_opcode();
            break;
    }

    ++m_total_cycle_count;
}
}