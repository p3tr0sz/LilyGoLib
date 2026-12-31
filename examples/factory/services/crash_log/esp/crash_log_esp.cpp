/**
 * @file  crash_log_esp.cpp
 * @brief The steps in RTC memory, and the core dump of ESP-IDF.
 */
#ifdef ARDUINO

#include "../crash_log.h"
#include "../saved_crash.h"

#include <Arduino.h>
#include <LilyGoLog.h>
#include <esp_core_dump.h>
#include <esp_flash.h>
#include <esp_sleep.h>

#include <algorithm>
#include <memory>

namespace {

RTC_NOINIT_ATTR CrashTrailMemory s_memory;

/* Made with the first step of a run, which is how the steps of the run before are saved from it. */
CrashTrail &trail()
{
    static CrashTrail trail(s_memory);
    return trail;
}

class FlashedDump final : public CrashDump {
public:
    FlashedDump()
    {
        if (esp_core_dump_image_check() != ESP_OK || esp_core_dump_image_get(&address_, &size_) != ESP_OK) size_ = 0;
    }

    size_t size() const override { return size_; }

    bool read(size_t offset, uint8_t *to, size_t length) const override
    {
        return esp_flash_read(nullptr, to, address_ + offset, length) == ESP_OK;
    }

    std::optional<CrashSummary> summary() const override
    {
        const auto found = std::make_unique<esp_core_dump_summary_t>();
        if (esp_core_dump_get_summary(found.get()) != ESP_OK) return std::nullopt;
        CrashSummary summary{ reinterpret_cast<const char *>(found->app_elf_sha256), found->exc_task, found->ex_info.exc_cause,
                              found->ex_info.exc_vaddr, {} };
        const uint32_t depth = std::min<uint32_t>(found->exc_bt_info.depth, 16);
        summary.code_addresses.assign(found->exc_bt_info.bt, found->exc_bt_info.bt + depth);
        return summary;
    }

    void forget() override
    {
        esp_core_dump_image_erase();
        size_ = 0;
    }

private:
    size_t address_ = 0, size_ = 0;
};

const char *woken_by()
{
    switch (esp_sleep_get_wakeup_cause()) {
    case ESP_SLEEP_WAKEUP_EXT1:  return "woken by touch or button";
    case ESP_SLEEP_WAKEUP_EXT0:  return "woken by the radio";
    case ESP_SLEEP_WAKEUP_TIMER: return "woken by the timer";
    default:                     return "woken";
    }
}

}   // namespace

void crash_step(const char *what) { trail().step(what, millis()); }
void crash_step_woken() { crash_step(woken_by()); }
void crash_doing(const char *what) { trail().doing(what); }
void crash_note_circumstances(const CrashCircumstances &now) { trail().circumstances(now); }

void crash_log_save(const LastRestart &restart)
{
    const FormerTrail &former = trail().former();
    crash_step(SAVING_STEP);
    FlashedDump dump;
    if (!save_crash(restart, former, dump)) LILYGO_LOG_E("The crash could not be written to its files");
    crash_step("started");
}

#endif /* ARDUINO */
