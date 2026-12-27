/**
 * @file  dark_display.h
 * @brief The display goes dark while the watch goes on: the open app, music, scans and the desktop run, and nothing sleeps.
 *
 * What lights it again presses nothing. Before the backlight comes on, the app has been told and its picture is drawn,
 * because coming on slowly holds up the UI thread for as long as it takes. UI thread only.
 */
#pragma once

#include <cstdint>

/* What the watch does for it. */
class DarkStage {
public:
    /* From cover() to uncover() touches and keys count as activity and do nothing else. A finger that is down at either
     * of them does nothing more until it is lifted. */
    virtual void cover() = 0;
    virtual void uncover() = 0;

    virtual void fade_out() = 0;                /* both return when it is done */
    virtual void fade_in(uint8_t level) = 0;
    virtual void set_level(uint8_t level) = 0;

    virtual void tell_app_dark() = 0;           /* either may close the app */
    virtual void tell_app_lit() = 0;
    virtual void draw() = 0;                    /* returns when the picture is on the display */
    virtual void note_activity() = 0;           /* the timeout starts again */

protected:
    ~DarkStage() = default;
};

/* What says that somebody wants the display. */
struct DisplaySigns {
    uint32_t now_ms;        /* read before idle_ms, or a touch from before may look like one since */
    uint32_t idle_ms;       /* since the last touch, button or key, or since something kept the display lit */
    uint32_t messages;      /* shown so far */
};

class DarkDisplay {
public:
    explicit DarkDisplay(DarkStage &stage) : stage_(stage) {}

    /* Until the backlight is on again. */
    bool is_dark() const { return state_ != State::Lit; }

    /* `lit_level` is what it comes back to. */
    void go_dark(const DisplaySigns &signs, uint8_t lit_level);

    /* Lights the display when somebody has touched the watch, or a message has opened, since it went dark. true: it did. */
    bool light_when_wanted(const DisplaySigns &signs);

    void light_now();                   /* for what wants to be seen: at the level from before, without fading in */
    void light_at(uint8_t level);       /* somebody has just chosen it */

    /* No longer dark, but not lit either: the watch goes on to sleep. Returns the level to come back to. */
    uint8_t leave_unlit();

private:
    enum class State : uint8_t { Lit, Dark, Lighting };

    bool show_picture();
    void finish();

    DarkStage &stage_;
    State state_ = State::Lit;
    uint8_t lit_level_ = 0;
    DisplaySigns when_dark_ = {};
};
