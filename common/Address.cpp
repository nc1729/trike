#include "common/Address.h"
#include "common/t9.h"
#include "common/util.hpp"

#include <stdexcept>

Address::Address(int addr_int)
{
    m_addr_str = util::int_to_be_str(addr_int);
    // convert back to int to ensure int is in bounds
    m_addr_int = util::septavingt_str_to_int(m_addr_str);
}

Address::Address(std::string_view addr_str)
{
    if (util::string_is_addr(addr_str))
    {
        m_addr_str = addr_str;
        m_addr_int = util::septavingt_str_to_int(m_addr_str);
    }
    else
    {
        throw std::runtime_error("Bad address value");
    }
}

t9 Address::get_high() const
{
    return t9(m_addr_str.substr(0, 3));
}

t9 Address::get_low() const
{
    return t9(m_addr_str.substr(3, 3));
}