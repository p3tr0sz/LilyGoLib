/**
 * @file  notifications.cpp
 * @brief The watch's notifications (notifications.h).
 */
#include "notifications.h"

#include <exception>
#include <utility>

std::string Notifications::next_id()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return "n" + std::to_string(++last_number_);
}

/* Takes no memory: `fresh` is moved into the list as it is. */
void Notifications::keep(std::list<Notification> &fresh)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    kept_.remove_if([&](const Notification &kept) { return kept.id == fresh.front().id; });
    kept_.splice(kept_.begin(), fresh);
    while (kept_.size() > kKept) kept_.pop_back();
}

std::string Notifications::raise(Notification notification, Show show)
{
    if (notification.id.empty()) notification.id = next_id();
    /* First everything that can fail for lack of memory, down to the place in the list. */
    const std::string json = desktop_.to_json(notification);
    std::string id = notification.id;
    std::list<Notification> fresh(1, notification);
    show(notification);
    keep(fresh);
    try {
        desktop_.publish(notification, json);
    } catch (const std::exception &) {
        /* The person has seen it: the caller must not take this for a notification that failed. */
    }
    return id;
}

void Notifications::take_back(std::string_view id)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    kept_.remove_if([&](const Notification &kept) { return kept.id == id; });
}

std::string Notifications::list_json() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    std::string json = "[";
    for (const Notification &kept : kept_) {
        if (json.size() > 1) json += ',';
        json += desktop_.to_json(kept);
    }
    return json + "]";
}
