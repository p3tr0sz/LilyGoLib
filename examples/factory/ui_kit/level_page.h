/**
 * @file  level_page.h
 * @brief A page to set one level: minus, the number, plus and a bar. For a row that opens it see level_row.h.
 */
#pragma once

#include "level_controls.h"
#include "sub_page.h"

/* A member of the screen that opens it, with the rules of a SubPage (sub_page.h). UI thread only.
 *
 * The listener hears nothing before the person moves something, `moves` at each step and `let_go` once after them, with
 * the last value: at the latest when the page is left, or when the shell takes the focus and the fingers from an app
 * that closes. It hears nothing once this object is gone, and may destroy it.
 *
 * With an encoder `let_go` comes when the editing of the bar ends, by a short or a long press, or when the focus goes on.
 * Without touch only the bar can be reached, not minus and plus: one click of the encoder moves it by 1.
 *
 *     LevelPage effect_{ { [this](int32_t effect) { haptics_.try_tap_effect(effect); },
 *                          [this](int32_t effect) { haptics_.choose_tap_effect(effect); } } }; */
class LevelPage {
public:
    explicit LevelPage(LevelListener listener) : listener_(std::make_shared<const LevelListener>(std::move(listener))) {}
    ~LevelPage() { if (controls_) controls_->forget(); }
    LevelPage(const LevelPage &) = delete;
    LevelPage &operator=(const LevelPage &) = delete;

    /* As SubPage::open(). A value outside the scale is shown as the one next to it, and nobody hears of that. */
    bool open(lv_obj_t *from, const char *title, const LevelScale &scale, int32_t value);
    void close() { page_.close(); }
    bool is_open() const { return controls_ != nullptr; }

    /* On the open page, for a value that came from elsewhere, or when `moves` takes another than it was given: that one
     * is let go then. Does nothing when it is not open. */
    void show(int32_t value);

private:
    void left();

    const LevelControls::Listener listener_;
    LevelControls *controls_ = nullptr;         /* until the page begins to go; kept by the controls */
    SubPage page_{ [this] { left(); } };
};
