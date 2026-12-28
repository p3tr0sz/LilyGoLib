#include "time_left.h"

namespace timer {

uint32_t shown_seconds(uint32_t left_ms)
{
    return left_ms / 1000 + (left_ms % 1000 != 0);
}

/* Milliseconds by seconds are thousandths. */
uint32_t thousandths_left(uint32_t left_ms, uint32_t length_s)
{
    return length_s ? left_ms / length_s : 0;
}

}   // namespace timer
