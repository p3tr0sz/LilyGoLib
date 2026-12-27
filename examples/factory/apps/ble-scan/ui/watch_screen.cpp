#include "watch_screen.h"

/* Laid out for the screen of this board. */
#if defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(LVGL_HOST_TEST)

#include "look.h"
#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"

namespace ble_scan {

static constexpr OptionTitles TITLES = {
    { LV_SYMBOL_BLUETOOTH, "Active scan" }, { LV_SYMBOL_EDIT, "Named only" }, { LV_SYMBOL_REFRESH, "Auto refresh" },
    { LV_SYMBOL_BELL, "Every" }, "15 s\n30 s\n60 s",
};

AppInstance create_watch_screen(const ScannerParts &parts)
{
    auto screen = std::make_unique<WatchScreen>(parts);
    AppInstance instance;
    instance.power = &screen->power();
    instance.screen = std::move(screen);
    return instance;
}

void WatchScreen::build(lv_obj_t *root)
{
    build_list(root);
    controls_.add_scan_button(root, "Scan now");
    ui_made(ui_create_menu_row(root, LV_SYMBOL_SETTINGS, "Options", options_cb, this));

    scanner_.open();
    controls_.refresh();
    if (scanner_.can_scan()) {
        timer_ = controls_.start_timer();
    } else {
        rows_.hide();
        lv_obj_add_flag(scan_line_, LV_OBJ_FLAG_HIDDEN);
    }
}

void WatchScreen::build_list(lv_obj_t *root)
{
    lv_obj_t *card = ui_made(ui_create_card(root, "Nearby"));
    status_ = ui_made(ui_create_note(card, ""));
    rows_.build(card);
    scan_line_ = ui_made(ui_create_caption(card, ""));
}

void WatchScreen::show_texts()
{
    const StatusLine status = scanner_.status();
    ui_label_set_text_if_changed(status_, status.text);
    lv_obj_set_style_text_color(status_, color_of(status.tone), 0);
    ui_label_set_text_if_changed(scan_line_, scanner_.scan_line());
    show_details();
}

void WatchScreen::draw_list()
{
    rows_.draw(scanner_);
}

/* "--" while the device is not in the list; another one never takes its place. */
void WatchScreen::show_details()
{
    details_.show(details_of(scanner_.selected(), scanner_.now_ms()));
}

void WatchScreen::options_cb(lv_event_t *event)
{
    static_cast<WatchScreen *>(lv_event_get_user_data(event))->open_options(lv_event_get_target_obj(event));
}

void WatchScreen::open_options(lv_obj_t *from)
{
    sub_page_.open(from, "Options", [this](lv_obj_t *page) {
        controls_.add_options(ui_made(ui_create_card(page, nullptr)), TITLES);
        controls_.add_clear_button(page, "Clear list");
    });
}

/* Does nothing for a device that has gone since the list was drawn. */
void WatchScreen::device_picked(const DeviceId &id, lv_obj_t *row)
{
    const FoundDevice *device = scanner_.shown().find(id);
    if (!device) return;
    scanner_.select(id);
    show_details();
    NameText title;                                                 /* the font of the titles has no accents */
    write_readable_name(device->name, Letters::Ascii, title);
    sub_page_.open(row, title[0] ? title : "Device",
                   [this](lv_obj_t *page) { details_.build(ui_made(ui_create_card(page, nullptr))); });
}

}   // namespace ble_scan

#endif /* ARDUINO_T_WATCH_S3_ULTRA || LVGL_HOST_TEST */
