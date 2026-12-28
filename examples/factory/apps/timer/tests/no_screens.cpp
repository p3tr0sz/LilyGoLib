#if defined(LIFECYCLE_HOST_TEST)
/* What timer_app.cpp links to, empty: the tests read its description and never open it. The real ones need LVGL and
 * the hardware layer. */
#include "apps/timer/application/timer_session.h"
#include "core/app/app_instance.h"

#include <stdlib.h>

/* Other apps and tests have stand-ins for this too: weak, so that one program can hold them all. */
__attribute__((weak)) const ClockService &clock_service()
{
    abort();
}

namespace timer {

AppInstance create_screen(const TimerSession &)
{
    return {};
}

}   // namespace timer
#endif
