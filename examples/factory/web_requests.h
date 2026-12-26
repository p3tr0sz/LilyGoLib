/**
 * @file      web_requests.h
 * @brief     The requests the web server is answering, and how the UI thread ends them before it stops the server.
 *
 * Stopping the server waits until its thread is done with the request it is in. That request may need the UI thread
 * itself: the board lock, which the UI thread holds while LVGL runs, for the next read of a file, or the answer to a
 * job (web_ui_call). Both waits had no end, and after 20 s the watchdog restarted the watch. So:
 *
 *   resource_error_t why;
 *   if (!web_requests_end_and_stop(web_transport_stop, &why)) return refuse(why.message);      // with a limit
 *
 * and web_requests_allow() when it starts again. A refusal can cost the browser something too: what did not end in time
 * has lost its connection.
 */
#pragma once

#include "core/lifecycle/pausable_work.h"
#include "core/lifecycle/app_resource.h"
#include "web_stop_times.h"

#include <functional>
#include <string>

/* One request, on the stack of its handler for as long as it uses the socket. */
class WebRequest {
public:
    explicit WebRequest(int socket);

    /* false: the server is about to stop. Close the connection without an answer. */
    explicit operator bool() const { return static_cast<bool>(run_); }
    /* The socket was shut down under it: neither read nor write any more. */
    bool is_broken_off() const { return run_.is_broken_off(); }

private:
    static void shut_down_socket(void *request);

    const int socket_;
    PausableWork::Run run_;
};

/* For a request that must not be cut, on the stack of its handler: while one exists web_requests_end() says no at
 * once, with `why`, which has to outlive it. */
class UncutRequest {
public:
    explicit UncutRequest(const char *why);
    ~UncutRequest();
    UncutRequest(const UncutRequest &) = delete;
    UncutRequest &operator=(const UncutRequest &) = delete;
};

/* UI thread: false, with the reason, while a request must not be cut. Only a question: it changes nothing. */
bool web_requests_may_end(resource_error_t *error);

/* UI thread: refuses new requests and ends the running ones. Each may finish for a moment, then its socket is shut
 * down. false, and `error` says why: one must not be cut, and nothing has changed; or one did not end in time, although
 * its socket was shut down. New requests are allowed again then, those that were cut end late. */
bool web_requests_end(resource_error_t *error);
void web_requests_allow(void);

/* UI thread: the same, and then `stop`, which returns when the server has stopped, or false when it runs on. No request
 * is answered until it has returned, above all no handshake of a late WebSocket: its messages would take the place of
 * the one to stop (web_server_stop.h). false, and `error` says why: the server runs on, and answers requests again. */
bool web_requests_end_and_stop(const std::function<bool(StopTimes &)> &stop, resource_error_t *error);
/* For the log, once: how long the parts of the last stop took, with the requests that were ended before it
 * (StopTimes::text()). Empty when there was nothing to stop. */
std::string web_requests_take_stop_times(void);
