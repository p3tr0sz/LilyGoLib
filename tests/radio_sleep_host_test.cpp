/**
 * @file  radio_sleep_host_test.cpp
 * @brief Host tests for src/radio/RadioSleep.h: nights with a radio, a person and a timer that wake a board which only writes
 *        down what it was told.
 */
#include "tools/host_test.h"

#include "src/radio/RadioSleep.h"

#include <deque>
#include <string>

namespace {

constexpr uint32_t MINUTE_MS = 60 * 1000;

/* Each sleep ends as the night says, and without a word of it when its time is over. */
class Night final : public RadioSleepBoard
{
public:
    struct End {
        uint32_t after_ms;
        WokenBy by;
    };

    uint64_t nowMs() override { return now_ms; }
    bool isRadioNeeded() override { return needed_for == 0 ? false : (needed_for--, true); }
    void turnRadioOff() override { log += "off "; }
    bool letRadioWake() override
    {
        if (has_packet) return false;
        log += "arm ";
        is_armed = true;
        return true;
    }
    void letRadioWakeNoMore() override
    {
        log += "disarm ";
        is_armed = false;
    }
    WokenBy sleep(uint32_t longest_ms) override
    {
        log += longest_ms == WITHOUT_TIMER ? "sleep " : "sleep" + std::to_string(longest_ms) + " ";
        if (ends.empty() || ends.front().after_ms >= longest_ms) {
            if (longest_ms == WITHOUT_TIMER) {
                host_test_fail(__FILE__, __LINE__, "it never wakes again");
                return WokenBy::Nobody;
            }
            now_ms += longest_ms;
            return WokenBy::RadioOrTimer;
        }
        const End end = ends.front();
        ends.pop_front();
        now_ms += end.after_ms;
        return end.by;
    }
    bool canSleepOn() override
    {
        EXPECT_FALSE(is_armed);             /* its pin belongs to the one who looks */
        log += "look ";
        now_ms += look_takes_ms;
        return sleeps_on_for == 0 ? false : (sleeps_on_for--, true);
    }

    std::deque<End> ends;
    uint64_t now_ms = 5000;
    int needed_for = 1000, sleeps_on_for = 1000;       /* so many times yes */
    uint32_t look_takes_ms = 0;
    bool has_packet = false, is_armed = false;
    std::string log;
};

}   // namespace

TEST(radio_sleep_ends_with_a_message_to_show)
{
    Night night;
    night.ends = { { 3000, WokenBy::RadioOrTimer } };
    night.sleeps_on_for = 0;
    EXPECT_TRUE(RadioSleep(night).run(RadioSleep::FOR_EVER));
    EXPECT_EQ(night.log, "arm sleep600000 disarm look ");
}

TEST(radio_sleep_goes_on_after_a_packet_that_is_no_message)
{
    Night night;
    night.ends = { { 3000, WokenBy::RadioOrTimer }, { 4000, WokenBy::Person } };
    EXPECT_TRUE(RadioSleep(night).run(RadioSleep::FOR_EVER));
    EXPECT_EQ(night.log, "arm sleep600000 disarm look arm sleep600000 disarm ");
}

/* Also when a packet came at the same moment: it is looked at when the watch is awake. */
TEST(radio_sleep_ends_for_a_person_without_a_look_at_the_radio)
{
    Night night;
    night.ends = { { 10, WokenBy::Person } };
    EXPECT_TRUE(RadioSleep(night).run(RadioSleep::FOR_EVER));
    EXPECT_EQ(night.log, "arm sleep600000 disarm ");
}

TEST(radio_sleep_looks_every_ten_minutes_when_nothing_comes)
{
    Night night;
    night.sleeps_on_for = 2;
    EXPECT_TRUE(RadioSleep(night).run(RadioSleep::FOR_EVER));
    EXPECT_EQ(night.log, "arm sleep600000 disarm look arm sleep600000 disarm look arm sleep600000 disarm look ");
}

TEST(radio_sleep_looks_soon_when_the_radio_has_something_already)
{
    Night night;
    night.has_packet = true;
    night.sleeps_on_for = 1;
    EXPECT_TRUE(RadioSleep(night).run(RadioSleep::FOR_EVER));
    EXPECT_EQ(night.log, "sleep1000 look sleep1000 look ");
}

TEST(radio_sleep_gives_up_when_the_board_cannot_sleep)
{
    Night night;
    night.ends = { { 0, WokenBy::Nobody } };
    EXPECT_FALSE(RadioSleep(night).run(RadioSleep::FOR_EVER));
    EXPECT_EQ(night.log, "arm sleep600000 disarm ");           /* and nothing of it is left */
    night.ends = { { 0, WokenBy::Nobody } };
    night.needed_for = 0;
    EXPECT_FALSE(RadioSleep(night).run(RadioSleep::FOR_EVER));
}

TEST(radio_sleep_ends_when_its_time_is_over_however_often_it_was_woken)
{
    Night night;
    night.ends = { { 9 * MINUTE_MS, WokenBy::RadioOrTimer } };
    night.look_takes_ms = 2000;
    EXPECT_TRUE(RadioSleep(night).run(15 * MINUTE_MS));
    EXPECT_EQ(night.log, "arm sleep600000 disarm look arm sleep358000 disarm look ");
    EXPECT_EQ(night.now_ms, 5000u + 15 * MINUTE_MS + 2000);
}

/* A look that takes longer than what is left must not make the rest a very long time. */
TEST(radio_sleep_ends_when_the_last_look_took_too_long)
{
    Night night;
    night.ends = { { 500, WokenBy::RadioOrTimer } };
    night.look_takes_ms = 10000;
    EXPECT_TRUE(RadioSleep(night).run(1000));
    EXPECT_EQ(night.log, "arm sleep1000 disarm look ");
}

TEST(radio_sleep_turns_the_radio_off_when_nobody_needs_it_any_more)
{
    Night night;
    night.needed_for = 1;
    night.ends = { { 3000, WokenBy::RadioOrTimer }, { 20 * MINUTE_MS, WokenBy::Person } };
    EXPECT_TRUE(RadioSleep(night).run(RadioSleep::FOR_EVER));
    EXPECT_EQ(night.log, "arm sleep600000 disarm look off sleep ");
}

TEST(radio_sleep_without_the_radio_still_ends_in_time)
{
    Night night;
    night.needed_for = 1;
    night.ends = { { 3000, WokenBy::RadioOrTimer } };
    EXPECT_TRUE(RadioSleep(night).run(20 * MINUTE_MS));
    EXPECT_EQ(night.log, "arm sleep600000 disarm look off sleep1197000 ");
}
