/**
 * @file  motion_sensor_app.cpp
 * @brief Shows how the watch is held: a ball that rolls on a dial, and roll, pitch and heading as numbers.
 *
 * domain/ says where the ball is, ui/ has the screen, services/motion/ the values. Boards that have only a BMA423 are
 * not here: it measures no rotation. They keep their old screen, ui_sensor.cpp, described in
 * shell/old_apps/sensor_apps.cpp.
 */
#include "core/app/app_code.h"
#include "services/board/board.h"
#include "services/motion/motion.h"
#include "ui/dial_screen.h"

#include <lvgl.h>

#if FACTORY_HAS_BHI260 || !FACTORY_HAS_BMA423

extern const AppDescription motion_sensor_app;

#if defined(EXCLUDE_IMU)

static constexpr AppCode CODE = LEFT_OUT;

#else

static AppInstance create(const AppContext &)
{
    return motion_sensor::create_dial_screen(motion_service());
}

LV_IMG_DECLARE(img_gyroscope);
static constexpr AppCode CODE = in_this_build(create, &img_gyroscope);

#endif

constexpr AppDescription motion_sensor_app = {
    "motion-sensor", "Sensor",
    "Motion sensor: orientation and movement.",
    AppCategory::Sensors, CODE.icon, CODE.create, AppFrame::TitledPage, CODE.is_available,
};

#endif
