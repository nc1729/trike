#pragma once

#include <array>
#include <cstdint> // int8_t
#include <iostream>
#include <string>
#include <string_view>

// t9 - implementation of 9-trit tryte
// can take values in -9841 to 9841
class t9
{
    // as a compromise between storing trits directly (and multiplying to get values)
    // or storing values directly (looking up trits in giant table or moduloing by 3 a lot to get trits)
    // store 3-trit values as int8_ts, and then consult trit_table to get trits
    int8_t m_low = 0;
    int8_t m_mid = 0;
    int8_t m_high = 0;

public:

    // constructors
    t9() : m_low{ 0 }, m_mid{ 0 }, m_high{ 0 } {};
    // integer constructor - does divisions, so potentially slow
    // must be called explicitly
    explicit t9(int64_t n);
    t9(int8_t low, int8_t mid, int8_t high);
    // generate low, mid and high from septavingt char equivalents ('M' -> -13, etc)
    t9(std::string_view str);

    // get integer representations of tryte
    int get_value() const;
    int get_unsigned_value() const;

    std::array<int8_t, 9> get_trit_array() const;
    int get_trit(size_t index) const;
    // returns an array of 3 ints corresponding to the
    // low, middle, high 3 trits (with values between -13 and 13 inclusive)
    std::array<int, 3> get_trifles() const { return {m_low, m_mid, m_high}; }
    int inline get_high() const { return m_high; }
    int inline get_mid() const { return m_mid; }
    int inline get_low() const { return m_low; }

    // convert tryte to string representations, for display
    char get_high_char() const;
    char get_mid_char() const;
    char get_low_char() const;
    std::string get_str() const;

    // helper functions for setting signed trit values
    void set_trit(size_t index, int val);
    void inline set_high(int val) { m_high = static_cast<int8_t>(val); }
    void inline set_mid(int val) { m_mid = static_cast<int8_t>(val); }
    void inline set_low(int val) { m_low = static_cast<int8_t>(val); }

    t9 operator-() const;

    t9& operator+=(t9 const& rhs);
    t9& operator-=(t9 const& rhs);
    friend t9 operator+(t9 lhs, t9 const& rhs);
    friend t9 operator-(t9 lhs, t9 const& rhs);

    t9& operator++();
    t9& operator--();
    
    bool operator==(t9 const& rhs) const;
    bool operator!=(t9 const& rhs) const;
    bool operator<(t9 const& rhs) const;
    bool operator<=(t9 const& rhs) const;
    bool operator>(t9 const& rhs) const;
    bool operator>=(t9 const& rhs) const;

    // tritwise ternary op - t1[i] = TOP(t1[i], t2[i])
    // defined by trits in op tryte
    // these trits encode the truth table of the operation
    //           t2 in
    //      | + | 0 | - |
    //    + | 8 | 7 | 6 |
    // t1 0 | 5 | 4 | 3 |
    // in - | 2 | 1 | 0 |
    //
    // therefore AND(t1, t2) = MIN(t1, t2) = TOP(t1, t2, $MIH)
    static void ternary_op(t9& t1, t9 const& t2, t9 const& op);

    // addition with carry
    static void add_with_carry(t9& t1, t9 const& t2, int8_t& carry);
    //static void add_with_carry(t9& t1, t9 const& t2, int8_t&& carry);

    // set tryte to zero
    void zero();
    // flip trits: + -> -, - -> +, 0 -> 0
    void flip();

    int get_sign() const;

    bool is_zero() const;

    void trit_shift(int shift);
    static void trit_shift(t9& low, t9& high, int shift);

    // stream extraction and insertion operators
    friend std::ostream& operator<<(std::ostream& os, t9 const& t);
    friend std::istream& operator>>(std::istream& is, t9& t);

};