#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_web_requests.cpp
 * @brief Host tests for web_requests with real threads, sockets and the simulator's board lock. The test itself is the
 *        UI thread in the middle of an LVGL event: it holds the board lock and wants to stop the server. A request that
 *        has to be cut makes its test last the 0.3 s it may take to finish, one that does not end a whole second. Also
 *        run under the thread sanitizer.
 */
#include "host_test.h"
#include "host_test_gate.h"

#include "../core/lifecycle/ui_job_queue.h"
#include "../services/board/board_lock.h"
#include "../web_requests.h"

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

namespace {

using std::chrono::seconds;

const char *const BUSY = "The web desktop is busy. Try again.";
/* The person waits, and the watchdog restarts the watch after 20 s. The limits of web_requests.cpp are 1 s together. */
constexpr seconds TOO_LONG(5);

/* The UI thread inside its loop, where some code took the lock once more. */
struct InsideLvglEvent {
    InsideLvglEvent() { board_lock_take(); board_lock_take(); }
    ~InsideLvglEvent() { board_lock_give(); board_lock_give(); web_requests_allow(); }
};

struct Connection {
    Connection() { EXPECT_EQ(socketpair(AF_UNIX, SOCK_STREAM, 0, ends), 0); }
    ~Connection() { close(ends[0]); close(ends[1]); }

    int watch() const { return ends[0]; }
    bool is_cut() const         /* seen from the browser; nothing is ever sent here */
    {
        char byte;
        return recv(ends[1], &byte, 1, MSG_DONTWAIT) == 0;
    }

    int ends[2];
};

/* The server's thread with one request, which does `work`. */
struct Server {
    explicit Server(std::function<void(const WebRequest &)> work) : thread([this, work] {
        const WebRequest request(connection.watch());
        EXPECT_TRUE(static_cast<bool>(request));
        has_started.open();
        work(request);
        was_broken_off = request.is_broken_off();
    })
    {
        has_started.wait();
    }
    ~Server() { if (thread.joinable()) thread.join(); }

    Connection connection;
    Gate has_started;
    bool was_broken_off = false;
    std::thread thread;
};

void read_a_piece_of_a_file()
{
    board_lock_take();
    board_lock_give();
}

bool is_a_new_request_answered()
{
    const Connection connection;
    const WebRequest request(connection.watch());
    return static_cast<bool>(request);
}

bool end_requests(std::string *why = nullptr)
{
    resource_error_t error = {};
    const bool have_ended = web_requests_end(&error);
    if (why) *why = error.message;
    return have_ended;
}

/* Another thread, which waits for the lock until this one gives it back. */
struct WantsTheBoardLock {
    ~WantsTheBoardLock() { thread.join(); }

    std::atomic<bool> has_it{false};
    std::thread thread{[this] {
        board_lock_take();
        has_it = true;
        board_lock_give();
    }};
};

}  // namespace

TEST(server_without_a_request_can_stop_and_takes_no_new_one_until_it_is_allowed)
{
    const InsideLvglEvent ui;
    EXPECT_TRUE(end_requests());
    EXPECT_TRUE(end_requests());
    EXPECT_FALSE(is_a_new_request_answered());
    web_requests_allow();
    EXPECT_TRUE(is_a_new_request_answered());
}

/* The hang: a download needs the board lock for its next piece, and the UI thread holds it while it waits. */
TEST(download_that_needs_the_board_lock_ends)
{
    const InsideLvglEvent ui;
    Server server([](const WebRequest &request) {
        while (!request.is_broken_off()) read_a_piece_of_a_file();
        read_a_piece_of_a_file();                           /* closes the file */
    });
    EXPECT_TRUE(end_requests());
    server.thread.join();
    EXPECT_TRUE(server.was_broken_off);
    EXPECT_TRUE(server.connection.is_cut());
}

TEST(upload_that_waits_for_its_browser_ends)
{
    const InsideLvglEvent ui;
    Server server([&server](const WebRequest &) {
        char piece[64];
        EXPECT_EQ(recv(server.connection.watch(), piece, sizeof(piece), 0), 0);
        read_a_piece_of_a_file();
    });
    EXPECT_TRUE(end_requests());
}

TEST(request_that_waits_for_the_ui_thread_is_told_that_it_is_busy_and_answers)
{
    const InsideLvglEvent ui;
    bool has_run = true;
    Server server([&](const WebRequest &) { has_run = ui_job_call([] {}, 20000); });
    EXPECT_TRUE(end_requests());
    server.thread.join();
    EXPECT_FALSE(has_run);
    EXPECT_FALSE(server.was_broken_off);
    EXPECT_FALSE(server.connection.is_cut());
}

