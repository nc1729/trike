#include <array>
#include <sstream>
#include <vector>

#include "common/constants.h"
#include "common/t9.h"
#include "common/util.hpp"
#include "trike/APU.h"
#include "trike/CPU.h"
#include "trike/Debugger.h"
#include "trike/DiskManager.h"
#include "trike/DeviceManager.h"
#include "trike/Memory.h"
#include "trike/PPU.h"

namespace trike
{

void Debugger::step()
{
    // advance all components forward one tick
    m_cpu.tick();
    m_device_manager.tick();
    m_disk_manager.tick();
    m_ppu.tick();
    m_apu.tick();
}

void Debugger::start_loop(int cycle_count, bool& breakpoint_hit)
{
    m_hit_breakpoint = false;
    int loop_cycle_count = 0;
    while (m_cpu.get_state() == CPU::State::DEBUG
        && loop_cycle_count < cycle_count)
    {
        // tick CPU - first check for interrupts
        bool pc_changed = m_cpu.handle_interrupts();
        // if interrupted, check if program counter has hit a breakpoint
        if (pc_changed)
        {
            if (is_breakpoint(m_cpu.m_PC))
            {
                m_hit_breakpoint = m_breakpoints[m_cpu.m_PC];
                if (m_hit_breakpoint) break;
            }
        }
        
        // then perform next fetch-decode-execute cycle
        m_cpu.fetch_decode_execute();

        // check again if program counter has hit a breakpoint
        if (is_breakpoint(m_cpu.m_PC))
        {
            m_hit_breakpoint = m_breakpoints[m_cpu.m_PC];
            if (m_hit_breakpoint) break;
        }

        // tick all components
        m_device_manager.tick();
        m_disk_manager.tick();
        m_ppu.tick();
        m_apu.tick();

        ++loop_cycle_count;
    }

    breakpoint_hit = m_hit_breakpoint;
}

std::string Debugger::print_state()
{
    std::stringstream out;
    out << "PC: $" << util::int_to_be_str(m_cpu.m_PC) << '\n';
    out << "SP: $" << m_cpu.m_SP_high << m_cpu.m_SP_low << '\n';
    out << "Instruction: " << m_cpu.m_opcode << '\n';

    out << "SIGN: " << m_cpu.SIGN_FLAG << "\tCARRY: " << m_cpu.CARRY_FLAG;
    out << "\tSTACK: " << m_cpu.STACK_FLAG << "\tPRIORITY: " << m_cpu.PRIORITY << '\n';
    int alignment = 0;
    std::string reg_names = "ABCDEFGHIJKLM";
    for (int i = 0; i < 13; i++)
    {
        out << reg_names[i] << ": #";
        out << m_cpu.m_regs[12 - i] << m_cpu.m_regs[14 + i] << '\t';
        ++alignment;
        if (alignment == 3)
        {
            out << '\n';
            alignment = 0;
        }
    }
    out << '\n';

    return out.str();
}

std::vector<t9> Debugger::read_from_addr(int addr, int number)
{
    std::vector<t9> out(number);
    for (int i = 0; i < number; ++i)
    {
        out[i] = m_memory[addr + i];
    }

    return out;
}

void Debugger::write_to_addr(int addr, std::vector<t9> const& trytes)
{
    for (int i = 0; i < trytes.size(); ++i)
    {
        m_memory[addr + i] = trytes[i];
    }
}

void Debugger::add_breakpoint(int addr)
{
    m_breakpoints[addr] = true;
}

void Debugger::remove_breakpoint(int addr)
{
    m_breakpoints.erase(addr);
}

bool Debugger::is_breakpoint(int addr) const
{
    return util::is_in(m_breakpoints, addr);
}

std::map<int, bool> Debugger::get_breakpoints() const
{
    return m_breakpoints;
}

void Debugger::disable_breakpoint(int addr)
{
    if (is_breakpoint(addr))
    {
        m_breakpoints[addr] = false;
    }
}

void Debugger::enable_breakpoint(int addr)
{
    if (is_breakpoint(addr))
    {
        m_breakpoints[addr] = true;
    }
}

bool Debugger::is_breakpoint_enabled(int addr) const
{
    if (is_breakpoint(addr))
    {
        return m_breakpoints.at(addr);
    }
    else
    {
        return false;
    }
}

}