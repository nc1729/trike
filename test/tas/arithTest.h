#pragma once

#include <vector>

#include "test/test.h"

namespace arithTest
{
    bool trit_shift_left_001();
    bool trit_shift_left_002();
    bool trit_shift_left_003();
    bool trit_shift_left_004();
    bool trit_shift_left_005();
    bool trit_shift_left_006();
    bool trit_shift_left_007();
    bool trit_shift_left_008();
    bool trit_shift_right_001();
    bool trit_shift_right_002();
    bool trit_shift_right_003();
    bool trit_shift_right_004();
    bool trit_shift_right_005();
    bool trit_shift_right_006();
    bool trit_shift_right_007();
    
    std::vector<TestFnPtr> static const list =
    {
        arithTest::trit_shift_left_001,
        arithTest::trit_shift_left_002,
        arithTest::trit_shift_left_003,
        arithTest::trit_shift_left_004,
        arithTest::trit_shift_left_005,
        arithTest::trit_shift_left_006,
        arithTest::trit_shift_left_007,
        arithTest::trit_shift_left_008,
        arithTest::trit_shift_right_001,
        arithTest::trit_shift_right_002,
        arithTest::trit_shift_right_003,
        arithTest::trit_shift_right_004,
        arithTest::trit_shift_right_005,
        arithTest::trit_shift_right_006,
        arithTest::trit_shift_right_007
    };
}
