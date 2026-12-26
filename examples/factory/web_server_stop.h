/**
 * @file      web_server_stop.h
 * @brief     Gets the one thread of the watch's web server (esp_http_server) out of everything it may wait for, so that
 *            it takes the message to stop.
 *
 * httpd_stop() sends that message and then waits without a limit. But the thread can stand in a connection for as long
 * as the browser likes: an event for a browser that sleeps, a request that arrives byte by byte. Meanwhile its queue
 * fills, and a message that finds no place there is lost without a word, also the one to stop. And a WebSocket that is
 * shut down fills it once more: in every round, until it is closed, the server sends itself a message to close it. So,
 * when no more events are sent and no more requests are answered:
 *
 *   if (!end_connections(s_sockets, s_queue, times)) return false;     // with a limit; the server runs on
 *   httpd_stop(s_server);
 *
 * Both have to stay so until httpd_stop() has returned: the handshake of a WebSocket that comes late would put up to five
 * messages in front of the one to stop. web_requests_end_and_stop() sees to that.
 *
 * Tried with the server's own code on the Mac (docs/next-step-sd-apps-and-memory.md, "Exclusive mode").
 */
#pragma once

#include "web_stop_times.h"

#include <stdint.h>

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <set>

/* The sockets the server has open; the server's thread adds and removes them. */
class OpenSockets {
public:
    void add(int socket);
    /* Before close(): afterwards its number can belong to someone else, also to the next connection. */
    void remove(int socket);

    /* Whoever waits for it goes on at once, and the server closes it. */
    void shut_down(int socket);
    /* Also those that open later, until allow(). */
    void shut_down_all();
    void allow();
    /* Those that were open at shut_down_all(). Browsers may go on connecting, so perhaps there is always one open. But a
     * later one never becomes a WebSocket: its handshake is refused (WebRequest), and the server closes it directly,
     * without a message to itself. */
    bool are_closed_within(std::chrono::milliseconds limit);

private:
    std::mutex mutex_;              /* guards the fields below */
    std::condition_variable closed_;
    std::set<int> open_, closing_;
    bool are_shut_down_ = false;
};

/* The messages on their way to the server's thread. */
class ServerQueue {
public:
    /* Has the server's thread call was_taken(message). The message may get lost. */
    using Send = void (*)(uintptr_t message);

    explicit ServerQueue(Send send) : send_(send) {}

    /* true: the server's thread has taken everything that was sent before, so there is room for the next message. */
    bool is_worked_off_within(std::chrono::milliseconds limit);
    void was_taken(uintptr_t message);

private:
    const Send send_;
    uintptr_t last_sent_ = 0;
    std::mutex mutex_;              /* guards last_taken_ */
    std::condition_variable taken_;
    uintptr_t last_taken_ = 0;
};

/* An answer on its way may finish for a moment, then every socket is shut down, and so are those that open later.
 * true: the server's thread waits for nothing but its queue, that is empty, and nobody is left who fills it.
 * false: it did not get that far within the limits (web_stop_times.h), which nothing known makes it do. httpd_stop()
 * could wait for ever then, so do not call it: the server runs on, without the connections it had, and takes new ones. */
bool end_connections(OpenSockets &sockets, ServerQueue &queue, StopTimes &times);
