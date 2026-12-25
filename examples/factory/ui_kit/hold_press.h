/**
 * @file  hold_press.h
 * @brief When a press-and-hold may run its action.
 *
 * The action runs only from still_down(), a report of the touch itself. A press can end without anybody
 * telling the control, so neither a timer nor an animation may decide that it was held long enough.
 *
 * A finger that holds stays where it is. One that moves away from where it came down is dragging, however
 * slowly; it stays a drag when the finger comes back.
 */
#pragma once

#include <cstdint>

/* Where the finger is on the control. Always the same for a button or a key, which cannot move away. */
struct TouchPoint {
    int32_t x = 0, y = 0;
};

class HoldPress {
public:
    /* reach_px: how far the finger may be from where it came down. */
    HoldPress(uint32_t needed_ms, int32_t reach_px) : needed_ms_(needed_ms), reach_px_(reach_px) {}

    /* A finger came down on the control. During an earlier press: the time starts again. */
    void press(uint32_t now, TouchPoint at = {});
    /* The finger is still down. True once per press: run the action now, then say acted(). */
    bool still_down(uint32_t now, TouchPoint at = {});
    /* The finger was lifted. True if it did not hold for long enough, so the person needs the hint. */
    bool release();
    /* The touch now means something else or was dropped: touch reset, scroll or swipe, control disabled. */
    void cancel();

    /* The hold goes on: the action still comes if the finger stays. */
    bool holding() const { return state_ == State::Holding; }

    /* The action is running: only now is a click on the control meant. */
    bool acting() const { return state_ == State::Acting; }
    void acted();

private:
    enum class State : uint8_t { Idle, Holding, Drifted, Acting };

    bool within_reach(TouchPoint at) const;

    uint32_t needed_ms_;
    int32_t reach_px_;
    TouchPoint down_at_;
    uint32_t pressed_at_ = 0;
    State state_ = State::Idle;
};
