#if defined(LVGL_HOST_TEST)
/**
 * @file  open_and_close_test.cpp
 * @brief The Power app closed from every state, on each kind of board: nothing is left behind, and nobody is asked for anything.
 */
#include "open_power.h"
#include "tools/host_test.h"

using namespace power;

namespace {

struct OnTheWatch : OpenPower {
    OnTheWatch() : OpenPower(Board::Ultra, PowerOffKind::ShipMode) {}
};
struct OnThePager : OpenPower {
    OnThePager() : OpenPower(Board::Pager, PowerOffKind::ShipMode) {}
};

template <typename Screen> void expect_closes_properly()
{
    EXPECT_TRUE(closes_properly<Screen>([](Screen &) {}));
    EXPECT_TRUE(closes_properly<Screen>([](Screen &app) { app.run(1500); }));
    EXPECT_TRUE(closes_properly<Screen>([](Screen &app) { app.power->screen_off(); }));
    EXPECT_TRUE(closes_properly<Screen>([](Screen &app) { app.put_finger_on("Restart"); }));
}

}   // namespace

TEST(power_closes_properly_from_every_state)
{
    expect_closes_properly<OpenPower>();
    expect_closes_properly<OnTheWatch>();
    expect_closes_properly<OnThePager>();
}

TEST(power_closed_during_a_hold_asks_for_nothing)
{
    OpenPower app;
    app.put_finger_on("Restart");
    app.run(500);
    app.close();
    app.run(1000);
    EXPECT_EQ(app.leaver.asked, "");
}

#endif /* LVGL_HOST_TEST */
