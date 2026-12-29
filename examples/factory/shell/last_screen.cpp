#include "last_screen.h"

#include "ui_kit/try_build.h"

namespace {

constexpr size_t ROOM = 8 * 1024;           /* for three widgets and what LVGL needs to draw them */

lv_obj_t *build(lv_obj_t *layer, const char *text, const lv_font_t *font, const lv_image_dsc_t &picture)
{
    lv_obj_t *const last = ui_made(lv_obj_create(layer));
    lv_obj_remove_style_all(last);
    lv_obj_set_size(last, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(last, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(last, LV_OPA_COVER, 0);

    lv_obj_t *const image = ui_made(lv_image_create(last));
    lv_image_set_src(image, &picture);
    lv_obj_center(image);

    lv_obj_t *const label = ui_made(lv_label_create(last));
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_align(label, LV_ALIGN_BOTTOM_MID, 0, -30);
    return last;
}

}   // namespace

/* On the top layer, or a message that is open would hide it. */
OwnedObject show_last_screen(const char *text, const lv_font_t *font, const lv_image_dsc_t &picture)
{
    OwnedObject last;
    const auto make = [&](lv_obj_t *layer) { last.reset(build(layer, text, font, picture)); };
    if (!ui_build_or_undo(lv_layer_top(), make, ROOM)) return nullptr;
    lv_refr_now(nullptr);
    return last;
}
