/**
 * @file  power_while_growing.h
 * @brief A PowerStaysOn for a file that comes in piece by piece from somebody who may go away without a word.
 */
#pragma once

#include "power.h"
#include "core/time/elapsed_time.h"

#include <optional>

/* One task. Whoever has it calls look() a few times a second, and done() when nobody will any more. */
class PowerWhileGrowing {
public:
    static constexpr uint32_t GIVEN_UP_AFTER_MS = 10 * 1000;      /* without a new piece */

    void look(uint32_t size, uint32_t now_ms);
    void done() { stays_on_.reset(); size_.reset(); }

private:
    std::optional<PowerStaysOn> stays_on_;
    std::optional<uint32_t> size_;
    ElapsedTime since_piece_;
};
