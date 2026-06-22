#pragma once

#include "common/t9.h"
#include <vector>

namespace trike
{

class Memory
{
    // fill memory with default constructed trytes (all zeroes)
    // add some padding trytes at the end - this will catch the program counter overflowing
    // as 000 is a HALT instruction trike will crash at once
    // this makes checks for being in bounds unnecessary
    std::vector<t9> m_memory{PADDED_SIZE};

public:
    static int constexpr SIZE = 531441;
    static int constexpr PADDED_SIZE = SIZE + 16 - (SIZE % 16);
    static int constexpr HALF_SIZE = (SIZE - 1) / 2;
    Memory() 
    { 
        m_memory.resize(PADDED_SIZE); 
    }

    // access via int for speed
    // input integer should be in range [-HALF_SIZE, HALF_SIZE]
    t9& operator[](int addr) { return m_memory[addr + HALF_SIZE]; }

    // clear memory - should be run on startup
    void clear();

    friend class Debugger;
};
}