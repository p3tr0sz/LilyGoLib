/**
 * @file  scanner_controls.h
 * @brief What drives the scanner from a screen: the buttons, the options and the timer. After each of them the screen
 *        is asked to show what is new, but not in the dark. The switches hold no option themselves, so their page may
 *        come and go.
 */
#pragma once

#include "apps/ble-scan/application/scanner.h"
#include "core/app/app_instance.h"
#include "ui_kit/owned.h"

#include <lvgl.h>

namespace ble_scan {

struct OptionTitle {
    const char *icon;
    const char *text;
};

struct OptionTitles {
    OptionTitle active, named_only, auto_refresh, every;
    const char *intervals;          /* three lines: 15, 30 and 60 seconds */
};

class ScannerView {
public:
    virtual void show_texts() = 0;      /* all but the list */
    virtual void draw_list() = 0;

protected:
    ~ScannerView() = default;
};

class ScannerControls final : public PowerListener {
public:
    ScannerControls(Scanner &scanner, ScannerView &view) : scanner_(scanner), view_(view) {}

    void add_scan_button(lv_obj_t *parent, const char *text);
    void add_clear_button(lv_obj_t *parent, const char *text);
    void add_options(lv_obj_t *card, const OptionTitles &titles);

    /* The scanner goes on by itself as long as the timer lives. The screen keeps it as its last member. */
    [[nodiscard]] OwnedTimer start_timer();

    /* What is new, and the list when it is due. */
    void refresh();

    /* The scanner goes on in the dark. */
    void screen_off() override { is_dark_ = true; }
    void screen_on() override;

private:
    static void tick_cb(lv_timer_t *timer);
    static void scan_now_cb(lv_event_t *event);
    static void clear_cb(lv_event_t *event);
    template <bool ScanOptions::*OPTION> static void switched_cb(lv_event_t *event);
    template <bool ScanOptions::*OPTION> void add_switch(lv_obj_t *card, const OptionTitle &title);
    static void interval_picked_cb(lv_event_t *event);
    void change(const ScanOptions &options);
    void draw_list();

    Scanner &scanner_;
    ScannerView &view_;
    bool is_dark_ = false;
};

}   // namespace ble_scan
