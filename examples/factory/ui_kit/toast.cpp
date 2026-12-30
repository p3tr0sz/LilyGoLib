#include "toast.h"

#include "core/memory/memory_room.h"
#include "fonts.h"
#include "theme.h"

#include <lvgl.h>

static constexpr size_t ROOM = 8 * 1024;        /* also for drawing it once */

static lv_obj_t *s_toast = nullptr;

static void toast_gone_cb(lv_event_t *event)
{
    if (lv_event_get_target_obj(event) == s_toast) s_toast = nullptr;
}

static void add_text(lv_obj_t *toast, const char *text)
{
    lv_obj_t *label = lv_label_create(toast);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, ui_caption_font(), 0);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
}

void ui_toast(const char *text, uint32_t shown_ms)
{
    if (!memory_has_room_for(HeapToAsk::kPsram, ROOM)) return;
    lv_obj_t *const last = s_toast;
    s_toast = lv_obj_create(lv_layer_top());
    lv_obj_set_size(s_toast, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(s_toast, UI_COLOR_CARD_FOCUS, 0);
    lv_obj_set_style_bg_opa(s_toast, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_toast, 0, 0);
    lv_obj_set_style_radius(s_toast, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_hor(s_toast, 28, 0);
    lv_obj_set_style_pad_ver(s_toast, 14, 0);
    lv_obj_remove_flag(s_toast, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(s_toast, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(s_toast, LV_ALIGN_BOTTOM_MID, 0, -24);
    lv_obj_add_event_cb(s_toast, toast_gone_cb, LV_EVENT_DELETE, nullptr);
    add_text(s_toast, text);
    if (last) lv_obj_delete(last);          /* not before, `text` may be from it */
    lv_obj_delete_delayed(s_toast, shown_ms);
}

void ui_toast(const char *text)
{
    ui_toast(text, UI_TOAST_MS);
}
