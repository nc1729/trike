#pragma once

#include <array>

#include "common/Address.h"
#include "common/constants.h"
#include "common/t9.h"
#include "trike/Memory.h"

namespace trike
{

class CPU
{
public:
    // useful information for debugger - all CPU errors should set a useful code
    enum class ErrorCode
    {
        NONE,
        HALT,
        BAD_OPCODE,
        STACK_OVERFLOW,
        STACK_UNDERFLOW
    };

    enum class State
    {
        // CPU is switched off
        OFF,
        // CPU is running in main loop
        RUNNING,
        // CPU is asleep, will be awoken by interrupts of higher priority
        SLEEP,
        // CPU is in debug mode - must be cycled using trike's Debugger
        DEBUG,
        // CPU has crashed - must be reset to begin execution again
        CRASH
    };

    CPU() = delete;
    CPU(Memory& memory) : m_memory{memory} {};
    
	// perform a CPU cycle - handle any interrupts, then perform fetch-decode-execute cycle
    void tick();

    // initialise CPU ready for loop
    void init();

    // send reset interrupt - overrides all other interrupts, resets CPU
    void reset();

    // interrupts
    // external devices can call this function to raise interrupts
    // high 3 trits are interrupt priority, low 6 trits are interrupt number
    // interrupt pin is which pin to set interrupt on (18 pins)
    // interrupts will be handled before next tick
    int raise_interrupt(t9 const& data, size_t pin);
    int raise_interrupt(int type, int priority, size_t pin);

    void set_start_addr(int start_addr) { m_start_addr = start_addr; m_PC = start_addr; }

    void turn_off() { m_state = State::OFF; }

    void set_state(State state) { m_prev_state = m_state; m_state = state; }
    State get_state() const { return m_state; }

    void set_start_state(State state) { m_start_state = state; }

private:
    Memory& m_memory;
    int m_start_addr = constants::Addr::ROM_START;
    State m_start_state = State::RUNNING;

    ErrorCode m_error_code = ErrorCode::NONE;
    ErrorCode get_error_code() const { return m_error_code; }

    State m_state = State::OFF;
    State m_prev_state = m_state;

    /*
    registers
    */
    // 26 general purpose 9-trit registers
    // pairs of these can be used as 18-trit registers by certain instructions
    // zeroth entry in this array is a hidden register, used for temp storage
    // order: MH, LH, KH, ..., BH, AH, TEMP, AL, BL, ..., ML
    std::array<t9, 27> m_regs;
    t9& m_temp_reg = m_regs[13];

    // special registers
    // program counter - int for speed
    int m_PC = m_start_addr;
    // stack pointer - user can set stack to wherever they like with SSTK instruction
    // PUSH instructions increment this, POP instructions decrement it
    // STACK flag is set if it underflows or overflows
    // SSTK instruction clears STACK flag
    t9 m_SP_low = constants::Addr::STACK_START.get_low();
    t9 m_SP_high = constants::Addr::STACK_START.get_high();
    // increment stack pointer - returns 1 if overflow, -1 if underflow, 0 otherwise
    int inc_sp();
    // decrement stack pointer - returns 1 if overflow, -1 if underflow, 0 otherwise
    int dec_sp();
    // flags
    int SIGN_FLAG = 0;
    int CARRY_FLAG = 0;
    int STACK_FLAG = 0;
    int PRIORITY = constants::Interrupt::Priority::HIGHEST;
    // current opcode
    t9 m_opcode;

    // special register ops
    int get_sign_flag() const { return SIGN_FLAG; } const
    int get_carry_flag() const { return CARRY_FLAG; } const
    int get_stack_flag() const { return STACK_FLAG; } const
    int get_priority() const { return PRIORITY; } const
    void set_sign_flag(int val) { SIGN_FLAG = val; }
    void set_carry_flag(int val) { CARRY_FLAG = val; }
    void set_stack_flag(int val) { STACK_FLAG = val; }
    void set_priority_flag(int val) { PRIORITY = val; }

    // on sleep, cache program counter - restore to this on wake
    int m_sleep_addr = m_start_addr;

    /*
    interrupt handling
    */
    // 18 pins - different components/devices can signal CPU on different pins
    // need to keep track of interrupt pin status and the interrupt data
    // given to each pin through raise_interrupt calls
    struct InterruptPin
    {
        int state = constants::Interrupt::INTERRUPT_READY;
        t9 data;

        int priority() const { return data.get_high(); }
        int offset() const { return data.get_low() + 27 * data.get_mid(); }
    };
    std::array<InterruptPin, 18> m_interrupt_pins;
    // each cycle, check for interrupts
    // recursively loop through interrupt pins - if pin is raised and the priority
    // of the interrupt is greater than current priority level,
    // jump to its interrupt handler in the interrupt jump table
    // return true if an interrupt is successful (program counter changed)
    bool handle_interrupts();
    bool m_interrupt_raised = false;

    /*
    CPU cycle
    */
    // handle any interrupts that have been triggered,
    // then perform fetch-decode-execute cycle
    void cycle();

