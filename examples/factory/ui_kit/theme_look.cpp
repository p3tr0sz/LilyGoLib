#include "theme_look.h"

#include "styles.h"
#include "widget_styles.h"

#include <lvgl.h>
#include <lvgl_private.h>       /* what is in an lv_theme_t */

static lv_style_selector_t part_in(lv_part_t part, lv_state_t state)
{
    return static_cast<lv_style_selector_t>(part) | static_cast<lv_style_selector_t>(state);
}

static void glow_with_focus(lv_obj_t *widget)
{
    lv_obj_add_style(widget, &ui_styles.focus_glow, LV_STATE_FOCUSED);
    lv_obj_add_style(widget, &ui_styles.focus_glow, LV_STATE_FOCUS_KEY);
}

static void dress_button(lv_obj_t *button)
{
    lv_obj_add_style(button, &ui_widget_styles.button, LV_PART_MAIN);
    glow_with_focus(button);
    lv_obj_add_style(button, &ui_widget_styles.button_pressed, LV_STATE_PRESSED);
}

static void dress_slider(lv_obj_t *slider)
{
    lv_obj_add_style(slider, &ui_styles.slider_track, LV_PART_MAIN);
    lv_obj_add_style(slider, &ui_styles.accent_btn, LV_PART_INDICATOR);
    lv_obj_add_style(slider, &ui_styles.slider_knob, LV_PART_KNOB);
    glow_with_focus(slider);
}

static void dress_switch(lv_obj_t *control)
{
    lv_obj_add_style(control, &ui_widget_styles.switch_off, LV_PART_MAIN);
    lv_obj_add_style(control, &ui_widget_styles.switch_on, part_in(LV_PART_INDICATOR, LV_STATE_CHECKED));
    lv_obj_add_style(control, &ui_widget_styles.switch_knob, LV_PART_KNOB);
    glow_with_focus(control);
}

static void dress_dropdown(lv_obj_t *dropdown)
{
    lv_obj_add_style(dropdown, &ui_widget_styles.dropdown, LV_PART_MAIN);
    glow_with_focus(dropdown);
}

static void dress_dropdown_list(lv_obj_t *list)
{
    lv_obj_add_style(list, &ui_widget_styles.dropdown, 0);
    lv_obj_add_style(list, &ui_styles.accent_btn, part_in(LV_PART_SELECTED, LV_STATE_CHECKED));
}

static void dress_list(lv_obj_t *list) { lv_obj_add_style(list, &ui_widget_styles.list, 0); }

static void dress_menu_page(lv_obj_t *page) { lv_obj_add_style(page, &ui_widget_styles.menu_page, 0); }

static void dress_menu_row(lv_obj_t *row)
{
    lv_obj_add_style(row, &ui_styles.card, 0);
    lv_obj_add_style(row, &ui_styles.focus_glow, LV_STATE_FOCUS_KEY);
    lv_obj_add_style(row, &ui_styles.focus_glow, LV_STATE_PRESSED);
}

/* These too are made scrollable, so LVGL would work out a scrollbar for each of them in every repaint, which nothing draws.
 * The mode and not the flag: this runs before the constructor, which sets the flag again. */
static void dress_words_or_picture(lv_obj_t *widget) { lv_obj_set_scrollbar_mode(widget, LV_SCROLLBAR_MODE_OFF); }

struct WidgetLook {
    const lv_obj_class_t *made_by;
    void (*dress)(lv_obj_t *widget);
};

static const WidgetLook LOOKS[] = {
    { &lv_button_class, dress_button },
    { &lv_slider_class, dress_slider },
    { &lv_switch_class, dress_switch },
    { &lv_dropdown_class, dress_dropdown },
    { &lv_dropdownlist_class, dress_dropdown_list },
    { &lv_textarea_class, glow_with_focus },
    { &lv_list_class, dress_list },
    { &lv_menu_cont_class, dress_menu_row },
    { &lv_menu_page_class, dress_menu_page },
    { &lv_label_class, dress_words_or_picture },
    { &lv_image_class, dress_words_or_picture },
};

static void dress(lv_theme_t *, lv_obj_t *widget)
{
    ui_styles_init();
    for (const WidgetLook &look : LOOKS) {
        if (lv_obj_check_type(widget, look.made_by)) look.dress(widget);
    }
}

void ui_install_theme()
{
    static lv_theme_t *const lvgls_own = lv_display_get_theme(nullptr);
    static lv_theme_t ours;
    ours = *lvgls_own;
    lv_theme_set_parent(&ours, lvgls_own);
    lv_theme_set_apply_cb(&ours, dress);
    lv_display_set_theme(nullptr, &ours);
}

static lv_obj_tree_walk_res_t draw_again(lv_obj_t *widget, void *)
{
    lv_obj_invalidate(widget);
    return LV_OBJ_TREE_WALK_NEXT;
}

void ui_refresh_theme()
{
    ui_styles_refresh();
    ui_install_theme();
    lv_obj_tree_walk(lv_screen_active(), draw_again, nullptr);
}
