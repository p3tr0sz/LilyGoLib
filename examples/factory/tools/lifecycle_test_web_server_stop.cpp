#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_web_server_stop.cpp
 * @brief Host tests for web_server_stop with a server like esp_http_server: one thread, and a queue of six messages
 *        that loses the seventh without a word. Where it stands in a connection the test lasts the 0.3 s an answer may
 *        take to finish. Also run under the thread sanitizer.
 */
#include "host_test.h"
#include "host_test_gate.h"

#include "../web_server_stop.h"

#include <deque>
#include <functional>
#include <memory>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

namespace {

using std::chrono::milliseconds;

constexpr milliseconds LONG(20000);                 /* never reached */
/* The limits of web_server_stop.cpp are 0.4 s together. */
constexpr milliseconds TOO_LONG(2500);

struct Connection {
    Connection() { EXPECT_EQ(socketpair(AF_UNIX, SOCK_STREAM, 0, ends), 0); }
    ~Connection() { close(ends[0]); close(ends[1]); }

    int watch() const { return ends[0]; }
    bool is_cut() const         /* seen from the browser */
    {
        char byte;
        return recv(ends[1], &byte, 1, MSG_DONTWAIT) == 0;
    }

    int ends[2];
};

/* The server's thread: does one piece of work after the other, and ends with the message to stop. */
class Server {
public:
    using Work = std::function<void()>;

    static constexpr size_t PLACES = 6;

    Server() : thread_([this] { while (has_not_stopped_) next()(); }) {}

    void send(Work work)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.size() == PLACES) return;        /* lost */
        queue_.push_back(std::move(work));
        has_work_.notify_all();
    }

    /* Like httpd_stop(): hangs when the message is lost. */
    void stop()
    {
        send([this] { has_not_stopped_ = false; });
        thread_.join();
    }

    /* The thread reads from a browser that sends nothing. */
    void stands_in(const Connection &connection)
    {
        const auto is_reading = std::make_shared<Gate>();
        send([is_reading, socket = connection.watch()] {
            is_reading->open();
            char byte;
            EXPECT_EQ(recv(socket, &byte, 1, 0), 0);
        });
        is_reading->wait();
    }

    void fill_the_queue()
    {
        for (size_t i = 0; i < PLACES; i++) send([] {});
    }

private:
    Work next()
    {
        std::unique_lock<std::mutex> lock(mutex_);
        has_work_.wait(lock, [this] { return !queue_.empty(); });
        Work work = std::move(queue_.front());
        queue_.pop_front();
        return work;
    }

    std::mutex mutex_;
    std::condition_variable has_work_;
    std::deque<Work> queue_;
    bool has_not_stopped_ = true;
    std::thread thread_;
};

/* What the ServerQueue under test sends to; a plain function pointer needs a static. */
std::function<void(uintptr_t)> s_send;
void send_to_the_test(uintptr_t message) { s_send(message); }

struct RunningServer {
    RunningServer() { s_send = [this](uintptr_t message) { server.send([this, message] { queue.was_taken(message); }); }; }

    void stop()
    {
        end_connections(sockets, queue);
        server.stop();
    }

    OpenSockets sockets;
    ServerQueue queue{send_to_the_test};
    Server server;
};

}  // namespace

TEST(server_with_an_idle_connection_stops_and_shuts_it_down)
{
    RunningServer running;
    const Connection idle;
    running.sockets.add(idle.watch());
    running.stop();
    EXPECT_TRUE(idle.is_cut());
}

/* An event for a browser that sleeps, and more events behind it. */
TEST(server_that_stands_in_a_connection_with_a_full_queue_stops)
{
    RunningServer running;
    const Connection asleep, idle;
    running.sockets.add(asleep.watch());
    running.sockets.add(idle.watch());
    running.server.stands_in(asleep);
    running.server.fill_the_queue();
    const auto start = std::chrono::steady_clock::now();
    running.stop();
    EXPECT_TRUE(std::chrono::steady_clock::now() - start < TOO_LONG);
}

/* It works off its queue in time, and only then the first bytes of a request arrive. */
TEST(server_that_stands_in_a_connection_only_after_the_first_message_stops)
{
    RunningServer running;
    const Connection half;
    running.sockets.add(half.watch());
    bool is_first = true;
    const auto send = s_send;
    s_send = [&](uintptr_t message) {
        send(message);
        if (!is_first) return;
        is_first = false;
        running.server.stands_in(half);
        running.server.fill_the_queue();
    };
    running.stop();
}

TEST(answer_that_is_ready_in_time_is_sent_before_the_sockets_are_shut_down)
{
    RunningServer running;
    const Connection browser;
    running.sockets.add(browser.watch());
    Gate is_stopping;
    const auto send = s_send;
    s_send = [&](uintptr_t message) { is_stopping.open(); send(message); };
    running.server.send([&] {
        is_stopping.wait();
        EXPECT_EQ(::send(browser.watch(), "ok", 2, 0), 2);
    });
    running.stop();
    char answer[2];
    EXPECT_EQ(recv(browser.ends[1], answer, sizeof(answer), 0), 2);
}

TEST(connection_that_opens_while_the_server_stops_is_shut_down_at_once)
{
    OpenSockets sockets;
    sockets.shut_down_all();
    const Connection late, after_the_next_start;
    sockets.add(late.watch());
    EXPECT_TRUE(late.is_cut());
    sockets.allow();
    sockets.add(after_the_next_start.watch());
    EXPECT_FALSE(after_the_next_start.is_cut());
}

TEST(one_connection_is_shut_down_and_the_others_stay)
{
    OpenSockets sockets;
    const Connection asleep, other;
    sockets.add(asleep.watch());
    sockets.add(other.watch());
    sockets.shut_down(asleep.watch());
    EXPECT_TRUE(asleep.is_cut());
    EXPECT_FALSE(other.is_cut());
}

/* Its number may belong to a file by then. */
TEST(socket_the_server_closed_is_left_alone)
{
    OpenSockets sockets;
    const Connection open, closed;
    sockets.add(open.watch());
    sockets.add(closed.watch());
    sockets.remove(closed.watch());
    sockets.shut_down(closed.watch());
    sockets.shut_down_all();
    EXPECT_TRUE(open.is_cut());
    EXPECT_FALSE(closed.is_cut());
}

TEST(queue_is_worked_off_only_when_the_last_message_was_taken)
{
    ServerQueue queue(send_to_the_test);
    int sent = 0;
    s_send = [&](uintptr_t message) { sent++; queue.was_taken(message - 1); };
    EXPECT_FALSE(queue.is_worked_off_within(milliseconds(150)));
    EXPECT_EQ(sent, 2);
    s_send = [&](uintptr_t message) { queue.was_taken(message); };
    EXPECT_TRUE(queue.is_worked_off_within(LONG));
}

TEST(message_that_got_lost_is_sent_again)
{
    ServerQueue queue(send_to_the_test);
    int lost = 0;
    s_send = [&](uintptr_t message) { if (lost < 2) lost++; else queue.was_taken(message); };
    EXPECT_TRUE(queue.is_worked_off_within(LONG));
    EXPECT_EQ(lost, 2);
}

#endif /* LIFECYCLE_HOST_TEST */
