#include "dark_display.h"

void DarkDisplay::go_dark(const DisplaySigns &signs, uint8_t lit_level)
{
    if (is_dark()) return;
    state_ = State::Dark;
    lit_level_ = lit_level;
    when_dark_ = signs;
    stage_.cover();
    stage_.fade_out();
    stage_.tell_app_dark();         /* last: it may close, or open a message */
}

bool DarkDisplay::light_when_wanted(const DisplaySigns &signs)
{
    if (state_ != State::Dark) return false;
    if (signs.messages != when_dark_.messages) {
        light_now();
        return true;
    }
    if (signs.idle_ms >= signs.now_ms - when_dark_.now_ms) return false;
    if (!show_picture()) return false;
    stage_.fade_in(lit_level_);
    finish();
    return true;
}

void DarkDisplay::light_now()
{
    light_at(lit_level_);
}

void DarkDisplay::light_at(uint8_t level)
{
    if (!show_picture()) return;
    stage_.set_level(level);
    finish();
}

uint8_t DarkDisplay::leave_unlit()
{
    stage_.uncover();
    state_ = State::Lit;
    return lit_level_;
}

/* false: it is not dark, or the app that is told asks for the light once more. */
bool DarkDisplay::show_picture()
{
    if (state_ != State::Dark) return false;
    state_ = State::Lighting;
    stage_.uncover();
    stage_.tell_app_lit();
    stage_.draw();
    return true;
}

void DarkDisplay::finish()
{
    state_ = State::Lit;
    stage_.note_activity();
}
