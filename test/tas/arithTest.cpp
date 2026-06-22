#include <array>
#include <cstdint>
#include <string>
#include <sstream>

#include "common/util.hpp"
#include "tas/tas.h"
#include "test/tas/arithTest.h"
#include "test/test.h"


bool arithTest::trit_shift_left_001()
{
    TEST_START

    std::string program = "main: 2 << 1";
    std::string assembly = tas::tas(program, 0);
    std::string expected = util::int_to_le_str(2 * 3);
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool arithTest::trit_shift_left_002()
{
    // ints are LONG, so don't overflow at 9841
    TEST_START
    std::string program = "main: 2 << 10";
    std::string assembly = tas::tas(program, 0);
    std::string expected = util::int_to_le_str(2 * 59049); // 3**10
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool arithTest::trit_shift_left_003()
{
    // too big a shift, end up at 0
    TEST_START
    std::string program = "main: 2 << 20";
    std::string assembly = tas::tas(program, 0);
    std::string expected = util::int_to_le_str(0);
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool arithTest::trit_shift_left_004()
{
    // shift a short
    TEST_START
    std::string program = "main: $abc << 3";
    std::string assembly = tas::tas(program, 0);
    std::string expected = "bc0";
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool arithTest::trit_shift_left_005()
{
    // short overflow
    TEST_START
    std::string program = "main: $abc << 10";
    std::string assembly = tas::tas(program, 0);
    std::string expected = "000";
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool arithTest::trit_shift_left_006()
{
    // shift a long
    TEST_START
    std::string program = "main: $abcdef << 12";
    std::string assembly = tas::tas(program, 0);
    std::string expected = "000ef0";
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool arithTest::trit_shift_left_007()
{
    // long overflow
    TEST_START
    std::string program = "main: $abcdef << 300";
    std::string assembly = tas::tas(program, 0);
    std::string expected = "000000";
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool arithTest::trit_shift_left_008()
{
    TEST_START
    std::string program = ".const VALUE 3; main: LOAD A, $abcdef << VALUE";
    std::string assembly = tas::tas(program, 0);
    std::string expected = "ea0ef0bcd";
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool arithTest::trit_shift_right_001()
{
    TEST_START

    std::string program = "main: 8 >> 1";
    std::string assembly = tas::tas(program, 0);
    std::string expected = "00c000"; // 8 = 00..00+0- -> 00..00+0 = 3
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool arithTest::trit_shift_right_002()
{
    // shift out of range
    TEST_START
    std::string program = "main: 10 >> 4";
    std::string assembly = tas::tas(program, 0);
    std::string expected = util::int_to_le_str(0);
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool arithTest::trit_shift_right_003()
{
    // shift a short
    TEST_START
    std::string program = "main: $abc >> 3";
    std::string assembly = tas::tas(program, 0);
    std::string expected = "0ab";
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool arithTest::trit_shift_right_004()
{
    // short overflow
    TEST_START
    std::string program = "main: $abc >> 10";
    std::string assembly = tas::tas(program, 0);
    std::string expected = "000";
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool arithTest::trit_shift_right_005()
{
    // shift a long
    TEST_START
    std::string program = "main: $abcdef >> 12";
    std::string assembly = tas::tas(program, 0);
    std::string expected = "0ab000";
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool arithTest::trit_shift_right_006()
{
    // long overflow
    TEST_START
    std::string program = "main: $abcdef >> 18";
    std::string assembly = tas::tas(program, 0);
    std::string expected = "000000";
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool arithTest::trit_shift_right_007()
{
    TEST_START
        std::string program = ".const VALUE 3; main: LOAD A, $abcdef >> VALUE";
    std::string assembly = tas::tas(program, 0);
    std::string expected = "ea0cde0ab";
    TEST_EQUAL(assembly, expected);

    TEST_END;
}
