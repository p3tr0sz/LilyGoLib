#if defined(LIFECYCLE_HOST_TEST)
/* What display_test_app.cpp links to, empty: the tests read its description and never open it. The real ones need LVGL. */
#include "core/app/app_closer.h"
#include "core/app/app_instance.h"

namespace display_test {

AppInstance create_caption_screen(AppCloser &)
{
    return {};
}

AppInstance create_panel_screen(AppCloser &)
{
    return {};
}

}   // namespace display_test
#endif
