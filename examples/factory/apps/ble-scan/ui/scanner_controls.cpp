#include "scanner_controls.h"

#include "ui_kit/cards.h"
#include "ui_kit/pressed.h"

namespace ble_scan {

void ScannerControls::add_scan_button(lv_obj_t *parent, const char *text)
{
    lv_obj_t *row = ui_create_card_button(parent, LV_SYMBOL_REFRESH, "Scan", text, nullptr);
    lv_obj_add_event_cb(lv_obj_get_child(row, -1), scan_now_cb, LV_EVENT_CLICKED, this);
}

void ScannerControls::add_clear_button(lv_obj_t *parent, const char *text)
{
    lv_obj_t *row = ui_create_card_button(parent, LV_SYMBOL_CLOSE, "Clear", text, nullptr);
    lv_obj_add_event_cb(lv_obj_get_child(row, -1), clear_cb, LV_EVENT_CLICKED, this);
}

OwnedTimer ScannerControls::start_timer() { return ui_start_timer(tick_cb, Scanner::TICK_MS, this); }

void ScannerControls::refresh()
{
    if (is_dark_) return;
    view_.show_texts();
    if (scanner_.is_list_due() && !ui_is_something_pressed()) draw_list();
}

/* Also when the list is not due, and under the finger that lit the display: that one can press no row. */
void ScannerControls::screen_on()
{
    is_dark_ = false;
    view_.show_texts();
    draw_list();
}

void ScannerControls::draw_list()
{
    view_.draw_list();
    scanner_.list_drawn();
}

void ScannerControls::tick_cb(lv_timer_t *timer)
{
    ScannerControls &self = *static_cast<ScannerControls *>(lv_timer_get_user_data(timer));
    self.scanner_.tick();
    self.refresh();
}

void ScannerControls::scan_now_cb(lv_event_t *event)
{
    ScannerControls &self = *static_cast<ScannerControls *>(lv_event_get_user_data(event));
    self.scanner_.scan_now();
    self.refresh();
}

void ScannerControls::clear_cb(lv_event_t *event)
{
    ScannerControls &self = *static_cast<ScannerControls *>(lv_event_get_user_data(event));
    self.scanner_.clear();
    self.refresh();
}

void ScannerControls::add_options(lv_obj_t *card, const OptionTitles &titles)
{
    add_switch<&ScanOptions::is_active>(card, titles.active);
    add_switch<&ScanOptions::is_named_only>(card, titles.named_only);
    add_switch<&ScanOptions::is_auto_refresh>(card, titles.auto_refresh);
    const uint8_t interval = static_cast<uint8_t>(scanner_.options().every);
    lv_obj_t *row = ui_create_card_dropdown(card, titles.every.icon, titles.every.text, titles.intervals, interval, nullptr);
    lv_obj_t *choice = lv_obj_get_child(row, -1);
    lv_obj_set_width(choice, 110);
    lv_obj_add_event_cb(choice, interval_picked_cb, LV_EVENT_VALUE_CHANGED, this);
}

template <bool ScanOptions::*OPTION> void ScannerControls::add_switch(lv_obj_t *card, const OptionTitle &title)
{
    lv_obj_t *row = ui_create_card_switch(card, title.icon, title.text, scanner_.options().*OPTION, nullptr);
    lv_obj_add_event_cb(lv_obj_get_child(row, -1), switched_cb<OPTION>, LV_EVENT_VALUE_CHANGED, this);
}

template <bool ScanOptions::*OPTION> void ScannerControls::switched_cb(lv_event_t *event)
{
    ScannerControls &self = *static_cast<ScannerControls *>(lv_event_get_user_data(event));
    ScanOptions options = self.scanner_.options();
    options.*OPTION = lv_obj_has_state(lv_event_get_target_obj(event), LV_STATE_CHECKED);
    self.change(options);
}

void ScannerControls::interval_picked_cb(lv_event_t *event)
{
    ScannerControls &self = *static_cast<ScannerControls *>(lv_event_get_user_data(event));
    ScanOptions options = self.scanner_.options();
    options.every = static_cast<ScanEvery>(lv_dropdown_get_selected(lv_event_get_target_obj(event)));
    self.change(options);
}

void ScannerControls::change(const ScanOptions &options)
{
    scanner_.change_options(options);
    refresh();
}

}   // namespace ble_scan
