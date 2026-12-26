/**
 * @file      web_server_stop.h
 * @brief     Gets the one thread of the watch's web server (esp_http_server) out of everything it may wait for, so that
 *            it takes the message to stop.
 *
 * httpd_stop() sends that message and then waits without a limit. But the thread can stand in a connection for as long
 * as the browser likes: an event for a browser that sleeps, a request that arrives byte by byte. Meanwhile its queue
 * fills, and a message that finds no place there is lost without a word, also the one to stop. So:
 *
 *   end_connections(s_sockets, s_queue);
 *   httpd_stop(s_server);
 *
 * Tried with the server's own code on the Mac (docs/next-step-sd-apps-and-memory.md, "Exclusive mode").
 */
#pragma once

#include <stdint.h>

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <set>

/* The sockets the server has open; the server's thread adds and removes them. */
class OpenSockets {
public:
    void add(int socket);
    void remove(int socket);        /* before close(): afterwards its number can belong to someone else */

    /* Whoever waits for it goes on at once, and the server closes it. */
    void shut_down(int socket);
    /* Also those that open later, until allow(). */
    void shut_down_all();
    void allow();

private:
    std::mutex mutex_;              /* guards the fields below */
    std::set<int> open_;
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

/* An answer on its way may finish for a moment, then every socket is shut down. Returns when the server's thread waits
 * for nothing but its queue, and that is empty. Without a limit, so only after web_requests_end(): a request that waits
 * for something other than its socket keeps it waiting. */
void end_connections(OpenSockets &sockets, ServerQueue &queue);
