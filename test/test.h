#pragma once

#include <array>
#include <cstdint>
#include <iostream>
#include <vector>

#define TEST_START int64_t test_num = 0; try {

#define TEST_EQUAL(x, y) \
    test_num++;  \
    if (!((x) == (y)))      \
    {                     \
      std::cout << __func__ << ": Failure, test " << (test_num) << ": expected " << (x) << " == " << (y) << '\n'; \
      return false;       \
    }

#define TEST_VEC_EQUAL(x, y) \
    test_num++; \
    if (!((x) == (y))) \
    {                  \
      std::cout << __func__ << ": Failure, test " << (test_num) << ": expected "; \
      print_vector((x)); \
      std::cout << " == "; \
      print_vector((y)); \
      return false; \
    }

#define TEST_VEC_NEQUAL(x, y) \
    test_num++; \
    if (!((x) != (y))) \
    {                  \
      std::cout << __func__ << ": Failure, test " << (test_num) << ": expected "; \
      print_vector((x)); \
      std::cout << " != "; \
      print_vector((y)); \
      return false; \
    }

#define TEST_ARR_EQUAL(x, y) \
    test_num++; \
    if (!((x) == (y))) \
    {                  \
      std::cout << __func__ << ": Failure, test " << (test_num) << ": expected "; \
      print_array((x)); \
      std::cout << " == "; \
      print_array((y)); \
      return false; \
    }

#define TEST_ARR_NEQUAL(x, y) \
    test_num++; \
    if (!((x) != (y))) \
    {                  \
      std::cout << __func__ << ": Failure, test " << (test_num) << ": expected "; \
      print_array((x)); \
      std::cout << " != "; \
      print_array((y)); \
      return false; \
    }

#define TEST_NEQUAL(x, y) \
    test_num++; \
    if (!((x) != (y)))      \
    {                     \
      std::cout << __func__ << ": Failure, test " << (test_num) << ": expected " << (x) << " != " << (y) << '\n'; \
      return false;       \
    }

#define TEST_LTHAN(x, y) \
    test_num++; \
    if (!((x) < (y)))        \
    {                       \
        std::cout << __func__ << ": Failure, test " << (test_num) << ": expected " << (x) << " < " << (y) << '\n'; \
        return false;       \
    }

#define TEST_GTHAN(x, y) \
    test_num++; \
    if (!((x) > (y)))        \
    {                       \
        std::cout << __func__ << ": Failure, test " << (test_num) << " expected " << (x) << " > " << (y) << '\n'; \
        return false;       \
    }

#define TEST_LTHAN_OR_EQ(x, y) \
    test_num++; \
    if (!((x) <= (y)))         \
    {                          \
        std::cout << __func__ << ": Failure, test " << (test_num) << " expected " << (x) << " <= " << (y) << '\n'; \
        return false;          \
    }

#define TEST_GTHAN_OR_EQ(x, y) \
    test_num++; \
    if (!((x) >= (y)))         \
    {                          \
        std::cout << __func__ << ": Failure, test " << (test_num) << ": expected " << (x) << " >= " << (y) << '\n'; \
        return false;          \
    }

#define TEST_TRUE(x) \
    test_num++; \
    if (!(x)) \
    {         \
        std::cout << __func__ << ": Failure, test " << (test_num) << ": expected true, got false\n"; \
        return false; \
    }

#define TEST_FALSE(x) \
    test_num++; \
    if ((x)) \
    {         \
        std::cout << __func__ << ": Failure, test " << (test_num) << ": expected false, got true\n"; \
        return false; \
    }

#define TEST_ERR(str) std::cout << __func__ << ": Failure, threw error " << str << '\n';

#define TEST_END } catch (std::runtime_error const& err) { TEST_ERR(err.what()); return false; }  return true;

using TestFnPtr = bool (*)(void);

void run_test(TestFnPtr test_fn,
    int64_t& passing_tests);

void run_test_family(std::vector<TestFnPtr> const& test_family,
    std::string const& test_family_name);

template<typename T>
void print_vector(std::vector<T> const& vec)
{
    size_t length = vec.size();
    size_t index = 0;

    std::cout << "{";
    for (T const& el : vec)
    {
        std::cout << el;
        index++;
        if (index != length)
        {
            std::cout << ", ";
        }
    }
    std::cout << "}";
}

template<typename T, size_t N>
void print_array(std::array<T, N> const& arr)
{
    size_t index = 0;

    std::cout << "{";
    for (T const& el : arr)
    {
        std::cout << el;
        index++;
        if (index != N)
        {
            std::cout << ", ";
        }
    }
    std::cout << "}";
}
