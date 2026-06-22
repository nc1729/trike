#include <array>
#include <cstdint>
#include <string>
#include <sstream>

#include "common/t9.h"
#include "test/common/t9Test.h"
#include "test/test.h"


bool t9Test::def_ctor()
{
    TEST_START

    t9 t1;
    TEST_EQUAL(t1.get_value(), 0);

    TEST_END;
}

bool t9Test::int_ctor()
{
    TEST_START

    t9 t1{ 1000 };
    TEST_EQUAL(t1.get_str(), "aja");
    t9 t2{ 0 };
    TEST_EQUAL(t2.get_value(), 0);
    t9 t3{ -81 };
    TEST_EQUAL(t3.get_str(), "0C0");
    t9 t4{ 100000 };
    TEST_EQUAL(t4.get_value(), 1585);

    TEST_END;
}

bool t9Test::trifle_ctor()
{
    TEST_START

    t9 t1{ -13, 0, 13 };
    TEST_EQUAL(t1.get_str(), "m0M");
    t9 t2{ 12, 6, -1 };
    TEST_EQUAL(t2.get_value(), -729 + (27 * 6) + 12);

    TEST_END;
}

bool t9Test::str_ctor()
{
    TEST_START

    t9 t1("AbC");
    TEST_EQUAL(t1.get_str(), "AbC");
    TEST_EQUAL(t1.get_value(), -729 + (27 * 2) - 3);

    TEST_END;
}

bool t9Test::get_trit()
{
    TEST_START

    t9 t1;
    TEST_EQUAL(t1.get_trit(2), 0);
    t9 t2{ 9841 };
    TEST_EQUAL(t2.get_trit(6), 1);
    t9 t3{"0jk"};
    TEST_EQUAL(t3.get_trit(0), -1);
    TEST_EQUAL(t3.get_trit(1), 1);
    TEST_EQUAL(t3.get_trit(2), 1);
    TEST_EQUAL(t3.get_trit(4), 0);

    TEST_END;
}

bool t9Test::get_value()
{
    TEST_START

    t9 t1{ 28 };
    TEST_EQUAL(t1.get_value(), 28);

    t9 t2{ -1000 };
    TEST_EQUAL(t2.get_value(), -1000);

    t9 t3{ 1000000 };
    TEST_EQUAL(t3.get_value(), -3833);

    TEST_END;
}

bool t9Test::get_unsigned_value()
{
    TEST_START

    t9 t1{ 100 };
    TEST_EQUAL(t1.get_unsigned_value(), 100);
    t9 t2{"MMM"};
    TEST_EQUAL(t2.get_unsigned_value(), 9842);
    t9 t3;
    TEST_EQUAL(t3.get_unsigned_value(), 0);
    t9 t4{ 1000000 };
    TEST_EQUAL(t4.get_unsigned_value(), 15850);

    TEST_END;
}

bool t9Test::get_trit_array()
{
    TEST_START

    t9 t1{ 9839 };
    std::array<int8_t, 9> expected1{ {-1, 1, 1, 1, 1, 1, 1, 1, 1} };
    TEST_ARR_EQUAL(t1.get_trit_array(), expected1);
    t9 t2{ -243 };
    std::array<int8_t, 9> expected2{ {0, 0, 0, 0, 0, -1, 0, 0, 0} };
    TEST_ARR_EQUAL(t2.get_trit_array(), expected2);

    TEST_END;
}

bool t9Test::get_trifles()
{
    TEST_START

    t9 t1{ 729 - 3 };
    std::array<int, 3> expected1{ {-3, 0, 1 } };
    TEST_ARR_EQUAL(t1.get_trifles(), expected1);
    t9 t2{ -10 * 729 + 27 * 7 };
    std::array<int, 3> expected2{ {0, 7, -10 } };
    TEST_ARR_EQUAL(t2.get_trifles(), expected2);

    TEST_END;
}

bool t9Test::get_high()
{
    TEST_START

    t9 t1{ 729 };
    TEST_EQUAL(t1.get_high(), 1);
    t9 t2{ -23 };
    TEST_EQUAL(t2.get_high(), 0);
    t9 t3{ -9841 };
    TEST_EQUAL(t3.get_high(), -13);

    TEST_END;
}

bool t9Test::get_mid()
{
    TEST_START

    t9 t1{ 81 };
    TEST_EQUAL(t1.get_mid(), 3);
    t9 t2{ -11 };
    TEST_EQUAL(t2.get_mid(), 0);
    t9 t3{ -9841 };
    TEST_EQUAL(t3.get_mid(), -13);

    TEST_END;
}

bool t9Test::get_low()
{
    TEST_START

    t9 t1{ 5 };
    TEST_EQUAL(t1.get_low(), 5);
    t9 t2{ -27 };
    TEST_EQUAL(t2.get_low(), 0);
    t9 t3{ -9841 };
    TEST_EQUAL(t3.get_low(), -13);

    TEST_END;
}

