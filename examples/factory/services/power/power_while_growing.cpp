#include "power.h"

void PowerWhileGrowing::look(uint32_t size, uint32_t now_ms)
{
    if (size_ != size) {
        size_ = size;
        since_piece_.start(now_ms);
        if (!stays_on_) stays_on_.emplace(RunningWork::Transfer);
    } else if (since_piece_.elapsed(now_ms) >= GIVEN_UP_AFTER_MS) {
        stays_on_.reset();
    }
}
