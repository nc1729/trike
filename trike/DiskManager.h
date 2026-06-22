#pragma once

#include "trike/Disk.h"
#include "common/t9.h"

#include <array>

namespace trike
{

class Memory;
class CPU;

class DiskManager
{
public:
    DiskManager() = delete;
    DiskManager(Memory& memory, CPU& cpu);
    bool insert_disk(Disk* disk, int number);
    bool remove_disk(int number);
    Disk* get_disk(int number);
    bool disk_is_connected(int number) const;

    // run on trike startup
    void init();
    // do work for this tick -  service disk read/write requests
    void tick();

private:
    // memory access
    Memory& m_memory;
    // CPU access for sending interrupts
    CPU& m_cpu;
    std::array<Disk*, 3> m_disks{{nullptr, nullptr, nullptr}};

    int m_tick_count = 0;

    void read_write_disks();

    // read contents of disk to trike internal RAM buffer
    bool read_disk(int disk_num, int page_num);
    // write contents of trike internal RAM buffer to disk
    bool write_disk(int disk_num, int page_num);

    // copy data from disk header to disk info buffer
    // this can be modified by programs, but is refreshed 
    // when the disk in question is read/written
    void set_disk_info(int disk_num);
    // reset disk info trytes - do this when removing disk
    void clear_disk_info(int disk_num);

    friend class Debugger;
};
}