    // fetch next opcode and decode it, then execute the instruction
    void fetch_decode_execute();
    // keep track of total cycles elapsed
    int64_t m_total_cycle_count = 0;
    // if we find an unrecognised opcode, set CPU state to CRASH
    void bad_opcode();
    
    /*
    CPU operations
    */
    // M - misc one 18-trit arg ops
    // SHL r18
    void shift_left(t9& reg_low, t9& reg_high);
    // SHR r18
    void shift_right(t9& reg_low, t9& reg_high);
    // PUSH r18/i18
    void push(t9 arg_low, t9 arg_high);
    // POP r18
    void pop(t9& reg_low, t9& reg_high);
    // PEEK r18
    void peek(t9& reg_low, t9& reg_high);
    // INC r18
    void inc(t9& reg_low, t9& reg_high);
    // DEC r18
    void dec(t9& reg_low, t9& reg_high);
    // NEXT r18
    void next(t9& reg_low, t9& reg_high);
    // PREV r18
    void prev(t9& reg_low, t9& reg_high);
    // CPZ r18
    void compare_with_zero(t9 reg_low, t9 reg_high);
    // GSTK r18
    void get_stack_ptr(t9& reg_low, t9& reg_high);
    // SSTK r18/i18
    void set_stack_ptr(t9 arg_low, t9 arg_high);
    // GPC r18
    void get_program_counter(t9& reg_low, t9& reg_high);
    // NOT r18
    void trit_not(t9& reg_low, t9& reg_high);
    // ZERO r18
    void zero(t9& reg_low, t9& reg_high);

    // L - SET r18, r18/i18
    void set(t9& reg_low, t9& reg_high, t9 arg_low, t9 arg_high);
    
    // K - TADD r9, r9/i9
    void trit_add(t9& reg, t9 arg);

    // J - JPH.COND r18/i18
    void jump_and_push(bool cond, t9 dest_low, t9 dest_high, int op_length);

    // I - NOR r9, r9/i9
    void trit_nor(t9& reg, t9 arg);

    // H - NAND r9, r9/i9
    void trit_nand(t9& reg, t9 arg);

    // G - TOP r9, r9/i9, i9
    void ternary_op(t9& reg, t9 arg, t9 op);

    // F - UNUSED

    // E - SAVE r18, r18/i18
    void save(t9 reg_low, t9 reg_high, t9 addr_low, t9 addr_high);

    // D - SAVE r9, r18/i18
    void save(t9 reg, t9 addr_low, t9 addr_high);

    // C - CMP r18, r18/i18
    void compare(t9 reg_low, t9 reg_high, t9 arg_low, t9 arg_high);

    // B - SUBC r9, r9/i9
    void sub_with_carry(t9& reg, t9 arg);

    // A - SUB r9, r9/i9
    void sub(t9& reg, t9 arg);

    // 0 - system
    void halt();
    void sleep();
    void debug();
    // TJMP r18/i18/*, r18/i18/*, r18/i18/*
    void ternary_jump(int type);
    // PJP.COND
    void pop_and_jump(bool cond);
    // RFI.COND
    void return_from_interrupt(bool cond);
    // BRK r9/i9
    void cpu_interrupt(t9 arg);
    // PHF
    void push_flags();
    // PPF
    void pop_flags();

    // a - ADD r9, r9/i9
    void add(t9& reg, t9 arg);

    // b - ADC r9, r9/i9
    void add_with_carry(t9& reg, t9 arg);

    // c - CMP r9, r9/i9
    void compare(t9 reg, t9 arg);

    // d - LOAD r9, r18/i18
    void load(t9& reg, t9 addr_low, t9 addr_high);

    // e - LOAD r18, r18/i18
    void load(t9& reg_low, t9& reg_high, t9 addr_low, t9 addr_high);

    // f - UNUSED

    // g - TOP r9, i9, r9/i9

    // h - AND r9, r9/i9
    void trit_and(t9& reg, t9 arg);
    
    // i - OR r9, r9/i9
    void trit_or(t9& reg, t9 arg);

    // j - JMP.COND r18/i18
    void jump(bool cond, t9 dest_low, t9 dest_high, int op_length);

    // k - TMUL r9, r9/i9
    void trit_mult(t9& reg, t9 arg);

    // l - SET r9, r9/i9
    void set(t9& reg, t9 arg);

    // m - misc one 9-trit arg ops
    // SHL r9
    void shift_left(t9& reg);
    // SHR r9
    void shift_right(t9& reg);
    // PUSH r9/i9
    void push(t9 arg);
    // POP r9
    void pop(t9& reg);
    // PEEK r9
    void peek(t9& reg);
    // INC r9
    void inc(t9& reg);
    // DEC r9
    void dec(t9& reg);
    // NEXT r9
    void next(t9& reg);
    // PREV r9
    void prev(t9& reg);
    // CPZ r9
    void compare_with_zero(t9 reg);
    // GFL r9
    void get_flags(t9& reg);
    // SFL r9/i9
    void set_flags(t9 arg);
    // NOT r9
    void trit_not(t9& reg);
    // ZERO r9
    void zero(t9& reg);
    
    
    friend class Debugger;
};
}