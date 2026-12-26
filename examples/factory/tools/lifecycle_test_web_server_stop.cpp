#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_web_server_stop.cpp
 * @brief Host tests for web_server_stop with a server like esp_http_server: one thread, and a queue of six messages
 *        that loses the seventh without a word. Where it stands in a connection the test lasts the 0.3 s an answer may
 *        take to finish, where it does not let go 0.5 s more. Also run under the thread sanitizer.
 */
#include "host_test.h"
#include "host_test_gate.h"

#include "../web_server_stop.h"

#include <algorithm>
#include <atomic>
#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <vector>

namespace {

using std::chrono::milliseconds;

constexpr milliseconds LONG(20000);                 /* never reached */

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

/* The server's thread. In every round it takes one message, and then looks after its connections. */
class Server {
public:
    using Work = std::function<void()>;

    static constexpr size_t PLACES = 6;

    explicit Server(std::function<void(int)> on_close)
        : on_close_(std::move(on_close)), thread_([this] { while (has_not_stopped_) do_a_round(); }) {}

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

    void serve(int socket)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        connections_.push_back(socket);
    }
    void serve_web_socket(int socket)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        web_sockets_.push_back(socket);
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
    void do_a_round()
    {
        next()();
        if (!has_not_stopped_) return;
        for (const int socket : cut_among(connections_)) close(connections_, socket);
        /* A WebSocket is closed by a message, and until then there is one more in every round. */
        for (const int socket : cut_among(web_sockets_)) send([this, socket] { close(web_sockets_, socket); });
    }

    Work next()
    {
        std::unique_lock<std::mutex> lock(mutex_);
        if (!has_work_.wait_for(lock, milliseconds(1), [this] { return !queue_.empty(); })) return [] {};
        Work work = std::move(queue_.front());
        queue_.pop_front();
        return work;
    }

    std::vector<int> cut_among(const std::vector<int> &sockets)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<int> cut;
        char byte;
        for (const int socket : sockets) {
            if (recv(socket, &byte, 1, MSG_PEEK | MSG_DONTWAIT) == 0) cut.push_back(socket);
        }
        return cut;
    }

    void close(std::vector<int> &sockets, int socket)
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            const auto found = std::find(sockets.begin(), sockets.end(), socket);
            if (found == sockets.end()) return;     /* an earlier message has closed it */
            sockets.erase(found);
        }
        on_close_(socket);
    }

    const std::function<void(int)> on_close_;
    std::mutex mutex_;              /* guards the queue and both lists */
    std::condition_variable has_work_;
    std::deque<Work> queue_;
    std::vector<int> connections_, web_sockets_;
    bool has_not_stopped_ = true;
    std::thread thread_;
};

/* What the ServerQueue under test sends to; a plain function pointer needs a static. */
std::function<void(uintptr_t)> s_send;
void send_to_the_test(uintptr_t message) { s_send(message); }

bool ends_with(const std::string &text, const std::string &end)
{
    return text.size() >= end.size() && text.compare(text.size() - end.size(), end.size(), end) == 0;
}

struct RunningServer {
    RunningServer() { s_send = [this](uintptr_t message) { server.send([this, message] { queue.was_taken(message); }); }; }

    void open(const Connection &connection)
    {
        sockets.add(connection.watch());
        server.serve(connection.watch());
    }
    void open_web_socket(const Connection &connection)
    {
        sockets.add(connection.watch());
        server.serve_web_socket(connection.watch());
    }

    /* Like web_transport_stop(). */
    bool stop()
    {
        if (!end_connections(sockets, queue, times)) return false;
        server.stop();
        return true;
    }

    OpenSockets sockets;
    ServerQueue queue{send_to_the_test};
    StopTimes times;
    std::function<void(int)> on_close = [this](int socket) { sockets.remove(socket); };
    Server server{[this](int socket) { on_close(socket); }};
};

}  // namespace

TEST(server_with_an_idle_connection_stops_and_shuts_it_down)
{
    RunningServer running;
    const Connection idle;
    running.open(idle);
    EXPECT_TRUE(running.stop());
    EXPECT_TRUE(idle.is_cut());
    const Connection late;
    running.sockets.add(late.watch());
    EXPECT_TRUE(late.is_cut());
}

