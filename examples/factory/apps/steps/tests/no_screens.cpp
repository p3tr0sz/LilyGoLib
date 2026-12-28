#if defined(LIFECYCLE_HOST_TEST)
/* What steps_app.cpp links to, empty: the tests read its description and never open it. The real ones need LVGL and the
 * hardware layer. */
#include "core/app/app_instance.h"
#include "services/steps/steps.h"

#include <stdlib.h>

/* Other apps and tests may have a stand-in for it too: weak, so that one program can hold them all. */
__attribute__((weak)) StepCounter &step_counter()
{
    abort();
}

namespace steps {

AppInstance create_screen(StepCounter &)
{
    return {};
}

}   // namespace steps
#endif
