/**
 * @file      web_event_outbox.cpp
 * @brief     Events for the desktop until the web server's thread sends them (web_event_outbox.h).
 */
#include "web_event_outbox.h"

#include <algorithm>
#include <utility>

bool EventOutbox::put(int connection, const char *text, size_t length)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (events_.size() == PLACES) return false;
    events_.push_back({ connection, std::string(text, length) });
    return true;
}

bool EventOutbox::take(Event *event)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (events_.empty()) return false;
    *event = std::move(events_.front());
    events_.pop_front();
    return true;
}

void EventOutbox::forget(int connection)
{
    std::lock_guard<std::mutex> lock(mutex_);
    const auto is_for_it = [connection](const Event &event) { return event.connection == connection; };
    events_.erase(std::remove_if(events_.begin(), events_.end(), is_for_it), events_.end());
}
