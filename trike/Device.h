#pragma once

#include "common/constants.h"
#include "common/t9.h"

#include <array>
#include <string>

namespace trike
{

class DeviceManager;

class Device
{
protected:
    std::array<t9, constants::Device::BUF_SIZE> m_buffer;
    std::string const m_name;
    int m_priority = constants::Device::DEFAULT_INTERRUPT_PRIORITY;

    int m_connect = constants::Device::ConnectFlag::CONNECTED;
    int m_status = constants::Device::Status::IDLE;
    int m_info = constants::Device::Info::NONE;
    
    // which trike port is this device plugged into?
    // -1 => not connected at all
    int m_number = -1;

public:
    Device(std::string const& name, int priority = constants::Device::DEFAULT_INTERRUPT_PRIORITY) 
    : m_name{name}, m_priority{priority} {}
    virtual ~Device() {}

    std::string const& get_name() const { return m_name; }
    void set_priority(int priority);
    int get_priority() const { return m_priority; }
    int get_number() const { return m_number; }

    bool is_connected() const { return m_connect == constants::Device::ConnectFlag::CONNECTED; };

    int get_status() const { return m_status; }

    int get_info() const { return m_info; }
    void clear_info() { m_info = constants::Device::Info::NONE; }

    void clear_buffer();

    t9 get_status_tryte() const;

    // is trike ready to receive read/write requests?
    bool is_trike_ready() const;

    bool set_idle();
    bool send_read_request();
    bool send_write_request();

    friend class DeviceManager;
};
}