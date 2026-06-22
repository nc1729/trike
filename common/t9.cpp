#include <array>
#include <cassert>
#include <cstdint> // int8_t
#include <iostream>
#include <string>
#include <string_view>

#include "common/constants.h"
#include "common/t9.h"

t9::t9(int64_t n)
{
    m_low = n % 27;
    n /= 27;
    if (m_low > 13)
    {
        m_low -= 27;
        ++n;
    }
    else if (m_low < -13)
    {
        m_low += 27;
        --n;
    }

    m_mid = n % 27;
    n /= 27;
    if (m_mid > 13)
    {
        m_mid -= 27;
        ++n;
    }
    else if (m_mid < -13)
    {
        m_mid += 27;
        --n;
    }

    m_high = n % 27;
    if (m_high > 13)
    {
        m_high -= 27;
    }
    else if (m_high < -13)
    {
        m_high += 27;
    }
}

t9::t9(int8_t low, int8_t mid, int8_t high)
{
    assert(low <= 13 && low >= -13);
    assert(mid <= 13 && mid >= -13);
    assert(high <= 13 && high >= -13);

    m_low = low;
    m_mid = mid;
    m_high = high;
}

t9::t9(std::string_view str)
{
    assert(str.length() == 3);

    size_t low_index = constants::schars.find(str[2]);
    size_t mid_index = constants::schars.find(str[1]);
    size_t high_index = constants::schars.find(str[0]);

    assert(low_index != std::string::npos);
    assert(mid_index != std::string::npos);
    assert(high_index != std::string::npos);

    m_low = static_cast<int>(low_index) - 13;
    m_mid = static_cast<int>(mid_index) - 13;
    m_high = static_cast<int>(high_index) - 13;
}

int t9::get_value() const
{
    return static_cast<int>(m_low) + 27 * static_cast<int>(m_mid) + 729 * static_cast<int>(m_high);
}

int t9::get_unsigned_value() const
{
    int value = get_value();
    return value < 0 ? value + 19683 : value;
}

std::array<int8_t, 9> t9::get_trit_array() const
{
    std::array<int8_t, 9> out{ {0, 0, 0, 0, 0, 0, 0, 0, 0} };
    std::array<int8_t, 3> const& low_trits = constants::trit_table[m_low + 13];
    std::array<int8_t, 3> const& mid_trits = constants::trit_table[m_mid + 13];
    std::array<int8_t, 3> const& high_trits = constants::trit_table[m_high + 13];

    out[0] = low_trits[0];
    out[1] = low_trits[1];
    out[2] = low_trits[2];
    out[3] = mid_trits[0];
    out[4] = mid_trits[1];
    out[5] = mid_trits[2];
    out[6] = high_trits[0];
    out[7] = high_trits[1];
    out[8] = high_trits[2];

    return out;
}

int t9::get_trit(size_t index) const
{
    switch (index)
    {
    case 0:
    case 1:
    case 2:
        {
            std::array<int8_t, 3> const& low_trits = constants::trit_table[m_low + 13];
            return low_trits[index];
        }
        break;
    case 3:
    case 4:
    case 5:
        {
            std::array<int8_t, 3> const& mid_trits = constants::trit_table[m_mid + 13];
            return mid_trits[index - 3];
        }
        break;
    case 6:
    case 7:
    case 8:
        {
            std::array<int8_t, 3> const& high_trits = constants::trit_table[m_high + 13];
            return high_trits[index - 6];
        }
        break;
    default:
        throw std::invalid_argument("Invalid trit index");
        break;
    }
}

char t9::get_high_char() const
{
    return constants::schars[m_high + 13];
}

char t9::get_mid_char() const
{
    return constants::schars[m_mid + 13];
}

char t9::get_low_char() const
{
    return constants::schars[m_low + 13];
}

