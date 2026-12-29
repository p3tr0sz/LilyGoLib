/**
 * @file  sensor_line_host_test.cpp
 * @brief Host tests for src/sensor/SensorLineWatch.h: a sensor whose queue is read by the rule, pass by pass of the loop.
 */
#include "tools/host_test.h"

#include "src/sensor/SensorLineWatch.h"

#include <vector>

namespace {

/* Its line is high while something waits, or for good. An edge is a signal to the loop, unless it gets lost. */
class LoopWithSensor {
public:
    void event_arrives()
    {
        if (!line_is_high()) has_signal_ = true;
        waiting_++;
    }
    void signal_gets_lost() { has_signal_ = false; }

    void pass()
    {
        const bool has_signal = has_signal_;
        has_signal_ = false;
        if (watch.isReadDue(has_signal, line_is_high(), now_ms)) read();
    }

    /* One pass each millisecond; the loop of the watch has at least that pause. */
    void run(uint32_t for_ms)
    {
        for (uint32_t end = now_ms + for_ms; now_ms != end; now_ms++) pass();
    }

    bool line_is_high() const { return waiting_ > 0 || is_stuck; }

    SensorLineWatch watch;
    uint32_t now_ms = 5000;
    bool is_stuck = false, fails = false;
    int arrives_while_reading = 0;          /* events, one in each read */
    bool loses_signals = false;             /* of those */
    int events_read = 0, times_told = 0;
    std::vector<uint32_t> read_at_ms;

private:
    void read()
    {
        read_at_ms.push_back(now_ms);
        if (!fails) {
            events_read += waiting_;
            waiting_ = 0;
        }
        if (arrives_while_reading > 0) {    /* the queue was empty for a moment, so the line rises again */
            arrives_while_reading--;
            event_arrives();
            if (loses_signals) signal_gets_lost();
        }
        if (watch.isStuckAfterRead(line_is_high(), now_ms)) times_told++;
    }

    bool has_signal_ = false;
    int waiting_ = 0;
};

struct StartedLoop : LoopWithSensor {
    StartedLoop() { watch.start(); }
};

}   // namespace

TEST(sensor_line_signal_is_read_at_once)
{
    StartedLoop loop;
    loop.run(100);
    EXPECT_TRUE(loop.read_at_ms.empty());
    loop.event_arrives();
    loop.pass();
    EXPECT_EQ(loop.events_read, 1);
    loop.run(10000);
    EXPECT_EQ(loop.read_at_ms.size(), 1u);
}

TEST(sensor_line_whose_signal_got_lost_is_read_after_a_moment)
{
    StartedLoop loop;
    loop.event_arrives();
    loop.signal_gets_lost();
    loop.run(20);
    EXPECT_EQ(loop.events_read, 0);         /* the signal may be on its way */
    loop.run(1);
    EXPECT_EQ(loop.events_read, 1);
}

TEST(sensor_line_that_was_high_before_the_start_is_read)
{
    LoopWithSensor loop;
    loop.event_arrives();
    loop.signal_gets_lost();                /* nobody listened yet */
    loop.run(1000);
    loop.watch.start();
    loop.run(21);
    EXPECT_EQ(loop.events_read, 1);
}

TEST(sensor_line_that_rises_again_while_reading_is_read_in_the_next_pass)
{
    StartedLoop loop;
    loop.arrives_while_reading = 3;
    loop.event_arrives();
    loop.run(4);
    EXPECT_EQ(loop.events_read, 4);
}

TEST(sensor_line_whose_signals_get_lost_while_reading_is_read_after_a_moment_each_time)
{
    StartedLoop loop;
    loop.loses_signals = true;
    loop.arrives_while_reading = 3;
    loop.event_arrives();
    loop.run(200);
    EXPECT_EQ(loop.events_read, 4);
    EXPECT_EQ(loop.times_told, 0);

    loop.arrives_while_reading = 1;         /* helped: the pause is short again */
    loop.event_arrives();
    loop.run(21);
    EXPECT_EQ(loop.events_read, 6);
}

