#if defined(LIFECYCLE_HOST_TEST)
/* What vibration_app.cpp links to, empty: the tests read its description and never open it. The real ones need LVGL and
 * the hardware layer. */
#include "core/app/app_instance.h"
#include "services/haptics/haptics.h"

#include <stdlib.h>

/* Other apps and tests have a stand-in for this too: weak, so that one program can hold them all. */
__attribute__((weak)) Haptics &haptics()
{
    abort();
}

namespace vibration {

std::unique_ptr<AppScreen> create_vibration_screen(Haptics &, const char *)
{
    return nullptr;
}

}   // namespace vibration
#endif
