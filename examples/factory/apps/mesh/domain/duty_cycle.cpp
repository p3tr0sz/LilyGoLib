#include "duty_cycle.h"

#include <algorithm>
#include <numeric>

namespace mesh {

void DutyCycle::go_to(uint32_t now_ms)
{
    const uint32_t passed_ms = now_ms - part_began_ms_;
    if (passed_ms > INT32_MAX) {            /* the clock went back */
        part_began_ms_ = now_ms;
        return;
    }
    const size_t parts = std::min<size_t>(passed_ms / PART_MS, PARTS);
    std::copy_backward(sent_ms_.begin(), sent_ms_.end() - parts, sent_ms_.end());
    std::fill_n(sent_ms_.begin(), parts, 0);
    part_began_ms_ += passed_ms / PART_MS * PART_MS;
}

void DutyCycle::sent(uint32_t now_ms, uint32_t air_ms)
{
    go_to(now_ms);
    sent_ms_[0] += air_ms;
}

uint32_t DutyCycle::used_ms(uint32_t now_ms)
{
    go_to(now_ms);
    return std::accumulate(sent_ms_.begin(), sent_ms_.end(), uint32_t(0));
}

bool DutyCycle::allows(uint32_t now_ms, uint32_t air_ms, uint8_t percent)
{
    return used_ms(now_ms) + air_ms <= HOUR_MS / 100 * percent;
}

bool DutyCycle::has_used_less(uint32_t now_ms, uint8_t percent, uint32_t parts)
{
    return used_ms(now_ms) < HOUR_MS / 100 * percent / parts;
}

}   // namespace mesh
