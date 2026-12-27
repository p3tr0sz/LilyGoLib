#include "device_rows.h"

#include "apps/ble-scan/domain/device_text.h"
#include "look.h"
#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/theme.h"

#include <algorithm>
#include <utility>

namespace ble_scan {

/* The list does not scroll by itself: a box that scrolls inside the page fights the finger. */
void DeviceRows::build(lv_obj_t *card)
{
    list_ = ui_made(lv_obj_create(card));
    lv_obj_remove_style_all(list_);
    lv_obj_set_size(list_, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(list_, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(list_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(list_, LV_OBJ_FLAG_CLICKABLE);
    lv_label_set_text(ui_made(lv_label_create(list_)), "");     /* the first scan fills one line at least */
}

void DeviceRows::hide()
{
    lv_obj_add_flag(list_, LV_OBJ_FLAG_HIDDEN);
}

void DeviceRows::draw(const Scanner &scanner)
{
    const uint32_t old_ones = lv_obj_get_child_count(list_);
    const size_t room = room_for_rows(std::min(scanner.shown().count, MOST_ROWS));
    if (!build_.try_on(list_, [&](lv_obj_t *) { add_rows(scanner); }, room)) return;
    for (uint32_t i = 0; i < old_ones; i++) lv_obj_delete(lv_obj_get_child(list_, 0));
    std::swap(listed_, next_);
}

void DeviceRows::add_rows(const Scanner &scanner)
{
    const ShownDevices &shown = scanner.shown();
    if (!shown.count) ui_made(ui_create_note(list_, scanner.empty_list_text()));
    const uint32_t now = scanner.now_ms();
    for (size_t i = 0; i < std::min(shown.count, MOST_ROWS); i++) {
        const FoundDevice &device = shown.devices[i];
        const RowTexts texts = watch_row(device, now);
        Row &row = (*next_)[i];
        row = { &picker_, device.id };
        ui_made(ui_create_card_signal_row(list_, LV_SYMBOL_BLUETOOTH, texts.title, texts.detail, texts.signal,
                                          color_of(strength_of(device.rssi)), tapped_cb, &row));
    }
    MoreText more;
    write_more(shown, MOST_ROWS, more);
    if (more[0]) ui_made(ui_create_note(list_, more));
}

void DeviceRows::tapped_cb(lv_event_t *event)
{
    const Row &row = *static_cast<Row *>(lv_event_get_user_data(event));
    row.picker->device_picked(row.id, lv_event_get_current_target_obj(event));
}

}   // namespace ble_scan
