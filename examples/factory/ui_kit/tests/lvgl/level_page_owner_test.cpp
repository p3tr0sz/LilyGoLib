#if defined(LVGL_HOST_TEST)
/**
 * @file  level_page_owner_test.cpp
 * @brief The owner of a LevelPage closes it, opens it again, goes, or has no memory while it hears of a value; or the app
 *        closes in the middle of a move. The address checker of the host tests ends a test that uses
 *        something that is gone.
 */
#include "board_of_test.h"
#include "level_on_page.h"
#include "tools/host_test.h"

#include <new>

enum class At { Moves, LetGo };

/* Does `then` once, the first time it hears of a value in the way of `at`. */
struct Acting {
    std::string heard;
    std::function<void()> then;
    At at;
    LevelPage page{ { [this](int32_t value) { hear(" " + std::to_string(value), At::Moves); },
                      [this](int32_t value) { hear(" =" + std::to_string(value), At::LetGo); } } };

    explicit Acting(At when) : at(when) {}
    void hear(const std::string &what, At now)
    {
        heard += what;
        if (now != at || !then) return;
        const std::function<void()> once = std::move(then);
        then = nullptr;
        once();                                 /* last: it may destroy this */
    }
};

/* Each way of moving the level, from the first touch until the finger is off again. */
static const std::function<void(const LevelWidgets &)> WAYS[] = {
    [](const LevelWidgets &level) { level.tap(level.plus); },
    [](const LevelWidgets &level) {
        level.press(level.minus);
        level.screen.run(900);
        level.lift();
    },
    [](const LevelWidgets &level) {
        level.drag(70);
        level.lift();
    },
    [](const LevelWidgets &level) {
        level.key(LV_KEY_RIGHT);
        level.screen.run(50);
        lv_group_focus_next(level.screen.group);
        level.screen.run(5);
    },
};

/* A board without touch, so the back button is there for the focus to go on to. */
template <typename Try> static void in_every_way(Try attempt)
{
    const OnBoard board(Board::Pager);
    for (At at : { At::Moves, At::LetGo }) {
        for (const auto &move : WAYS) {
            AppPage app;
            auto owner = std::make_unique<Acting>(at);
            owner->page.open(app.button, "Effect", EFFECTS, 50);
            app.screen.run(SLIDE_MS);
            attempt(app, owner, [&] { move(LevelWidgets(app)); });
            app.screen.finger.down = false;
            app.screen.run(SLIDE_MS);
        }
    }
}

TEST(level_may_destroy_its_owner_whatever_it_reports)
{
    in_every_way([](AppPage &app, std::unique_ptr<Acting> &owner, const std::function<void()> &move) {
        owner->then = [&] { owner.reset(); };
        move();
        EXPECT_TRUE(!owner);
        app.screen.run(SLIDE_MS);
        EXPECT_EQ(app.pages_over(), 0u);
    });
}

TEST(level_may_be_closed_by_what_it_reports_and_is_let_go_once)
{
    in_every_way([](AppPage &app, std::unique_ptr<Acting> &owner, const std::function<void()> &move) {
        owner->then = [&] { owner->page.close(); };
        move();
        app.screen.run(SLIDE_MS);
        EXPECT_FALSE(owner->page.is_open());
        EXPECT_EQ(times_let_go(owner->heard), 1);
        EXPECT_EQ(end_of(owner->heard)[1], '=');
        EXPECT_EQ(app.pages_over(), 0u);
    });
}

TEST(level_may_be_opened_again_by_what_it_reports)
{
    in_every_way([](AppPage &app, std::unique_ptr<Acting> &owner, const std::function<void()> &move) {
        owner->then = [&] { EXPECT_TRUE(owner->page.open(app.button, "Again", EFFECTS, 99)); };
        move();
        app.screen.run(SLIDE_MS);
        EXPECT_TRUE(owner->page.is_open());
        EXPECT_EQ(LevelWidgets(app).text(), "99");
        EXPECT_EQ(times_let_go(owner->heard), 1);
        EXPECT_EQ(app.pages_over(), 1u);
    });
}

TEST(level_whose_owner_has_no_memory_tells_the_person_and_goes_on)
{
    in_every_way([](AppPage &app, std::unique_ptr<Acting> &owner, const std::function<void()> &move) {
        app.screen.run(2000);
        owner->then = [] { throw std::bad_alloc(); };
        move();
        EXPECT_TRUE(find_text(lv_layer_top(), "Not enough memory") != nullptr);
        EXPECT_TRUE(owner->page.is_open());
        EXPECT_EQ(times_let_go(owner->heard), 1);
    });
}

/* The shell takes the focus and the fingers from the page while the app is still there to hear it. */
TEST(level_on_the_move_is_let_go_when_the_app_closes)
{
    for (int way = 0; way < 3; way++) {
        AppPage app;
        auto owner = std::make_unique<LevelOwner>();
        owner->open(app);
        const LevelWidgets level(app);
        if (way == 0) level.drag(80);
        if (way == 1) level.press(level.plus);
        if (way == 2) level.key(LV_KEY_RIGHT);
        app.screen.run(600);
        const std::string text = level.text();
        EXPECT_EQ(times_let_go(owner->heard), 0);
        std::string heard;
        app.close([&] {
            heard = owner->heard;
            owner.reset();
        });
        EXPECT_EQ(times_let_go(heard), 1);
        EXPECT_EQ(end_of(heard), " =" + text);
        app.screen.lift(app.screen.finger);
    }
}

/* It may be written to flash there, but nothing it starts may bring the page back. */
TEST(level_let_go_by_a_closing_app_may_destroy_its_owner)
{
    for (int way = 0; way < 2; way++) {
        AppPage app;
        auto owner = std::make_unique<Acting>(At::LetGo);
        owner->page.open(app.button, "Effect", EFFECTS, 50);
        app.screen.run(SLIDE_MS);
        const LevelWidgets level(app);
        if (way == 0) level.drag(80);
        else level.key(LV_KEY_RIGHT);
        owner->then = [&] { owner.reset(); };
        app.close([&] { EXPECT_TRUE(!owner); });
        app.screen.lift(app.screen.finger);
    }
}

/* "One case apart" in sub_page.h: the page of the level stays, hidden, until LVGL works on its timers next. */
TEST(level_destroyed_while_the_page_over_it_is_deleted_hears_nothing_more)
{
    AppPage app;
    auto owner = std::make_unique<LevelOwner>();
    SubPage above{ [&] { owner.reset(); } };
    owner->open(app);
    lv_obj_t *const level_page = lv_obj_get_child(app.page(), -1);
    above.open(LevelWidgets(app).bar, "Above", [](lv_obj_t *content) { lv_button_create(content); });
    app.screen.run(SLIDE_MS);
    lv_obj_delete(lv_obj_get_child(level_page, -1));
    EXPECT_TRUE(owner == nullptr);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}
#endif /* LVGL_HOST_TEST */
