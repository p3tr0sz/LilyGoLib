#include "dark_screen.h"

#include "app_host.h"
#include "ui_kit/message_view.h"

void DarkScreen::tell_app_dark()
{
    host_.screen_off();
}

void DarkScreen::tell_app_lit()
{
    host_.screen_on();
}

void DarkScreen::draw()
{
    lv_refr_now(nullptr);
}

void DarkScreen::note_activity()
{
    lv_display_trigger_activity(nullptr);
}

DisplaySigns DarkScreen::signs()
{
    const uint32_t now_ms = lv_tick_get();      /* first, see DisplaySigns */
    return { now_ms, lv_display_get_inactive_time(nullptr), ui_messages_shown() };
}
