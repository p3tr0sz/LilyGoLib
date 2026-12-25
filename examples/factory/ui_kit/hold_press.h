/**
 * @file  hold_press.h
 * @brief When a press-and-hold may run its action.
 *
 * The action runs only from still_down(), a report of the touch itself. A press can end without anybody
 * telling the control, so neither a timer nor an animation may decide that it was held long enough.
 */
#pragma once

#include <cstdint>

class HoldPress {
public:
    explicit HoldPress(uint32_t needed_ms) : needed_ms_(needed_ms) {}

    /* A finger came down on the control. During an earlier press: the time starts again. */
    void press(uint32_t now);
    /* The finger is still down on the control. True once per press: run the action now, then say acted(). */
    bool still_down(uint32_t now);
    /* The finger was lifted. True if that was too early, so the person needs the hint. */
    bool release();
    /* Any other end: touch reset, scroll or swipe, finger off the control, control disabled. */
    void cancel();

    /* The action is running: only now is a click on the control meant. */
    bool acting() const { return state_ == State::Acting; }
    void acted();

private:
    enum class State : uint8_t { Idle, Holding, Acting };

    uint32_t needed_ms_;
    uint32_t pressed_at_ = 0;
    State state_ = State::Idle;
};
