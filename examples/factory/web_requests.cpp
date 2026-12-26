/**
 * @file      web_requests.cpp
 * @brief     The requests the web server is answering (web_requests.h).
 */
#include "web_requests.h"

#include "core/lifecycle/lock_break.h"
#include "core/lifecycle/ui_job_queue.h"
#include "services/board/board_lock.h"

#include <sys/socket.h>

#include <atomic>

namespace {

PausableWork s_requests;
bool s_have_ended = false;          /* UI thread, like the next one */
StopTimes s_times;
std::atomic<int> s_uncut{0};
std::atomic<const char *> s_uncut_because{""};

/* Around every wait of the UI thread for the server's threads: gives them what they may be waiting for. */
struct WaitForServer {
    const UiJobWaitersLetGo no_jobs;
    const LockBreak unlocked{board_lock};
};

}  // namespace

WebRequest::WebRequest(int socket) : socket_(socket), run_(s_requests, shut_down_socket, this)
{
}

/* The handler still has the socket open, so this cannot hit one that was closed and opened again for someone else. */
void WebRequest::shut_down_socket(void *request)
{
    shutdown(static_cast<const WebRequest *>(request)->socket_, SHUT_RDWR);
}

UncutRequest::UncutRequest(const char *why)
{
    s_uncut_because = why;
    s_uncut++;
}

UncutRequest::~UncutRequest()
{
    s_uncut--;
}

bool web_requests_may_end(resource_error_t *error)
{
    if (s_uncut == 0) return true;
    resource_error_set(error, "%s", s_uncut_because.load());
    return false;
}

bool web_requests_end(resource_error_t *error)
{
    if (s_have_ended) return true;
    s_times.clear();
    if (!web_requests_may_end(error)) return false;
    const WaitForServer wait;
    s_have_ended = s_times.measure("requests", [] { return s_requests.pause({ REQUESTS_TO_FINISH, CUT_REQUESTS_TO_END }); });
    if (!s_have_ended) resource_error_set(error, "The web desktop is busy. Try again.");
    return s_have_ended;
}

void web_requests_allow(void)
{
    s_have_ended = false;
    s_requests.resume();
}

bool web_requests_end_and_stop(const std::function<bool(StopTimes &)> &stop, resource_error_t *error)
{
    if (!web_requests_end(error)) return false;
    {
        const WaitForServer wait;
        if (stop(s_times)) return true;
    }
    web_requests_allow();
    resource_error_set(error, "The web desktop does not stop. Try again.");
    return false;
}

std::string web_requests_take_stop_times(void)
{
    const std::string text = s_times.text();
    s_times.clear();
    return text;
}
