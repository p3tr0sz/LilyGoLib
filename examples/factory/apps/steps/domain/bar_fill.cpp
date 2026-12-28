#include "bar_fill.h"

namespace steps {

int32_t bar_fill(uint32_t steps, uint32_t highest)
{
    if (highest == 0) return 0;
    return static_cast<int32_t>(uint64_t(steps) * FULL_BAR / highest);
}

}   // namespace steps