std::string t9::get_str() const
{
    std::string out = "000";

    out[0] = constants::schars[m_high + 13];
    out[1] = constants::schars[m_mid + 13];
    out[2] = constants::schars[m_low + 13];

    return out;
}

void t9::set_trit(size_t index, int val)
{
    switch (index)
    {
        case 0:
        case 1:
        case 2:
            {
                std::array<int8_t, 3> low_trits = constants::trit_table[m_low + 13];
                low_trits[index] = static_cast<int8_t>(val);
                m_low = low_trits[0] + 3 * low_trits[1] + 9 * low_trits[2];
            }
            break;
        case 3:
        case 4:
        case 5:
            {
                std::array<int8_t, 3> mid_trits = constants::trit_table[m_mid + 13];
                mid_trits[index - 3] = static_cast<int8_t>(val);
                m_mid = mid_trits[0] + 3 * mid_trits[1] + 9 * mid_trits[2];
            }
            break;
        case 6:
        case 7:
        case 8:
            {
                std::array<int8_t, 3> high_trits = constants::trit_table[m_high + 13];
                high_trits[index - 6] = static_cast<int8_t>(val);
                m_high = high_trits[0] + 3 * high_trits[1] + 9 * high_trits[2];
            }
            break;
        default:
            throw std::invalid_argument("Invalid trit index");
            break;
    }
}

t9 t9::operator-() const
{
    t9 out;
    out.m_low = -m_low;
    out.m_mid = -m_mid;
    out.m_high = -m_high;

    return out;
}

t9& t9::operator+=(t9 const& rhs)
{
    int8_t carry = 0;
    m_low += rhs.m_low;
    if (m_low > 13)
    {
        m_low -= 27;
        carry = 1;
    }
    else if (m_low < -13)
    {
        m_low += 27;
        carry = -1;
    }

    m_mid += (rhs.m_mid + carry);
    if (m_mid > 13)
    {
        m_mid -= 27;
        carry = 1;
    }
    else if (m_mid < -13)
    {
        m_mid += 27;
        carry = -1;
    }
    else
    {
        carry = 0;
    }

    m_high += (rhs.m_high + carry);
    if (m_high > 13)
    {
        m_high -= 27;
    }
    else if (m_high < -13)
    {
        m_high += 27;
    }

    return *this;
}

t9& t9::operator-=(t9 const& rhs)
{
    int8_t carry = 0;
    m_low -= rhs.m_low;
    if (m_low > 13)
    {
        m_low -= 27;
        carry = 1;
    }
    else if (m_low < -13)
    {
        m_low += 27;
        carry = -1;
    }

    m_mid += (-rhs.m_mid + carry);
    if (m_mid > 13)
    {
        m_mid -= 27;
        carry = 1;
    }
    else if (m_mid < -13)
    {
        m_mid += 27;
        carry = -1;
    }
    else
    {
        carry = 0;
    }

    m_high += (-rhs.m_high + carry);
    if (m_high > 13)
    {
        m_high -= 27;
    }
    else if (m_high < -13)
    {
        m_high += 27;
    }

    return *this;
}

t9 operator+(t9 lhs, t9 const& rhs)
{
    lhs += rhs;
    return lhs;
}

t9 operator-(t9 lhs, t9 const& rhs)
{
    lhs -= rhs;
    return lhs;
}

t9& t9::operator++()
{
    ++m_low;
    if (m_low == 14)
    {
        m_low = -13;
        ++m_mid;
        if (m_mid == 14)
        {
            m_mid = -13;
            ++m_high;
            if (m_high == 14)
            {
                m_high = -13;
            }
        }
    }

    return *this;
}

t9& t9::operator--()
{
    --m_low;
    if (m_low == -14)
    {
        m_low = 13;
        --m_mid;
        if (m_mid == -14)
        {
            m_mid = 13;
            --m_high;
            if (m_high == -14)
            {
                m_high = 13;
            }
        }
    }

    return *this;
}

