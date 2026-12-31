/**
 * @file  sensor_signal_host_test.cpp
 * @brief Host tests for src/sensor/Bhi260Signal.h: how it starts, when it reads, and what it tells. When a line that stays
 *        high is read has its own tests in sensor_line_host_test.cpp.
 */
#include "tools/host_test.h"

#include "src/sensor/Bhi260Signal.h"

#include <Arduino.h>

namespace {

constexpr char NOT_READ[] = "sensor: its queue cannot be read: API:I/O error Sensor:No error\n";
constexpr char STAYS_HIGH[] = "sensor: its signal line stays high, however often it is read\n";

std::string told;

struct WatchWithSensor {
    WatchWithSensor()
    {
        stand_in_board = {};
        told.clear();
        signal.logTo([](const char *line) { told += std::string(line) + "\n"; });
    }

    void begin() { signal.begin([] {}); }

    /* One pass each millisecond, without a signal. */
    void run(uint32_t for_ms)
    {
        for (uint32_t i = 0; i < for_ms; i++) {
            stand_in_board.now_ms++;
            signal.poll(false);
        }
    }

    SensorBHI260AP sensor;
    Bhi260Signal signal{ sensor };
};

}   // namespace

TEST(sensor_signal_answers_are_kept_off_the_line_before_anybody_listens)
{
    WatchWithSensor watch;
    watch.begin();
    EXPECT_STREQ(stand_in_board.steps.c_str(), "setting pin listen ");
    EXPECT_EQ(int(stand_in_board.interrupt_setting), 0x0c);     /* what was set before stays */
    EXPECT_STREQ(told.c_str(), "");
}

TEST(sensor_signal_no_kind_of_entry_has_the_size_0_with_which_the_driver_never_ends)
{
    WatchWithSensor watch;
    watch.sensor.getDev()->event_size[52] = 5;
    watch.begin();
    for (const uint8_t size : watch.sensor.getDev()->event_size) EXPECT_TRUE(size > 0);
    EXPECT_EQ(int(watch.sensor.getDev()->event_size[52]), 5);       /* what the chip named stays */
    EXPECT_EQ(int(watch.sensor.getDev()->event_size[8]), 1);
}

TEST(sensor_signal_listens_also_when_the_sensor_does_not_take_the_setting)
{
    WatchWithSensor watch;
    stand_in_board.setting_result = -1;
    watch.begin();
    EXPECT_STREQ(stand_in_board.steps.c_str(), "pin listen ");
    EXPECT_STREQ(told.c_str(), "sensor: answers still raise its signal line, it did not take the setting\n");
}

TEST(sensor_signal_reads_nothing_before_it_has_begun)
{
    WatchWithSensor watch;
    stand_in_board.is_line_high = true;
    EXPECT_FALSE(watch.signal.poll(true));
    watch.run(5000);
    EXPECT_EQ(watch.sensor.reads, 0);
    watch.begin();
    watch.run(21);
    EXPECT_EQ(watch.sensor.reads, 1);
}

TEST(sensor_signal_says_whether_it_read)
{
    WatchWithSensor watch;
    watch.begin();
    EXPECT_FALSE(watch.signal.poll(false));
    EXPECT_TRUE(watch.signal.poll(true));
    EXPECT_EQ(watch.sensor.reads, 1);
}

TEST(sensor_signal_queue_that_cannot_be_read_is_told_with_the_reason_once_until_it_works_again)
{
    WatchWithSensor watch;
    watch.begin();
    watch.sensor.fails = true;
    for (int i = 0; i < 100; i++) watch.signal.poll(true);
    EXPECT_STREQ(told.c_str(), NOT_READ);

    watch.sensor.fails = false;
    watch.signal.poll(true);
    watch.sensor.fails = true;
    told.clear();
    for (int i = 0; i < 100; i++) watch.signal.poll(true);
    EXPECT_STREQ(told.c_str(), NOT_READ);
}

TEST(sensor_signal_line_that_stays_high_is_told_once_until_it_was_low)
{
    WatchWithSensor watch;
    watch.begin();
    stand_in_board.is_line_high = true;
    watch.run(60000);
    EXPECT_STREQ(told.c_str(), STAYS_HIGH);

    stand_in_board.is_line_high = false;
    watch.run(1);
    stand_in_board.is_line_high = true;
    told.clear();
    watch.run(60000);
    EXPECT_STREQ(told.c_str(), STAYS_HIGH);
}
