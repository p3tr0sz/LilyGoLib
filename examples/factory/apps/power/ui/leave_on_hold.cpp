#include "leave_on_hold.h"

#include "ui_kit/hold_hint.h"

namespace power {

template <Leaving HOW> static void leave_cb(lv_event_t *event)
{
    static_cast<WatchLeaver *>(lv_event_get_user_data(event))->leave(HOW);
}

static lv_event_cb_t callback_for(Leaving how)
{
    switch (how) {
    case Leaving::PowerOff: break;
    case Leaving::Restart: return leave_cb<Leaving::Restart>;
    case Leaving::Sleep: return leave_cb<Leaving::Sleep>;
    }
    return leave_cb<Leaving::PowerOff>;
}

void leave_on_hold(lv_obj_t *control, Leaving how, const char *hint, WatchLeaver &leaver)
{
    lv_obj_add_event_cb(control, callback_for(how), LV_EVENT_CLICKED, &leaver);
    ui_act_on_hold(control, hint);
}

void leave_on_hold_as_the_page_says(lv_obj_t *control, Leaving how, WatchLeaver &leaver)
{
    lv_obj_add_event_cb(control, callback_for(how), LV_EVENT_CLICKED, &leaver);
    ui_act_on_hold_as_the_page_says(control);
}

}   // namespace power
