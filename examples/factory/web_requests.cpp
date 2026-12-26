/**
 * @file      web_requests.cpp
 * @brief     The requests the web server is answering (web_requests.h).
 */
#include "web_requests.h"

#include "services/board/board_lock.h"

#include <sys/socket.h>

#include <atomic>

namespace {

using std::chrono::milliseconds;

/* The person has tapped an app or a switch and waits for this. */
constexpr PausableWork::Patience PATIENCE = { milliseconds(300), milliseconds(700) };

PausableWork s_requests;
std::atomic<int> s_uncut{0};
std::atomic<const char *> s_uncut_because{""};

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
    if (!web_requests_may_end(error)) return false;
    const WaitForServer wait;
    if (s_requests.pause(PATIENCE)) return true;
    resource_error_set(error, "The web desktop is busy. Try again.");
    return false;
}

void web_requests_allow(void)
{
    s_requests.resume();
}

WaitForServer::WaitForServer() : unlocked_(board_lock)
{
}
