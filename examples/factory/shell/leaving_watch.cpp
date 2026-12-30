#include "leaving_watch.h"

#include "last_screen.h"
#include "leaving_texts.h"
#include "ui_kit/try_build.h"

void LeavingWatch::leave(Leaving how)
{
    stop_asking();
    how_ = how;
    leave_unless(WorkSet());
}

void LeavingWatch::switch_off_unasked(const lv_image_dsc_t &picture)
{
    stop_asking();
    how_ = Leaving::PowerOff;
    if (!parts_.power.can_shut_down()) return say_still_on();
    say_goodbye(picture);
    end();
}

/* Unless something runs that is not in `accepted`: that is what the person knows of. Work can start while the last screen is
 * shown, so it is asked for again right before the end. */
void LeavingWatch::leave_unless(WorkSet accepted)
{
    if (how_ == Leaving::PowerOff && !parts_.power.can_shut_down()) return say_still_on();
    WorkSet running = running_work();
    if (!accepted.has_all_of(running)) return ask(running);
    say_goodbye(parts_.picture);
    running = running_work();
    if (accepted.has_all_of(running)) return end();
    last_screen_.reset();
    ask(running);
}

void LeavingWatch::say_goodbye(const lv_image_dsc_t &picture)
{
    const LastWords words = last_words(how_, parts_.power.kind());
    last_screen_ = how_ == Leaving::Sleep ? show_sleep_screen(words.text, parts_.font)
                                          : show_last_screen(words.text, parts_.font, picture);
    parts_.save();
    parts_.wait_ms(words.shown_ms);
}

/* In the simulator, which cannot go off or restart, the last screen stays. A watch that is still on would have no way out of
 * it. */
void LeavingWatch::end()
{
    switch (how_) {
    case Leaving::PowerOff:
        return end_in_power_off();
    case Leaving::Restart:
        return parts_.power.restart();
    case Leaving::Sleep:
        parts_.power.sleep();
        last_screen_.reset();
        return;
    }
}

void LeavingWatch::end_in_power_off()
{
    if (parts_.power.shut_down()) return;
    last_screen_.reset();
    say_still_on();
}

void LeavingWatch::say_still_on()
{
    const StillOnWords words = still_on_words(parts_.power.kind());
    parts_.say(words.title, words.text);
}

/* Without memory for the question the watch stays on, and a toast says why. */
void LeavingWatch::ask(WorkSet running)
{
    const WarningWords words = warning_words(how_, parts_.power.kind());
    try {
        const std::string text = what_is_cut_off(running);
        if (!question_.open(words.title, text.c_str(), { words.leave_anyway, "Cancel" }, MessageStyle::AdvisesAgainst)) return;
        look_timer_ = ui_start_timer([](lv_timer_t *timer) {
            static_cast<LeavingWatch *>(lv_timer_get_user_data(timer))->look_at_work();
        }, LOOK_EVERY_MS, this);
    } catch (const std::bad_alloc &) {
        stop_asking();
        return ui_say_no_memory();
    }
    named_ = running;
    quiet_since_ms_.reset();
    stays_on_.emplace();
}

void LeavingWatch::stop_asking()
{
    look_timer_.reset();
    question_.close();
    stays_on_.reset();
}

void LeavingWatch::answered(size_t button)
{
    stop_asking();
    if (button == 0) leave_unless(named_);
}

/* For work that started since, or again, the question is asked anew instead of getting another text: a finger that is already on
 * its button accepts only what it has read. */
void LeavingWatch::look_at_work()
{
    if (!question_.is_open()) return stop_asking();
    const WorkSet running = running_work();
    if (!named_.has_all_of(running)) return ask(running);
    if (!running.is_empty()) return quiet_since_ms_.reset();
    if (!quiet_since_ms_) quiet_since_ms_ = lv_tick_get();
    if (named_.is_empty() || lv_tick_elaps(*quiet_since_ms_) < FINISHED_AFTER_MS) return;
    named_ = WorkSet();
    question_.change_text(NOTHING_IS_CUT_OFF);
}
