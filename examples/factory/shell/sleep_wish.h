/**
 * @file  sleep_wish.h
 * @brief A click on a button of the watch puts the display to sleep, unless that click has just lit it.
 */
#pragma once

#include <cstdint>
#include <optional>

class SleepWish {
public:
    /* A click is reported 300 ms after the press at the latest, and a finger that wakes the watch may rest on the button. */
    static constexpr uint32_t LIT_IT_ITSELF_MS = 1000;

    void display_was_lit(uint32_t now_ms) { lit_at_ms_ = now_ms; }
    void button_was_clicked(uint32_t now_ms);

    bool take();        /* once for each wish */

private:
    std::optional<uint32_t> lit_at_ms_;
    bool is_wished_ = false;
};
