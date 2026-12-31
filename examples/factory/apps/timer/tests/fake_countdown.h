/**
 * @file  fake_countdown.h
 * @brief Timers whose time the test sets, and that keep their recent lengths in no file.
 */
#pragma once

#include "services/clock/clock.h"

#include <algorithm>
#include <array>
#include <vector>

namespace timer {

class FakeCountdown : public Countdown {
public:
    bool start(uint32_t seconds) override
    {
        if (seconds == 0 || seconds > LONGEST_S) return false;
        length = seconds;
        left = seconds * 1000;
        now = CountdownState::Running;
        return true;
    }
    void pause() override { if (now == CountdownState::Running) now = CountdownState::Paused; }
    void resume() override { if (now == CountdownState::Paused) now = CountdownState::Running; }
    void cancel() override { now = CountdownState::Idle; }

    CountdownState state() const override { return now; }
    uint32_t left_ms() const override
    {
        times_read++;
        return now == CountdownState::Idle ? 0 : left;
    }
    uint32_t length_s() const override { return length; }

    CountdownState now = CountdownState::Idle;
    uint32_t left = 0, length = 0;
    mutable int times_read = 0;
};

/* It is the first timer itself, as most tests have no other. */
class FakeCountdowns final : public FakeCountdown, public Countdowns {
public:
    Countdown &at(size_t slot) override { return slot ? others[slot - 1] : static_cast<FakeCountdown &>(*this); }
    const Countdown &at(size_t slot) const override { return const_cast<FakeCountdowns *>(this)->at(slot); }

    uint32_t recent_length_s(size_t index) const override { return index < recent.size() ? recent[index] : 0; }
    bool remember_length(uint32_t seconds) override
    {
        remembered.push_back(seconds);
        recent.erase(std::remove(recent.begin(), recent.end(), seconds), recent.end());
        recent.insert(recent.begin(), seconds);
        if (recent.size() > MOST_RECENT) recent.pop_back();
        return can_save;
    }

    std::array<FakeCountdown, SLOTS - 1> others;
    std::vector<uint32_t> recent, remembered;
    bool can_save = true;
};

}   // namespace timer
