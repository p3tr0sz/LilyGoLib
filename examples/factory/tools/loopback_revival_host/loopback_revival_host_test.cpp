#if defined(LOOPBACK_REVIVAL_HOST_TEST)
/**
 * @file  loopback_revival_host_test.cpp
 * @brief Host tests of services/web_desktop/esp/loopback_revival.cpp on a model of lwIP's loopback (fake_watch.h).
 */
#include "../host_test.h"
#include "fake_watch.h"
#include "services/web_desktop/esp/loopback_revival.h"

using Messages = std::vector<int>;

constexpr int LOOK_MS = 200;

/* Like the one of the web server it lives longer than anything that could still ask for it. */
static LoopbackRevival &new_watch()
{
    static LoopbackRevival *revival = nullptr;
    if (revival) {
        revival->stop();
        watch.lwip_works();
        delete revival;
    }
    watch = FakeWatch();
    return *(revival = new LoopbackRevival());
}

/* lwIP cannot ask its own task to deliver this one. */
static void send_and_forget(int message)
{
    watch.fill_box();
    EXPECT_TRUE(watch.send(message));
    watch.lwip_works();
}

TEST(lwip_forgets_a_message_and_all_after_it_without_the_revival)
{
    new_watch();
    send_and_forget(1);
    int refused = 0;
    for (int message = 2; message <= 100; message++) {
        if (!watch.send(message)) refused++;
        watch.time_passes_while_lwip_works(LOOK_MS);
    }
    EXPECT_TRUE(watch.arrived.empty());
    EXPECT_EQ(refused, 100 - LOOPBACK_PLACES);
}

TEST(a_forgotten_message_is_delivered_at_the_next_look)
{
    LoopbackRevival &revival = new_watch();
    EXPECT_TRUE(revival.start());
    send_and_forget(1);
    watch.time_passes_while_lwip_works(LOOK_MS - 1);
    EXPECT_TRUE(watch.arrived.empty());
    watch.time_passes_while_lwip_works(1);
    EXPECT_TRUE(watch.arrived == Messages({ 1 }));
    EXPECT_EQ(revival.worth_telling(), 1);
}

TEST(those_behind_a_forgotten_message_arrive_in_their_order_and_later_ones_by_themselves)
{
    LoopbackRevival &revival = new_watch();
    revival.start();
    send_and_forget(1);
    watch.send(2);
    watch.send(3);
    watch.time_passes_while_lwip_works(LOOK_MS);
    EXPECT_TRUE(watch.arrived == Messages({ 1, 2, 3 }));
    watch.send(4);
    watch.lwip_works();
    EXPECT_TRUE(watch.arrived == Messages({ 1, 2, 3, 4 }));
    EXPECT_EQ(revival.worth_telling(), 1);
}

TEST(a_message_without_memory_is_refused_and_not_forgotten)
{
    LoopbackRevival &revival = new_watch();
    revival.start();
    watch.has_memory = false;
    EXPECT_FALSE(watch.send(1));
    watch.has_memory = true;
    EXPECT_TRUE(watch.send(2));
    watch.lwip_works();
    EXPECT_TRUE(watch.arrived == Messages({ 2 }));
    EXPECT_EQ(revival.worth_telling(), 0);
}

TEST(a_message_that_got_the_last_memory_so_that_its_question_got_none_is_delivered_too)
{
    LoopbackRevival &revival = new_watch();
    revival.start();
    watch.has_memory_for_questions = false;
    EXPECT_TRUE(watch.send(1));
    watch.time_passes_while_lwip_works(10 * LOOK_MS);
    EXPECT_TRUE(watch.arrived.empty());
    watch.has_memory_for_questions = true;
    watch.time_passes_while_lwip_works(LOOK_MS);
    EXPECT_TRUE(watch.arrived == Messages({ 1 }));
}

TEST(a_look_that_finds_the_box_full_comes_again)
{
    LoopbackRevival &revival = new_watch();
    revival.start();
    watch.fill_box();
    watch.send(1);
    watch.time_passes(LOOK_MS);
    watch.lwip_works();
    EXPECT_TRUE(watch.arrived.empty());
    watch.time_passes_while_lwip_works(LOOK_MS);
    EXPECT_TRUE(watch.arrived == Messages({ 1 }));
}

TEST(a_message_is_delivered_at_the_first_look_when_there_is_no_place_for_the_second)
{
    LoopbackRevival &revival = new_watch();
    revival.start();
    send_and_forget(1);
    watch.time_passes(LOOK_MS);
    watch.has_memory = false;
    watch.lwip_works();
    EXPECT_TRUE(watch.arrived == Messages({ 1 }));
    watch.has_memory = true;
    send_and_forget(2);
    watch.time_passes_while_lwip_works(LOOK_MS);
    EXPECT_TRUE(watch.arrived == Messages({ 1, 2 }));
}

TEST(a_message_on_its_way_behind_a_look_is_not_taken_for_a_forgotten_one)
{
    LoopbackRevival &revival = new_watch();
    revival.start();
    for (int message = 1; message <= 50; message++) {
        watch.time_passes(LOOK_MS);
        watch.send(message);
        watch.lwip_works();
        EXPECT_EQ((int)watch.arrived.size(), message);
    }
    EXPECT_EQ(revival.worth_telling(), 0);
    send_and_forget(51);
    watch.time_passes_while_lwip_works(LOOK_MS);
    EXPECT_EQ((int)watch.arrived.size(), 51);
}

