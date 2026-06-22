#include <cstdint>
#include <vector>
#include <iostream>

#include "test/test.h"

void run_test(TestFnPtr test_fn,
    int64_t& passing_tests)
{
    if (test_fn())
    {
        passing_tests += 1;
    }
    return;
}

void run_test_family(std::vector<TestFnPtr> const& test_family,
    std::string const& test_family_name)
{
    std::cout << "Running test family " << test_family_name << '\n';
    int64_t passing_tests = 0;
    int64_t number_of_tests = test_family.size();
    for (auto& test : test_family)
    {
        run_test(test, passing_tests);
    }
    std::cout << passing_tests << " of " << number_of_tests << " tests passed.\n";
}