TEST(sensor_line_that_a_read_made_low_starts_anew_also_when_it_rises_before_the_next_pass)
{
    StartedLoop loop;
    loop.is_stuck = true;
    loop.run(200);                          /* the pause is long now */
    const uint32_t low_at_ms = loop.now_ms;
    EXPECT_FALSE(loop.watch.isStuckAfterRead(false, low_at_ms));
    EXPECT_FALSE(loop.watch.isReadDue(false, true, low_at_ms + 1000));      /* its signal got lost */
    EXPECT_FALSE(loop.watch.isReadDue(false, true, low_at_ms + 1019));
    EXPECT_TRUE(loop.watch.isReadDue(false, true, low_at_ms + 1020));
}

TEST(sensor_line_that_was_low_for_a_moment_is_waited_for_from_its_new_start)
{
    StartedLoop loop;
    EXPECT_FALSE(loop.watch.isReadDue(false, true, 0));
    EXPECT_FALSE(loop.watch.isReadDue(false, false, 10));
    EXPECT_FALSE(loop.watch.isReadDue(false, true, 100));
    EXPECT_FALSE(loop.watch.isReadDue(false, true, 119));
    EXPECT_TRUE(loop.watch.isReadDue(false, true, 120));
}

TEST(sensor_line_that_is_stuck_is_read_less_and_less)
{
    StartedLoop loop;
    loop.is_stuck = true;
    loop.run(1 + 20 + 20 + 40 + 80 + 160 + 320 + 500 + 500);
    const std::vector<uint32_t> expected = { 5020, 5040, 5080, 5160, 5320, 5640, 6140, 6640 };
    EXPECT_TRUE(loop.read_at_ms == expected);
}

TEST(sensor_line_that_is_stuck_is_told_once_until_it_was_low)
{
    StartedLoop loop;
    loop.is_stuck = true;
    loop.run(2000);
    EXPECT_EQ(loop.times_told, 0);
    loop.run(60000);
    EXPECT_EQ(loop.times_told, 1);
    loop.is_stuck = false;
    loop.run(1000);
    loop.is_stuck = true;
    loop.run(60000);
    EXPECT_EQ(loop.times_told, 2);
}

TEST(sensor_line_that_is_stuck_still_brings_the_events)
{
    StartedLoop loop;
    loop.is_stuck = true;
    loop.run(60000);
    loop.event_arrives();
    loop.run(500);
    EXPECT_EQ(loop.events_read, 1);
}

TEST(sensor_line_that_rises_each_time_is_not_stuck_although_it_is_high_after_each_read)
{
    StartedLoop loop;
    for (int i = 0; i < 100; i++) {         /* it was low for a moment, between the read and the look at the line */
        EXPECT_TRUE(loop.watch.isReadDue(true, true, loop.now_ms));
        EXPECT_FALSE(loop.watch.isStuckAfterRead(true, loop.now_ms));
        loop.now_ms += 20;
    }
}

TEST(sensor_line_is_read_again_after_a_read_that_failed)
{
    StartedLoop loop;
    loop.fails = true;
    loop.event_arrives();
    loop.run(100);
    EXPECT_EQ(loop.events_read, 0);
    EXPECT_EQ(loop.read_at_ms.size(), 3u);  /* after 0, 20 and 60 ms */
    loop.fails = false;
    loop.run(100);
    EXPECT_EQ(loop.events_read, 1);
}

TEST(sensor_line_of_a_sensor_that_is_not_there_is_never_read)
{
    LoopWithSensor loop;
    loop.is_stuck = true;                   /* an open pin can show anything */
    loop.event_arrives();
    loop.run(10000);
    EXPECT_TRUE(loop.read_at_ms.empty());
}

TEST(sensor_line_is_watched_when_the_clock_starts_again_at_zero)
{
    StartedLoop loop;
    loop.now_ms = UINT32_MAX - 9;
    loop.event_arrives();
    loop.signal_gets_lost();
    loop.run(20);
    EXPECT_EQ(loop.events_read, 0);
    loop.run(1);
    EXPECT_EQ(loop.events_read, 1);
}
