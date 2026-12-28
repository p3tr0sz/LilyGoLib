#if defined(LVGL_HOST_TEST)
/**
 * @file  steps_settings_test.cpp
 * @brief Settings > Steps: the switch shows what holds, a tap changes it, and one that was not saved is told.
 */
#include "shell/steps_settings.h"
#include "tools/host_test.h"
#include "ui_kit/tests/lvgl/app_on_page.h"
#include "ui_kit/tests/lvgl/app_page.h"

#include <memory>

namespace {

constexpr uint32_t TOAST_GOES_MS = 3000;

class FakeSwitch final : public StepCounter {
public:
    bool is_on() const override { return on; }
    bool switch_on() override { return change_to(true); }
    bool switch_off() override { return change_to(false); }
    std::optional<uint32_t> today() override { return std::nullopt; }
    std::optional<LastDays> last_days() override { return std::nullopt; }
    void poll() override {}
    void watch_was_asleep() override {}
    bool save_now() override { return true; }

    bool on = true, can_save = true;
    int changes = 0;

private:
    bool change_to(bool is_on)
    {
        on = is_on;
        changes++;
        return can_save;
    }
};

struct OpenSteps {
    explicit OpenSteps(bool is_on)
    {
        counter.on = is_on;
        app.screen.run(TOAST_GOES_MS);                      /* of the test before */
        build_steps_settings(app.content, counter);
        app.screen.run(50);
    }

    lv_obj_t *control() { return find_widget(app.content, &lv_switch_class); }
    bool shows_on() { return lv_obj_has_state(control(), LV_STATE_CHECKED); }
    bool tells_not_saved() { return find_text(lv_layer_top(), "The switch was not saved") != nullptr; }

    void tap()
    {
        lv_obj_scroll_to_view(control(), LV_ANIM_OFF);
        app.screen.run(50);
        lv_area_t area;
        lv_obj_get_coords(control(), &area);
        app.screen.press(app.screen.finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
        app.screen.lift(app.screen.finger);
        app.screen.run(300);
    }

    FakeSwitch counter;                                     /* outlives the page */
    AppPage app;
};

}   // namespace

TEST(steps_switch_shows_whether_steps_are_counted)
{
    for (const bool is_on : { false, true }) {
        OpenSteps steps(is_on);
        EXPECT_EQ(steps.shows_on(), is_on);
        EXPECT_TRUE(find_text(steps.app.content, "Count steps") != nullptr);
        EXPECT_EQ(steps.counter.changes, 0);
    }
}

TEST(steps_switch_changes_with_each_tap)
{
    OpenSteps steps(true);
    steps.tap();
    EXPECT_FALSE(steps.counter.on);
    EXPECT_FALSE(steps.shows_on());
    steps.tap();
    EXPECT_TRUE(steps.counter.on);
    EXPECT_TRUE(steps.shows_on());
    EXPECT_EQ(steps.counter.changes, 2);
    EXPECT_FALSE(steps.tells_not_saved());
}

TEST(steps_switch_that_was_not_saved_is_told_and_holds)
{
    OpenSteps steps(true);
    steps.counter.can_save = false;
    steps.tap();
    EXPECT_TRUE(steps.tells_not_saved());
    EXPECT_FALSE(steps.counter.on);
    EXPECT_FALSE(steps.shows_on());
}

TEST(steps_chosen_for_a_corner_switch_on_and_tell_when_that_was_not_saved)
{
    for (const bool can_save : { true, false }) {
        OpenSteps steps(false);
        steps.counter.can_save = can_save;
        switch_steps_on(steps.counter);
        steps.app.screen.run(50);
        EXPECT_TRUE(steps.counter.on);
        EXPECT_EQ(steps.tells_not_saved(), !can_save);
    }
}
#endif
