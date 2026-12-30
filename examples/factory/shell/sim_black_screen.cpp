#ifndef ARDUINO

#include "sim_black_screen.h"

lv_obj_t *sim_create_black_screen(const char *hint)
{
    lv_obj_t *black = lv_obj_create(lv_layer_top());
    lv_obj_set_size(black, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(black, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(black, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(black, 0, 0);
    lv_obj_set_style_radius(black, 0, 0);
    lv_obj_remove_flag(black, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *label = lv_label_create(black);
    lv_label_set_text(label, hint);
    lv_obj_set_style_text_color(label, lv_color_hex(0x333333), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_align(label, LV_ALIGN_BOTTOM_MID, 0, -12);
    return black;
}

lv_obj_t *sim_create_dim_layer()
{
    lv_obj_t *const veil = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(veil);
    lv_obj_set_size(veil, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(veil, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(veil, LV_OPA_60, 0);
    lv_obj_remove_flag(veil, LV_OBJ_FLAG_CLICKABLE);
    return veil;
}

#endif
