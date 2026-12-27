#if defined(LVGL_HOST_TEST)
/**
 * @file  refused_new_test.cpp
 * @brief SubPage::open() and ui_try_build() when `new` gets no memory any more, from the first allocation on, from the
 *        second, and so on until there is enough: either all is there, or nothing is left and the person is told.
 */
#include "app_on_page.h"
#include "app_page.h"
#include "core/memory/tests/allocation_control.h"
#include "tools/host_test.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/owned.h"
#include "ui_kit/sub_page.h"

#include <vector>

static const char *const LONG_TITLE = "A title that is too long for the small buffer of a string";
static constexpr size_t MOST = 100;             /* allocations; none of the builds here takes as many */

/* Texts, a list that grows, and a timer that writes to the labels until `left` stops it. */
struct Notes {
    std::string text;
    std::vector<lv_obj_t *> labels;
    OwnedTimer timer;
    int left = 0;
    SubPage page{ [this] {
        left++;
        timer.reset();
        labels.clear();
    } };

    void build(lv_obj_t *content)
    {
        for (int i = 0; i < 6; i++) {
            text = "a text too long for the small buffer of a string, number " + std::to_string(i);
            labels.push_back(ui_made(ui_create_note(content, text.c_str())));
        }
        timer = ui_start_timer([](lv_timer_t *timer) {
            const Notes &notes = *static_cast<Notes *>(lv_timer_get_user_data(timer));
            for (lv_obj_t *label : notes.labels) lv_label_set_text(label, notes.text.c_str());
        }, 50, this);
    }

    bool open(lv_obj_t *from, size_t allocations)
    {
        const NoMemory after(allocations);
        return page.open(from, LONG_TITLE, [this](lv_obj_t *content) { build(content); });
    }
};

static bool is_person_told() { return find_text(lv_layer_top(), "Not enough memory") != nullptr; }

TEST(sub_page_leaves_nothing_whenever_new_gets_no_memory)
{
    AppPage app;
    app.screen.run(2000);
    size_t enough = 0;
    for (; enough < MOST; enough++) {
        Notes notes;
        const size_t before = lvgl_blocks();
        lv_group_focus_obj(app.other_button);
        const bool is_open = notes.open(app.button, enough);
        EXPECT_EQ(is_open, notes.page.content() != nullptr);
        EXPECT_EQ(app.pages_over(), is_open ? 1u : 0u);
        EXPECT_EQ(is_person_told(), !is_open);
        if (is_open) break;
        EXPECT_TRUE(!notes.timer && notes.left <= 1);
        EXPECT_TRUE(lv_group_get_focused(app.screen.group) == app.other_button);
        app.screen.run(2000);
        EXPECT_TRUE(lvgl_blocks() <= before);
    }
    EXPECT_TRUE(enough > 5 && enough < MOST);
}

/* Either the old one stays as it was, or it was left, and so was the new one if its build() had begun. */
TEST(sub_page_that_is_replaced_stays_or_goes_whenever_new_gets_no_memory)
{
    AppPage app;
    bool stayed = false, went = false;
    for (size_t enough = 0; enough < MOST; enough++) {
        Notes notes;
        EXPECT_TRUE(notes.open(app.button, MOST));
        app.screen.run(SLIDE_MS);
        lv_obj_t *const first = notes.page.content();
        if (notes.open(app.button, enough)) break;
        if (notes.page.content()) {
            EXPECT_TRUE(notes.page.content() == first);
            EXPECT_EQ(notes.left, 0);
            EXPECT_TRUE(notes.timer != nullptr);
            stayed = true;
            app.screen.run(SLIDE_MS);
            continue;
        }
        EXPECT_TRUE(notes.left == 1 || notes.left == 2);
        EXPECT_TRUE(!notes.timer);
        went = true;
        app.screen.run(SLIDE_MS);
        EXPECT_TRUE(lv_obj_get_group(app.button) == app.screen.group);
        EXPECT_TRUE(lv_group_get_focused(app.screen.group) != nullptr);
    }
    EXPECT_TRUE(stayed && went);
}

TEST(part_of_a_page_leaves_nothing_whenever_new_gets_no_memory)
{
    AppPage app;
    const uint32_t before = lv_obj_get_child_count(app.content);
    size_t enough = 0;
    for (; enough < MOST; enough++) {
        Notes notes;
        const auto build = [&](lv_obj_t *content) { notes.build(content); };
        bool is_built;
        {
            const NoMemory after(enough);
            is_built = ui_try_build(app.content, build);
        }
        app.screen.run(200);
        if (is_built) break;
        EXPECT_EQ(lv_obj_get_child_count(app.content), before);
    }
    EXPECT_TRUE(enough > 5 && enough < MOST);
}
#endif /* LVGL_HOST_TEST */
