#pragma once

#include <vector>

#include "test/test.h"

namespace tasTest
{
    bool halt();
    bool ternary_jump_1();
    bool new_line_char();
    
    std::vector<TestFnPtr> static const list =
    {

        tasTest::halt,
        tasTest::ternary_jump_1,
        tasTest::new_line_char,
    };
}
