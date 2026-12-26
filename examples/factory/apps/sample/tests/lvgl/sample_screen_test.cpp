#if defined(LVGL_HOST_TEST)
/**
 * @file  sample_screen_test.cpp
 * @brief The screen of the sample app on real LVGL, closed from every state it can be in. What the shell does around it
 *        is tested on the simulator.
 */
#include "apps/sample/ui/sample_screen.h"
#include "core/app/tests/fake_app_memory.h"
#include "tools/host_test.h"
#include "ui_kit/tests/lvgl/app_on_page.h"
#include "ui_kit/tests/lvgl/plain_page.h"

#include <stdio.h>
#include <string>
#include <vector>

using namespace sample;

namespace {

/* What the screen needs from outside. Outlives it. */
struct Outside final : AppCloser, SampleProbe {
    void close() override { times_asked_to_close++; }
    void building(SampleControls &) override {}
    void destroyed() override { notes.push_back("destroyed"); }
    void note(const char *what) override { notes.push_back(what); }

    FakeAppMemory memory{ declared_buffers(SampleMemory::READINGS, SampleMemory::FILTER, SampleMemory::PICTURE) };
    std::vector<std::string> notes;
    int times_asked_to_close = 0;
};

class OpenSample : public AppOnPage {
public:
    OpenSample()
    {
        auto made = std::make_unique<SampleScreen>(outside, outside, outside.memory);
        screen = made.get();
        open(std::move(made));
    }
    ~OpenSample() { close(); }      /* it uses what is outside */

    uint32_t sub_pages() { return lv_obj_get_child_count(whole_page()) - 1; }
    std::string status() { return lv_label_get_text(part(&lv_label_class)); }

    Outside outside;
    SampleScreen *screen;
};

constexpr uint32_t WHILE_IT_SLIDES_MS = 50, UNTIL_IT_HAS_GONE_MS = 500;

void go_back() { lv_obj_send_event(s_back_button, LV_EVENT_CLICKED, nullptr); }

}   // namespace

TEST(sample_closes_properly_from_every_state)
{
    EXPECT_TRUE(closes_properly<OpenSample>([](OpenSample &) {}));
    EXPECT_TRUE(closes_properly<OpenSample>([](OpenSample &sample) { sample.screen->enter_field(); }));
    EXPECT_TRUE(closes_properly<OpenSample>([](OpenSample &sample) { sample.screen->start_work(); }));
    EXPECT_TRUE(closes_properly<OpenSample>([](OpenSample &sample) {
        sample.screen->start_failing_work();
        sample.run(200);
    }));
}

TEST(sample_closes_properly_with_its_sub_page_open_or_sliding)
{
    EXPECT_TRUE(closes_properly<OpenSample>([](OpenSample &sample) { sample.screen->push_page(); }));
    EXPECT_TRUE(closes_properly<OpenSample>([](OpenSample &sample) {
        sample.screen->push_page();
        sample.run(UNTIL_IT_HAS_GONE_MS);
    }));
    EXPECT_TRUE(closes_properly<OpenSample>([](OpenSample &sample) {
        sample.screen->push_page();
        sample.run(UNTIL_IT_HAS_GONE_MS);
        go_back();
        sample.run(WHILE_IT_SLIDES_MS);
    }));
}

TEST(sample_page_opens_and_goes_with_back)
{
    OpenSample sample;
    sample.screen->push_page();
    sample.run(UNTIL_IT_HAS_GONE_MS);
    EXPECT_EQ(1u, sample.sub_pages());
    EXPECT_TRUE(find_text(sample.whole_page(), "Go back") != nullptr);
    go_back();
    sample.run(UNTIL_IT_HAS_GONE_MS);
    EXPECT_EQ(0u, sample.sub_pages());
}

TEST(sample_shows_on_its_timer_how_its_work_goes)
{
    OpenSample sample;
    EXPECT_EQ(sample.status(), "idle");
    sample.screen->start_work();
    sample.run(100);
    EXPECT_EQ(sample.status(), "busy");
}

TEST(sample_asks_the_shell_to_close_it_and_is_still_there_after_that)
{
    OpenSample sample;
    sample.screen->tap_close();
    EXPECT_EQ(1, sample.outside.times_asked_to_close);
    EXPECT_TRUE(sample.outside.notes == std::vector<std::string>{ "callback done" });
}

/* Not with the simulator's LVGL 9.5: it ends the program itself instead of returning nullptr. */
TEST(sample_without_memory_for_its_first_widget_gives_up_and_goes)
{
    if (lv_version_minor() < 6) {
        printf("       skipped with LVGL 9.%d: a build without memory\n", lv_version_minor());
        return;
    }
    lv_obj_t *page = lv_obj_create((ScriptedScreen::get(), lv_screen_active()));
    Outside outside;
    bool has_thrown = false;
    auto screen = std::make_unique<SampleScreen>(outside, outside, outside.memory);
    try {
        LvglShortage nothing_left;
        screen->build(page);
    } catch (const std::bad_alloc &) {
        has_thrown = true;
    }
    EXPECT_TRUE(has_thrown);
    screen.reset();
    lv_obj_delete(page);
    ScriptedScreen::get().run(500);
    EXPECT_TRUE(outside.notes == std::vector<std::string>{ "destroyed" });
}

#endif /* LVGL_HOST_TEST */
