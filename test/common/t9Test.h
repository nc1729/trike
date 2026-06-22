#pragma once

#include <vector>

#include "test/test.h"

namespace t9Test
{
    bool def_ctor();
    bool int_ctor();
    bool trifle_ctor();
    bool str_ctor();

    bool get_trit();

    bool get_value();
    bool get_unsigned_value();

    bool get_trit_array();

    bool get_trifles();
    bool get_high();
    bool get_mid();
    bool get_low();

    bool set_trit();
    bool set_high();
    bool set_mid();
    bool set_low();

    bool get_high_char();
    bool get_mid_char();
    bool get_low_char();
    bool get_str();

    bool add();
    bool sub();

    bool inc();
    bool dec();

    bool equal();
    bool not_equal();
    bool less_than();
    bool less_than_or_equal();
    bool greater_than();
    bool greater_than_or_equal();

    bool ternary_op();

    bool add_with_carry();

    bool zero();
    bool flip();

    bool get_sign();

    bool trit_shift();

    bool stream_in();
    bool stream_out();

    std::vector<TestFnPtr> static const list =
    {
    t9Test::def_ctor,
    t9Test::int_ctor,
    t9Test::trifle_ctor,
    t9Test::str_ctor,
    t9Test::get_trit,
    t9Test::get_value,
    t9Test::get_unsigned_value,
    t9Test::get_trit_array,
    t9Test::get_trifles,
    t9Test::get_high,
    t9Test::get_mid,
    t9Test::get_low,
    t9Test::set_trit,
    t9Test::set_high,
    t9Test::set_mid,
    t9Test::set_low,
    t9Test::get_high_char,
    t9Test::get_mid_char,
    t9Test::get_low_char,
    t9Test::get_str,
    t9Test::add,
    t9Test::sub,
    t9Test::inc,
    t9Test::dec,
    t9Test::equal,
    t9Test::not_equal,
    t9Test::less_than,
    t9Test::less_than_or_equal,
    t9Test::greater_than,
    t9Test::greater_than_or_equal,
    t9Test::ternary_op,
    t9Test::add_with_carry,
    t9Test::zero,
    t9Test::flip,
    t9Test::get_sign,
    t9Test::trit_shift,
    t9Test::stream_in,
    t9Test::stream_out
    };
}
