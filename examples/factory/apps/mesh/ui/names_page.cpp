#include "names_page.h"

#include "text_row.h"
#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/toast.h"

namespace mesh {

void NamesPage::open(lv_obj_t *from)
{
    page_.open(from, "My name", [this](lv_obj_t *page) { build(page); });
}

void NamesPage::build(lv_obj_t *page)
{
    keyboard_.begin(page);
    lv_obj_t *const card = ui_made(ui_create_card(page, nullptr));
    long_name_ = create_text_row(card, { LV_SYMBOL_EDIT, "Name", "", LONGEST_OWN_LONG_NAME }, keyboard_, typed_cb, this);
    short_name_ = create_text_row(card, { LV_SYMBOL_EDIT, "Short", "", LONGEST_SHORT_NAME }, keyboard_, typed_cb, this);
    ui_made(ui_create_note(card, "Everybody nearby sees these names. The short one has up to 4 letters."));
    show_names();
}

/* What was kept may be shorter than what was typed. */
void NamesPage::show_names()
{
    const NodeNames &names = session_.names();
    lv_textarea_set_text(long_name_, names.long_name);
    lv_textarea_set_text(short_name_, names.short_name);
}

void NamesPage::take_over()
{
    if (!session_.rename(lv_textarea_get_text(long_name_), lv_textarea_get_text(short_name_))) ui_toast("The name was not saved");
    show_names();
}

void NamesPage::typed_cb(lv_event_t *event)
{
    static_cast<NamesPage *>(lv_event_get_user_data(event))->take_over();
}

}   // namespace mesh
