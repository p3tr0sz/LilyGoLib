#include "chip_total.h"

uint32_t ChipTotal::new_steps(uint32_t total)
{
    if (!last_) {
        last_ = total;
        return 0;
    }
    const bool has_started_again = total < *last_;
    const uint32_t steps = has_started_again ? total : total - *last_;
    if (steps > MOST_AT_ONCE) return 0;
    last_ = total;
    return steps;
}
