#pragma once

#include "common/t9.h"

#include <string>

/*
Address

helper class for storing trike memory addresses
*/
class Address
{
    std::string m_addr_str = "000000";
    int m_addr_int = 0;

public:
    Address() : m_addr_str{"000000"}, m_addr_int{0} {}
    Address(int addr_int);
    Address(std::string_view addr_str);

    operator int() const { return m_addr_int; }
    operator std::string() const { return m_addr_str; }

    t9 get_high() const;
    t9 get_low() const;
};