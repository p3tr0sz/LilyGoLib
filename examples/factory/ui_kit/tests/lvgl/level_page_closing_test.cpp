#if defined(LVGL_HOST_TEST)
/**
 * @file  level_page_closing_test.cpp
 * @brief A level whose app closes while its last value still waits to be let go, or that opens its page again then; and
 *        the encoder that ends the editing with a long press.
 */
#include "core/memory/tests/allocation_control.h"
#include "level_on_page.h"
#include "tools/host_test.h"
#include "ui_kit/level_row.h"

/* The focus goes on from the bar: `let_go` waits for LVGL's next round. */
static void move_and_go_on(AppPage &app)
{
    const LevelWidgets level(app);
    lv_obj_t *const other = lv_button_create(lv_obj_get_parent(level.bar));
    level.key(LV_KEY_RIGHT);
    lv_group_focus_obj(other);
}

TEST(level_that_waits_to_be_let_go_is_so_when_the_app_closes)
{
    for (const bool has_memory : { true, false }) {
        AppPage app;
        std::string heard;
        auto page = std::make_unique<LevelPage>(LevelListener{ nullptr, [&](int32_t value) { heard += " =" + std::to_string(value); } });
        page->open(app.button, "Effect", EFFECTS, 10);
        app.screen.run(SLIDE_MS);
        {
            LvglShortage shortage;
            if (has_memory) shortage.allow(SIZE_MAX / 2);
            move_and_go_on(app);
        }
        if (!has_memory) app.screen.run(500);
        EXPECT_EQ(heard, "");
        app.close([&] {
            EXPECT_EQ(heard, " =11");
            page.reset();
        });
        EXPECT_EQ(heard, " =11");
    }
}

TEST(level_that_waits_to_be_let_go_hears_nothing_when_only_its_owner_goes)
{
    AppPage app;
    std::string heard;
    auto page = std::make_unique<LevelPage>(LevelListener{ nullptr, [&](int32_t) { heard += "let go"; } });
    page->open(app.button, "Effect", EFFECTS, 10);
    app.screen.run(SLIDE_MS);
    move_and_go_on(app);
    page.reset();
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(heard, "");
}

/* Opens its page again in `let_go`, with memory for so many calls of new. */
struct Reopening {
    AppPage &app;
    size_t enough;
    int times = 0;
    LevelPage page{ { nullptr, [this](int32_t) {
        times++;
        const NoMemory after(enough);
        page.open(app.button, "A title too long for the small buffer of a string", EFFECTS, 3);
    } } };

    Reopening(AppPage &on, size_t calls) : app(on), enough(calls) {}
};

TEST(level_may_be_opened_again_while_its_app_closes_whatever_memory_is_left)
{
    for (const bool waits : { false, true }) {
        for (size_t enough = 0; enough < 30; enough++) {
            AppPage app;
            auto owner = std::make_unique<Reopening>(app, enough);
            owner->page.open(app.button, "Effect", EFFECTS, 50);
            app.screen.run(SLIDE_MS);
            if (waits) move_and_go_on(app);
            else LevelWidgets(app).drag(60);
            app.close([&] {
                owner->page.show(9);
                EXPECT_EQ(owner->times, 1);
                owner.reset();
            });
            app.screen.lift(app.screen.finger);
        }
    }
}

/* As sub_page.h asks for it: the page with the row goes first, and the page of the level with it. */
struct RowOnSubPage {
    std::string heard;
    std::function<void()> then;
    LevelRow level{ { nullptr, [this](int32_t value) {
        heard += " =" + std::to_string(value);
        if (then) then();
    } } };
    lv_obj_t *row = nullptr;
    SubPage list{ [] {} };

    void open(AppPage &app)
    {
        list.open(app.button, "List", [this](lv_obj_t *content) { row = level.build(content, nullptr, "Effect", EFFECTS, 10); });
        app.screen.run(SLIDE_MS);
        lv_obj_send_event(row, LV_EVENT_CLICKED, nullptr);
        app.screen.run(SLIDE_MS);
    }
};

TEST(level_on_a_sub_page_is_let_go_once_when_the_app_closes)
{
    enum { Still, Dragged, Waits, WaitsAndOpensAgain };
    for (int way = Still; way <= WaitsAndOpensAgain; way++) {
        AppPage app;
        std::string heard;
        {
            RowOnSubPage *const owner = new RowOnSubPage;
            owner->open(app);
            lv_obj_t *const list_page = lv_obj_get_child(app.page(), -1);
            const LevelWidgets level(app, list_page);
            if (way == Dragged) level.drag(60);
            if (way >= Waits) {
                lv_obj_t *const other = lv_button_create(lv_obj_get_parent(level.bar));
                level.key(LV_KEY_RIGHT);
                lv_group_focus_obj(other);
            }
            owner->then = [&, owner] {
                heard = owner->heard;
                if (way == WaitsAndOpensAgain) lv_obj_send_event(owner->row, LV_EVENT_CLICKED, nullptr);
            };
            app.close([&] { delete owner; });
        }
        app.screen.lift(app.screen.finger);
        EXPECT_EQ(times_let_go(heard), way == Still ? 0 : 1);
        if (way >= Waits) EXPECT_EQ(heard, " =11");
    }
}

TEST(level_page_deleted_by_a_closing_app_is_not_open_any_more)
{
    AppPage app;
    auto owner = std::make_unique<LevelOwner>();
    owner->open(app);
    app.close([&] {
        lv_obj_delete(lv_obj_get_child(app.page(), -1));
        EXPECT_FALSE(owner->page.is_open());
        owner->page.show(9);
        owner.reset();
    });
}

TEST(level_moved_with_the_encoder_is_let_go_by_a_long_press)
{
    AppPage app;
    LevelOwner owner;
    owner.open(app);
    const LevelWidgets level(app);
    lv_button_create(lv_obj_get_parent(level.bar));         /* LVGL keeps editing where the focus cannot go on */
    level.key(LV_KEY_LEFT);
    lv_group_set_editing(app.screen.group, true);
    app.screen.run(5);
    owner.heard.clear();
    lv_group_send_data(app.screen.group, LV_KEY_LEFT);
    EXPECT_EQ(owner.heard, " 8");
    app.screen.press(app.screen.encoder);
    app.screen.run(700);
    EXPECT_FALSE(lv_group_get_editing(app.screen.group));
    EXPECT_EQ(owner.heard, " 8 =8");
    app.screen.lift(app.screen.encoder);
    EXPECT_EQ(owner.heard, " 8 =8");
}
#endif /* LVGL_HOST_TEST */
