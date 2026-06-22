#include "common/constants.h"
#include "common/t9.h"
#include "common/util.hpp"
#include "trike/CPU.h"

#include <cassert>

namespace trike
{

void CPU::shift_left(t9& reg_low, t9& reg_high)
{
    t9::trit_shift(reg_low, reg_high, 1);
}

void CPU::shift_right(t9& reg_low, t9& reg_high)
{
    t9::trit_shift(reg_low, reg_high, -1);
}

void CPU::push(t9 arg_low, t9 arg_high)
{
    push(arg_low);
    push(arg_high);
}

void CPU::pop(t9& reg_low, t9& reg_high)
{
    pop(reg_high);
    pop(reg_low);
}

void CPU::peek(t9& reg_low, t9& reg_high)
{
    // make a copy of the stack pointer
    m_temp_reg = m_SP_low;

    // decrement the copy; we ignore underflow for a peek
    --m_temp_reg;

    reg_high = m_memory[util::trytes_to_int_addr(m_temp_reg, m_SP_high)];

    // decrement copy again
    --m_temp_reg;
    reg_low = m_memory[util::trytes_to_int_addr(m_temp_reg, m_SP_high)];
}

void CPU::inc(t9& reg_low, t9& reg_high)
{
    ++reg_low;
    if (reg_low.get_value() == -9841)
    {
        // overflow
        ++reg_high;
    }

    SIGN_FLAG = util::get_sign(reg_low, reg_high);
}

void CPU::dec(t9& reg_low, t9& reg_high)
{
    --reg_low;
    if (reg_low.get_value() == 9841)
    {
        // underflow
        --reg_high;
    }

    SIGN_FLAG = util::get_sign(reg_low, reg_high);
}

void CPU::next(t9& reg_low, t9& reg_high)
{
    ++reg_low;
    if (reg_low.get_value() == -9841)
    {
        ++reg_high;
    }

    ++reg_low;
    if (reg_low.get_value() == -9841)
    {
        ++reg_high;
    }

    SIGN_FLAG = util::get_sign(reg_low, reg_high);
}

void CPU::prev(t9& reg_low, t9& reg_high)
{
    --reg_low;
    if (reg_low.get_value() == 9841)
    {
        --reg_high;
    }

    --reg_low;
    if (reg_low.get_value() == 9841)
    {
        --reg_high;
    }

    SIGN_FLAG = util::get_sign(reg_low, reg_high);
}

void CPU::compare_with_zero(t9 reg_low, t9 reg_high)
{
    SIGN_FLAG = util::get_sign(reg_low, reg_high);
}

void CPU::get_stack_ptr(t9& reg_low, t9& reg_high)
{
    reg_low = m_SP_low;
    reg_high = m_SP_high;
}

void CPU::set_stack_ptr(t9 arg_low, t9 arg_high)
{
    m_SP_low = arg_low;
    m_SP_high = arg_high;

    // clear stack flag
    STACK_FLAG = 0;
}

void CPU::get_program_counter(t9& reg_low, t9& reg_high)
{
    std::array<t9, 2> pc_trytes = util::int_to_trytes(m_PC);
    reg_low = pc_trytes[0];
    reg_high = pc_trytes[1];
}

void CPU::trit_not(t9& reg_low, t9& reg_high)
{
    reg_low.flip();
    reg_high.flip();
    util::get_sign(reg_low, reg_high);
}

void CPU::zero(t9& reg_low, t9& reg_high)
{
    reg_low.zero();
    reg_high.zero();
}

void CPU::set(t9& reg_low, t9& reg_high, t9 arg_low, t9 arg_high)
{
    reg_low = arg_low;
    reg_high = arg_high;
}

void CPU::trit_add(t9& reg, t9 arg)
{
    m_temp_reg = t9(-2, 8, -6); // $FhB encodes trit add operation
    t9::ternary_op(reg, arg, m_temp_reg);
    SIGN_FLAG = reg.get_sign();
}

void CPU::jump_and_push(bool cond, t9 dest_low, t9 dest_high, int op_length)
{
    if (cond)
    {
        // push return address
        std::array<t9, 2> pc_trytes = util::int_to_trytes(m_PC + op_length);
        push(pc_trytes[0], pc_trytes[1]);
        m_PC = util::trytes_to_int_addr(dest_low, dest_high);
    }
    else
    {
        m_PC += op_length;
    }
}

void CPU::trit_nor(t9& reg, t9 arg)
{
    m_temp_reg = t9(-8, -9, -13); // $MIH encodes trit nor operation
    t9::ternary_op(reg, arg, m_temp_reg);
    SIGN_FLAG = reg.get_sign();
}

void CPU::trit_nand(t9& reg, t9 arg)
{
    m_temp_reg = t9(13, 1, -8); // $Ham encodes trit nand operation
    t9::ternary_op(reg, arg, m_temp_reg);
    SIGN_FLAG = reg.get_sign();
}

void CPU::ternary_op(t9& reg, t9 arg, t9 op)
{
    t9::ternary_op(reg, arg, op);
    SIGN_FLAG = reg.get_sign();
}

void CPU::save(t9 reg_low, t9 reg_high, t9 addr_low, t9 addr_high)
{
    int addr_int = util::trytes_to_int_addr(addr_low, addr_high);
    m_memory[addr_int] = reg_low;
    // possible write out-of-bounds here
    m_memory[addr_int + 1] = reg_high;
}

void CPU::save(t9 reg, t9 addr_low, t9 addr_high)
{
    int addr_int = util::trytes_to_int_addr(addr_low, addr_high);
    m_memory[addr_int] = reg;
}

void CPU::compare(t9 reg_low, t9 reg_high, t9 arg_low, t9 arg_high)
{
    int reg_int = util::trytes_to_int(reg_low, reg_high);
    int arg_int = util::trytes_to_int(arg_low, arg_high);

    if (reg_int < arg_int)
    {
        SIGN_FLAG = -1;
    }
    else if (reg_int > arg_int)
    {
        SIGN_FLAG = 1;
    }
    else
    {
        SIGN_FLAG = 0;
    }
}

void CPU::sub_with_carry(t9& reg, t9 arg)
{
    int8_t carry = static_cast<int8_t>(CARRY_FLAG);
    t9::add_with_carry(reg, -arg, carry);
    SIGN_FLAG = reg.get_sign();
    CARRY_FLAG = carry;
}

void CPU::sub(t9& reg, t9 arg)
{
    reg -= arg;
    SIGN_FLAG = reg.get_sign();
}

void CPU::halt()
{
    m_prev_state = m_state;
    m_state = State::CRASH;
    m_error_code = ErrorCode::HALT;
}

void CPU::sleep()
{
    if (m_state == State::RUNNING)
    {
        m_prev_state = m_state;
        m_state = State::SLEEP;
    }
}

void CPU::debug()
{
    m_prev_state = m_state;
    m_state = State::DEBUG;
}

void CPU::ternary_jump(int type)
{
    // fill in destination addresses depending on value of 3-trit type
    int dest_neg = 0;
    int dest_zero = 0;
    int dest_pos = 0;
    std::array<int, 3> reg_codes = m_memory[m_PC + 1].get_trifles();
    switch (type)
    {
        case -13:
            // --- : TJP i18, i18, i18
            dest_neg = util::trytes_to_int_addr(m_memory[m_PC + 1], m_memory[m_PC + 2]);
            dest_zero = util::trytes_to_int_addr(m_memory[m_PC + 3], m_memory[m_PC + 4]);
            dest_pos = util::trytes_to_int_addr(m_memory[m_PC + 5], m_memory[m_PC + 6]);
            break;
        case -12:
            // --0 : TJP i18, i18, *
            dest_neg = util::trytes_to_int_addr(m_memory[m_PC + 1], m_memory[m_PC + 2]);
            dest_zero = util::trytes_to_int_addr(m_memory[m_PC + 3], m_memory[m_PC + 4]);
            dest_pos = m_PC + 5;
            break;
        case -11:
            // --+ : TJP i18, i18, r18
            dest_neg = util::trytes_to_int_addr(m_memory[m_PC + 2], m_memory[m_PC + 3]);
            dest_zero = util::trytes_to_int_addr(m_memory[m_PC + 4], m_memory[m_PC + 5]);
            dest_pos = util::trytes_to_int_addr(m_regs[13 + reg_codes[2]], m_regs[13 - reg_codes[2]]);
            break;
        case -10:
            // -0- : TJP i18, *, i18
            dest_neg = util::trytes_to_int_addr(m_memory[m_PC + 1], m_memory[m_PC + 2]);
            dest_zero = m_PC + 5;
            dest_pos = util::trytes_to_int_addr(m_memory[m_PC + 3], m_memory[m_PC + 4]);
            break;
        case -9:
            // -00 : TJP i18, *, *
            dest_neg = util::trytes_to_int_addr(m_memory[m_PC + 1], m_memory[m_PC + 2]);
            dest_zero = m_PC + 3;
            dest_pos = m_PC + 3;
            break;
        case -8:
            // -0+ : TJP i18, *, r18
            dest_neg = util::trytes_to_int_addr(m_memory[m_PC + 2], m_memory[m_PC + 3]);
            dest_zero = m_PC + 4;
            dest_pos = util::trytes_to_int_addr(m_regs[13 + reg_codes[0]], m_regs[13 - reg_codes[0]]);
            break;
        case -7:
            // -+- : TJP i18, r18, i18
            dest_neg = util::trytes_to_int_addr(m_memory[m_PC + 2], m_memory[m_PC + 3]);
            dest_zero = util::trytes_to_int_addr(m_regs[13 + reg_codes[1]], m_regs[13 - reg_codes[1]]);
            dest_pos = util::trytes_to_int_addr(m_memory[m_PC + 4], m_memory[m_PC + 5]);
            break;
        case -6:
            // -+0 : TJP i18, r18, *
            dest_neg = util::trytes_to_int_addr(m_memory[m_PC + 2], m_memory[m_PC + 3]);
            dest_zero = util::trytes_to_int_addr(m_regs[13 + reg_codes[1]], m_regs[13 - reg_codes[1]]);
            dest_pos = m_PC + 4;
            break;
        case -5:
            // -++ : TJMP i18, r18, r18
            dest_neg = util::trytes_to_int_addr(m_memory[m_PC + 2], m_memory[m_PC + 3]);
            dest_zero = util::trytes_to_int_addr(m_regs[13 + reg_codes[1]], m_regs[13 - reg_codes[1]]);
            dest_pos = util::trytes_to_int_addr(m_regs[13 + reg_codes[0]], m_regs[13 - reg_codes[0]]);
            break;
        case -4:
            // 0-- : TJMP *, i18, i18
            dest_neg = m_PC + 5;
            dest_zero = util::trytes_to_int_addr(m_memory[m_PC + 1], m_memory[m_PC + 2]);
            dest_pos = util::trytes_to_int_addr(m_memory[m_PC + 3], m_memory[m_PC + 4]);
            break;
        case -3:
            // 0-0 : TJMP *, i18, *
            dest_neg = m_PC + 3;
            dest_zero = util::trytes_to_int_addr(m_memory[m_PC + 1], m_memory[m_PC + 2]);
            dest_pos = m_PC + 3;
            break;
        case -2:
            // 0-+ : TJMP *, i18, r18
            dest_neg = m_PC + 4;
            dest_zero = util::trytes_to_int_addr(m_memory[m_PC + 2], m_memory[m_PC + 3]);
            dest_pos = util::trytes_to_int_addr(m_regs[13 + reg_codes[0]], m_regs[13 - reg_codes[0]]);
            break;
        case -1:
            // 00- : TJMP *, *, i18
            dest_neg = m_PC + 3;
            dest_zero = m_PC + 3;
            dest_pos = util::trytes_to_int_addr(m_memory[m_PC + 1], m_memory[m_PC + 2]);
            break;
        case 0:
            // 000 : TJMP *, *, *
            dest_neg = m_PC + 1;
            dest_zero = m_PC + 1;
            dest_pos = m_PC + 1;
            break;
        case 1:
            // 00+ : TJMP *, *, r18
            dest_neg = m_PC + 2;
            dest_zero = m_PC + 2;
            dest_pos = util::trytes_to_int_addr(m_regs[13 + reg_codes[0]], m_regs[13 - reg_codes[0]]);
            break;
        case 2:
            // 0+- : TJMP *, r18, i18
            dest_neg = m_PC + 4;
            dest_zero = util::trytes_to_int_addr(m_regs[13 + reg_codes[1]], m_regs[13 - reg_codes[1]]);
            dest_pos = util::trytes_to_int_addr(m_memory[m_PC + 2], m_memory[m_PC + 3]);
            break;
        case 3:
            // 0+0 : TJMP *, r18, *
            dest_neg = m_PC + 2;
            dest_zero = util::trytes_to_int_addr(m_regs[13 + reg_codes[1]], m_regs[13 - reg_codes[1]]);
            dest_pos = m_PC + 2;
            break;
        case 4:
            // 0++ : TJMP *, r18, r18
            dest_neg = m_PC + 2;
            dest_zero = util::trytes_to_int_addr(m_regs[13 + reg_codes[1]], m_regs[13 - reg_codes[1]]);
            dest_pos = util::trytes_to_int_addr(m_regs[13 + reg_codes[0]], m_regs[13 - reg_codes[0]]);
            break;
        case 5:
            // +-- : TJMP r18, i18, i18
            dest_neg = util::trytes_to_int_addr(m_regs[13 + reg_codes[2]], m_regs[13 - reg_codes[2]]);
            dest_zero = util::trytes_to_int_addr(m_memory[m_PC + 2], m_memory[m_PC + 3]);
            dest_pos = util::trytes_to_int_addr(m_memory[m_PC + 4], m_memory[m_PC + 5]);
            break;
        case 6:
            // +-0 : TJMP r18, i18, *
            dest_neg = util::trytes_to_int_addr(m_regs[13 + reg_codes[2]], m_regs[13 - reg_codes[2]]);
            dest_zero = util::trytes_to_int_addr(m_memory[m_PC + 2], m_memory[m_PC + 3]);
            dest_pos = m_PC + 4;
            break;
        case 7:
            // +-+ : TJMP r18, i18, r18
            dest_neg = util::trytes_to_int_addr(m_regs[13 + reg_codes[2]], m_regs[13 - reg_codes[2]]);
            dest_zero = util::trytes_to_int_addr(m_memory[m_PC + 2], m_memory[m_PC + 3]);
            dest_pos = util::trytes_to_int_addr(m_regs[13 + reg_codes[0]], m_regs[13 - reg_codes[0]]);
            break;
        case 8:
            // +0- : TJMP r18, *, i18
            dest_neg = util::trytes_to_int_addr(m_regs[13 + reg_codes[2]], m_regs[13 - reg_codes[2]]);
            dest_zero = m_PC + 4;
            dest_pos = util::trytes_to_int_addr(m_memory[m_PC + 2], m_memory[m_PC + 3]);
            break;
        case 9:
            // +00 : TJMP r18, *, *
            dest_neg = util::trytes_to_int_addr(m_regs[13 + reg_codes[2]], m_regs[13 - reg_codes[2]]);
            dest_zero = m_PC + 2;
            dest_pos = m_PC + 2;
            break;
        case 10:
            // +0+ : TJMP r18, *, r18
            dest_neg = util::trytes_to_int_addr(m_regs[13 + reg_codes[2]], m_regs[13 - reg_codes[2]]);
            dest_zero = m_PC + 2;
            dest_pos = util::trytes_to_int_addr(m_regs[13 + reg_codes[0]], m_regs[13 - reg_codes[0]]);
            break;
        case 11:
            // ++- : TJMP r18, r18, i18
            dest_neg = util::trytes_to_int_addr(m_regs[13 + reg_codes[2]], m_regs[13 - reg_codes[2]]);
            dest_zero = util::trytes_to_int_addr(m_regs[13 + reg_codes[1]], m_regs[13 - reg_codes[1]]);
            dest_pos = util::trytes_to_int_addr(m_memory[m_PC + 2], m_memory[m_PC + 3]);
            break;
        case 12:
            // ++0 : TJMP r18, r18, *
            dest_neg = util::trytes_to_int_addr(m_regs[13 + reg_codes[2]], m_regs[13 - reg_codes[2]]);
            dest_zero = util::trytes_to_int_addr(m_regs[13 + reg_codes[1]], m_regs[13 - reg_codes[1]]);
            dest_pos = m_PC + 2;
            break;
        case 13:
            // +++ : TJMP r18, r18, r18
            dest_neg = util::trytes_to_int_addr(m_regs[13 + reg_codes[2]], m_regs[13 - reg_codes[2]]);
            dest_zero = util::trytes_to_int_addr(m_regs[13 + reg_codes[1]], m_regs[13 - reg_codes[1]]);
            dest_pos = util::trytes_to_int_addr(m_regs[13 + reg_codes[0]], m_regs[13 - reg_codes[0]]);
            break;
        default:
            // this should never happen - just don't jump at all in this case
            assert(false);
            dest_neg = m_PC + 1;
            dest_zero = m_PC + 1;
            dest_pos = m_PC + 1;
            break;
    }

    // do ternary jump
    if (SIGN_FLAG == -1)
    {
        m_PC = dest_neg;
    }
    else if (SIGN_FLAG == 0)
    {
        m_PC = dest_zero;
    }
    else
    {
        m_PC = dest_pos;
    }
}

void CPU::pop_and_jump(bool cond)
{
    if (cond)
    {
        std::array<t9, 2> pc_trytes;
        pop(pc_trytes[0], pc_trytes[1]);
        m_PC = util::trytes_to_int_addr(pc_trytes[0], pc_trytes[1]);
    }
    else
    {
        ++m_PC;
    }
}

void CPU::return_from_interrupt(bool cond)
{
    if (cond)
    {
        // pop PC, then FLAGS
        std::array<t9, 2> pc_trytes;
        pop(pc_trytes[0], pc_trytes[1]);
        m_PC = util::trytes_to_int_addr(pc_trytes[0], pc_trytes[1]);
        pop_flags();
        
        // if all pins are quiet, switch flag off
        m_interrupt_raised = std::any_of(m_interrupt_pins.begin(), 
            m_interrupt_pins.end(), 
            [](InterruptPin const& pin) { 
                return pin.state == constants::Interrupt::INTERRUPT_RAISED; });
    }
    else
    {
        ++m_PC;
    }
}

void CPU::push_flags()
{
    push(t9(static_cast<int8_t>(SIGN_FLAG + 3 * CARRY_FLAG + 9 * STACK_FLAG), 0, PRIORITY));
}

void CPU::pop_flags()
{
    pop(m_temp_reg);
    set_flags(m_temp_reg);
}

void CPU::add(t9& reg, t9 arg)
{
    reg += arg;
    SIGN_FLAG = reg.get_sign();
}

void CPU::add_with_carry(t9& reg, t9 arg)
{
    int8_t carry = static_cast<int8_t>(CARRY_FLAG);
    t9::add_with_carry(reg, arg, carry);
    SIGN_FLAG = reg.get_sign();
    CARRY_FLAG = carry;
}

void CPU::compare(t9 reg, t9 arg)
{
    int reg_int = reg.get_value();
    int arg_int = arg.get_value();

    if (reg_int < arg_int)
    {
        SIGN_FLAG = -1;
    }
    else if (reg_int > arg_int)
    {
        SIGN_FLAG = 1;
    }
    else
    {
        SIGN_FLAG = 0;
    }
}

void CPU::load(t9& reg, t9 addr_low, t9 addr_high)
{
    int addr_int = util::trytes_to_int_addr(addr_low, addr_high);
    reg = m_memory[addr_int];
}

void CPU::load(t9& reg_low, t9& reg_high, t9 addr_low, t9 addr_high)
{
    int addr_int = util::trytes_to_int_addr(addr_low, addr_high);
    reg_low = m_memory[addr_int];
    reg_high = m_memory[addr_int + 1];
}

void CPU::trit_and(t9& reg, t9 arg)
{
    m_temp_reg = t9(-13, -1, 8); // $hAM encodes trit and operation
    t9::ternary_op(reg, arg, m_temp_reg);
    SIGN_FLAG = reg.get_sign();
}

void CPU::trit_or(t9& reg, t9 arg)
{
    m_temp_reg = t9(8, 9, 13); // $mih encodes trit or operation
    t9::ternary_op(reg, arg, m_temp_reg);
    SIGN_FLAG = reg.get_sign();
}

void CPU::jump(bool cond, t9 dest_low, t9 dest_high, int op_length)
{
    if (cond)
    {
        m_PC = util::trytes_to_int_addr(dest_low, dest_high);
    }
    else
    {
        m_PC += op_length;
    }
}

void CPU::trit_mult(t9& reg, t9 arg)
{
    m_temp_reg = t9(-8, 0, 8); // $h0H encodes trit mult operation
    t9::ternary_op(reg, arg, m_temp_reg);
    SIGN_FLAG = reg.get_sign();
}

void CPU::set(t9& reg, t9 arg)
{
    reg = arg;
}

void CPU::shift_left(t9& reg)
{
    reg.trit_shift(1);
}

void CPU::shift_right(t9& reg)
{
    reg.trit_shift(-1);
}

void CPU::push(t9 arg)
{
    m_memory[util::trytes_to_int_addr(m_SP_low, m_SP_high)] = arg;
    STACK_FLAG = inc_sp();
}

void CPU::pop(t9& reg)
{
    STACK_FLAG = dec_sp();
    reg = m_memory[util::trytes_to_int_addr(m_SP_low, m_SP_high)];
}

void CPU::peek(t9& reg)
{
    // make a copy of the stack pointer
    m_temp_reg = m_SP_low;

    // decrement the copy; we ignore underflow for a peek
    --m_temp_reg;

    reg = m_memory[util::trytes_to_int_addr(m_temp_reg, m_SP_high)];
}

void CPU::inc(t9& reg)
{
    ++reg;
    SIGN_FLAG = reg.get_sign();
}

void CPU::dec(t9& reg)
{
    --reg;
    SIGN_FLAG = reg.get_sign();
}

void CPU::next(t9& reg)
{
    ++reg;
    ++reg;
    SIGN_FLAG = reg.get_sign();
}

void CPU::prev(t9& reg)
{
    --reg;
    --reg;
    SIGN_FLAG = reg.get_sign();
}

void CPU::compare_with_zero(t9 reg)
{
    SIGN_FLAG = reg.get_sign();
}

void CPU::get_flags(t9& reg)
{
    reg.set_high(PRIORITY);
    reg.set_mid(0);
    reg.set_low(SIGN_FLAG + 3 * CARRY_FLAG + 9 * STACK_FLAG);
}

void CPU::set_flags(t9 arg)
{
    PRIORITY = arg.get_high();

    std::array<int8_t, 3> low_trits = constants::trit_table[arg.get_low() + 13];
    SIGN_FLAG = low_trits[0];
    CARRY_FLAG = low_trits[1];
    STACK_FLAG = low_trits[2];
}

void CPU::trit_not(t9& reg)
{
    reg.flip();
}

void CPU::zero(t9& reg)
{
    reg.zero();
}

void CPU::cpu_interrupt(t9 arg)
{
    raise_interrupt(arg, constants::Interrupt::Pin::CPU);
}
}