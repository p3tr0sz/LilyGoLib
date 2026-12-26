#include "known_time.h"

bool KnownTime::ask_rtc()
{
    const std::optional<LocalTime> answer = rtc_.read();
    if (!answer || !is_real(*answer)) return false;
    last_answer_ = second_of(*answer);
    answered_at_ms_ = clock_.now_ms();
    return true;
}

std::optional<LocalSecond> KnownTime::since_last_answer() const
{
    if (!last_answer_) return std::nullopt;
    return *last_answer_ + static_cast<LocalSecond>((clock_.now_ms() - answered_at_ms_) / 1000);
}

std::optional<LocalSecond> KnownTime::read()
{
    ask_rtc();
    return since_last_answer();
}

std::optional<LocalSecond> KnownTime::read_if_minute_may_have_changed()
{
    const uint64_t now_ms = clock_.now_ms();
    const bool has_slept = now_ms - last_look_ms_ > LONGEST_PAUSE_MS;
    last_look_ms_ = now_ms;
    if (!has_slept && !must_look_ && now_ms < next_look_ms_) return std::nullopt;

    must_look_ = false;                     /* before the reading: a clock set during it is read again */
    const bool has_answered = ask_rtc();
    next_look_ms_ = now_ms + (has_answered ? static_cast<uint32_t>(60 - *last_answer_ % 60) * 1000 : RETRY_MS);
    return since_last_answer();
}
