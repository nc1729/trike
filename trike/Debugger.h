#pragma once

#include "common/t9.h"
#include "trike/APU.h"
#include "trike/CPU.h"
#include "trike/DiskManager.h"
#include "trike/DeviceManager.h"
#include "trike/Memory.h"
#include "trike/PPU.h"

#include <map>
#include <string>
#include <vector>

namespace trike
{

/*
Debugger - should be a public member of Computer object
Allows for external access to CPU, memory and other internal state
Should allow for debugging in a GUI frontend
*/
class Debugger
{
    CPU& m_cpu;
    Memory& m_memory;
    APU& m_apu;
    PPU& m_ppu;
    DiskManager& m_disk_manager;
    DeviceManager& m_device_manager;
    

public:
    Debugger(CPU& cpu, Memory& memory, APU& apu, PPU& ppu, 
        DiskManager& disk_manager, DeviceManager& device_manager) :
        m_cpu{ cpu },
        m_memory{ memory },
        m_apu{apu},
        m_ppu{ppu},
        m_disk_manager{disk_manager},
        m_device_manager{device_manager}
    {
    };

    Memory& memory() { return m_memory; }

    // perform a single CPU cycle (and handle any interrupts that have occurred)
    void step();

    // run until cycle_count cycles have been run or a breakpoint is hit
    void start_loop(int cycle_count, bool& hit_breakpoint);
    bool m_hit_breakpoint = false;

    int64_t get_cycle_count() { return m_cpu.m_total_cycle_count; }
    std::string print_state();

    CPU::State get_cpu_state() const { return m_cpu.get_state(); }

    // get value of 9-trit register (reg_index goes from -13 to 13)
    t9& get_reg(int reg_index) { return m_cpu.m_regs[reg_index + 13]; }

    int& get_PC() { return m_cpu.m_PC; }
    t9& get_SP_low() { return m_cpu.m_SP_low; }
    t9& get_SP_high() { return m_cpu.m_SP_high; }
    t9& get_prev_opcode() { return m_cpu.m_opcode; }
    int& get_sign_flag() { return m_cpu.SIGN_FLAG; }
    int& get_stack_flag() { return m_cpu.STACK_FLAG; }
    int& get_carry_flag() { return m_cpu.CARRY_FLAG; }
    int& get_priority() { return m_cpu.PRIORITY; }

    // read trytes from memory
    std::vector<t9> read_from_addr(int addr, int number);
    // write trytes to memory
    void write_to_addr(int addr, std::vector<t9> const& trytes);

private:
    // breakpoints are active or inactive...
    std::map<int, bool> m_breakpoints;
public:
    void add_breakpoint(int addr);
    void remove_breakpoint(int addr);
    bool is_breakpoint(int addr) const;
    std::map<int, bool> get_breakpoints() const;

    void disable_breakpoint(int addr);
    void enable_breakpoint(int addr);
    bool is_breakpoint_enabled(int addr) const;

    bool hit_breakpoint() const { return m_hit_breakpoint; }

    friend class Computer;
};

}