bool t9::operator==(t9 const& rhs) const
{
    return m_low == rhs.m_low && m_mid == rhs.m_mid && m_high == rhs.m_high;
}

bool t9::operator!=(t9 const& rhs) const
{
    return !(*this == rhs);
}

bool t9::operator<(t9 const& rhs) const
{
    int lhs_value = this->get_value();
    int rhs_value = rhs.get_value();

    return lhs_value < rhs_value;
}

bool t9::operator<=(t9 const& rhs) const
{
    int lhs_value = this->get_value();
    int rhs_value = rhs.get_value();

    return lhs_value <= rhs_value;
}

bool t9::operator>(t9 const& rhs) const
{
    return !(*this <= rhs);
}

bool t9::operator>=(t9 const& rhs) const
{
    return !(*this < rhs);
}

void t9::ternary_op(t9& t1, t9 const& t2, t9 const& op)
{
    std::array<int8_t, 9> t1_trits = t1.get_trit_array();
    std::array<int8_t, 9> t2_trits = t2.get_trit_array();
    std::array<int8_t, 9> op_trits = op.get_trit_array();

    for (size_t i = 0; i < 9; i++)
    {
        // (-1, -1) maps to op_trit -4 which maps to trit 8 in op
        // (see truth table layout in header file)
        int op_trit_index = 4 + 3 * t1_trits[i] + t2_trits[i];
        
        int8_t new_trit = op_trits[op_trit_index];
        t1.set_trit(i, new_trit);
    }
}

void t9::add_with_carry(t9& t1, t9 const& t2, int8_t& carry)
{
    t1.m_low += (t2.m_low + carry);
    if (t1.m_low > 13)
    {
        t1.m_low -= 27;
        carry = 1;
    }
    else if (t1.m_low < -13)
    {
        t1.m_low += 27;
        carry = -1;
    }
    else
    {
        carry = 0;
    }

    t1.m_mid += (t2.m_mid + carry);
    if (t1.m_mid > 13)
    {
        t1.m_mid -= 27;
        carry = 1;
    }
    else if (t1.m_mid < -13)
    {
        t1.m_mid += 27;
        carry = -1;
    }
    else
    {
        carry = 0;
    }

    t1.m_high += (t2.m_high + carry);
    if (t1.m_high > 13)
    {
        t1.m_high -= 27;
        carry = 1;
    }
    else if (t1.m_high < -13)
    {
        t1.m_high += 27;
        carry = -1;
    }
    else
    {
        carry = 0;
    }
}

/*
void t9::add_with_carry(t9& t1, t9 const& t2, int8_t&& carry)
{
    t1.m_low += (t2.m_low + carry);
    if (t1.m_low > 13)
    {
        t1.m_low -= 27;
        carry = 1;
    }
    else if (t1.m_low < -13)
    {
        t1.m_low += 27;
        carry = -1;
    }
    else
    {
        carry = 0;
    }

    t1.m_mid += (t2.m_mid + carry);
    if (t1.m_mid > 13)
    {
        t1.m_mid -= 27;
        carry = 1;
    }
    else if (t1.m_mid < -13)
    {
        t1.m_mid += 27;
        carry = -1;
    }
    else
    {
        carry = 0;
    }

    t1.m_high += (t2.m_high + carry);
    if (t1.m_high > 13)
    {
        t1.m_high -= 27;
        carry = 1;
    }
    else if (t1.m_high < -13)
    {
        t1.m_high += 27;
        carry = -1;
    }
    else
    {
        carry = 0;
    }
}
*/

void t9::zero()
{
    m_low = 0;
    m_mid = 0;
    m_high = 0;
}

void t9::flip()
{
    m_low = -m_low;
    m_mid = -m_mid;
    m_high = -m_high;
}

int t9::get_sign() const
{
    int value = this->get_value();
    if (value > 0)
    {
        return 1;
    }
    else if (value < 0)
    {
        return -1;
    }
    else
    {
        return 0;
    }
}