/* The answer it was about to give is lost. */
TEST(server_goes_on_soon_when_a_request_does_not_end_and_that_request_ends_later)
{
    const InsideLvglEvent ui;
    Gate folder_is_copied;
    Server server([&](const WebRequest &) { folder_is_copied.wait(); });
    std::string why;
    const auto start = std::chrono::steady_clock::now();
    EXPECT_FALSE(end_requests(&why));
    EXPECT_TRUE(std::chrono::steady_clock::now() - start < TOO_LONG);
    EXPECT_STREQ(why.c_str(), BUSY);
    EXPECT_TRUE(is_a_new_request_answered());
    EXPECT_TRUE(server.connection.is_cut());
    folder_is_copied.open();
    server.thread.join();
    EXPECT_TRUE(is_a_new_request_answered());
    EXPECT_TRUE(end_requests());
}

/* A WebSocket that came so late would take the place of the message to stop. */
TEST(no_request_is_answered_until_the_server_has_stopped)
{
    const InsideLvglEvent ui;
    bool was_answered = true;
    resource_error_t why;
    EXPECT_TRUE(web_requests_end_and_stop([&](StopTimes &) {
        was_answered = is_a_new_request_answered();
        std::thread(read_a_piece_of_a_file).join();         /* the server's thread, on its way out */
        return true;
    }, &why));
    EXPECT_FALSE(was_answered);
    EXPECT_FALSE(is_a_new_request_answered());
}

TEST(server_that_does_not_stop_answers_requests_again_and_the_ui_thread_has_its_lock_back)
{
    std::unique_ptr<WantsTheBoardLock> other;
    {
        const InsideLvglEvent ui;
        resource_error_t why;
        EXPECT_FALSE(web_requests_end_and_stop([](StopTimes &) { return false; }, &why));
        EXPECT_STREQ(why.message, "The web desktop does not stop. Try again.");
        EXPECT_TRUE(is_a_new_request_answered());
        other = std::make_unique<WantsTheBoardLock>();
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        EXPECT_FALSE(other->has_it);
        EXPECT_TRUE(web_requests_end_and_stop([](StopTimes &) { return true; }, &why));
    }
}

TEST(server_with_a_request_that_does_not_end_is_not_stopped)
{
    const InsideLvglEvent ui;
    Gate folder_is_copied;
    Server server([&](const WebRequest &) { folder_is_copied.wait(); });
    bool was_stopped = false;
    resource_error_t why;
    EXPECT_FALSE(web_requests_end_and_stop([&](StopTimes &) { return was_stopped = true; }, &why));
    EXPECT_FALSE(was_stopped);
    EXPECT_TRUE(web_requests_take_stop_times().find(" (limit)") != std::string::npos);
    EXPECT_STREQ(why.message, BUSY);
    folder_is_copied.open();
}

TEST(times_of_a_stop_have_the_requests_that_were_ended_before_it)
{
    const InsideLvglEvent ui;
    Server server([&server](const WebRequest &) {
        char piece[64];
        EXPECT_EQ(recv(server.connection.watch(), piece, sizeof(piece), 0), 0);
    });
    EXPECT_TRUE(end_requests());
    resource_error_t why;
    EXPECT_TRUE(web_requests_end_and_stop([](StopTimes &times) { return times.measure("server", [] { return true; }); }, &why));
    const std::string times = web_requests_take_stop_times();
    EXPECT_TRUE(times.find(" ms: requests 3") != std::string::npos);        /* the 0.3 s it had to finish */
    EXPECT_TRUE(times.find(", server ") != std::string::npos);
    EXPECT_TRUE(web_requests_take_stop_times().empty());
    EXPECT_TRUE(web_requests_end_and_stop([](StopTimes &) { return true; }, &why));     /* it had stopped already */
    EXPECT_TRUE(web_requests_take_stop_times().empty());
}

TEST(firmware_update_is_not_cut_and_says_so_at_once)
{
    const InsideLvglEvent ui;
    Gate is_writing, is_written;
    Server server([&](const WebRequest &) {
        const UncutRequest whole("A firmware update is being written. Try again when it is done.");
        is_writing.open();
        is_written.wait();
    });
    is_writing.wait();
    std::string why;
    EXPECT_FALSE(end_requests(&why));
    EXPECT_STREQ(why.c_str(), "A firmware update is being written. Try again when it is done.");
    EXPECT_TRUE(is_a_new_request_answered());
    is_written.open();
    server.thread.join();
    EXPECT_FALSE(server.was_broken_off);
    EXPECT_FALSE(server.connection.is_cut());
    EXPECT_TRUE(end_requests());
}

#endif /* LIFECYCLE_HOST_TEST */
