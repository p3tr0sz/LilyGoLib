#include "picker_screen.h"

#include "screens.h"
#include "ui_kit/cards.h"
#include "ui_kit/made.h"

namespace qr_code {

static constexpr int32_t CODE_SIZE = 240;
static const char *const ROWS = "Device\nWiFi\nLocation\nWebsite";
static const char *const ROWS_WITHOUT_GNSS = "Device\nWiFi\nWebsite";

std::unique_ptr<AppScreen> create_picker_screen(const WatchInfo &watch)
{
    return std::make_unique<PickerScreen>(watch);
}

void PickerScreen::build(lv_obj_t *root)
{
    card_.build(root, CODE_SIZE);
    lv_obj_set_style_text_align(card_.status(), LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(card_.status(), LV_PCT(100));
    lv_label_set_long_mode(card_.status(), LV_LABEL_LONG_WRAP);

    lv_obj_t *card = ui_made(ui_create_card(root, nullptr));
    lv_obj_t *row = ui_made(ui_create_card_picker(card, LV_SYMBOL_LIST, "Show",
                                                  watch_.has_gnss() ? ROWS : ROWS_WITHOUT_GNSS, 0, nullptr));
    lv_obj_add_event_cb(lv_obj_get_child(row, -1), picked_cb, LV_EVENT_VALUE_CHANGED, this);
    show(QrTemplate::Device);
}

void PickerScreen::picked_cb(lv_event_t *event)
{
    PickerScreen &self = *static_cast<PickerScreen *>(lv_event_get_user_data(event));
    const uint32_t row = lv_dropdown_get_selected(lv_event_get_target_obj(event));
    self.show(self.watch_.has_gnss() ? template_in_row(row) : template_in_row_without_gnss(row));
}

void PickerScreen::show(QrTemplate kind)
{
    const QrText text = template_text(kind, watch_, QrText());
    card_.set_status(card_.show_code(text.c_str()) ? text.c_str() : "Too long for a QR code");
}

}   // namespace qr_code
