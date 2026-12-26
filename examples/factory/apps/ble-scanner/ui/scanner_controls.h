/**
 * @file  scanner_controls.h
 * @brief What drives the scanner from a screen: the buttons, the options and the timer. After each of them the screen
 *        is asked to show what is new. The switches hold no option themselves, so their page may come and go.
 */
#pragma once

#include "apps/ble-scanner/application/scanner.h"

#include <lvgl.h>
#include <memory>

namespace ble_scanner {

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
    virtual void refresh() = 0;

protected:
    ~ScannerView() = default;
};

class ScannerControls {
public:
    ScannerControls(Scanner &scanner, ScannerView &view) : scanner_(scanner), view_(view) {}

    void add_scan_button(lv_obj_t *parent, const char *text);
    void add_clear_button(lv_obj_t *parent, const char *text);
    void add_options(lv_obj_t *card, const OptionTitles &titles);

    /* The scanner goes on by itself from now on, as long as this object lives. */
    void start_timer();

private:
    struct TimerDeleter {
        void operator()(lv_timer_t *timer) const { lv_timer_delete(timer); }
    };

    static void tick_cb(lv_timer_t *timer);
    static void scan_now_cb(lv_event_t *event);
    static void clear_cb(lv_event_t *event);
    template <bool ScanOptions::*OPTION> static void switched_cb(lv_event_t *event);
    template <bool ScanOptions::*OPTION> void add_switch(lv_obj_t *card, const OptionTitle &title);
    static void interval_picked_cb(lv_event_t *event);
    void change(const ScanOptions &options);

    Scanner &scanner_;
    ScannerView &view_;
    std::unique_ptr<lv_timer_t, TimerDeleter> timer_;
};

}   // namespace ble_scanner
