#if defined(LIFECYCLE_HOST_TEST)
/* What help_app.cpp links to, empty: the tests read its description and never open it. The real one needs LVGL. */
#include "core/app/app_instance.h"
#include "core/app/app_registry.h"

namespace help {

std::unique_ptr<AppScreen> create_help_screen(const AppRegistry &) { return nullptr; }

}   // namespace help
#endif