/* An event for a browser that sleeps, and more events behind it. */
TEST(server_that_stands_in_a_connection_with_a_full_queue_stops)
{
    RunningServer running;
    const Connection asleep, idle;
    running.open_web_socket(asleep);
    running.open(idle);
    running.server.stands_in(asleep);
    running.server.fill_the_queue();
    EXPECT_TRUE(running.stop());
}

TEST(server_with_as_many_web_sockets_as_it_takes_stops)
{
    RunningServer running;
    const Connection desktops[4];
    for (const Connection &desktop : desktops) running.open_web_socket(desktop);
    running.server.stands_in(desktops[0]);
    running.server.fill_the_queue();
    EXPECT_TRUE(running.stop());
}

/* The messages that close them fill the queue until the last one is closed, so an empty queue says nothing before. */
TEST(connections_have_ended_only_when_every_web_socket_is_closed)
{
    RunningServer running;
    const Connection desktops[4];
    std::atomic<int> closed{0};
    running.on_close = [&](int socket) {
        std::this_thread::sleep_for(milliseconds(20));
        closed++;
        running.sockets.remove(socket);
    };
    for (const Connection &desktop : desktops) running.open_web_socket(desktop);
    EXPECT_TRUE(end_connections(running.sockets, running.queue, running.times));
    EXPECT_EQ(closed, 4);
    running.server.stop();
}

TEST(message_that_finds_the_queue_full_after_the_shutdown_is_sent_again)
{
    RunningServer running;
    const Connection desktop;
    running.open_web_socket(desktop);
    int lost = 0;
    const auto send = s_send;
    s_send = [&](uintptr_t message) { if (desktop.is_cut() && lost < 2) lost++; else send(message); };
    EXPECT_TRUE(running.stop());
    EXPECT_EQ(lost, 2);
}

/* Each time one is closed the next one is there already, and gets its number. */
TEST(browsers_that_connect_again_at_once_do_not_hold_the_stop_up)
{
    RunningServer running;
    const Connection browser;
    running.on_close = [&](int socket) {
        running.sockets.remove(socket);
        running.sockets.add(socket);
        running.server.serve(socket);
    };
    running.open(browser);
    EXPECT_TRUE(running.stop());
}

TEST(server_that_does_not_close_a_connection_runs_on_and_takes_new_ones)
{
    RunningServer running;
    const Connection forgotten, next;
    running.sockets.add(forgotten.watch());
    EXPECT_FALSE(running.stop());
    EXPECT_TRUE(ends_with(running.times.text(), " (limit)"));
    running.open(next);
    EXPECT_FALSE(next.is_cut());
    running.sockets.remove(forgotten.watch());
    EXPECT_TRUE(running.stop());
}

TEST(server_that_waits_for_something_else_runs_on_until_it_is_asked_again)
{
    RunningServer running;
    Gate something_else;
    running.server.send([&] { something_else.wait(); });
    EXPECT_FALSE(running.stop());
    something_else.open();
    EXPECT_TRUE(running.stop());
}

/* It works off its queue in time, and only then the first bytes of a request arrive. */
TEST(server_that_stands_in_a_connection_only_after_the_first_message_stops)
{
    RunningServer running;
    const Connection half;
    running.open(half);
    bool is_first = true;
    const auto send = s_send;
    s_send = [&](uintptr_t message) {
        send(message);
        if (!is_first) return;
        is_first = false;
        running.server.stands_in(half);
        running.server.fill_the_queue();
    };
    EXPECT_TRUE(running.stop());
}

TEST(answer_that_is_ready_in_time_is_sent_before_the_sockets_are_shut_down)
{
    RunningServer running;
    const Connection browser;
    running.open(browser);
    Gate is_stopping;
    const auto send = s_send;
    s_send = [&](uintptr_t message) { is_stopping.open(); send(message); };
    running.server.send([&] {
        is_stopping.wait();
        EXPECT_EQ(::send(browser.watch(), "ok", 2, 0), 2);
    });
    EXPECT_TRUE(running.stop());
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

TEST(connection_that_opens_later_with_the_number_of_a_closed_one_is_not_waited_for)
{
    OpenSockets sockets;
    const Connection first, second;
    sockets.add(first.watch());
    sockets.add(second.watch());
    sockets.shut_down_all();
    sockets.remove(first.watch());
    sockets.add(first.watch());
    EXPECT_FALSE(sockets.are_closed_within(milliseconds(10)));
    sockets.remove(second.watch());
    EXPECT_TRUE(sockets.are_closed_within(LONG));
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
