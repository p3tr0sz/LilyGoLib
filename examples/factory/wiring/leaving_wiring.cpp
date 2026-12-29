/**
 * @file  leaving_wiring.cpp
 * @brief See leaving_wiring.h.
 */
#include "leaving_wiring.h"

#include "services/steps/steps.h"
#include "ui_define.h"          /* gives lv_font_montserrat_18 the size for the display of the board */

LV_IMAGE_DECLARE(img_poweroff);

/* Never destroyed, like the ring page: LVGL is gone before the statics go. */
LeavingWatch &leaving_watch()
{
    static LeavingWatch &leaving = *new LeavingWatch({ power_switch(), [] { step_counter().save_now(); }, lv_delay_ms,
                                                       ui_msg_pop_up, &lv_font_montserrat_18, img_poweroff });
    return leaving;
}

WatchLeaver &watch_leaver()
{
    return leaving_watch();
}
