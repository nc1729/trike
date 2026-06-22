#include "common/constants.h"
#include "common/t9.h"
#include "common/util.hpp"
#include "trike/CPU.h"

#include <algorithm>

namespace trike
{

void CPU::tick()
{
    switch (m_state)
    {
        case State::OFF:
        case State::CRASH:
            break;
        case State::RUNNING:
        case State::DEBUG:
            cycle();
            break;
        case State::SLEEP:
            // if CPU is asleep, only handle interrupts
            if (handle_interrupts())
            {
                // we were interrupted - wake up
                m_state = m_prev_state;
            }
            break;
    }
}

void CPU::init()
{
    // zero registers
    for (t9& reg : m_regs)
    {
        reg.zero();
    }

    // reset stack pointer
    m_SP_low = constants::Addr::STACK_START.get_low();
    m_SP_high = constants::Addr::STACK_START.get_high();

    // reset program counter
    m_PC = m_start_addr;

    // reset flags
    SIGN_FLAG = 0;
    CARRY_FLAG = 0;
    STACK_FLAG = 0;
    PRIORITY = constants::Interrupt::Priority::HIGHEST;

    // reset interrupt pins
    for (InterruptPin& pin : m_interrupt_pins)
    {
        pin.state = constants::Interrupt::INTERRUPT_READY;
        pin.data.zero();
    }
    m_interrupt_raised = false;

    // reset CPU state
    m_state = m_start_state;
    m_error_code = ErrorCode::NONE;

    // reset internal cycle count
    m_total_cycle_count = 0;
}

void CPU::reset()
{
    // set reset pin directly
    m_interrupt_pins[constants::Interrupt::Pin::RESET].state = constants::Interrupt::INTERRUPT_RAISED;
}

int CPU::raise_interrupt(t9 const& data, size_t pin_number)
{
    if (pin_number > 17)
    {
        // invalid pin
        return constants::Interrupt::PIN_DISABLED;
    }

    if (m_state == State::OFF || m_state == State::CRASH)
    {
        // if CPU is switched off or has crashed, device shouldn't keep trying
        // to raise interrupt, so pretend interrupt was successfully raised
        return constants::Interrupt::PIN_SUCCESS;
    }

    InterruptPin& pin = m_interrupt_pins[pin_number];

    if (pin.state  == constants::Interrupt::INTERRUPT_DISABLED)
    {
        return constants::Interrupt::PIN_DISABLED;
    }
    else if (pin.state == constants::Interrupt::INTERRUPT_RAISED)
    {
        return constants::Interrupt::PIN_BUSY;
    }

    // if we get here, we can raise an interrupt
    // copy interrupt data to pin and raise pin
    pin.data = data;
    pin.state = constants::Interrupt::INTERRUPT_RAISED;
    m_interrupt_raised = true;

    return constants::Interrupt::PIN_SUCCESS;
}

int CPU::raise_interrupt(int type, int priority, size_t pin_number)
{
    return raise_interrupt(t9(729 * priority + type), pin_number);
}

int CPU::inc_sp()
{
    ++m_SP_low;
    if (m_SP_low.get_value() == -9841 && STACK_FLAG == constants::CPU::STACK_OK) [[unlikely]]
    {
        // stack has overflowed
        return constants::CPU::STACK_OVERFLOW;
    }

    return STACK_FLAG;
}

int CPU::dec_sp()
{
    --m_SP_low;
    if (m_SP_low.get_value() == 9841 && STACK_FLAG == constants::CPU::STACK_OK) [[unlikely]]
    {
        // stack has underflowed
        return constants::CPU::STACK_UNDERFLOW;
    }

    return STACK_FLAG;
}

bool CPU::handle_interrupts()
{
    bool pc_changed = false;

    // CPU::raise_interrupt will set m_interrupt_raised to true if an interrupt is raised successfully,
    // so as a slight optimisation we can check this flag before looping through interrupt pins
    if (!m_interrupt_raised) return false;

    // reset pin is special - if it is raised, immediately reset, regardless of priority
    if (m_interrupt_pins[constants::Interrupt::Pin::RESET].state == constants::Interrupt::INTERRUPT_RAISED)
    {
        init();
        return true;
    }

    // loop through interrupt pins
    // if pin is raised, check if its priority is higher
    // if it is, jump to the interrupt handler given by the interrupt's offset
    for (InterruptPin& pin : m_interrupt_pins)
    {
        if (pin.state == constants::Interrupt::INTERRUPT_RAISED 
            && pin.priority() > PRIORITY)
        {
            // we interrupt this broadcast
            // fetch relevant offset into jump table
            int offset = pin.offset();

            // store flags register on stack
            push_flags();

            // set priority to new priority
            PRIORITY = pin.priority();

            // store program counter on stack
            std::array<t9, 2> pc_trytes = util::int_to_trytes(m_PC);
            push(pc_trytes[0], pc_trytes[1]);

            // jump to interrupt handler
            t9 handler_addr_low = m_memory[constants::Addr::JUMP_TABLE_MID + 2 * offset];
            t9 handler_addr_high = m_memory[constants::Addr::JUMP_TABLE_MID + 2 * offset + 1];
            m_PC = util::trytes_to_int(handler_addr_low, handler_addr_high);
            pc_changed = true;

            // reset pin so it can be used again by other interrupts
            pin.state = constants::Interrupt::INTERRUPT_READY;
        }
    }

    return pc_changed;
}

void CPU::bad_opcode()
{
    m_state = State::CRASH;
    m_error_code = ErrorCode::BAD_OPCODE;
}

}