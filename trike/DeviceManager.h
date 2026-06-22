#pragma once

#include "trike/Device.h"

#include <array>

namespace trike
{

class Memory;
class CPU;

class DeviceManager
{
public:
    DeviceManager() = delete;
    DeviceManager(Memory& memory, CPU& cpu);
    bool connect_device(Device* device, int number);
    bool disconnect_device(int number);
    Device* get_device(int number);

    // run on trike startup
    void init();
    // do work for this tick - read/write from all connected devices
    void tick();
    
private:
    // access to trike memory
    Memory& m_memory;
    // CPU access for sending interrupts
    CPU& m_cpu;

    int m_tick_count = 0;
    
    // array of devices - connect 27 at once
    std::array<Device*, 27> m_devices;

    // when status tryte is written, send an interrupt to trike for it to handle a request
    bool send_device_interrupt(int device_number, int interrupt_number);

    void copy_device_status_to_trike_memory(Device* device);
    void copy_device_buffer_to_trike_memory(Device* device);
    void copy_trike_memory_to_device_buffer(Device* device);

    void tick_device(Device* device);

    // by setting trits trike can request I/O from device
    // check whether these trits are set and change device status accordingly, if device isn't busy
    void check_for_trike_requests(Device* device);

    void handle_device_write_req(Device* device);
    void handle_device_writing(Device* device);
    void handle_device_write_complete(Device* device);
    void handle_device_read_req(Device* device);
    void handle_device_reading(Device* device);
    void handle_device_read_complete(Device* device);
    void handle_idle(Device* device);
    void handle_trike_write_req(Device* device);
    void handle_trike_writing(Device* device);
    void handle_trike_write_complete(Device* device);
    void handle_trike_read_req(Device* device);
    void handle_trike_reading(Device* device);
    void handle_trike_read_complete(Device* device);

    /*
    void tick_devices();

    

    void check_trike_flag(Device* device);

    // device has signalled it is ready for trike to read from it
    // change its state and flag in trike memory, and raise interrupt
    void handle_ready_for_trike_read(Device* device);
    // check whether trike has set its copy of the device status to TRIKE_READ_COMPLETE
    // if it has, change device status accordingly
    void handle_trike_reading(Device* device);
    // device has signalled it is ready for trike to write to it
    // change its state and flag in trike memory, and raise interrupt
    void handle_ready_for_trike_write(Device* device);
    // check whether trike has set its copy of the device status to TRIKE_WRITE_COMPLETE
    // if it has, change device status accordingly
    void handle_trike_writing(Device* device);

    // all other handlers just ensure trike flags are kept in sync
    void handle_trike_read_complete(Device* device);
    void handle_trike_write_complete(Device* device);
    void handle_device_reading(Device* device);
    void handle_device_writing(Device* device);
    void handle_ready_for_device_read(Device* device);
    void handle_ready_for_device_write(Device* device);
    void handle_device_read_complete(Device* device);
    void handle_device_write_complete(Device* device);

    
    */

    friend class Debugger;
};
}