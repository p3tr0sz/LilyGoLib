#if defined(LVGL_HOST_TEST)
/**
 * @file  open_and_close_test.cpp
 * @brief The app closed from every state it has, and opened with any amount of memory: it shows whole cards and says when some
 *        are missing, or it gives up before LVGL is refused anything.
 */
#include "open_help.h"
#include "tools/host_test.h"
#include "ui_kit/try_build.h"

#include <algorithm>
#include <set>

using namespace help;

static const Entries APPS = many_apps(42);

/* The first of APPS, with the words below them; or all, without. */
static bool shows_whole_cards_and_says_the_rest(lv_obj_t *page)
{
    const Entries cards = cards_on(page);
    return cards.size() <= APPS.size() && std::equal(cards.begin(), cards.end(), APPS.begin())
           && says_cut_off(page) == (cards.size() < APPS.size());
}

/* build() on a page that is there already. false: it threw. */
static bool is_built(AppScreen &app, lv_obj_t *page)
{
    try {
        app.build(page);
        return true;
    } catch (const std::bad_alloc &) {
        return false;
    }
}

/* All that LVGL holds of an open page that was drawn. */
static size_t memory_of_all_cards()
{
    Installed installed(APPS);
    lv_obj_t *const page = lv_obj_create((ScriptedScreen::get(), lv_screen_active()));
    std::unique_ptr<AppScreen> app = create_help_screen(installed.registry);
    LvglShortage plenty;
    plenty.allow(SIZE_MAX / 2);
    app->build(page);
    ScriptedScreen::get().run(50);
    app.reset();
    lv_obj_delete(page);
    return plenty.most_held();
}

struct OpenWithLittleMemory {
    OpenWithLittleMemory()
    {
        shortage.allow(UI_ROOM_FOR_PART + 8 * 1024);
        app.open(create_help_screen(installed.registry));
    }
    void close() { app.close(); }

    Installed installed{ APPS };
    AppOnPage app;
    LvglShortage shortage;
};

TEST(help_closes_properly_from_every_state)
{
    EXPECT_TRUE(closes_properly<OpenHelp>([](OpenHelp &) {}));
    EXPECT_TRUE(closes_properly<OpenHelp>([](OpenHelp &open) {
        lv_obj_scroll_to_y(open.app.page(), LV_COORD_MAX, LV_ANIM_ON);
        open.app.run(100);                                  /* it still moves */
    }));
}

TEST(help_closes_properly_when_cards_are_missing)
{
    EXPECT_TRUE(closes_properly<OpenWithLittleMemory>([](OpenWithLittleMemory &open) {
        EXPECT_TRUE(says_cut_off(open.app.page()));
    }));
}

TEST(help_never_lets_lvgl_run_out_whatever_is_left)
{
    const size_t enough = memory_of_all_cards() + UI_ROOM_FOR_PART;
    Installed installed(APPS);
    ScriptedScreen &screen = ScriptedScreen::get();
    int gave_up = 0, only_words = 0, cut_off = 0, complete = 0;
    for (size_t left = 0; left <= enough; left += 1009) {
        lv_obj_t *const page = lv_obj_create(lv_screen_active());
        screen.run(50);
        std::unique_ptr<AppScreen> app = create_help_screen(installed.registry);
        LvglShortage shortage;
        shortage.allow(left);
        if (!is_built(*app, page)) {
            gave_up++;
            EXPECT_EQ(lv_obj_get_child_count(page), 0u);
        } else {
            EXPECT_TRUE(shows_whole_cards_and_says_the_rest(page));
            (cards_on(page).empty() ? only_words : says_cut_off(page) ? cut_off : complete)++;
        }
        screen.run(50);                                     /* drawing takes memory too */
        EXPECT_EQ(shortage.refused(), 0);
        app.reset();
        lv_obj_delete(page);
    }
    EXPECT_TRUE(gave_up > 0 && only_words > 0 && cut_off > 0 && complete > 0);
}

/* Another task took the memory between the question and the card. Each label in turn, and what is as large as one. Not with
 * LVGL 9.5: a parent's list of children is at one time as large as a label, and 9.5 writes to it without looking whether it
 * got it (lv_obj_class_create_obj()). 9.6 looks. */
TEST(help_leaves_no_half_card_when_a_label_is_refused)
{
    if (lv_version_minor() < 6) {
        printf("       skipped with LVGL 9.%d: a refused list of children\n", lv_version_minor());
        return;
    }
    Installed installed(APPS);
    lv_obj_t *const like = lv_label_create((ScriptedScreen::get(), lv_screen_active()));
    std::set<size_t> cards_before_the_words;
    int gave_up = 0;
    bool is_refused = true;
    for (int before = 0; is_refused; before++) {
        lv_obj_t *const page = lv_obj_create(lv_screen_active());
        std::unique_ptr<AppScreen> app = create_help_screen(installed.registry);
        LvglShortage shortage;
        shortage.allow(SIZE_MAX / 2);
        shortage.refuse_one_like(like, before);
        if (!is_built(*app, page)) {
            gave_up++;
            EXPECT_EQ(lv_obj_get_child_count(page), 0u);
        } else {
            EXPECT_TRUE(shows_whole_cards_and_says_the_rest(page));
            if (says_cut_off(page)) cards_before_the_words.insert(cards_on(page).size());
        }
        is_refused = shortage.refused() > 0;
        app.reset();
        lv_obj_delete(page);
    }
    EXPECT_EQ(gave_up, 1);
    EXPECT_EQ(cards_before_the_words.size(), APPS.size());      /* none, one, ... all but the last */
    lv_obj_delete(like);
}
#endif /* LVGL_HOST_TEST */
