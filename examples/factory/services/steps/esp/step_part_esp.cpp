/**
 * @file  step_part_esp.cpp
 * @brief The BHI260AP, which counts steps by itself and puts each change of the count into its queue, with the time.
 *
 * LilyGoLib prepares the chip in a task of its own and reads its queue in instance.loop() when it interrupts. When the queue
 * is full the chip throws the oldest events away. No step is lost by that, as each event has the whole count, but the steps
 * of lost events then have the time of the next one.
 *
 * Do not ask the chip for parameters here. The answer to bhy2_get_fifo_ctrl() has 20 bytes and the function room for 16, so
 * the driver takes only the header and gives up. The answer stays in the chip, which then holds its signal line high for ever:
 * no edge, no interrupt, no step.
 */
#ifdef ARDUINO

#include "../step_part.h"

#include <LilyGoLib.h>

#ifdef USING_BHI260_SENSOR
#include "../event_age.h"
#include "core/lifecycle/lifecycle_log.h"

#include <bosch/bhi260x/bhy2_hif.h>

#include <algorithm>
#include <cstdio>
#include <new>
#include <optional>
#endif

namespace {

#ifdef USING_BHI260_SENSOR
class BoardSteps final : public StepPart {
public:
    bool is_ready() override { return instance.getDeviceProbe() & HW_BHI260AP_ONLINE; }

    bool switch_on(StepListener &listener) override
    {
        listener_ = &listener;
        const bool is_on = listen() && instance.sensor.configure(BoschSensorID::STEP_COUNTER, 1.0f, 0);    /* 1 event/s at most */
        if (!is_on) {
            switch_off();
            return false;
        }
        lifecycle_log("steps: counting");
        return true;
    }

    void switch_off() override
    {
        instance.sensor.configure(BoschSensorID::STEP_COUNTER, 0, 0);
        instance.sensor.removeResultEvent(BoschSensorID::STEP_COUNTER, count_changed);
    }

    bool read_queue() override
    {
        const uint32_t start_ms = millis();
        reports_ = oldest_s_ = 0;
        uint64_t now = 0;
        if (bhy2_hif_req_and_get_hw_timestamp(&now, &instance.sensor.getDev()->hif) == BHY2_OK) now_ticks_ = now;
        const bool is_read = instance.sensor.update();
        if (!is_read) return false;             /* with now_ticks_ kept */
        log_if_worth_it(millis() - start_ms);
        now_ticks_.reset();
        return true;
    }

private:
    /* The driver keeps its callbacks in a list. Without memory for one more it throws, which must not reach LVGL. */
    bool listen()
    {
        try {
            return instance.sensor.onResultEvent(BoschSensorID::STEP_COUNTER, count_changed, this);
        } catch (const std::bad_alloc &) {
            return false;
        }
    }

    /* The log keeps 200 lines, and the watch may sleep hundreds of times a day. A missing time is there once until it is back. */
    void log_if_worth_it(uint32_t took_ms)
    {
        constexpr uint32_t LONG_READ_MS = 50, LONG_WAIT_S = 10 * 60;
        const bool has_time = now_ticks_.has_value();
        const bool has_lost_its_time = reports_ > 0 && !has_time && !is_missing_time_in_log_;
        if (reports_ > 0) is_missing_time_in_log_ = !has_time;
        const bool is_of_interest = took_ms >= LONG_READ_MS || oldest_s_ >= LONG_WAIT_S || has_lost_its_time;
        if (!is_of_interest) return;
        char line[128];
        snprintf(line, sizeof(line), "steps: queue read in %u ms, %u step events, the oldest %u s old%s", unsigned(took_ms),
                 unsigned(reports_), unsigned(oldest_s_), has_time ? "" : ", but the sensor did not tell its time");
        lifecycle_log(line);
    }

    static void count_changed(uint8_t, const uint8_t *data, uint32_t, uint64_t *ticks, void *user_data)
    {
        BoardSteps &self = *static_cast<BoardSteps *>(user_data);
        const uint32_t age_s = self.now_ticks_ ? event_age_s(*ticks, *self.now_ticks_) : 0;
        self.reports_++;
        self.oldest_s_ = std::max(self.oldest_s_, age_s);
        self.listener_->steps_reported({ bhy2_parse_step_counter(data), age_s });
    }

    StepListener *listener_ = nullptr;
    /* The sensor's time after a sleep, kept until read_queue() has worked: when it fails, the loop may read what waits. Only if
     * the sensor told its time. What came after it, and what is read without it, counts as of now. */
    std::optional<uint64_t> now_ticks_;
    uint32_t reports_ = 0, oldest_s_ = 0;
    bool is_missing_time_in_log_ = false;
};
#else
class BoardSteps final : public StepPart {
public:
    bool is_ready() override { return false; }
    bool switch_on(StepListener &) override { return false; }
    void switch_off() override {}
    bool read_queue() override { return true; }
};
#endif

}   // namespace

StepPart &step_part()
{
    static BoardSteps steps;
    return steps;
}

#endif /* ARDUINO */
