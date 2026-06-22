#include <iostream>
#include <chrono>
#include <string>
#include <vector>

#include "common/t9.h"
#include "common/util.hpp"
#include "trike/Computer.h"

std::string speed_test()
{
    // loop INC A; JMP.NZ loop; HLT
    // Maa jC0 000 000 000
    std::string ternary = "MaajC0000000000";
    //std::string ternary = tas::tas(program, "000000");

    return ternary;
}

int main()
{
    std::string program = speed_test();

    trike::Computer computer;
    computer.load_program(program, 0);
    std::chrono::steady_clock clock;
    std::cout << "Program loaded\n";

    // with a high cycles per tick CPU will just run and run - makes for a clean test
    int cycles_per_tick = 1'000'000'000;
    computer.turn_on(0, cycles_per_tick, false);
    
    using namespace std::chrono_literals;
    auto start = clock.now();
    computer.tick();
    auto end = clock.now();

    size_t ms_elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    std::cout << "Time elapsed: " << ms_elapsed << "ms\n";
    std::cout << "Cycle count: " << computer.debugger.get_cycle_count() << '\n';
    std::cout << "Average operations per second: " << computer.debugger.get_cycle_count() * 1000.0 / ms_elapsed << '\n';

    computer.turn_off();
}

