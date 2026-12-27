#if defined(LVGL_HOST_TEST)
/**
 * @file  open_and_close_test.cpp
 * @brief The app closed from every state: nothing is left behind, and an effect still on the move is saved once.
 */
#include "open_vibration.h"
#include "tools/host_test.h"

using namespace vibration;

TEST(vibration_closes_properly_from_every_state)
{
    EXPECT_TRUE(closes_properly<OpenVibration>([](OpenVibration &) {}));
    EXPECT_TRUE(closes_properly<OpenVibration>([](OpenVibration &open) { open.app.tap_play(); }));
    EXPECT_TRUE(closes_properly<OpenVibration>([](OpenVibration &open) { open.app.open_effect(); }));
    EXPECT_TRUE(closes_properly<OpenVibration>([](OpenVibration &open) {
        open.app.open_effect();
        open.app.tap(open.app.button(LV_SYMBOL_PLUS));
    }));
}

/* The finger is still on the screen when the app goes, and lifts after it. */
struct ClosedUnderTheFinger : OpenVibration {
    ~ClosedUnderTheFinger() { app.lift_finger(); }
};

TEST(vibration_closes_properly_while_the_effect_moves)
{
    EXPECT_TRUE(closes_properly<ClosedUnderTheFinger>([](OpenVibration &open) {
        open.app.open_effect();
        open.app.drag_bar(60);
    }));
    EXPECT_TRUE(closes_properly<ClosedUnderTheFinger>([](OpenVibration &open) {
        open.app.open_effect();
        open.app.put_finger_on(open.app.button(LV_SYMBOL_PLUS));
        open.app.run(1000);
    }));
}

TEST(vibration_saves_an_effect_that_still_moves_once_when_the_app_closes)
{
    ClosedUnderTheFinger open;
    open.app.open_effect();
    open.app.drag_bar(60);
    open.haptics.heard.clear();
    open.close();
    EXPECT_EQ(open.haptics.heard, " =" + std::to_string(open.haptics.effect));
}

TEST(vibration_opened_again_shows_the_effect_chosen_before)
{
    FakeHaptics haptics;
    {
        OpenApp app(haptics);
        app.open_effect();
        app.tap(app.button(LV_SYMBOL_PLUS));
    }
    OpenApp app(haptics);
    EXPECT_FALSE(app.is_effect_open());
    EXPECT_EQ(app.effect_in_row(), "16");
}

/* Memory refused at the last piece of the screen, when all callbacks are there. */
class RefusedAtTheEnd final : public AppScreen {
public:
    explicit RefusedAtTheEnd(Haptics &haptics) : screen_(create_vibration_screen(haptics, "")) {}
    void build(lv_obj_t *root) override
    {
        screen_->build(root);
        throw std::bad_alloc();
    }

private:
    const std::unique_ptr<AppScreen> screen_;
};

static bool is_built(AppOnPage &app, std::unique_ptr<AppScreen> screen)
{
    try {
        app.open(std::move(screen));
        return true;
    } catch (const std::bad_alloc &) {
        return false;
    }
}

TEST(vibration_that_could_not_be_built_leaves_nothing_behind)
{
    ScriptedScreen::get();
    FakeHaptics haptics;
    LeftBehind before = LeftBehind::now();
    for (int round = 0; round < 20; round++) {
        AppOnPage app;
        haptics.has_no_memory = true;
        EXPECT_FALSE(is_built(app, create_vibration_screen(haptics, "")));
        app.close();
        haptics.has_no_memory = false;
        EXPECT_FALSE(is_built(app, std::make_unique<RefusedAtTheEnd>(haptics)));
        app.close();
        const LeftBehind after = LeftBehind::now();
        if (round == 0) before.blocks = after.blocks;
        EXPECT_EQ(after.widgets, before.widgets);
        EXPECT_EQ(after.timers, before.timers);
        EXPECT_TRUE(after.blocks <= before.blocks);
    }
    EXPECT_EQ(haptics.heard, "");
}
#endif /* LVGL_HOST_TEST */
