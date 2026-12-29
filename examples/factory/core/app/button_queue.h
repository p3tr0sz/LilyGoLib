/**
 * @file  button_queue.h
 * @brief Presses of the board's buttons on their way from the thread that reports them to the UI thread.
 *
 * One thread adds, one takes, and neither waits for the other or needs memory. Each press is an entry of its own, so two
 * fast clicks are two, in their order.
 */
#pragma once

#include "app_instance.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

struct PressedButton {
    AppButton button;
    ButtonPress press;
};

class ButtonQueue {
public:
    /* More than a person presses while the UI thread is busy. What does not fit is lost. */
    static constexpr uint32_t CAPACITY = 16;

    void add(PressedButton pressed)
    {
        const uint32_t added = added_.load(std::memory_order_relaxed);
        if (added - taken_.load(std::memory_order_acquire) == CAPACITY) return;
        presses_[added % CAPACITY] = pressed;
        added_.store(added + 1, std::memory_order_release);
    }

    /* The oldest one. false: there is none. */
    bool take(PressedButton &pressed)
    {
        const uint32_t taken = taken_.load(std::memory_order_relaxed);
        if (taken == added_.load(std::memory_order_acquire)) return false;
        pressed = presses_[taken % CAPACITY];
        taken_.store(taken + 1, std::memory_order_release);
        return true;
    }

    /* All so far. By the thread that takes. */
    void forget() { taken_.store(added_.load(std::memory_order_acquire), std::memory_order_release); }

private:
    std::array<PressedButton, CAPACITY> presses_{};
    std::atomic<uint32_t> added_{ 0 }, taken_{ 0 };
};
