#if defined(LIFECYCLE_HOST_TEST)
/* What motion_sensor_app.cpp links to, empty: the tests read its description and never open it. The real ones need LVGL
 * and the hardware layer. */
#include "core/app/app_instance.h"
#include "services/motion/motion.h"

#include <stdlib.h>

MotionSensor &motion_service()
{
    abort();
}

namespace motion_sensor {

AppInstance create_dial_screen(MotionSensor &)
{
    return {};
}

}   // namespace motion_sensor
#endif
