#include "common/constants.h"
#include "trike/Device.h"
#include "trike/DeviceManager.h"
#include "trike/CPU.h"
#include "trike/Memory.h"

#include <cassert>

namespace trike
{

DeviceManager::DeviceManager(Memory& memory, CPU& cpu) : m_memory{memory}, m_cpu{cpu}
{
    for (int i = 0; i < 27; ++i)
    {
        m_devices[i] = nullptr;
    }
}

bool DeviceManager::connect_device(Device* device, int number)
{
    if (number > 27 || number < 0)
    {
        return false;
    }

    if (!device) return false;

    if (m_devices[number])
    {
        // device already exists at this number
        device->m_connect = constants::Device::ConnectFlag::ERROR;
        device->m_status = constants::Device::Status::IDLE;
        device->m_info = constants::Device::Info::PORT_FULL;
        device->m_number = -1;
        return false;
    }

    // add device to DeviceManager's device table
    m_devices[number] = device;

    // set device status
    device->m_connect = constants::Device::ConnectFlag::CONNECTED;
    device->m_status = constants::Device::Status::IDLE;
    device->m_info = constants::Device::Info::NONE;
    device->m_number = number;

    copy_device_status_to_trike_memory(device);

    // send interrupt to trike to let user programs know we've connected
    send_device_interrupt(number, constants::Interrupt::Type::device_connected_interrupt_num(number));
    
    return true;
}

bool DeviceManager::disconnect_device(int number)
{
    if (number > 27 || number < 0)
    {
        return false;
    }

    Device* device = m_devices[number];

    if (!device) return false;

    device->m_connect = constants::Device::ConnectFlag::DISCONNECTED;
    device->m_status = constants::Device::Status::IDLE;
    device->m_info = constants::Device::Info::NONE;
    device->m_number = -1;

    copy_device_status_to_trike_memory(device);

    // send interrupt to trike to let user programs know we've disconnected
    send_device_interrupt(number, 
        constants::Interrupt::Type::device_disconnected_interrupt_num(number));

    // remove device from DeviceManager's table
    m_devices[number] = nullptr;

    return true;
}

Device* DeviceManager::get_device(int number)
{
    if (number > 27 || number < 0)
    {
        return nullptr;
    }

    return m_devices[number];
}

void DeviceManager::init()
{
    for (int device_number = 0; device_number < 27; ++device_number)
    {
        Device* device = m_devices[device_number];
        if (device)
        {
            device->m_connect = constants::Device::ConnectFlag::CONNECTED;
            device->m_status = constants::Device::Status::IDLE;
            device->m_info = constants::Device::Info::NONE;
            device->m_number = device_number;

            copy_device_status_to_trike_memory(device);
        }
    }

    // start tick count at a different value to offset this tick from all other devices
    m_tick_count = 4;
}

void DeviceManager::tick()
{
    ++m_tick_count;
    if (m_tick_count == constants::Device::TICK_RATE)
    {
        [[unlikely]]
        for (int device_number = 0; device_number < 27; ++device_number)
        {
            Device* device = m_devices[device_number];
            if (device && device->is_connected())
            {
                tick_device(device);
            }
        }
        m_tick_count = 0;
    }
}

bool DeviceManager::send_device_interrupt(int device_number, int interrupt_number)
{
    if (!m_devices[device_number]) return false;

    Device* device = m_devices[device_number];

    int interrupt_result = constants::Interrupt::PIN_BUSY;
    for (int j = 0; j < 9; ++j)
    {
        interrupt_result = m_cpu.raise_interrupt(
            interrupt_number,
            device->get_priority(),
            constants::Interrupt::Pin::DEV_PIN_0 + j);

        if (interrupt_result == constants::Interrupt::PIN_SUCCESS)
        {
            // no need to keep trying if we've successfully interrupted
            return true;
        }
    }

    // if we get here, we were unable to interrupt trike
    // device is sent error code
    device->m_info = constants::Device::Info::TRIKE_BUSY;

    return false;
}

void DeviceManager::copy_device_status_to_trike_memory(Device* device)
{
    int status_addr = constants::Addr::DEVICE_STATUS + device->m_number;
    m_memory[status_addr] = device->get_status_tryte();
}

void DeviceManager::copy_device_buffer_to_trike_memory(Device* device)
{
    int buffer_addr = constants::Addr::DEVICE_BUFFERS + constants::Device::BUF_SIZE * device->m_number;
    for (int i = 0; i < constants::Device::BUF_SIZE; ++i)
    {
        m_memory[buffer_addr + i] = device->m_buffer[i];
    }
}

void DeviceManager::copy_trike_memory_to_device_buffer(Device* device)
{
    int buffer_addr = constants::Addr::DEVICE_BUFFERS + constants::Device::BUF_SIZE * device->m_number;
    for (int i = 0; i < constants::Device::BUF_SIZE; ++i)
    {
        device->m_buffer[i] = m_memory[buffer_addr + i];
    }
}

void DeviceManager::tick_device(Device* device)
{
    // has trike sent a read/write request?
    // if so, change device status accordingly
    check_for_trike_requests(device);

    // now take action depending on device status
    switch (device->m_status)
    {
    case constants::Device::Status::DEVICE_WRITE_REQ:
        handle_device_write_req(device);
        break;
    case constants::Device::Status::DEVICE_WRITING:
        handle_device_writing(device);
        break;
    case constants::Device::Status::DEVICE_WRITE_COMPLETE:
        handle_device_write_complete(device);
        break;
    case constants::Device::Status::DEVICE_READ_REQ:
        handle_device_read_req(device);
        break;
    case constants::Device::Status::DEVICE_READING:
        handle_device_reading(device);
        break;
    case constants::Device::Status::DEVICE_READ_COMPLETE:
        handle_device_read_complete(device);
        break;
    case constants::Device::Status::IDLE:
        break;
    case constants::Device::Status::TRIKE_WRITE_REQ:
        handle_trike_write_req(device);
        break;
    case constants::Device::Status::TRIKE_WRITING:
        handle_trike_writing(device);
        break;
    case constants::Device::Status::TRIKE_WRITE_COMPLETE:
        handle_trike_write_complete(device);
        break;
    case constants::Device::Status::TRIKE_READ_REQ:
        handle_trike_read_req(device);
        break;
    case constants::Device::Status::TRIKE_READING:
        handle_trike_reading(device);
        break;
    case constants::Device::Status::TRIKE_READ_COMPLETE:
        handle_trike_read_complete(device);
        break;
    default:
        assert(false);
        break;
    }
}

void DeviceManager::check_for_trike_requests(Device* device)
{
    // trike requests only succeed when device is idle
    if (device->m_status == constants::Device::Status::IDLE)
    {
        int status_addr = constants::Addr::DEVICE_STATUS + device->m_number;
        int status = m_memory[status_addr].get_mid();
        if (status == constants::Device::Status::DEVICE_READ_REQ
            || status == constants::Device::Status::DEVICE_WRITE_REQ)
        {
            // copy new status over to device - handlers will then do required work
            device->m_status = status;
        }
    }
}

void DeviceManager::handle_device_write_req(Device* device)
{
    device->m_status = constants::Device::Status::DEVICE_WRITING;
    device->m_info = constants::Device::Info::NONE;
    copy_device_status_to_trike_memory(device);
}

void DeviceManager::handle_device_writing(Device* device)
{
    copy_device_status_to_trike_memory(device);
}

void DeviceManager::handle_device_write_complete(Device* device)
{
    // device has finished writing - copy buffer back to trike if no error
    if (device->m_info == constants::Device::Info::NONE)
    {
        copy_device_buffer_to_trike_memory(device);
    }

    copy_device_status_to_trike_memory(device);
    send_device_interrupt(device->m_number,
        constants::Interrupt::Type::device_write_complete_interrupt_num(device->m_number));
}

void DeviceManager::handle_device_read_req(Device* device)
{
    // copy trike buffer to device
    copy_trike_memory_to_device_buffer(device);

    device->m_status = constants::Device::Status::DEVICE_READING;
    device->m_info = constants::Device::Info::NONE;
    copy_device_status_to_trike_memory(device);
}

void DeviceManager::handle_device_reading(Device* device)
{
    copy_device_status_to_trike_memory(device);
}

void DeviceManager::handle_device_read_complete(Device* device)
{
    copy_device_status_to_trike_memory(device);
    send_device_interrupt(device->m_number,
        constants::Interrupt::Type::device_write_complete_interrupt_num(device->m_number));
}

void DeviceManager::handle_idle(Device* device)
{
    copy_device_status_to_trike_memory(device);
}

void DeviceManager::handle_trike_write_req(Device* device)
{
    if (send_device_interrupt(device->m_number,
        constants::Interrupt::Type::device_trike_write_request_interrupt_num(device->m_number)))
    {
        // interrupt was successful
        device->m_status = constants::Device::Status::TRIKE_WRITING;
    }
    else
    {
        // interrupt was not successful, write error code
        device->m_info = constants::Device::Info::TRIKE_BUSY;
        device->m_status = constants::Device::Status::IDLE;
    }

    copy_device_status_to_trike_memory(device);
}

void DeviceManager::handle_trike_writing(Device* device)
{
    int status_addr = constants::Addr::DEVICE_STATUS + device->m_number;
    int status = m_memory[status_addr].get_mid();
    if (status == constants::Device::Status::TRIKE_WRITE_COMPLETE)
    {
        device->m_status = status;
        int info = m_memory[status_addr].get_high();
        if (info == constants::Device::Info::NONE)
        {
            copy_trike_memory_to_device_buffer(device);
        }
        device->m_info = info;
    }
}

void DeviceManager::handle_trike_write_complete(Device* device)
{
    // device should change state to send another request
    copy_device_status_to_trike_memory(device);
}

void DeviceManager::handle_trike_read_req(Device* device)
{
    if (send_device_interrupt(device->m_number,
        constants::Interrupt::Type::device_trike_read_request_interrupt_num(device->m_number)))
    {
        // interrupt was successful
        device->m_status = constants::Device::Status::TRIKE_READING;
        copy_device_buffer_to_trike_memory(device);
    }
    else
    {
        // interrupt was not successful, write error code
        device->m_info = constants::Device::Info::TRIKE_BUSY;
        device->m_status = constants::Device::Status::IDLE;
    }

    copy_device_status_to_trike_memory(device);
}

void DeviceManager::handle_trike_reading(Device* device)
{
    int status_addr = constants::Addr::DEVICE_STATUS + device->m_number;
    int status = m_memory[status_addr].get_mid();
    int info = m_memory[status_addr].get_high();
    if (status == constants::Device::Status::TRIKE_READ_COMPLETE)
    {
        // trike has finished with the buffer, update device status
        device->m_status = status;
        device->m_info = info;
    }
}

void DeviceManager::handle_trike_read_complete(Device* device)
{
    // device should acknolwedge TRIKE_READ_COMPLETE state and reset to idle
    copy_device_status_to_trike_memory(device);
}

}
