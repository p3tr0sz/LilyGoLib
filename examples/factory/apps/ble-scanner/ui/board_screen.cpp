#include "board_screen.h"

#include "apps/ble-scanner/domain/device_text.h"
#include "look.h"
#include "ui_kit/cards.h"
#include "ui_kit/made.h"

#include <cstdio>

namespace ble_scanner {

static constexpr OptionTitles TITLES = {
    { LV_SYMBOL_BLUETOOTH, "Active Scan" }, { LV_SYMBOL_LIST, "Named Only" }, { LV_SYMBOL_REFRESH, "Auto Refresh" },
    { LV_SYMBOL_SETTINGS, "Interval" }, "15s\n30s\n60s",
};

std::unique_ptr<AppScreen> create_board_screen(const ScannerParts &parts)
{
    return std::make_unique<BoardScreen>(parts);
}

void BoardScreen::build(lv_obj_t *root)
{
    start_with_usual_interval();
    build_overview(root);
    build_controls(root);
    table_.build(ui_made(ui_create_card(root, "Nearby Devices")));
    details_.build(ui_made(ui_create_card(root, "Selected Device")));

    scanner_.open();
    table_.draw(scanner_);
    refresh();
    if (scanner_.can_scan()) controls_.start_timer();
}

/* These boards keep every option but this one. */
void BoardScreen::start_with_usual_interval()
{
    ScanOptions options = scanner_.options();
    options.every = ScanEvery::Seconds30;
    scanner_.change_options(options);
}

void BoardScreen::build_overview(lv_obj_t *root)
{
    lv_obj_t *card = ui_made(ui_create_card(root, "Overview"));
    status_ = ui_made(create_caption(card, ""));
    shown_count_ = create_value_row(card, LV_SYMBOL_LIST, "Shown", "0");
    all_count_ = create_value_row(card, LV_SYMBOL_BLUETOOTH, "All Seen", "0");
    named_count_ = create_value_row(card, LV_SYMBOL_LIST, "Named", "0");
    strongest_ = create_value_row(card, LV_SYMBOL_WARNING, "Strongest", "--");
    scan_line_ = ui_made(create_caption(card, ""));
}

void BoardScreen::build_controls(lv_obj_t *root)
{
    lv_obj_t *card = ui_made(ui_create_card(root, "Controls"));
    controls_.add_scan_button(card, "Now");
    controls_.add_options(card, TITLES);
    controls_.add_clear_button(card, "Clear");
}

void BoardScreen::refresh()
{
    show_status();
    show_overview();
    show_selected();
    if (scanner_.is_list_due() && !is_something_pressed()) draw_list();
}

void BoardScreen::draw_list()
{
    table_.draw(scanner_);
    if (const FoundDevice *selected = scanner_.selected_or_first()) table_.mark(selected->id);
    scanner_.list_drawn();
}

/* The numbers stand below it here, so it only says that the scan is over. */
void BoardScreen::show_status()
{
    const StatusLine line = scanner_.status();
    const char *text = line.text;
    Tone tone = line.tone;
    if (scanner_.last_status() == ScanStatus::Found) {
        text = "Scan complete.";
        tone = Tone::Good;
    } else if (scanner_.last_status() == ScanStatus::NotInThisBuild) {
        text = "NimBLE observer role unavailable.";
        tone = Tone::Error;
    }
    show_text(status_, text);
    lv_obj_set_style_text_color(status_, color_of(tone), 0);

    const char *scan_line = scanner_.scan_line()[0] ? scanner_.scan_line() : "No scan yet.";
    show_text(scan_line_, scanner_.can_scan() ? scan_line : "This build cannot scan BLE devices.");
}

static void show_number(lv_obj_t *label, size_t number)
{
    char text[12];
    snprintf(text, sizeof(text), "%u", static_cast<unsigned>(number));
    show_text(label, text);
}

void BoardScreen::show_overview()
{
    const ShownDevices &shown = scanner_.shown();
    show_number(shown_count_, shown.count);
    show_number(all_count_, shown.all_count);
    show_number(named_count_, shown.named_count);
    if (!shown.count) return show_text(strongest_, "--");
    const RowTexts first = watch_row(shown.devices[0], scanner_.now_ms());
    char text[sizeof(first.title) + sizeof(first.signal) + 2];
    snprintf(text, sizeof(text), "%s  %s", first.title, first.signal);
    show_text(strongest_, text);
}

void BoardScreen::show_selected()
{
    details_.show(details_of(scanner_.selected_or_first(), scanner_.now_ms()));
}

/* Does nothing for a device that has gone since the list was drawn. */
void BoardScreen::device_picked(const DeviceId &id, lv_obj_t *)
{
    if (!scanner_.shown().find(id)) return;
    scanner_.select(id);
    show_selected();
    table_.mark(id);
}

}   // namespace ble_scanner
