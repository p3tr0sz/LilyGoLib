#if defined(LIFECYCLE_HOST_TEST)
/* What sd_card_app.cpp links to, empty: the tests read its description and never open it. The real ones need LVGL and
 * the hardware layer. */
#include "apps/sd-card/application/card_work.h"
#include "core/app/app_instance.h"

#include <stdlib.h>

/* Other apps and tests have stand-ins for this too: weak, so that one program can hold them all. */
__attribute__((weak)) CardStorage &card_storage()
{
    abort();
}

namespace sd_card {

AppInstance create_screen(CardStorage &, Clock, const AppMemory &)
{
    return {};
}

}   // namespace sd_card
#endif
