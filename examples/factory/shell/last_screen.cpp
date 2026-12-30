#include "last_screen.h"

#include "ui_kit/try_build.h"

namespace {

constexpr size_t ROOM = 8 * 1024;           /* for five widgets and what LVGL needs to draw them */

lv_obj_t *make_black(lv_obj_t *layer)
{
    lv_obj_t *const last = ui_made(lv_obj_create(layer));
    lv_obj_remove_style_all(last);
    lv_obj_set_size(last, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(last, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(last, LV_OPA_COVER, 0);
    return last;
}

void add_picture(lv_obj_t *last, const lv_image_dsc_t &picture)
{
    lv_obj_t *const image = ui_made(lv_image_create(last));
    lv_image_set_src(image, &picture);
    lv_obj_center(image);
}

/* The shape of LV_SYMBOL_PAUSE, which no font has in this size: about that of the picture of "Power off", and on a small
 * display so much smaller that it stays clear of the text. */
struct PauseSign {
    int32_t height, bar_width, between_bars;
};
PauseSign pause_sign_for_display()
{
    const int32_t height = LV_MIN(112, lv_display_get_vertical_resolution(nullptr) * 2 / 5);
    return { height, height * 2 / 5, height / 7 };
}

void add_bar(lv_obj_t *last, const PauseSign &sign, int32_t from_middle)
{
    lv_obj_t *const bar = ui_made(lv_obj_create(last));
    lv_obj_remove_style_all(bar);
    lv_obj_set_size(bar, sign.bar_width, sign.height);
    lv_obj_set_style_radius(bar, 10, 0);
    lv_obj_set_style_bg_color(bar, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_align(bar, LV_ALIGN_CENTER, from_middle, 0);
}

void add_text(lv_obj_t *last, const char *text, const lv_font_t *font)
{
    lv_obj_t *const label = ui_made(lv_label_create(last));
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_align(label, LV_ALIGN_BOTTOM_MID, 0, -30);
}

/* On the top layer, or a message that is open would hide it. */
template <typename AddSign> OwnedObject show(const char *text, const lv_font_t *font, AddSign add_sign)
{
    OwnedObject last;
    const auto make = [&](lv_obj_t *layer) {
        last.reset(make_black(layer));
        add_sign(last.get());
        add_text(last.get(), text, font);
    };
    if (!ui_build_or_undo(lv_layer_top(), make, ROOM)) return nullptr;
    lv_refr_now(nullptr);
    return last;
}

}   // namespace

OwnedObject show_last_screen(const char *text, const lv_font_t *font, const lv_image_dsc_t &picture)
{
    return show(text, font, [&](lv_obj_t *last) { add_picture(last, picture); });
}

OwnedObject show_sleep_screen(const char *text, const lv_font_t *font)
{
    return show(text, font, [](lv_obj_t *last) {
        const PauseSign sign = pause_sign_for_display();
        for (const int side : { -1, 1 }) add_bar(last, sign, side * (sign.bar_width + sign.between_bars) / 2);
    });
}
