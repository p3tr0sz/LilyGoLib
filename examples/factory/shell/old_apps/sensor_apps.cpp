/**
 * @file  sensor_apps.cpp
 * @brief Position and sensor apps that are not rewritten yet (old_app.h).
 */
#include "old_app.h"

#include "services/board/board.h"

LV_IMG_DECLARE(img_gps);
LV_IMG_DECLARE(img_gps_track);
LV_IMG_DECLARE(img_wireless);
LV_IMG_DECLARE(img_compass);
LV_IMG_DECLARE(img_energy);
LV_IMG_DECLARE(img_temperature);
LV_IMG_DECLARE(img_monitoring);

/* services/: what the app holds while it is open. */
extern const app_resource_t *const wifi_app_resources[];

extern const AppDescription gnss_app,
    track_log_app,
    wardrive_app,
    compass_app,
    ina219_app,
    thermal_camera_app,
    max30102_app,
    motion_sensor_app;

#if defined(EXCLUDE_GPS)
static constexpr OldAppCode gnss_code = LEFT_OUT;
#else
extern app_t ui_gnss_main;
static constexpr OldAppCode gnss_code = built_in<ui_gnss_main>();
#endif
constexpr AppDescription gnss_app = old_app(
    "gnss", "GNSS",
    "The GPS fix: position, altitude, speed and satellites.",
    AppCategory::GNSS, &img_gps, gnss_code);

#if defined(EXCLUDE_GPS) || defined(EXCLUDE_TRACK_LOGGER)
static constexpr OldAppCode track_log_code = LEFT_OUT;
#else
extern app_t ui_track_logger_main;
static constexpr OldAppCode track_log_code = built_in<ui_track_logger_main>(board_has_sd_storage);
#endif
constexpr AppDescription track_log_app = old_app(
    "track-log", "Track Log",
    "Record your GPS track to a file as you move.",
    AppCategory::GNSS, &img_gps_track, track_log_code);

#if defined(EXCLUDE_NUCLEO_TOOLS) || !FACTORY_WEB
static constexpr OldAppCode wardrive_code = LEFT_OUT;
#else
extern app_t ui_wardrive_main;
static constexpr OldAppCode wardrive_code = built_in<ui_wardrive_main>(nullptr, wifi_app_resources);
#endif
constexpr AppDescription wardrive_app = old_app(
    "wardrive", "Wardrive",
    "Log nearby Wi-Fi with the GPS position as you move; export a WiGLE CSV. Passive.",
    AppCategory::GNSS, &img_wireless, wardrive_code);

#if defined(EXCLUDE_COMPASS)
static constexpr OldAppCode compass_code = LEFT_OUT;
#else
extern app_t ui_compass_main;
static constexpr OldAppCode compass_code = built_in<ui_compass_main>();
#endif
constexpr AppDescription compass_app = old_app(
    "compass", "Compass",
    "Magnetometer heading, with a calibration routine.",
    AppCategory::Sensors, &img_compass, compass_code);

#if defined(EXCLUDE_INA219)
static constexpr OldAppCode ina219_code = LEFT_OUT;
#else
extern app_t ui_ina219_main;
static constexpr OldAppCode ina219_code = built_in<ui_ina219_main>(board_has_external_i2c);
#endif
constexpr AppDescription ina219_app = old_app(
    "ina219", "INA219",
    "Read voltage, current and power from the INA219 sensor.",
    AppCategory::Sensors, &img_energy, ina219_code);

#if defined(EXCLUDE_THERMAL)
static constexpr OldAppCode thermal_camera_code = LEFT_OUT;
#else
extern app_t ui_thermal_main;
static constexpr OldAppCode thermal_camera_code = built_in<ui_thermal_main>(board_has_external_i2c);
#endif
constexpr AppDescription thermal_camera_app = old_app(
    "thermal-camera", "Thermal",
    "Show a thermal image from an attached thermal camera.",
    AppCategory::Sensors, &img_temperature, thermal_camera_code);

#if defined(EXCLUDE_MAX30102)
static constexpr OldAppCode max30102_code = LEFT_OUT;
#else
extern app_t ui_max30102_main;
extern bool ui_max30102_probe();
static constexpr OldAppCode max30102_code = built_in<ui_max30102_main>(ui_max30102_probe);
#endif
constexpr AppDescription max30102_app = old_app(
    "max30102", "MAX30102",
    "Raw infrared and red light readings from the MAX30102 sensor.",
    AppCategory::Sensors, &img_monitoring, max30102_code);

/* Boards with nothing that measures rotation keep the old screen; for the others the app is in apps/motion-sensor/. */
#if FACTORY_HAS_BMA423 && !FACTORY_HAS_BHI260
LV_IMG_DECLARE(img_gyroscope);
#if defined(EXCLUDE_IMU)
static constexpr OldAppCode motion_sensor_code = LEFT_OUT;
#else
extern app_t ui_sensor_main;
static constexpr OldAppCode motion_sensor_code = built_in<ui_sensor_main>();
#endif
constexpr AppDescription motion_sensor_app = old_app(
    "motion-sensor", "Sensor",
    "Motion sensor: orientation and movement.",
    AppCategory::Sensors, &img_gyroscope, motion_sensor_code);
#endif
