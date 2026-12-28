/**
 * @file  ring_wiring.cpp
 * @brief See ring_wiring.h.
 */
#include "ring_wiring.h"

#include "ui_define.h"

#if FACTORY_WATCH_UI && !defined(EXCLUDE_CLOCK_TOOLS)

#include "shell/ring_page.h"
#include "ui_watch_shell.h"
#if FACTORY_WEB
#include "web_tools.h"
#endif

#include <new>

LV_FONT_DECLARE(font_alibaba_24);
LV_FONT_DECLARE(font_alibaba_100);

namespace {

constexpr uint32_t POLL_MS = 250;

/* In the list, for the desktop too, and on the display once the watch is looked at. An open message keeps the display
 * lit until somebody closes it; nobody is there now, so that is taken back. */
bool notify(const char *id, const char *title, const char *text)
{
    if (ui_msg_is_open()) return false;         /* a second message would not be shown */
    bool is_told = true;
#if FACTORY_WEB
    try {
        web_notify_raise(title, text, "warn", false, true, id);
    } catch (const std::bad_alloc &) {
        is_told = false;
    }
#else
    LV_UNUSED(id);
    ui_msg_pop_up(title, text);
#endif
    ui_msg_let_display_go_dark();
    return is_told;
}

/* An open message stays: it cannot be told from another one. */
void take_notice_back(const char *id)
{
#if FACTORY_WEB
    web_notify_take_back(id);
#else
    LV_UNUSED(id);
#endif
}

/* Never destroyed: when the simulator quits, LVGL takes its objects and timers away before the statics go, and a page that
 * is open would delete them again. */
RingPage &ring_page()
{
    static RingPage &page = *new RingPage({ clock_service().ringing, haptics(), watch_shell_wake, ui_toast, notify,
                                            take_notice_back, ui_create_card_action, &lv_font_montserrat_32, &font_alibaba_24,
                                            &font_alibaba_100, UI_SCREEN_MARGIN });
    return page;
}

void poll_cb(lv_timer_t *)
{
    ring_page().poll();
}

}   // namespace

void ring_page_start()
{
    static lv_timer_t *timer = lv_timer_create(poll_cb, POLL_MS, nullptr);
    LV_UNUSED(timer);
}

bool is_ring_page_open()
{
    return ring_page().is_open();
}

uint32_t ring_next_wake_ms()
{
    return clock_service().ringing.next_wake_ms();
}

#else

void ring_page_start() {}
bool is_ring_page_open() { return false; }
uint32_t ring_next_wake_ms() { return 0; }

#endif /* FACTORY_WATCH_UI && !EXCLUDE_CLOCK_TOOLS */
