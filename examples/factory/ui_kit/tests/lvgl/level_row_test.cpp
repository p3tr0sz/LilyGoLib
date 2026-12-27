#if defined(LVGL_HOST_TEST)
/**
 * @file  level_row_test.cpp
 * @brief A row with a level: it shows the value, opens the page, follows it, and may go before or after its owner.
 */
#include "level_on_page.h"
#include "tools/host_test.h"
#include "ui_kit/cards.h"
#include "ui_kit/level_row.h"

struct RowOwner {
    std::string heard;
    LevelRow level{ { [this](int32_t value) { heard += " " + std::to_string(value); },
                      [this](int32_t value) { heard += " =" + std::to_string(value); } } };
};

static std::string text_of(lv_obj_t *row) { return lv_label_get_text(lv_obj_get_child(row, -2)); }

static void tap_row(AppPage &app, lv_obj_t *row)
{
    lv_obj_send_event(row, LV_EVENT_CLICKED, nullptr);
    app.screen.run(SLIDE_MS);
}

TEST(level_row_shows_its_value_and_opens_the_page)
{
    AppPage app;
    RowOwner owner;
    lv_obj_t *row = owner.level.build(ui_create_card(app.content, nullptr), LV_SYMBOL_BELL, "Effect", EFFECTS, 10);
    EXPECT_EQ(text_of(row), "10");
    EXPECT_STREQ(lv_label_get_text(lv_obj_get_child(row, -1)), LV_SYMBOL_RIGHT);
    tap_row(app, row);
    EXPECT_EQ(app.pages_over(), 1u);
    EXPECT_TRUE(find_text(lv_obj_get_child(app.page(), -1), "Effect") != nullptr);
    const LevelWidgets level(app);
    EXPECT_EQ(level.text(), "10");
    level.tap(level.plus);
    EXPECT_EQ(text_of(row), "16");
    EXPECT_EQ(owner.level.value(), 16);
    EXPECT_EQ(owner.heard, " 16 =16");
    go_back();
    app.screen.run(SLIDE_MS);
    tap_row(app, row);
    EXPECT_EQ(LevelWidgets(app).text(), "16");
}

TEST(level_row_follows_every_step_and_what_is_shown_from_elsewhere)
{
    AppPage app;
    RowOwner owner;
    lv_obj_t *row = owner.level.build(app.content, nullptr, "Volume", { 0, 100 }, 400);
    EXPECT_EQ(text_of(row), "100%");
    owner.level.show(50);
    EXPECT_EQ(text_of(row), "50%");
    tap_row(app, row);
    const LevelWidgets level(app);
    level.drag(-60);
    EXPECT_EQ(text_of(row), level.text());
    EXPECT_FALSE(level.text() == "50%");
    level.lift();
    owner.level.show(70);
    EXPECT_EQ(text_of(row), "70%");
    EXPECT_EQ(level.text(), "70%");
}

TEST(level_row_without_a_title_has_one_too)
{
    AppPage app;
    RowOwner owner;
    lv_obj_t *row = owner.level.build(app.content, nullptr, nullptr, EFFECTS, 10);
    EXPECT_EQ(text_of(row), "10");
    tap_row(app, row);
    EXPECT_EQ(app.pages_over(), 1u);
}

TEST(level_row_that_is_deleted_leaves_its_page_working)
{
    AppPage app;
    RowOwner owner;
    lv_obj_t *row = owner.level.build(app.content, nullptr, "Effect", EFFECTS, 10);
    tap_row(app, row);
    lv_obj_delete(row);
    const LevelWidgets level(app);
    level.tap(level.plus);
    owner.level.show(5);
    EXPECT_EQ(owner.heard, " 16 =16");
    EXPECT_EQ(owner.level.value(), 5);
}

