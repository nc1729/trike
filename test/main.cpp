#include "test/test.h"
#include "test/common/t9Test.h"
#include "test/tas/arithTest.h"
#include "test/tas/tasTest.h"

#include <iostream>
#include <stdexcept>

int main()
{
    try
    {
        run_test_family(t9Test::list, "t9Test");
        run_test_family(tasTest::list, "tasTest");
        run_test_family(arithTest::list, "arithTest");
    }
    catch (std::runtime_error const& e)
    {
        std::cerr << "Exception: " << e.what() << '\n';
    }
}
