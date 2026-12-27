#include "labels.h"

#include "fonts.h"
#include "theme.h"

#include <string.h>

lv_obj_t *ui_create_caption(lv_obj_t *parent, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    if (!label) return nullptr;
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(label, ui_caption_font(), 0);
    return label;
}

lv_obj_t *ui_create_note(lv_obj_t *parent, const char *text)
{
    lv_obj_t *label = ui_create_caption(parent, text);
    if (!label) return nullptr;
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(label, LV_PCT(100));
    return label;
}

void ui_label_set_text_if_changed(lv_obj_t *label, const char *text)
{
    const char *shown = lv_label_get_text(label);
    if (shown && strcmp(shown, text) == 0) return;
    lv_label_set_text(label, text);
}
