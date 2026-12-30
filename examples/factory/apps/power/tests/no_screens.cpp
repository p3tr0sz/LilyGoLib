#if defined(LIFECYCLE_HOST_TEST) && !defined(LVGL_HOST_TEST)
/* What power_app.cpp links to, empty: the tests read its description and never open it. The real ones need LVGL and the
 * hardware layer. */
#include "core/app/app_instance.h"
#include "services/power/power.h"

#include <stdlib.h>

PowerSwitch &power_switch()
{
    abort();
}

WatchLeaver &watch_leaver()
{
    abort();
}

namespace power {

AppInstance create_watch_screen(const PowerSwitch &, WatchLeaver &)
{
    return {};
}

AppInstance create_board_screen(const PowerSwitch &, WatchLeaver &)
{
    return {};
}

}   // namespace power
#endif
