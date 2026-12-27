#if defined(LVGL_HOST_TEST)
/**
 * @file  level_page_owner_test.cpp
 * @brief The owner of a LevelPage closes it, opens it again, goes, or has no memory while it hears of a value; the app
 *        closes in the middle of a move; and an encoder and keys move the bar. The address checker of the host tests ends
 *        a test that uses something that is gone.
 */
#include "core/memory/tests/allocation_control.h"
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
    s_has_touch = false;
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
    s_has_touch = true;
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

TEST(level_moved_by_keys_is_let_go_when_the_focus_goes_on)
{
    AppPage app;
    LevelOwner owner;
    const Felt felt;
    owner.open(app);
    const LevelWidgets level(app);
    level.key(LV_KEY_RIGHT);
    level.key(LV_KEY_RIGHT);
    level.key(LV_KEY_LEFT);
    EXPECT_EQ(owner.heard, " 11 12 11");
    lv_obj_t *const other = lv_button_create(lv_obj_get_parent(level.bar));
    lv_group_focus_obj(other);
    app.screen.run(5);
    EXPECT_EQ(owner.heard, " 11 12 11 =11");
    EXPECT_EQ(Felt::taps(), 0);
}

/* Whether LVGL got to run since the focus went on, or not. */
TEST(level_moved_by_keys_is_let_go_once_when_its_page_goes_right_after)
{
    for (uint32_t wait_ms : { 0, 50 }) {
        AppPage app;
        LevelOwner owner;
        owner.open(app);
        const LevelWidgets level(app);
        lv_obj_t *const other = lv_button_create(lv_obj_get_parent(level.bar));
        level.key(LV_KEY_RIGHT);
        lv_group_focus_obj(other);
        app.screen.run(wait_ms);
        go_back();
        EXPECT_EQ(owner.heard, " 11 =11");
        app.screen.run(SLIDE_MS);
        EXPECT_EQ(owner.heard, " 11 =11");
    }
}

TEST(level_moved_by_keys_without_memory_is_let_go_when_its_page_goes)
{
    AppPage app;
    LevelOwner owner;
    owner.open(app);
    const LevelWidgets level(app);
    lv_obj_t *const other = lv_button_create(lv_obj_get_parent(level.bar));
    level.key(LV_KEY_RIGHT);
    {
        const LvglShortage shortage;
        lv_group_focus_obj(other);
        EXPECT_EQ(shortage.refused(), 0);
    }
    app.screen.run(50);
    EXPECT_EQ(owner.heard, " 11");
    owner.page.close();
    EXPECT_EQ(owner.heard, " 11 =11");
}

TEST(level_moved_with_the_encoder_is_let_go_by_a_press)
{
    AppPage app;
    LevelOwner owner;
    owner.open(app);
    const LevelWidgets level(app);
    level.key(LV_KEY_LEFT);
    lv_group_set_editing(app.screen.group, true);
    app.screen.press(app.screen.encoder);
    app.screen.lift(app.screen.encoder);
    EXPECT_EQ(owner.heard, " 9 =9");
    EXPECT_FALSE(lv_group_get_editing(app.screen.group));
}

TEST(level_page_of_an_encoder_gives_the_focus_back)
{
    AppPage app;
    LevelOwner owner;
    lv_group_focus_obj(app.other_button);
    owner.open(app);
    EXPECT_TRUE(lv_obj_get_group(LevelWidgets(app).bar) == app.screen.group);
    LevelWidgets(app).key(LV_KEY_RIGHT);
    go_back();
    EXPECT_EQ(owner.heard, " 11 =11");
    EXPECT_TRUE(lv_group_get_focused(app.screen.group) == app.other_button);
}

TEST(level_page_opens_whole_or_not_at_all_whatever_memory_is_left)
{
    AppPage app;
    LevelOwner owner;
    size_t needed;
    {
        LvglShortage plenty;
        plenty.allow(SIZE_MAX / 2);
        owner.open(app);
        needed = plenty.most_held();
        owner.page.close();
        app.screen.run(SLIDE_MS);
    }
    EXPECT_TRUE(needed <= SubPage::ROOM);
    for (size_t left = 0; left <= SubPage::ROOM; left += SubPage::ROOM / 16) {
        LvglShortage shortage;
        shortage.allow(left);
        const bool is_open = owner.open(app);
        EXPECT_EQ(is_open, owner.page.is_open());
        EXPECT_EQ(app.pages_over(), is_open ? 1u : 0u);
        EXPECT_EQ(shortage.refused(), 0);
        owner.page.close();
        app.screen.run(SLIDE_MS);
    }
}

TEST(level_page_leaves_nothing_whenever_new_gets_no_memory)
{
    AppPage app;
    bool is_open = false;
    int refused = 0;
    for (size_t enough = 0; !is_open && enough < 100; enough++) {
        LevelOwner owner;
        {
            const NoMemory after(enough);
            is_open = owner.page.open(app.button, "A title too long for the small buffer of a string", EFFECTS, 5);
        }
        refused += !is_open;
        EXPECT_EQ(is_open, owner.page.is_open());
        app.screen.run(SLIDE_MS);
        EXPECT_EQ(app.pages_over(), is_open ? 1u : 0u);
        EXPECT_EQ(owner.heard, "");
    }
    EXPECT_TRUE(is_open && refused > 3);
}
#endif /* LVGL_HOST_TEST */
