/**
 * @file  notifications.h
 * @brief The watch's notifications: shown on its screen, kept in a list and told to the web desktop.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <list>
#include <mutex>
#include <string>
#include <string_view>

struct Notification {
    std::string id;             /* "": gets one of its own */
    std::string title;
    std::string body;
    std::string level;          /* "info", "warn" or "alert" */
    long long ts = 0;           /* UTC seconds */
    bool vibrate = true;
};

/* How a notification reaches the desktop. */
class NotificationDesktop {
public:
    virtual std::string to_json(const Notification &notification) = 0;
    virtual void publish(const Notification &notification, const std::string &json) = 0;

protected:
    ~NotificationDesktop() = default;
};

/* Any task. */
class Notifications {
public:
    static constexpr size_t kKept = 20;

    using Show = void (*)(const Notification &);

    explicit Notifications(NotificationDesktop &desktop) : desktop_(desktop) {}

    /* Shows it, keeps it and tells the desktop; returns its id. It replaces a kept one with the same id. If this
     * throws, nothing was shown or kept, and raising it again makes no second one. */
    std::string raise(Notification notification, Show show);

    /* It was not true: it leaves the list, if it is still there. A desktop that showed it keeps what it shows. */
    void take_back(std::string_view id);

    /* [{...},...], newest first. */
    std::string list_json() const;

private:
    std::string next_id();
    void keep(std::list<Notification> &fresh);

    NotificationDesktop &desktop_;
    mutable std::mutex mutex_;
    std::list<Notification> kept_;           /* newest first */
    uint32_t last_number_ = 0;
};
