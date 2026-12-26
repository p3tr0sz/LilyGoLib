/**
 * @file      web_stop_times.cpp
 * @brief     How long stopping the web server took (web_stop_times.h).
 */
#include "web_stop_times.h"

bool StopTimes::measure(const char *part, const std::function<bool()> &work)
{
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    const bool is_in_time = work();
    const auto took = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start);
    total_ += took;
    if (!parts_.empty()) parts_ += ", ";
    parts_ += std::string(part) + " " + std::to_string((long)took.count()) + (is_in_time ? "" : " (limit)");
    return is_in_time;
}

void StopTimes::clear()
{
    total_ = std::chrono::milliseconds(0);
    parts_.clear();
}

std::string StopTimes::text() const
{
    return parts_.empty() ? "" : std::to_string((long)total_.count()) + " ms: " + parts_;
}
