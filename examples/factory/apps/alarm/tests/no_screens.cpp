#if defined(LIFECYCLE_HOST_TEST)
/* What alarm_app.cpp links to, empty: the tests read its description and never open it. The real ones need LVGL and
 * the hardware layer. */
#include "apps/alarm/application/alarm_editing.h"
#include "core/app/app_instance.h"

#include <stdlib.h>

/* Other apps and tests have stand-ins for these too: weak, so that one program can hold them all. */
__attribute__((weak)) const ClockService &clock_service()
{
    abort();
}

__attribute__((weak)) std::optional<int64_t> time_of_day_now()
{
    return std::nullopt;
}

namespace alarms {

AppInstance create_screen(const AlarmEditing &)
{
    return {};
}

}   // namespace alarms
#endif
