#include "ui_last_screen.h"

#include "ui_define.h"       /* gives lv_font_montserrat_18 the size for the display of the board */
#include "services/steps/steps.h"

/* On the top layer, or a message that is open would hide it. */
lv_obj_t *ui_show_last_screen(const char *text, const lv_image_dsc_t &picture)
{
    lv_obj_t *const last = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(last);
    lv_obj_set_size(last, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(last, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(last, LV_OPA_COVER, 0);

    lv_obj_t *image = lv_image_create(last);
    lv_image_set_src(image, &picture);
    lv_obj_center(image);

    lv_obj_t *label = lv_label_create(last);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_18, LV_PART_MAIN);
    lv_obj_align(label, LV_ALIGN_BOTTOM_MID, 0, -30);
    lv_refr_now(nullptr);
    return last;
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

bool ui_switch_off(const lv_image_dsc_t &picture)
{
    if (!hw_can_shutdown()) return false;
    const hw_power_off_mode_t mode = hw_get_power_off_mode();
    lv_obj_t *const last = ui_show_last_screen(switching_off_text(mode), picture);
    step_counter().save_now();
    lv_delay_ms(mode == HW_POWER_OFF_SHUTDOWN ? 1000 : 600);
    if (hw_shutdown()) return true;
    lv_obj_delete(last);
    return false;
}

void ui_restart()
{
    ui_show_last_screen("Restarting...");
    step_counter().save_now();
    lv_delay_ms(300);
#ifdef ARDUINO
    ESP.restart();
#endif
}

void ui_say_not_switched_off()
{
    if (hw_get_power_off_mode() == HW_POWER_OFF_SHIP_MODE) {
        ui_msg_pop_up("Ship mode unavailable", "Disconnect USB-C, then try again.");
    } else {
        ui_msg_pop_up("Still on", "It could not switch off. Try again.");
    }
}