bool t9Test::set_trit()
{
    TEST_START

    t9 t1;
    t1.set_trit(0, 1);
    TEST_EQUAL(t1.get_value(), 1);
    t1.set_trit(1, -1);
    TEST_EQUAL(t1.get_value(), -2);
    t1.set_trit(7, 1);
    TEST_EQUAL(t1.get_value(), 2185);
    t1.set_trit(7, 0);
    TEST_EQUAL(t1.get_value(), -2);

    TEST_END;
}

bool t9Test::set_high()
{
    TEST_START

    t9 t1;
    t1.set_high(12);
    TEST_EQUAL(t1.get_value(), 12 * 729);
    t1.set_high(-3);
    TEST_EQUAL(t1.get_value(), -3 * 729);
    t1.set_high(0);
    TEST_EQUAL(t1.get_value(), 0);

    TEST_END;
}

bool t9Test::set_mid()
{
    TEST_START

    t9 t1;
    t1.set_mid(-8);
    TEST_EQUAL(t1.get_value(), -8 * 27);
    t1.set_mid(11);
    TEST_EQUAL(t1.get_value(), 11 * 27);
    t1.set_mid(0);
    TEST_EQUAL(t1.get_value(), 0);

    TEST_END;
}

bool t9Test::set_low()
{
    TEST_START

    t9 t1;
    t1.set_low(5);
    TEST_EQUAL(t1.get_value(), 5);
    t1.set_low(-13);
    TEST_EQUAL(t1.get_value(), -13);
    t1.set_low(0);
    TEST_EQUAL(t1.get_value(), 0);

    TEST_END;
}

bool t9Test::get_high_char()
{
    TEST_START

    t9 t1{"a0f"};
    TEST_EQUAL(t1.get_high_char(), 'a');
    t9 t2{"Hfd"};
    TEST_EQUAL(t2.get_high_char(), 'H');
    t9 t3;
    TEST_EQUAL(t3.get_high_char(), '0');

    TEST_END;
}

bool t9Test::get_mid_char()
{
    TEST_START

    t9 t1{"kKg"};
    TEST_EQUAL(t1.get_mid_char(), 'K');
    t9 t2{"0gb"};
    TEST_EQUAL(t2.get_mid_char(), 'g');
    t9 t3;
    TEST_EQUAL(t3.get_mid_char(), '0');

    TEST_END;
}

bool t9Test::get_low_char()
{
    TEST_START

    t9 t1{"Ijj"};
    TEST_EQUAL(t1.get_low_char(), 'j');
    t9 t2{"l0M"};
    TEST_EQUAL(t2.get_low_char(), 'M');
    t9 t3;
    TEST_EQUAL(t3.get_low_char(), '0');

    TEST_END;
}

bool t9Test::get_str()
{
    TEST_START
    t9 t1{ 10 };
    TEST_EQUAL(t1.get_str(), "00j");

    t9 t2{ 754 };
    TEST_EQUAL(t2.get_str(), "aaB");

    t9 t3{ -9841 };
    TEST_EQUAL(t3.get_str(), "MMM");

    t9 t4{ 0 };
    TEST_EQUAL(t4.get_str(), "000");

    TEST_END;
}

bool t9Test::add()
{
    TEST_START

    t9 t1{ 10 };
    t9 t2{ -23 };
    TEST_EQUAL(t1 + t2, t9(-13));
    t9 t3{ 9841 };
    TEST_EQUAL(t1 + t3, t9(-9832));

    TEST_END;
}

bool t9Test::sub()
{
    TEST_START

    t9 t1{ -1000 };
    t9 t2{ 431 };
    TEST_EQUAL(t1 - t2, t9(-1431));
    t9 t3{ 9841 };
    TEST_EQUAL(t1 - t3, t9(8842));

    TEST_END;
}

bool t9Test::inc()
{
    TEST_START

    t9 t1{ 1 };
    ++t1;
    TEST_EQUAL(t1.get_value(), 2);
    t9 t2{ 9841 };
    ++t2;
    TEST_EQUAL(t2.get_value(), -9841);
    t9 t3{ -54 };
    ++t3;
    TEST_EQUAL(t3.get_value(), -53);

    TEST_END;
}

bool t9Test::dec()
{
    TEST_START

    t9 t1{ 1 };
    --t1;
    TEST_EQUAL(t1.get_value(), 0);
    t9 t2{ -9841 };
    --t2;
    TEST_EQUAL(t2.get_value(), 9841);
    t9 t3{ -54 };
    --t3;
    TEST_EQUAL(t3.get_value(), -55);

    TEST_END;
}

bool t9Test::equal()
{
    TEST_START
    
    t9 t1{ 729 - 27 * 6 + 11 };
    t9 t2{"aFk"};
    TEST_EQUAL(t1, t2);

    TEST_END;
}

bool t9Test::not_equal()
{
    TEST_START

    t9 t1{ 27 };
    t9 t2{ 100 };
    TEST_NEQUAL(t1, t2);
    TEST_END;
}

