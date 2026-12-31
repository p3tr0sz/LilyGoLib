#include "sleep_wish.h"

#include <utility>

void SleepWish::button_was_clicked(uint32_t now_ms)
{
    if (lit_at_ms_ && now_ms - *lit_at_ms_ < LIT_IT_ITSELF_MS) return;
    lit_at_ms_.reset();
    is_wished_ = true;
}

bool SleepWish::take() { return std::exchange(is_wished_, false); }
