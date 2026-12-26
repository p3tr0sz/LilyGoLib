/**
 * @file      web_event_outbox.h
 * @brief     Events for the desktop until the web server's thread sends them.
 *
 * The queue of esp_http_server loses a message without a word when it is full. So a message to the server's thread only
 * says "look here", and the texts wait here, where none is lost and none is left over.
 */
#pragma once

#include <stddef.h>

#include <deque>
#include <mutex>
#include <string>

/* Any thread may call it. */
class EventOutbox {
public:
    struct Event {
        int connection;
        std::string text;
    };

    /* While a browser does not read, the server's thread stands in its socket, by the code for 20 to 30 s. */
    static constexpr size_t PLACES = 16;

    /* false: full, and this event is dropped. */
    bool put(int connection, const char *text, size_t length);
    /* The oldest one; false when there is none. */
    bool take(Event *event);
    /* The connection is gone, and its number may soon belong to another one. */
    void forget(int connection);

private:
    std::mutex mutex_;              /* guards the field below */
    std::deque<Event> events_;
};