TEST(a_message_forgotten_between_the_two_looks_is_left_to_the_next_look)
{
    LoopbackRevival &revival = new_watch();
    revival.start();
    watch.time_passes(LOOK_MS);
    watch.send(1);
    watch.lwip_answers_one();               /* the look, which finds 1 */
    watch.lwip_answers_one();               /* lwIP's own question */
    EXPECT_TRUE(watch.arrived == Messages({ 1 }));
    send_and_forget(2);                     /* the second look finds 2 in place of 1 */
    EXPECT_TRUE(watch.arrived == Messages({ 1 }));
    EXPECT_EQ(revival.worth_telling(), 0);
    watch.time_passes_while_lwip_works(LOOK_MS);
    EXPECT_TRUE(watch.arrived == Messages({ 1, 2 }));
    EXPECT_EQ(revival.worth_telling(), 1);
}

TEST(a_look_that_finds_nothing_leaves_lwip_alone)
{
    LoopbackRevival &revival = new_watch();
    revival.start();
    watch.time_passes(LOOK_MS);
    EXPECT_EQ((int)watch.box.size(), 1);
    watch.lwip_answers_one();
    EXPECT_TRUE(watch.box.empty());
    EXPECT_EQ(watch.polls, 0);
    EXPECT_EQ(revival.worth_telling(), 0);
}

TEST(looks_do_not_fill_the_box_while_lwip_is_held_up)
{
    LoopbackRevival &revival = new_watch();
    revival.start();
    watch.time_passes(100 * LOOK_MS);
    EXPECT_EQ((int)watch.box.size(), 1);
    watch.lwip_works();
    watch.time_passes(LOOK_MS);
    EXPECT_EQ((int)watch.box.size(), 1);
}

TEST(a_long_sleep_is_followed_by_one_look)
{
    LoopbackRevival &revival = new_watch();
    revival.start();
    watch.sleeps(3600 * 1000);
    EXPECT_EQ(watch.timer_calls, 1);
    EXPECT_EQ((int)watch.box.size(), 1);
    watch.lwip_works();
    watch.time_passes(LOOK_MS - 1);
    EXPECT_TRUE(watch.box.empty());
    watch.time_passes(1);
    EXPECT_EQ((int)watch.box.size(), 1);
}

TEST(started_twice_it_has_one_timer_and_stopped_twice_none)
{
    LoopbackRevival &revival = new_watch();
    revival.stop();
    EXPECT_TRUE(revival.start());
    EXPECT_TRUE(revival.start());
    EXPECT_EQ(watch.timers, 1);
    watch.time_passes(LOOK_MS);
    EXPECT_EQ((int)watch.box.size(), 1);
    watch.lwip_works();
    revival.stop();
    revival.stop();
    EXPECT_EQ(watch.timers, 0);
    watch.time_passes(10 * LOOK_MS);
    EXPECT_TRUE(watch.box.empty());
}

TEST(a_look_on_its_way_at_the_stop_does_no_harm_and_the_next_start_looks_again)
{
    LoopbackRevival &revival = new_watch();
    revival.start();
    send_and_forget(1);
    watch.time_passes(LOOK_MS);
    revival.stop();
    EXPECT_EQ(watch.timers, 0);
    watch.lwip_works();
    EXPECT_TRUE(watch.arrived == Messages({ 1 }));
    EXPECT_TRUE(watch.box.empty());

    EXPECT_TRUE(revival.start());
    send_and_forget(2);
    watch.time_passes_while_lwip_works(LOOK_MS);
    EXPECT_TRUE(watch.arrived == Messages({ 1, 2 }));
}

TEST(stopped_and_started_between_two_looks_it_goes_on)
{
    LoopbackRevival &revival = new_watch();
    revival.start();
    send_and_forget(1);
    watch.time_passes(LOOK_MS);
    watch.lwip_answers_one();
    revival.stop();
    EXPECT_TRUE(revival.start());
    watch.lwip_works();
    EXPECT_TRUE(watch.arrived == Messages({ 1 }));
    send_and_forget(2);
    watch.time_passes_while_lwip_works(LOOK_MS);
    EXPECT_TRUE(watch.arrived == Messages({ 1, 2 }));
}

TEST(a_start_without_memory_fails_and_can_be_tried_again)
{
    LoopbackRevival &revival = new_watch();
    watch.has_memory = false;
    EXPECT_FALSE(revival.start());
    revival.stop();
    watch.has_memory = true;
    watch.timers_start = false;
    EXPECT_FALSE(revival.start());
    EXPECT_EQ(watch.timers, 0);
    watch.timers_start = true;
    EXPECT_TRUE(revival.start());
    EXPECT_EQ(watch.timers, 1);
}

TEST(it_looks_at_nothing_while_there_is_no_loopback)
{
    LoopbackRevival &revival = new_watch();
    watch.has_loopback = false;
    revival.start();
    watch.time_passes_while_lwip_works(3 * LOOK_MS);
    EXPECT_EQ(watch.polls, 0);
}

TEST(the_log_hears_of_the_first_one_and_of_each_time_the_number_has_doubled)
{
    LoopbackRevival &revival = new_watch();
    revival.start();
    Messages told;
    for (int message = 1; message <= 1000; message++) {
        send_and_forget(message);
        watch.time_passes_while_lwip_works(LOOK_MS);
        if (const int times = revival.worth_telling()) told.push_back(times);
    }
    EXPECT_EQ((int)watch.arrived.size(), 1000);
    EXPECT_TRUE(told == Messages({ 1, 2, 4, 8, 16, 32, 64, 128, 256, 512 }));
}

int main()
{
    return host_test_run_all();
}
#endif /* LOOPBACK_REVIVAL_HOST_TEST */
