/**
 * @file  crash_log_wiring.cpp
 * @brief See crash_log_wiring.h.
 */
#include "crash_log_wiring.h"

#include "core/memory/memory_probe.h"
#include "hal_interface.h"
#include "hw_config.h"
#include "mesh_wiring.h"
#include "services/crash_log/crash_log.h"

#include <lvgl.h>

namespace {

constexpr uint32_t NOTED_EVERY_MS = 30 * 1000;

void note_circumstances(lv_timer_t *)
{
    monitor_params_t battery;
    hw_get_monitor_params(battery);
    const internal_ram_t ram = internal_ram_now();
    crash_note_circumstances({ static_cast<uint32_t>(ram.free), static_cast<uint32_t>(ram.largest), battery.battery_percent,
                               is_mesh_listening() });
}

std::string date_and_time()
{
    struct tm now = {};
    hw_get_date_time(now);
    char text[32];
    return strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S", &now) ? text : "?";
}

std::vector<std::string> roots()
{
    std::vector<std::string> roots;
    if (const char *const flash = hw_config_flash_root()) roots.push_back(flash);
#ifdef ARDUINO
    if (hw_is_sd_insert()) roots.push_back("/sd");
#endif
    return roots;
}

}   // namespace

void crash_log_start()
{
    char app[32];
    const std::string reason = hw_reset_reason();
    const bool was_crash = hw_last_crash(app, sizeof(app)) || reason == "BROWNOUT";
    crash_log_save({ was_crash, reason, app, date_and_time(), roots() });
    lv_timer_create(note_circumstances, NOTED_EVERY_MS, nullptr);
}
