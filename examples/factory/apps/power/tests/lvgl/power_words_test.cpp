#if defined(LVGL_HOST_TEST)
/**
 * @file  power_words_test.cpp
 * @brief What the Power app offers and says on each kind of board.
 */
#include "apps/power/ui/power_words.h"
#include "tools/host_test.h"

#include <string>

using namespace power;

static std::string on(PowerOffKind kind, bool can_shut_down)
{
    return std::string(power_off_row(kind)) + "|" + power_off_hint(kind) + "|" + power_off_detail(kind, can_shut_down) + "|"
           + (offers_sleep(kind) ? sleep_detail(kind) : "no sleep");
}

TEST(power_words_follow_the_kind_of_board)
{
    EXPECT_EQ(on(PowerOffKind::Shutdown, true),
              "Power off|Hold to power off|Cut system power completely|Deep sleep until Power button");
    EXPECT_EQ(on(PowerOffKind::ShipMode, true), "Ship mode|Hold to power off|Disconnect battery path|Deep sleep until BOOT");
    EXPECT_EQ(on(PowerOffKind::DeepSleep, true),
              "Power off|Hold to power off, BOOT wakes|Simulate power off until BOOT|no sleep");
}

TEST(power_words_say_that_usb_is_in_the_way_of_ship_mode)
{
    EXPECT_EQ(on(PowerOffKind::ShipMode, false), "Ship mode|Hold to power off|Disconnect USB-C to continue|Deep sleep until BOOT");
    EXPECT_EQ(std::string(ship_mode_line(false)), "Unplug USB-C to use ship mode");
    EXPECT_EQ(std::string(ship_mode_line(true)), "Ready: hold Ship mode");
}

TEST(power_words_explain_each_kind)
{
    EXPECT_EQ(std::string(explanation(PowerOffKind::Shutdown).title), "Power Off");
    EXPECT_EQ(std::string(explanation(PowerOffKind::ShipMode).title), "Ship Mode");
    EXPECT_EQ(std::string(explanation(PowerOffKind::DeepSleep).title), "Deep Sleep");
    EXPECT_EQ(std::string(explanation(PowerOffKind::Shutdown).text),
              "The PMIC cuts system power completely. Hold Power or connect USB-C to start again.");
    EXPECT_EQ(std::string(explanation(PowerOffKind::ShipMode).text),
              "Ship mode disconnects the battery path. Unplug USB-C first; hold Power or reconnect USB-C to wake.");
    EXPECT_EQ(std::string(explanation(PowerOffKind::DeepSleep).text),
              "This device has no PMIC. Power off is simulated with deep sleep; press BOOT to wake.");
}

#endif /* LVGL_HOST_TEST */
