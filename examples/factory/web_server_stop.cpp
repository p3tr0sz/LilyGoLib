/**
 * @file      web_server_stop.cpp
 * @brief     Gets the web server's thread out of everything it may wait for (web_server_stop.h).
 */
#include "web_server_stop.h"

#include "core/lifecycle/wait_within.h"

#include <sys/socket.h>

using std::chrono::milliseconds;

namespace {

constexpr milliseconds UNTIL_SENT_AGAIN(100);       /* a thread that waits for its queue answers within a few ms */

}  // namespace

void OpenSockets::add(int socket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    open_.insert(socket);
    if (are_shut_down_) shutdown(socket, SHUT_RDWR);
}

void OpenSockets::remove(int socket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    open_.erase(socket);
    closing_.erase(socket);
    closed_.notify_all();
}

void OpenSockets::shut_down(int socket)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (open_.count(socket)) shutdown(socket, SHUT_RDWR);
}

void OpenSockets::shut_down_all()
{
    std::lock_guard<std::mutex> lock(mutex_);
    are_shut_down_ = true;
    closing_ = open_;
    for (const int socket : closing_) shutdown(socket, SHUT_RDWR);
}

bool OpenSockets::are_closed_within(milliseconds limit)
{
    std::unique_lock<std::mutex> lock(mutex_);
    return wait_within(limit, closed_, lock, [this] { return closing_.empty(); });
}

void OpenSockets::allow()
{
    std::lock_guard<std::mutex> lock(mutex_);
    are_shut_down_ = false;
}

/* Only the message sent last counts: the thread can take an earlier one, stand in a connection again, and leave the
 * queue full behind it. */
bool ServerQueue::is_worked_off_within(milliseconds limit)
{
    for (auto waited = milliseconds(0); waited < limit; waited += UNTIL_SENT_AGAIN) {
        const uintptr_t message = ++last_sent_;
        send_(message);
        std::unique_lock<std::mutex> lock(mutex_);
        if (wait_within(UNTIL_SENT_AGAIN, taken_, lock, [&] { return last_taken_ == message; })) return true;
    }
    return false;
}

void ServerQueue::was_taken(uintptr_t message)
{
    std::lock_guard<std::mutex> lock(mutex_);
    last_taken_ = message;
    taken_.notify_all();
}

bool end_connections(OpenSockets &sockets, ServerQueue &queue, StopTimes &times)
{
    times.measure("answer", [&] { return queue.is_worked_off_within(ANSWER_TO_FINISH); });
    sockets.shut_down_all();
    if (times.measure("sockets", [&] { return sockets.are_closed_within(SOCKETS_TO_CLOSE); }) &&
            times.measure("queue", [&] { return queue.is_worked_off_within(QUEUE_TO_EMPTY); })) return true;
    sockets.allow();
    return false;
}
