/**
 * @file      web_stop_times.h
 * @brief     How long each part of stopping the web server may take, and how long it took, for one line in the log:
 *
 *   [web] the server stopped after 440 ms: requests 0, answer 300 (limit), sockets 4, queue 2, mDNS 9, httpd_stop 125
 *
 * The UI stands still for that long.
 */
#pragma once

#include <chrono>
#include <functional>
#include <string>

/* The parts in their order. What does not finish within the first and the third is cut, as for a browser that sleeps.
 * At each of the others the stop is given up, and the server runs on. */
constexpr std::chrono::milliseconds REQUESTS_TO_FINISH(300);
constexpr std::chrono::milliseconds CUT_REQUESTS_TO_END(700);
constexpr std::chrono::milliseconds ANSWER_TO_FINISH(300);
constexpr std::chrono::milliseconds SOCKETS_TO_CLOSE(500);
constexpr std::chrono::milliseconds QUEUE_TO_EMPTY(500);

/* mDNS and httpd_stop come on top. They have no limit, but the server has let go by then. */
static_assert(REQUESTS_TO_FINISH + CUT_REQUESTS_TO_END + ANSWER_TO_FINISH + SOCKETS_TO_CLOSE + QUEUE_TO_EMPTY <=
              std::chrono::milliseconds(2300), "the UI would stand still for longer than web_server.h says");

class StopTimes {
public:
    /* Does one part of the stop, and returns what it returns: false when it reached its limit. */
    bool measure(const char *part, const std::function<bool()> &work);
    void clear();

    /* "431 ms: requests 0, answer 300 (limit)", or "" without a part. */
    std::string text() const;

private:
    std::chrono::milliseconds total_{0};
    std::string parts_;
};
