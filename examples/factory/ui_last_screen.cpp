#include "ui_last_screen.h"

#include "ui_define.h"       /* gives lv_font_montserrat_18 the size for the display of the board */

lv_obj_t *ui_show_last_screen(const char *text, const lv_image_dsc_t &picture)
{
    lv_obj_t *const before = lv_screen_active();
    lv_obj_t *const last = lv_obj_create(nullptr);
    lv_screen_load(last);
    lv_obj_set_style_bg_color(last, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_radius(last, 0, 0);

    lv_obj_t *image = lv_image_create(last);
    lv_image_set_src(image, &picture);
    lv_obj_center(image);

    lv_obj_t *label = lv_label_create(last);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_18, LV_PART_MAIN);
    lv_obj_align(label, LV_ALIGN_BOTTOM_MID, 0, -30);
    lv_refr_now(nullptr);
    return before;
}

void ui_leave_last_screen(lv_obj_t *screen_before)
{
    lv_obj_t *const last = lv_screen_active();
    lv_screen_load(screen_before);
    lv_obj_delete(last);
}

static const char *switching_off_text(hw_power_off_mode_t mode)
{
    switch (mode) {
    case HW_POWER_OFF_SHIP_MODE:
        return "Entering ship mode...";
    case HW_POWER_OFF_DEEP_SLEEP:
        return "Entering deep sleep...";
    case HW_POWER_OFF_SHUTDOWN:
    default:
        return "Powering off...";
    }
}

void ui_switch_off(const lv_image_dsc_t &picture)
{
    const hw_power_off_mode_t mode = hw_get_power_off_mode();
    ui_show_last_screen(switching_off_text(mode), picture);
    lv_delay_ms(mode == HW_POWER_OFF_SHUTDOWN ? 1000 : 600);
    hw_shutdown();
}
