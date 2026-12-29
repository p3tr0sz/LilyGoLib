/**
 * @file  hold_press.h
 * @brief When a press-and-hold may run its action.
 *
 * The action runs only from still_down(), a report of the touch itself. A press can end without anybody
 * telling the control, so neither a timer nor an animation may decide that it was held long enough.
 *
 * Only time counts in which the finger was seen. While the UI stands still there are no reports, and the finger may have
 * done anything in between, so a longer gap between two reports counts for no more than a short one.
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

struct HoldLimits {
    uint32_t needed_ms;
    uint32_t late_ms;       /* how much later than it is due a report may come and still count in full */
    int32_t reach_px;       /* how far the finger may be from where it came down */
};

class HoldPress {
public:
    explicit HoldPress(const HoldLimits &limits) : limits_(limits) {}

    /* next_due_ms, of both reports: after how long the next one comes. 0 for a touch screen, which reports all the time. */

    /* A finger came down on the control. During an earlier press: the time starts again. */
    void press(uint32_t now, TouchPoint at = {}, uint32_t next_due_ms = 0);
    /* The finger is still down. True once per press: run the action now, then say acted(). */
    bool still_down(uint32_t now, TouchPoint at = {}, uint32_t next_due_ms = 0);
    /* The finger was lifted. True if it did not hold for long enough, so the person needs the hint. */
    bool release();
    /* The touch now means something else or was dropped: touch reset, scroll or swipe, control disabled. */
    void cancel();

    /* The hold goes on: the action still comes if the finger stays. */
    bool holding() const { return state_ == State::Holding; }
    /* Where the finger came down. */
    TouchPoint down_at() const { return down_at_; }
    /* What would count if a report came now, for a picture of the hold. After the hold it stays as it was. */
    uint32_t held_ms(uint32_t now) const;

    /* The action is running: only now is a click on the control meant. */
    bool acting() const { return state_ == State::Acting; }
    void acted();

private:
    enum class State : uint8_t { Idle, Holding, Drifted, Acting };

    bool within_reach(TouchPoint at) const;

    HoldLimits limits_;
    TouchPoint down_at_;
    uint32_t held_ms_ = 0;              /* up to the latest report */
    uint32_t reported_at_ = 0;
    uint32_t next_due_ms_ = 0;
    State state_ = State::Idle;
};
