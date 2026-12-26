/**
 * @file  closing_time.h
 * @brief How long an app takes to close. One that takes longer than "Closing an app: specification"
 *        (docs/next-step-sd-apps-and-memory.md) allows is logged with its name.
 */
#pragma once

#include "app_stage.h"
#include "core/time/clock.h"

class ClosingTime {
public:
    static constexpr uint32_t LIMIT_MS = 500;       /* exactly this long is not too long yet */

    ClosingTime(const AppDescription &app, Clock clock) : app(app), clock_(clock), since_(clock()) {}

    void app_is_gone() { app_ms_ = clock_() - since_; }
    void launcher_is_back(AppStage &stage) const
    {
        const uint32_t total_ms = clock_() - since_;
        if (total_ms > LIMIT_MS) stage.log_slow_closing(app, total_ms, app_ms_);
    }

    const AppDescription &app;

private:
    const Clock clock_;
    const uint32_t since_;
    uint32_t app_ms_ = 0;
};
