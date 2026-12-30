/**
 * @file  leaving_watch.h
 * @brief How the watch goes off, restarts or sleeps, for the Power app, the power menu and the low battery alike: the question
 *        when something runs, the last screen, what has to be saved, and what follows when it is still on after all.
 */
#pragma once

#include "services/display/display.h"
#include "services/power/power.h"
#include "ui_kit/message_box.h"
#include "ui_kit/owned.h"

#include <optional>

struct LeavingParts {
    PowerSwitch &power;
    void (*save)();                                     /* what the watch would forget. It may come twice */
    void (*wait_ms)(uint32_t ms);                       /* while the last screen is read; LVGL does nothing meanwhile */
    void (*say)(const char *title, const char *text);   /* a message, when the watch is still on */
    const lv_font_t *font;                              /* of the last screen */
    const lv_image_dsc_t &picture;                      /* on it, but for sleep */
};

/* One for the whole watch, and never destroyed: the question belongs to nobody's page. UI thread only. */
class LeavingWatch final : public WatchLeaver {
public:
    explicit LeavingWatch(const LeavingParts &parts) : parts_(parts) {}
    ~LeavingWatch() = default;
    LeavingWatch(const LeavingWatch &) = delete;
    LeavingWatch &operator=(const LeavingWatch &) = delete;

    /* A question that is still open is about an earlier wish, and closes. It also does, and nothing ends, when something comes over
     * it or the display goes dark. Without memory for one the person is told to hold again.
     * When there is none for the same wish within HOLD_AGAIN_MS either, it goes through unasked: or a watch short of memory could
     * not be ended at all. */
    void leave(Leaving how) override;

    /* For the low battery, with its own picture. It asks nobody: LowBattery (services/power/low_battery.h) has waited for what
     * must not be cut off, and the battery ends the rest soon anyway. */
    void switch_off_unasked(const lv_image_dsc_t &picture);

private:
    /* More often than LVGL reads its input, and in the same round before that, as its timer is the newer one: so what comes over
     * the question is seen before anybody can answer it and uncover the question. */
    static constexpr uint32_t LOOK_EVERY_MS = 10;
    static constexpr uint32_t FINISHED_AFTER_MS = 2000;     /* without any work: a transfer has gaps between its files */
    static constexpr uint32_t UNANSWERED_MS = 60 * 1000;    /* then nobody is there, and it only keeps the display lit */
    static constexpr uint32_t HOLD_AGAIN_MS = 10 * 1000;
    static constexpr uint32_t HOLD_AGAIN_READ_MS = 4000;    /* three lines on a toast */

    struct Unasked {
        Leaving how;
        uint32_t at_ms;
    };

    /* false: there was no memory to ask, and the watch is on. */
    [[nodiscard]] bool leave_unless(WorkSet accepted);
    void say_goodbye(const lv_image_dsc_t &picture);
    void end();
    void end_in_power_off();
    void say_still_on();

    [[nodiscard]] bool ask(WorkSet running);            /* false: no memory, and no question is open */
    bool show_question(WorkSet running);
    bool is_told_to_hold_again(Leaving how) const;
    void tell_to_hold_again();
    void stop_asking();
    void answered(size_t button);
    void look_at_work();

    const LeavingParts parts_;
    Leaving how_ = Leaving::PowerOff;
    OwnedObject last_screen_;

    std::optional<Unasked> unasked_;        /* the last wish that there was no memory to ask about */
    WorkSet named_;                         /* what the open question says; nothing when it says that all has finished */
    std::optional<uint32_t> quiet_since_ms_;
    std::optional<ScreenStaysOn> stays_on_;
    MessageBox question_{ [this](size_t button) { answered(button); } };
    OwnedTimer look_timer_;
};
