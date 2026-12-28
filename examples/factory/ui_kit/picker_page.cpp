#include "picker_page.h"

#include "feedback.h"
#include "fonts.h"
#include "page.h"
#include "page_slide.h"
#include "pill_row.h"
#include "styles.h"
#include "theme.h"

#include <cstring>

static constexpr uint32_t TIME_TO_SEE_THE_MARK_MS = 200;
static constexpr size_t LONGEST_CHOICE = 64;
static constexpr lv_obj_flag_t IS_HEADER = LV_OBJ_FLAG_USER_1;

static void mark(lv_obj_t *list, int32_t chosen)
{
    for (int32_t i = 0; i < static_cast<int32_t>(lv_obj_get_child_count(list)); i++) {
        lv_obj_t *const row = lv_obj_get_child(list, i);
        if (!lv_obj_has_flag(row, IS_HEADER)) lv_obj_set_flag(lv_obj_get_child(row, -1), LV_OBJ_FLAG_HIDDEN, i != chosen);
    }
}

static void chosen_cb(lv_event_t *event)
{
    lv_obj_t *const row = lv_event_get_current_target_obj(event), *const list = lv_obj_get_parent(row);
    lv_obj_t *const dropdown = static_cast<lv_obj_t *>(lv_event_get_user_data(event));
    const int32_t chosen = lv_obj_get_index(row);
    mark(list, chosen);
    if (static_cast<int32_t>(lv_dropdown_get_selected(dropdown)) != chosen) {
        lv_dropdown_set_selected(dropdown, static_cast<uint32_t>(chosen));
        lv_obj_send_event(dropdown, LV_EVENT_VALUE_CHANGED, nullptr);
    }
    ui_feedback(Feedback::Tap);
    ui_slide_page_out(static_cast<lv_obj_t *>(lv_obj_get_user_data(list)), TIME_TO_SEE_THE_MARK_MS);
}

static void add_header(lv_obj_t *list, const char *text)
{
    lv_obj_t *const row = ui_create_pill_row(list);
    lv_obj_add_flag(row, IS_HEADER);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_top(row, 12, 0);
    lv_obj_t *const label = ui_add_pill_row_text(row, text);
    lv_obj_set_style_text_font(label, ui_caption_font(), 0);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_SECONDARY, 0);
}

static void add_choice(lv_obj_t *list, const char *text, lv_obj_t *dropdown)
{
    lv_obj_t *const row = ui_create_pill_row(list);
    ui_add_pill_row_text(row, text);
    lv_obj_t *const check = lv_label_create(row);
    lv_label_set_text(check, LV_SYMBOL_OK);
    lv_obj_add_style(check, &ui_styles.accent_text, 0);
    lv_obj_set_style_text_font(check, ui_button_font(), 0);
    lv_obj_add_event_cb(row, chosen_cb, LV_EVENT_CLICKED, dropdown);
}

/* One row each, so a row and its option have the same number. */
static void add_options(lv_obj_t *list, lv_obj_t *dropdown)
{
    const char *option = lv_dropdown_get_options(dropdown);
    while (*option) {
        const size_t length = strcspn(option, "\n");
        char text[LONGEST_CHOICE];
        lv_strlcpy(text, option, LV_MIN(length + 1, sizeof(text)));
        if (text[0] == UI_PICKER_HEADER_PREFIX) add_header(list, text + 1);
        else add_choice(list, text, dropdown);
        option += option[length] ? length + 1 : length;
    }
}

void ui_open_picker_page(lv_obj_t *row, const char *title, lv_obj_t *dropdown)
{
    if (lv_obj_has_state(dropdown, LV_STATE_DISABLED)) return;
    lv_obj_t *const list = ui_push_page(row, title ? title : "");
    add_options(list, dropdown);
    const int32_t chosen = static_cast<int32_t>(lv_dropdown_get_selected(dropdown));
    mark(list, chosen);
    lv_obj_t *const row_in_use = lv_obj_get_child(list, chosen);
    if (!row_in_use || lv_obj_has_flag(row_in_use, IS_HEADER)) return;
    lv_obj_update_layout(list);
    lv_obj_scroll_to_view(row_in_use, LV_ANIM_OFF);
}
