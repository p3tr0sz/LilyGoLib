#if defined(LIFECYCLE_HOST_TEST)
/* What qr_code_app.cpp links to, empty: the tests read its description and never open it. The real ones
 * need LVGL and the hardware layer. */
#include "apps/qr-code/domain/watch_info.h"
#include "core/app/app_instance.h"

#include <stdlib.h>

namespace qr_code {

const WatchInfo &this_watch()
{
    abort();
}

std::unique_ptr<AppScreen> create_picker_screen(const WatchInfo &)
{
    return nullptr;
}

std::unique_ptr<AppScreen> create_editor_screen(const WatchInfo &)
{
    return nullptr;
}

}   // namespace qr_code
#endif
