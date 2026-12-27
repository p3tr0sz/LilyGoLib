#include "low_battery.h"

#include <algorithm>

namespace {

enum class Level : uint8_t { Unknown, Low, Between, Good };

Level level_of(const BatteryReading &battery)
{
    if (battery.has_usb) return Level::Good;
    if (battery.millivolts < LowBattery::BELIEVED_FROM_MV) return Level::Unknown;
    if (battery.millivolts < LowBattery::LOW_BELOW_MV) return Level::Low;
    return battery.millivolts > LowBattery::GOOD_ABOVE_MV ? Level::Good : Level::Between;
}

}   // namespace

bool LowBattery::wants_reading(uint32_t now_ms)
{
    const bool is_over = state_ == State::Warning && left_ms_ == 0 && !is_confirmed_ && !is_held_;
    return !has_read_ || is_over || since_reading_.elapsed(now_ms) >= times_.read_every_ms;
}

void LowBattery::read(const BatteryReading &battery, uint32_t now_ms)
{
    const Level level = level_of(battery);
    has_read_ = true;
    since_reading_.start(now_ms);
    low_readings_ = level == Level::Low ? std::min(low_readings_ + 1, times_.low_readings) : 0;

    if (level == Level::Good) state_ = State::Watching;
    if (level == Level::Unknown && state_ == State::Warning) state_ = State::Watching;
    is_confirmed_ = state_ == State::Warning && left_ms_ == 0;
}

LowBatteryAdvice LowBattery::tick(uint32_t now_ms, Meanwhile meanwhile)
{
    const uint32_t passed_ms = std::min(since_tick_.elapsed(now_ms), LONGEST_STEP_MS);
    since_tick_.start(now_ms);
    is_held_ = meanwhile != Meanwhile::Nothing;
    if (is_held_) is_confirmed_ = false;            /* too old by the time it ends */

    if (state_ == State::PutOff && since_put_off_.elapsed(now_ms) >= times_.put_off_ms) state_ = State::Watching;
    if (state_ == State::Watching && low_readings_ >= times_.low_readings && meanwhile != Meanwhile::Ring) {
        state_ = State::Warning;
        left_ms_ = times_.countdown_ms;
    } else if (state_ == State::Warning && meanwhile == Meanwhile::Nothing) {
        if (is_confirmed_) return LowBatteryAdvice::SwitchOff;
        left_ms_ -= std::min(left_ms_, passed_ms);
    }
    if (state_ != State::Warning) return LowBatteryAdvice::Nothing;
    return meanwhile == Meanwhile::Writing ? LowBatteryAdvice::WarnAndWait : LowBatteryAdvice::Warn;
}

void LowBattery::put_off(uint32_t now_ms)
{
    state_ = State::PutOff;
    since_put_off_.start(now_ms);
}
