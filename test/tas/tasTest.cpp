#include <array>
#include <cstdint>
#include <string>
#include <sstream>

#include "common/Address.h"
#include "tas/tas.h"
#include "test/tas/tasTest.h"
#include "test/test.h"


bool tasTest::halt()
{
    TEST_START

    std::string program = "main: HALT";
    std::string assembly = tas::tas(program, 0);
    std::string expected = "000";
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool tasTest::ternary_jump_1()
{
    TEST_START

    std::string program = "TJMP $abcdef, D, *";
    std::string assembly = tas::tas(program, 0);
    std::string expected = "0jF0d0defabc";
    TEST_EQUAL(assembly, expected);

    TEST_END;
}

bool tasTest::new_line_char()
{
    TEST_START
    std::string program = "SET AL, '\\n'";
    std::string assembly = tas::tas(program, 0);
    std::string expected = "la000j";
    TEST_EQUAL(assembly, expected);

    TEST_END
}