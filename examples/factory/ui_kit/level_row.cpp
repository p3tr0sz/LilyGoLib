#include "level_row.h"

#include "cards.h"
#include "made.h"
#include "tappable_row.h"
#include "theme.h"

#include <utility>

/* The app hears it last: it may destroy the row. */
static LevelListener after(std::function<void(int32_t value)> write, LevelListener app)
{
    LevelListener both;
    both.moves = [write = std::move(write), moves = std::move(app.moves)](int32_t value) {
        write(value);
        if (moves) moves(value);
    };
    both.let_go = std::move(app.let_go);
    return both;
}

LevelRow::LevelRow(LevelListener listener)
    : page_(after([this](int32_t value) { write(value); }, std::move(listener))) {}

LevelRow::~LevelRow() { let_go_of_row(); }

void LevelRow::let_go_of_row()
{
    if (row_) lv_obj_remove_event_cb_with_user_data(row_, nullptr, this);
    row_ = text_ = nullptr;
}

static lv_obj_t *add_label(lv_obj_t *row, const char *text, const lv_font_t *font)
{
    lv_obj_t *const label = ui_made(lv_label_create(row));
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_SECONDARY, 0);
    return label;
}

lv_obj_t *LevelRow::build(lv_obj_t *card, const char *icon, const char *title, const LevelScale &scale, int32_t value)
{
    std::string page_title = title ? title : "";
    lv_obj_t *const row = ui_made(ui_create_card_item(card, icon, title, nullptr));
    page_.close();
    let_go_of_row();
    title_ = std::move(page_title);
    scale_ = scale;
    row_ = row;
    lv_obj_add_event_cb(row, row_gone_cb, LV_EVENT_DELETE, this);
    lv_obj_t *const last = lv_obj_get_child(row, -1);           /* the title */
    const lv_font_t *const font = lv_obj_get_style_text_font(last ? last : row, LV_PART_MAIN);
    lv_obj_t *const text = add_label(row, "", font);
    lv_obj_set_flex_grow(text, 1);
    lv_obj_set_style_text_align(text, LV_TEXT_ALIGN_RIGHT, 0);
    add_label(row, LV_SYMBOL_RIGHT, font);
    text_ = text;
    write(scale.nearest(value));
    ui_make_row_tappable(row, open_cb, this);
    return row;
}

void LevelRow::write(int32_t value)
{
    value_ = value;
    if (text_) lv_label_set_text(text_, scale_.text(value).text);
}

void LevelRow::show(int32_t value)
{
    write(scale_.nearest(value));
    page_.show(value);
}

void LevelRow::open_cb(lv_event_t *event)
{
    LevelRow &self = *static_cast<LevelRow *>(lv_event_get_user_data(event));
    self.page_.open(self.row_, self.title_.c_str(), self.scale_, self.value_);
}

void LevelRow::row_gone_cb(lv_event_t *event)
{
    LevelRow &self = *static_cast<LevelRow *>(lv_event_get_user_data(event));
    self.row_ = self.text_ = nullptr;
}
