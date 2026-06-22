#include "common/t9.h"
#include "trike/Memory.h"

#include <algorithm>

namespace trike
{

void Memory::clear()
{
    std::fill(m_memory.begin(), m_memory.end(), t9());
}
}