/**
 * @file  fake_countdown.h
 * @brief A timer whose time the test sets, and that keeps its recent lengths in no file.
 */
#pragma once

#include "services/clock/clock.h"

#include <algorithm>
#include <vector>

namespace timer {

class FakeCountdown final : public Countdown {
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

    uint32_t recent_length_s(size_t index) const override { return index < recent.size() ? recent[index] : 0; }
    bool remember_length(uint32_t seconds) override
    {
        remembered.push_back(seconds);
        recent.erase(std::remove(recent.begin(), recent.end(), seconds), recent.end());
        recent.insert(recent.begin(), seconds);
        if (recent.size() > MOST_RECENT) recent.pop_back();
        return can_save;
    }

    CountdownState now = CountdownState::Idle;
    uint32_t left = 0, length = 0;
    std::vector<uint32_t> recent, remembered;
    bool can_save = true;
    mutable int times_read = 0;
};

}   // namespace timer
