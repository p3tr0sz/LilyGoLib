#include "detail_rows.h"

#include "ui_kit/cards.h"
#include "ui_kit/screen_size.h"

#include <string.h>

namespace ble_scan {

struct Title {
    const char *icon;
    const char *text;
};

/* In the order of Detail. */
static constexpr Title TITLES[] = {
    { LV_SYMBOL_BLUETOOTH, "Name" },   { LV_SYMBOL_SETTINGS, "Address" }, { LV_SYMBOL_WIFI, "Signal" },
    { LV_SYMBOL_LIST, "Type" },        { LV_SYMBOL_REFRESH, "Seen" },     { LV_SYMBOL_LIST, "Service" },
    { LV_SYMBOL_SAVE, "Mfg Data" },    { LV_SYMBOL_SETTINGS, "Adv" },
};
static_assert(sizeof(TITLES) / sizeof(TITLES[0]) == DeviceDetails::COUNT, "one title for each detail");

DetailRows::DetailRows()
{
    for (Value &value : values_) lv_subject_init_string(&value.subject, value.text, nullptr, sizeof(value.text), "--");
}

DetailRows::~DetailRows()
{
    for (Value &value : values_) lv_subject_deinit(&value.subject);
}

void DetailRows::show(const DeviceDetails &details)
{
    for (size_t i = 0; i < values_.size(); i++) {
        if (strcmp(values_[i].text, details.texts[i]) != 0) lv_subject_copy_string(&values_[i].subject, details.texts[i]);
    }
}

void DetailRows::build(lv_obj_t *card)
{
    for (size_t i = 0; i < values_.size(); i++) {
        lv_obj_t *label = create_value_row(card, TITLES[i].icon, TITLES[i].text, "--");
        lv_label_bind_text(label, &values_[i].subject, nullptr);
    }
}

lv_obj_t *create_value_row(lv_obj_t *card, const char *icon, const char *title, const char *value)
{
    lv_obj_t *label = lv_obj_get_child(ui_create_card_info(card, icon, title, value), -1);
    lv_obj_set_width(label, ui_is_small_screen() ? 116 : 170);
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    return label;
}

}   // namespace ble_scan
