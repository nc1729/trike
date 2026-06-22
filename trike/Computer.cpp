#include "common/constants.h"
#include "common/t9.h"
#include "common/util.hpp"
#include "trike/Computer.h"
#include "trike/CPU.h"

#include <chrono>
#include <string>
#include <string_view>
#include <thread>

namespace trike
{

Computer::~Computer()
{
    turn_off();
}

void Computer::turn_on(int start_addr, bool debug)
{
    using namespace std::chrono_literals;

    // if already on, don't do anything
    if (m_on) return;

    m_on = true;

    if (debug)
    {
		m_cpu.set_start_state(CPU::State::DEBUG);
    }
    else
    {
		m_cpu.set_start_state(CPU::State::RUNNING);
    }

    //m_cpu.set_start_state(cpu_start_state);
    m_cpu.set_start_addr(start_addr);

    m_cpu.init();
    m_device_manager.init();
    m_disk_manager.init();
    m_ppu.init();
    m_apu.init();
}

void Computer::turn_off()
{
    m_cpu.turn_off();
    m_memory.clear();

    m_on = false;
}

bool Computer::load_program(std::string_view program, int addr)
{
    // verify program is valid
    bool valid_program = util::string_is_septavingt(program) && program.length() % 3 == 0;
    if (!valid_program)
    {
        // bad input string, program load failed
        return false;
    }

    // load program into given address
    size_t program_length_in_trytes = program.length() / 3;
    for (size_t i = 0; i < program_length_in_trytes; i++)
    {
        // tryte strings are 'high-mid-low'
        t9 t(program.substr(3 * i, 3));
        m_memory[addr] = t;
        ++addr;
    }

    return true;
}

uint32_t* Computer::get_framebuffer_ptr()
{
    return m_ppu.get_framebuffer().data();
}

int16_t const* Computer::get_audiobuffer_ptr()
{
    return m_apu.get_audiobuffer_ptr();
}

bool Computer::insert_disk(Disk* disk, int number)
{
    return m_disk_manager.insert_disk(disk, number);
}

bool Computer::remove_disk(int number)
{
    return m_disk_manager.remove_disk(number);
}

Disk* Computer::get_disk(int number)
{
    return m_disk_manager.get_disk(number);
}

bool Computer::connect_device(Device* device, int number)
{
    return m_device_manager.connect_device(device, number);
}

bool Computer::disconnect_device(int number)
{
    return m_device_manager.disconnect_device(number);
}

Device* Computer::get_device(int number)
{
    return m_device_manager.get_device(number);
}

void Computer::tick()
{
    // advance all components forward one CPU cycle
    m_cpu.tick();
    m_device_manager.tick();
    m_disk_manager.tick();
    m_ppu.tick();
    m_apu.tick();
}
}