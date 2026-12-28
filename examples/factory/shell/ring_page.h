/**
 * @file  ring_page.h
 * @brief The page over everything while the timer or an alarm rings: it lights the display and vibrates until it is
 *        answered. What rings, and for how long, is for services/clock/ to say.
 *
 * It lies on LVGL's top layer, so apps open and close below it without noticing. UI thread only.
 */
#pragma once

#include "services/clock/clock.h"
#include "services/haptics/haptics.h"

#include <lvgl.h>

struct RingPageParts {
    Ringing &ringing;
    Haptics &haptics;
    void (*wake_display)();
    void (*toast)(const char *text);
    /* Of a ring nobody answered, or of an alarm that did not ring. It takes the place of the one with the same id, if that
     * is not "". false: not now, ask again. */
    bool (*notify)(const char *id, const char *title, const char *text);
    void (*take_notice_back)(const char *id);

    lv_obj_t *(*create_pill)(lv_obj_t *box, const char *icon, const char *text, lv_event_cb_t cb);   /* as cards.h: the
                                                                                             button is the last child */
    const lv_font_t *bell_font, *title_font, *digits_font;
    int32_t side_margin;
};

class RingPage {
public:
    explicit RingPage(const RingPageParts &parts) : parts_(parts) {}
    ~RingPage() { close(); }
    RingPage(const RingPage &) = delete;
    RingPage &operator=(const RingPage &) = delete;

    bool is_open() const { return page_ != nullptr; }
    void poll();            /* every 250 ms: opens and closes the page, and tells of rings nobody answered and alarms missed */

private:
    static constexpr uint32_t VIBRATE_EVERY_MS = 1200;

    void open(const Ring &ring);
    void close();
    void add_head(const Ring &ring);
    void add_digits(const Ring &ring);
    void add_buttons(const Ring &ring);
    void alert();
    void tell_unanswered();
    void take_untrue_notice_back();
    void tell_missed();

    static void alert_cb(lv_timer_t *timer);
    static void stop_cb(lv_event_t *event);
    static void snooze_cb(lv_event_t *event);

    const RingPageParts parts_;
    lv_obj_t *page_ = nullptr;
    lv_timer_t *alert_timer_ = nullptr;
};
