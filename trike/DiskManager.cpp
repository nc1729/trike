#include "common/constants.h"
#include "common/util.hpp"
#include "trike/CPU.h"
#include "trike/Disk.h"
#include "trike/DiskManager.h"
#include "trike/Memory.h"

#include <cstdint>
#include <fstream>

namespace trike
{

DiskManager::DiskManager(Memory& memory, CPU& cpu) :
    m_memory{memory}, m_cpu{cpu}
{

}

bool DiskManager::insert_disk(Disk* disk, int number)
{
    // check disk number is valid
    if (number != 0 && number != 1 && number != 2)
    {
        return false;
    }

    // check disk slot isn't full already
    if (m_disks[number])
    {
        return false;
    }

    // check new disk pointer is valid
    // disk itself is checked for validity upon construction
    if (!disk)
    {
        return false;
    }

    m_disks[number] = disk;
    set_disk_info(number);

    m_cpu.raise_interrupt(constants::Interrupt::Type::DISK_ZERO_CONNECTED + number,
            constants::Disk::INTERRUPT_PRIORITY, constants::Interrupt::Pin::DISK);

    return true;
}

bool DiskManager::remove_disk(int number)
{
    // check disk number is valid
    if (number != 0 && number != 1 && number != 2)
    {
        return false;
    }

    // check disk is present to be removed
    if (!m_disks[number])
    {
        return false;
    }

    set_disk_info(number);
    m_disks[number] = nullptr;

    m_cpu.raise_interrupt(constants::Interrupt::Type::DISK_ZERO_DISCONNECTED - number,
            constants::Disk::INTERRUPT_PRIORITY, constants::Interrupt::Pin::DISK);

    return true;
}

Disk* DiskManager::get_disk(int number)
{
    // check disk number is valid
    if (number != 0 && number != 1 && number != 2)
    {
        return nullptr;
    }

    return m_disks[number];
}

bool DiskManager::disk_is_connected(int number) const
{
    if (number != 0 && number != 1 && number != 2)
    {
        return false;
    }

    if (m_disks[number])
    {
        return true;
    }
    else
    {
        return false;
    }
}

void DiskManager::init()
{
    for (int disk_num = 0; disk_num < 3; ++disk_num)
    {
        if (disk_is_connected(disk_num))
        {
            set_disk_info(disk_num);
        }
    }

    // start tick count at 1 to offset this tick from all other devices
    m_tick_count = 3;
}

void DiskManager::tick()
{
    ++m_tick_count;
    if (m_tick_count == constants::Disk::TICK_RATE)
    {
        [[unlikely]]
        read_write_disks();
        m_tick_count = 0;
    }
}

void DiskManager::read_write_disks()
{
    // only allow one disk op per tick
    bool complete = false;

    t9 control = m_memory[constants::Addr::DISK_CONTROL];
    t9 page_low = m_memory[constants::Addr::DISK_PAGE];
    t9 page_high = m_memory[constants::Addr::DISK_PAGE + 1];
    for (int i = 0; i < 3 && !complete; ++i)
    {
        int rw_req_trit = control.get_trit(i);

        if (rw_req_trit == constants::Disk::Control::READ_REQ)
        {
            int page_num = util::trytes_to_uint(page_low, page_high);
            set_disk_info(i);
            complete = read_disk(i, page_num);
        }
        else if (rw_req_trit == constants::Disk::Control::WRITE_REQ)
        {
            int page_num = util::trytes_to_uint(page_low, page_high);
            set_disk_info(i);
            complete = write_disk(i, page_num);
        }
    }
}

bool DiskManager::read_disk(int disk_num, int page_num)
{
    if (!disk_is_connected(disk_num))
    {
        return false;
    }

    Disk* disk = m_disks[disk_num];

    // check disk can be read from
    if (disk->get_rw_status() == constants::Disk::Info::WRITE_ONLY)
    {
        // signal to CPU disk read failed - tried to read from a page we can't access
        m_cpu.raise_interrupt(constants::Interrupt::Type::DISK_READ_FAIL_WRITE_ONLY,
            constants::Disk::INTERRUPT_PRIORITY, constants::Interrupt::Pin::DISK);
        return false;
    }
    // check page number is in range
    if (page_num >= disk->get_disk_size())
    {
        // signal to CPU disk read failed - tried to access a page that doesn't exist
        m_cpu.raise_interrupt(constants::Interrupt::Type::DISK_READ_FAIL_BAD_PAGE,
            constants::Disk::INTERRUPT_PRIORITY, constants::Interrupt::Pin::DISK);
        return false;
    }

    // open disk file and read PAGE_SIZE trytes from correct page
    std::ifstream disk_file{disk->get_path()};
    size_t char_index = constants::Disk::TRIKE_PAGE_SIZE * page_num * 3;
    disk_file.seekg(char_index, std::ios::beg);
    for (int i = 0; i < constants::Disk::TRIKE_PAGE_SIZE; ++i)
    {
        disk_file >> m_memory[constants::Addr::DISK_BUFFER + i];
    }

    // unset disk read/write request flag
    m_memory[constants::Addr::DISK_CONTROL].set_trit(disk_num, constants::Disk::Control::RW_COMPLETE);
    // set active disk flag
    m_memory[constants::Addr::DISK_CONTROL].set_high(disk_num);

    // signal to CPU disk read is complete
    m_cpu.raise_interrupt(constants::Interrupt::Type::DISK_READ_SUCCESS,
        constants::Disk::INTERRUPT_PRIORITY, constants::Interrupt::Pin::DISK);
    
    return true;
}

bool DiskManager::write_disk(int disk_num, int page_num)
{
    if (!disk_is_connected(disk_num))
    {
        return false;
    }

    Disk* disk = m_disks[disk_num];

    // check disk can be written to
    if (disk->get_rw_status() == constants::Disk::Info::READ_ONLY)
    {
        // signal to CPU disk write failed - tried to write to a page we can't access
        m_cpu.raise_interrupt(constants::Interrupt::Type::DISK_READ_FAIL_WRITE_ONLY,
            constants::Disk::INTERRUPT_PRIORITY, constants::Interrupt::Pin::DISK);
        return false;
    }
    // check page number is in range
    if (page_num >= disk->get_disk_size())
    {
        // signal to CPU disk write failed - tried to access a page that doesn't exist
        m_cpu.raise_interrupt(constants::Interrupt::Type::DISK_WRITE_FAIL_BAD_PAGE,
            constants::Disk::INTERRUPT_PRIORITY, constants::Interrupt::Pin::DISK);
        return false;
    }

    // open disk file and write PAGE_SIZE trytes to correct page
    std::fstream disk_file{disk->get_path()};
    size_t char_index = constants::Disk::TRIKE_PAGE_SIZE * page_num * 3;
    disk_file.seekg(char_index, std::ios::beg);
    for (int i = 0; i < constants::Disk::TRIKE_PAGE_SIZE; ++i)
    {
        disk_file << m_memory[constants::Addr::DISK_BUFFER + i];
    }

    // unset disk read/write request flag
    m_memory[constants::Addr::DISK_CONTROL].set_trit(disk_num, constants::Disk::Control::RW_COMPLETE);
    // set active disk flag
    m_memory[constants::Addr::DISK_CONTROL].set_high(disk_num);

    // signal to CPU disk write is complete
    m_cpu.raise_interrupt(constants::Interrupt::Type::DISK_WRITE_SUCCESS,
        constants::Disk::INTERRUPT_PRIORITY, constants::Interrupt::Pin::DISK);
    
    return true;
}

void DiskManager::set_disk_info(int disk_num)
{
    // already checked disk number is valid and disk exists
    Disk* disk = m_disks[disk_num];

    int info_addr = constants::Addr::DISK_INFO + disk_num * constants::Disk::INFO_SIZE;

    // set flags
    t9& flags = m_memory[info_addr + constants::Disk::Info::FLAGS_OFFSET];
    flags.set_trit(constants::Disk::Info::DISK_STATUS_FLAG, constants::Disk::Info::CONNECTED);
    flags.set_trit(constants::Disk::Info::RW_STATUS_FLAG, disk->get_rw_status());

    // set disk size
    std::array<t9, 2> disk_size = util::int_to_trytes(disk->get_disk_size());
    m_memory[info_addr + constants::Disk::Info::SIZE_OFFSET] = disk_size[0];
    m_memory[info_addr + constants::Disk::Info::SIZE_OFFSET + 1] = disk_size[1];

    // set name string
    int name_index = 0;
    for (char c : disk->get_name())
    {
        m_memory[info_addr + constants::Disk::Info::NAME_OFFSET + name_index] = t9(static_cast<int>(c));
        ++name_index;
    }
    m_memory[info_addr + constants::Disk::Info::NAME_OFFSET + name_index].zero();
}

void DiskManager::clear_disk_info(int disk_num)
{
    int info_addr = constants::Addr::DISK_INFO + disk_num * constants::Disk::INFO_SIZE;

    // clear flags
    t9& flags = m_memory[info_addr + constants::Disk::Info::FLAGS_OFFSET];
    flags.set_trit(constants::Disk::Info::DISK_STATUS_FLAG, constants::Disk::Info::DISCONNECTED);
    flags.set_trit(constants::Disk::Info::RW_STATUS_FLAG, 0);

    // set disk size to 0
    m_memory[info_addr + constants::Disk::Info::SIZE_OFFSET].zero();
    m_memory[info_addr + constants::Disk::Info::SIZE_OFFSET + 1].zero();

    // zero out name string
    for (int index = constants::Disk::Info::NAME_OFFSET; index < constants::Disk::INFO_SIZE; ++index)
    {
        m_memory[index].zero();
    }
}
}