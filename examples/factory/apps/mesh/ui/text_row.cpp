#include "text_row.h"

#include "ui_kit/cards.h"
#include "ui_kit/made.h"

namespace mesh {

lv_obj_t *create_text_row(lv_obj_t *card, const TextRow &row, ScreenKeyboard &keyboard, lv_event_cb_t done, void *user_data)
{
    lv_obj_t *const field = ui_made(lv_textarea_create(card));
    lv_textarea_set_one_line(field, true);
    lv_textarea_set_max_length(field, row.most_letters);
    lv_textarea_set_placeholder_text(field, row.when_empty);
    lv_obj_set_width(field, 1);
    lv_obj_set_flex_grow(field, 1);
    ui_made(ui_create_card_item(card, row.icon, row.title, field));
    keyboard.serve(field);
    lv_obj_add_event_cb(field, done, LV_EVENT_READY, user_data);
    return field;
}

}   // namespace mesh
