#include "trike/Device.h"

namespace trike
{

void Device::set_priority(int priority)
{
    m_priority = priority;
    if (m_priority > constants::Interrupt::Priority::HIGHEST)
    {
        m_priority = constants::Interrupt::Priority::HIGHEST;
    }
    else if (m_priority < constants::Interrupt::Priority::LOWEST)
    {
        m_priority = constants::Interrupt::Priority::LOWEST;
    }
}

void Device::clear_buffer()
{
    for (int i = 0; i < constants::Device::BUF_SIZE; ++i)
    {
        m_buffer[i].zero();
    }
}

t9 Device::get_status_tryte() const
{
    int8_t low = static_cast<int8_t>(m_connect);
    int8_t mid = static_cast<int8_t>(m_status);
    int8_t high = static_cast<int8_t>(m_info);

    return t9(low, mid, high);
}

bool Device::is_trike_ready() const
{
    bool ready = (m_status == constants::Device::Status::IDLE
        || m_status == constants::Device::Status::TRIKE_READ_COMPLETE
        || m_status == constants::Device::Status::TRIKE_WRITE_COMPLETE);
    
    return ready;
}

bool Device::set_idle()
{
    bool not_busy = is_trike_ready();
    if (not_busy)
    {
        m_status = constants::Device::Status::IDLE;
    }

    return not_busy;
}

bool Device::send_read_request()
{
    bool connected = is_connected();
    bool trike_ready = is_trike_ready();
    bool error_cleared = m_info == constants::Device::Info::NONE;

    bool request_success = connected && trike_ready && error_cleared;

    if (request_success)
    {
        m_status = constants::Device::Status::TRIKE_READ_REQ;
    }

    return request_success;
}

bool Device::send_write_request()
{
    bool connected = is_connected();
    bool trike_ready = is_trike_ready();
    bool error_cleared = m_info == constants::Device::Info::NONE;

    bool request_success = connected && trike_ready && error_cleared;

    if (request_success)
    {
        m_status = constants::Device::Status::TRIKE_WRITE_REQ;
    }

    return request_success;
}

}