bool t9Test::less_than()
{
    TEST_START

    t9 t1{ 200 };
    t9 t2{ 1000 };
    TEST_LTHAN(t1, t2);

    t9 t3{ -1000 };
    TEST_LTHAN(t3, t1);

    t9 t4{ -4000 };
    TEST_LTHAN(t4, t3);

    TEST_END;
}

bool t9Test::less_than_or_equal()
{
    TEST_START

    t9 t1{ -72 };
    t9 t2{ 100 };
    TEST_LTHAN_OR_EQ(t1, t2);

    t9 t3{ 100 };
    TEST_LTHAN_OR_EQ(t2, t3);

    TEST_END;
}

bool t9Test::greater_than()
{
    TEST_START

    t9 t1{ 100 };
    t9 t2{ -100 };
    TEST_GTHAN(t1, t2);

    t9 t3{ -1000 };
    TEST_GTHAN(t2, t3);
    TEST_GTHAN(t1, t3);

    TEST_END;
}

bool t9Test::greater_than_or_equal()
{
    TEST_START

    t9 t1{ 100 };
    t9 t2{ -72 };
    TEST_GTHAN_OR_EQ(t1, t2);

    t9 t3{ 100 };
    TEST_GTHAN_OR_EQ(t1, t3);

    TEST_END;
}

bool t9Test::ternary_op()
{
    TEST_START

    t9 t1{"gbA"};
    t9 t2{"laM"};
    t9 op1{"hAM"}; // AND
    t9::ternary_op(t1, t2, op1);
    TEST_EQUAL(t1, t9("fAM"));

    TEST_END;
}


bool t9Test::add_with_carry()
{
    TEST_START
    t9 t1{ 100 };
    int8_t carry = 0;
    t9::add_with_carry(t1, t1, carry); // t1 = t1 + t1
    TEST_EQUAL(t1, t9(200));

    t9 t2{ 730 };
    carry = 1;
    t9::add_with_carry(t2, t9(-1), carry);
    TEST_EQUAL(t2, t9(730));

    t9 t3{ 82 };
    carry = -1;
    t9::add_with_carry(t3, t9(-1), carry);
    TEST_EQUAL(t3, t9(80));

    // check for overflow behaviour
    carry = 0;
    t9 t4{ 9841 };
    t9::add_with_carry(t4, t9(1), carry);
    TEST_EQUAL(carry, 1);
    TEST_EQUAL(t4, t9(-9841));

    // check for underflow behaviour
    carry = 0;
    t9 t5{ -9841 };
    t9::add_with_carry(t5, t9(-1), carry);
    TEST_EQUAL(carry, -1);
    TEST_EQUAL(t5, t9(9841));

    // += operation is add_with_carry with carry = 0
    t9 t6{ 27 };
    t6 += t9(28);
    TEST_EQUAL(t6, t9(55));

    TEST_END;
}

bool t9Test::zero()
{
    TEST_START
    
    t9 t1{ 1000 };
    t1.zero();
    TEST_EQUAL(t1, t9(0));

    TEST_END;
}

bool t9Test::flip()
{
    TEST_START

    t9 t1{ 27 };
    t1.flip();
    TEST_EQUAL(t1.get_value(), -27);
    t9 t2{"0cK"};
    t2.flip();
    TEST_EQUAL(t2.get_str(), "0Ck");
    t9 t3{ 0 };
    t9 t4{ 0 };
    t4.flip();
    TEST_EQUAL(t3, t4);

    TEST_END;
}

bool t9Test::get_sign()
{
    TEST_START
    
    t9 t1{ 9 };
    TEST_EQUAL(t1.get_sign(), 1);
    t9 t2{ 0 };
    TEST_EQUAL(t2.get_sign(), 0);
    t9 t3{ -200 };
    TEST_EQUAL(t3.get_sign(), -1);

    TEST_END;
}

bool t9Test::trit_shift()
{
    TEST_START

    t9 t1{"0aD"};
    t1.trit_shift(3);
    TEST_EQUAL(t1, t9("aD0"));
    t1.trit_shift(-3);
    TEST_EQUAL(t1, t9("0aD"));
    t9 t2{"fKa"};
    t9 t3{"00a"};
    t9::trit_shift(t2, t3, 6);
    TEST_EQUAL(t2, t9("a00"));
    TEST_EQUAL(t3, t9("afK"));
    t9::trit_shift(t2, t3, 20);
    TEST_EQUAL(t2, t9(0));
    TEST_EQUAL(t3, t9(0));

    TEST_END;
}


bool t9Test::stream_in()
{
    TEST_START

    std::stringstream s;
    s << "AbC";
    t9 t1;
    s >> t1;
    TEST_EQUAL(t1, t9("AbC"));

    TEST_END;
}

bool t9Test::stream_out()
{
    TEST_START
    
    std::stringstream s;
    std::string str;


    t9 t1{"abc"};
    s << t1;
    s >> str;
    TEST_EQUAL(str, "abc");

    TEST_END;
}
