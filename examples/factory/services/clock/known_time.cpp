#include "known_time.h"

namespace {

LocalSecond seconds_between(uint64_t from_ms, uint64_t to_ms)
{
    return static_cast<LocalSecond>((to_ms - from_ms) / 1000);
}

}   // namespace

bool KnownTime::fits(const std::optional<Reading> &earlier, const Reading &reading)
{
    if (!earlier) return false;
    const LocalSecond off = reading.second - (earlier->second + seconds_between(earlier->at_ms, reading.at_ms));
    return off >= -FITS_WITHIN_S && off <= FITS_WITHIN_S;
}

KnownTime::Answer KnownTime::ask_rtc()
{
    const std::optional<LocalTime> time = rtc_.read();
    if (!time || !is_real(*time)) return Answer::None;
    const Reading reading = { second_of(*time), clock_.now_ms() };
    if (!fits(last_answer_, reading) && !fits(doubtful_, reading)) {
        doubtful_ = reading;
        return Answer::Doubtful;
    }
    last_answer_ = reading;
    doubtful_.reset();
    return Answer::Sure;
}

std::optional<LocalSecond> KnownTime::since_last_answer() const
{
    if (!last_answer_) return std::nullopt;
    return last_answer_->second + seconds_between(last_answer_->at_ms, clock_.now_ms());
}

std::optional<LocalSecond> KnownTime::read()
{
    for (int reading = 0; reading < MOST_DOUBTS && ask_rtc() == Answer::Doubtful; reading++) {}
    return since_last_answer();
}

std::optional<LocalSecond> KnownTime::read_if_minute_may_have_changed()
{
    const uint64_t now_ms = clock_.now_ms();
    const bool has_slept = now_ms - last_look_ms_ > LONGEST_PAUSE_MS;
    last_look_ms_ = now_ms;
    if (!has_slept && !must_look_ && now_ms < next_look_ms_) return std::nullopt;

    must_look_ = false;                     /* before the reading: a clock set during it is read again */
    const Answer answer = ask_rtc();
    if (answer == Answer::Doubtful && ++doubts_ < MOST_DOUBTS) {
        next_look_ms_ = now_ms;
        return std::nullopt;
    }
    doubts_ = 0;
    next_look_ms_ = now_ms + (answer == Answer::Sure ? static_cast<uint32_t>(60 - last_answer_->second % 60) * 1000 : RETRY_MS);
    return since_last_answer();
}
