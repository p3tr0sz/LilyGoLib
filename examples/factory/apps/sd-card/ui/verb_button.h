/**
 * @file  verb_button.h
 * @brief A button that says what a tap does now, and changes that by itself while a person uses it.
 */
#pragma once

#include <lvgl.h>

namespace sd_card {

struct TapHandler {
    void (*callback)(void *user_data);      /* from LVGL: it must not throw */
    void *user_data;
};

class VerbButton {
public:
    /* Hidden. Throws std::bad_alloc. */
    void build(lv_obj_t *card, const char *icon, const char *title, const TapHandler &on_tap);

    /* Each does something only if it changes what is there. */
    void show(const char *verb);
    void show_nothing();                    /* its place stays, so that nothing moves when it is back */
    void hide();

    /* What a person sees and taps. The work may be a step further. */
    bool says(const char *verb) const;
    lv_obj_t *widget() const { return button_; }        /* what takes the focus */

private:
    static void tap_cb(lv_event_t *event);
    void change_to(const char *verb);

    TapHandler on_tap_{};
    lv_obj_t *row_ = nullptr, *button_ = nullptr;
    const char *verb_ = nullptr;            /* nullptr: none can be seen */
    bool counts_ = false;                   /* the press: it began on the verb that is still there */
};

}   // namespace sd_card
