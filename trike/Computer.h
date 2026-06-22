#pragma once
#include <chrono>
#include <string_view>
#include <thread>

#include "common/Address.h"
#include "common/constants.h"
#include "trike/APU.h"
#include "trike/CPU.h"
#include "trike/DeviceManager.h"
#include "trike/DiskManager.h"
#include "trike/Debugger.h"
#include "trike/Memory.h"
#include "trike/PPU.h"

namespace trike
{

class Computer
{
public:
    Computer() {};
    ~Computer();
    Debugger debugger{m_cpu, m_memory, m_apu, m_ppu,
        m_disk_manager, m_device_manager};

    void turn_on(int start_addr = constants::Addr::ROM_START, bool debug = false);

    void turn_off();

    bool is_on() const { return m_on; }

    // write a program in ternary to a given address
    bool load_program(std::string_view program, int addr);

    // video output data access
    uint32_t* get_framebuffer_ptr();
    // audio output data access
    int16_t const* get_audiobuffer_ptr();

    bool insert_disk(Disk* disk, int number);
    bool remove_disk(int number);
    Disk* get_disk(int number);

    bool connect_device(Device* device, int number);
    bool disconnect_device(int number);
    Device* get_device(int number);

    // put computer into debug mode
    void start_debug() { m_cpu.set_state(CPU::State::DEBUG); }
    // put computer out of debug mode
    void stop_debug() { m_cpu.set_state(CPU::State::RUNNING); }

	bool has_crashed() const { return m_cpu.get_state() == CPU::State::CRASH; }

    // advance trike by a single CPU cycle
    void tick();
    
private:
    Memory m_memory;
    CPU m_cpu{m_memory};
    PPU m_ppu{m_memory, m_cpu};
    DeviceManager m_device_manager{m_memory, m_cpu};
    DiskManager m_disk_manager{m_memory, m_cpu};
    APU m_apu{m_memory, m_cpu};
    std::string m_ROM;

    bool m_on = false;
};

}