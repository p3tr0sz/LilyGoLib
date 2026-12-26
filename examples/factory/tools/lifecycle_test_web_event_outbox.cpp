#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_web_event_outbox.cpp
 * @brief Host tests for EventOutbox. Also run under the thread sanitizer.
 */
#include "host_test.h"

#include "../web_event_outbox.h"

#include <string.h>
#include <thread>

namespace {

constexpr int DESKTOP = 5, OLD_DESKTOP = 7;

bool put(EventOutbox &outbox, int connection, const char *text)
{
    return outbox.put(connection, text, strlen(text));
}

/* Takes everything that still waits: "5:hello 7:bye". */
void expect_rest(EventOutbox &outbox, const char *expected)
{
    std::string rest;
    EventOutbox::Event event;
    while (outbox.take(&event)) rest += (rest.empty() ? "" : " ") + std::to_string(event.connection) + ":" + event.text;
    EXPECT_STREQ(rest.c_str(), expected);
}

}  // namespace

TEST(events_leave_in_the_order_they_came)
{
    EventOutbox outbox;
    EXPECT_TRUE(put(outbox, OLD_DESKTOP, "seat.lost"));
    EXPECT_TRUE(put(outbox, DESKTOP, "hello"));
    EXPECT_TRUE(put(outbox, DESKTOP, "battery"));
    expect_rest(outbox, "7:seat.lost 5:hello 5:battery");
    expect_rest(outbox, "");
}

TEST(event_too_many_is_dropped_and_the_next_one_finds_room_again)
{
    EventOutbox outbox;
    for (size_t i = 0; i < EventOutbox::PLACES; i++) EXPECT_TRUE(put(outbox, DESKTOP, "."));
    EXPECT_FALSE(put(outbox, DESKTOP, "too many"));
    EventOutbox::Event event;
    EXPECT_TRUE(outbox.take(&event));
    EXPECT_STREQ(event.text.c_str(), ".");
    EXPECT_TRUE(put(outbox, DESKTOP, "last"));
}

TEST(events_of_a_closed_connection_are_gone_and_the_others_stay)
{
    EventOutbox outbox;
    put(outbox, OLD_DESKTOP, "a");
    put(outbox, DESKTOP, "b");
    put(outbox, OLD_DESKTOP, "c");
    put(outbox, DESKTOP, "d");
    outbox.forget(OLD_DESKTOP);
    expect_rest(outbox, "5:b 5:d");
}

TEST(every_event_is_taken_once_while_others_are_put)
{
    EventOutbox outbox;
    constexpr int EACH = 500;
    const auto puts = [&] { for (int i = 0; i < EACH; i++) while (!put(outbox, DESKTOP, "x")) std::this_thread::yield(); };
    std::thread a(puts), b(puts);
    EventOutbox::Event event;
    for (int taken = 0; taken < 2 * EACH;) {
        if (outbox.take(&event)) taken++;
        else std::this_thread::yield();
    }
    a.join();
    b.join();
    EXPECT_FALSE(outbox.take(&event));
}

#endif /* LIFECYCLE_HOST_TEST */
