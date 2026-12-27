#if defined(LIFECYCLE_HOST_TEST)
/* What stopwatch_app.cpp links to, empty: the tests read its description and never open it. The real ones need LVGL and
 * the hardware layer. */
#include "core/app/app_instance.h"
#include "services/clock/clock.h"
#include "services/haptics/haptics.h"

#include <stdlib.h>

/* Other apps and tests have stand-ins for these too: weak, so that one program can hold them all. */
__attribute__((weak)) const ClockService &clock_service()
{
    abort();
}

__attribute__((weak)) Haptics &haptics()
{
    abort();
}

namespace stopwatch {

AppInstance create_screen(LapStopwatch &, Haptics &)
{
    return {};
}

}   // namespace stopwatch
#endif