/* A list that is drawn again builds the row again. */
TEST(level_row_built_again_is_the_one_that_works)
{
    AppPage app;
    RowOwner owner;
    lv_obj_t *old_row = owner.level.build(app.content, nullptr, "Effect", EFFECTS, 10);
    lv_obj_t *row = owner.level.build(app.content, nullptr, "Effect", EFFECTS, 20);
    tap_row(app, old_row);
    EXPECT_EQ(app.pages_over(), 0u);
    lv_obj_delete(old_row);
    owner.level.show(30);
    EXPECT_EQ(text_of(row), "30");
    tap_row(app, row);
    EXPECT_EQ(app.pages_over(), 1u);
}

/* The scale of its page may be another one than that of the row now. */
TEST(level_row_built_again_closes_its_page)
{
    AppPage app;
    RowOwner owner;
    tap_row(app, owner.level.build(app.content, nullptr, "Effect", EFFECTS, 10));
    LevelWidgets(app).drag(60);
    owner.heard.clear();
    lv_obj_t *const row = owner.level.build(app.content, nullptr, "Volume", { 0, 100 }, 50);
    EXPECT_EQ(times_let_go(owner.heard), 1);
    EXPECT_EQ(text_of(row), "50%");
    app.screen.lift(app.screen.finger);
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
    tap_row(app, row);
    EXPECT_EQ(LevelWidgets(app).text(), "50%");
}

/* The page of the app is deleted after the app: the row outlives its owner for a moment. */
TEST(level_row_may_outlive_its_owner)
{
    AppPage app;
    auto owner = std::make_unique<RowOwner>();
    lv_obj_t *row = owner->level.build(app.content, nullptr, "Effect", EFFECTS, 10);
    tap_row(app, row);
    owner.reset();
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
    tap_row(app, row);
    EXPECT_EQ(app.pages_over(), 0u);
    lv_obj_delete(row);
}

/* As the old apps keep theirs: the owner goes with the row, also when the row goes in the middle of a move. */
TEST(level_row_may_take_its_owner_with_it)
{
    AppPage app;
    LevelRow *level = nullptr;
    lv_obj_t *row = nullptr;
    level = new LevelRow({ [&](int32_t) { lv_obj_delete(row); }, nullptr });
    row = level->build(app.content, nullptr, "Effect", EFFECTS, 10);
    lv_obj_add_event_cb(lv_obj_get_child(row, -1), [](lv_event_t *event) {
        delete static_cast<LevelRow *>(lv_event_get_user_data(event));
    }, LV_EVENT_DELETE, level);
    tap_row(app, row);
    const LevelWidgets widgets(app);
    widgets.drag(60);
    widgets.lift();
    app.screen.run(SLIDE_MS);
    EXPECT_EQ(app.pages_over(), 0u);
}

/* An app with one row, opened and closed in the order of the shell. */
struct LevelScreen final : AppScreen {
    std::string heard;
    LevelRow level{ { [this](int32_t value) { heard += " " + std::to_string(value); },
                      [this](int32_t value) { heard += " =" + std::to_string(value); } } };
    lv_obj_t *row = nullptr;

    void build(lv_obj_t *root) override
    {
        row = level.build(ui_create_card(root, nullptr), nullptr, "Effect", EFFECTS, 10);
    }
};

struct LevelApp : AppOnPage {
    LevelApp()
    {
        auto screen = std::make_unique<LevelScreen>();
        lv_obj_t *const *const row = &screen->row;
        open(std::move(screen));
        lv_obj_send_event(*row, LV_EVENT_CLICKED, nullptr);
        run(SLIDE_MS);
    }
};

TEST(level_row_leaves_nothing_behind_when_its_app_closes)
{
    EXPECT_TRUE(closes_properly<LevelApp>([](LevelApp &) {}));
    EXPECT_TRUE(closes_properly<LevelApp>([](LevelApp &app) {
        lv_obj_t *const bar = find_widget(lv_obj_get_child(app.whole_page(), -1), &lv_slider_class);
        lv_group_focus_obj(bar);
        lv_group_send_data(app.group(), LV_KEY_RIGHT);
    }));
    EXPECT_TRUE(closes_properly<LevelApp>([](LevelApp &) { go_back(); }));
}
#endif /* LVGL_HOST_TEST */