bool t9::is_zero() const
{
    return m_low == 0 && m_mid == 0 && m_high == 0;
}

void t9::trit_shift(int shift)
{
    if (shift > 8 || shift < -8)
    {
        // shifted everything off the end, zero out
        zero();
        return;
    }

    if (shift == 0)
    {
        // nothing to do
        return;
    }

    std::array<int8_t, 9> trits = get_trit_array();
    if (shift > 0)
    {
        // shift left
        for (int i = 8; i >= shift; --i)
        {
            trits[i] = trits[i - shift];
        }

        for (int i = 0; i < shift; ++i)
        {
            trits[i] = 0;
        }
    }
    else if (shift < 0)
    {
        // shift right
        shift = -shift;
        for (int i = 0; i < 9 - shift; ++i)
        {
            trits[i] = trits[i + shift];
        }

        for (int i = 0; i < shift; ++i)
        {
            trits[8 - i] = 0;
        }
    }

    m_low = trits[0] + 3 * trits[1] + 9 * trits[2];
    m_mid = trits[3] + 3 * trits[4] + 9 * trits[5];
    m_high = trits[6] + 3 * trits[7] + 9 * trits[8];
}

void t9::trit_shift(t9& low, t9& high, int shift)
{
    if (shift > 17 || shift < -17)
    {
        // shifted everything off the end, zero out
        low.zero();
        high.zero();
        return;
    }

    if (shift == 0)
    {
        // nothing to do
        return;
    }

    // make big trit array to hold all 18 trits
    std::array<int8_t, 18> trits;
    std::array<int8_t, 9> low_trits = low.get_trit_array();
    std::array<int8_t, 9> high_trits = high.get_trit_array();
    for (size_t i = 0; i < 9; i++)
    {
        trits[i] = low_trits[i];
        trits[i + 9] = high_trits[i];
    }

    if (shift > 0)
    {
        // shift left
        for (int i = 17; i >= shift; --i)
        {
            trits[i] = trits[i - shift];
        }

        for (int i = 0; i < shift; ++i)
        {
            trits[i] = 0;
        }
    }
    else if (shift < 0)
    {
        // shift right
        shift = -shift;
        for (int i = 0; i < 18 - shift; ++i)
        {
            trits[i] = trits[i + shift];
        }

        for (int i = 0; i < shift; ++i)
        {
            trits[17 - i] = 0;
        }
    }

    low.m_low = trits[0] + 3 * trits[1] + 9 * trits[2];
    low.m_mid = trits[3] + 3 * trits[4] + 9 * trits[5];
    low.m_high = trits[6] + 3 * trits[7] + 9 * trits[8];
    high.m_low = trits[9] + 3 * trits[10] + 9 * trits[11];
    high.m_mid = trits[12] + 3 * trits[13] + 9 * trits[14];
    high.m_high = trits[15] + 3 * trits[16] + 9 * trits[17];
}

std::ostream& operator<<(std::ostream& os, t9 const& t)
{
    os << t.get_str();
    return os;
}

std::istream& operator>>(std::istream& is, t9& t)
{
    char low = '\0';
    char mid = '\0';
    char high = '\0';
    is >> high >> mid >> low;
    if (!is)
    {
        // bad input stream - stop here before we try to build a tryte
        return is;
    }

    // check for correct input
    size_t low_index = constants::schars.find(low);
    size_t mid_index = constants::schars.find(mid);
    size_t high_index = constants::schars.find(high);
    if (low_index == std::string::npos || mid_index == std::string::npos || high_index == std::string::npos)
    {
        throw std::runtime_error("Bad input chars for tryte");
    }

    t = t9(static_cast<int8_t>(low_index) - 13, static_cast<int8_t>(mid_index) - 13, static_cast<int8_t>(high_index) - 13);

    return is;
}