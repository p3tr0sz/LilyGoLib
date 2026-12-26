#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  closing_time_test.cpp
 * @brief Host tests for the log line of an app that takes long to close, and for the list of apps an app gets to see.
 */
#include "scripted_app.h"
#include "core/app/app_registry.h"
#include "services/background_task/background_task.h"

namespace {

uint32_t s_now = 0;
uint32_t now() { return s_now; }

/* A watch on which an app and the parts it gives back take as long as the test says. */
struct SlowWatch {
    explicit SlowWatch(uint32_t start = 1000)
    {
        s_now = start;
        s_script = Script();
        s_script.on_destroy = [this] { s_now += app_ms; };
        stage.on_give_back = [this] { s_now += parts_ms; };
    }
    ~SlowWatch() { s_script = Script(); }

    void open_and_close()
    {
        host.open(app);
        s_now += 60 * 1000;                 /* how long it was open is not counted */
        press_back();
    }

    uint32_t app_ms = 0;
    uint32_t parts_ms = 0;
    FakeStage stage;
    FakeHeap heap;
    AppHost host{ stage, heap, NO_APPS, now };
    const AppDescription app = app_with(create_with_every_ability);
};

const AppRegistry *s_installed = nullptr;

AppInstance create_that_looks_around(const AppContext &context)
{
    s_installed = &context.installed;
    return create_without_abilities(context);
}

}   // namespace

TEST(closing_in_exactly_half_a_second_is_not_logged_and_one_ms_more_is)
{
    SlowWatch watch;
    watch.app_ms = 200;
    watch.parts_ms = 300;
    watch.open_and_close();
    EXPECT_EQ(times_traced("Sample closed in 500, 200"), 0u);
    EXPECT_STREQ(trace().back().c_str(), "launcher");
    watch.parts_ms = 301;
    watch.open_and_close();
    EXPECT_STREQ(trace().back().c_str(), "Sample closed in 501, 200");
}

TEST(closing_that_is_slow_because_of_the_app_says_so_once)
{
    SlowWatch watch;
    watch.app_ms = 3000;
    watch.open_and_close();
    EXPECT_EQ(times_traced("Sample closed in 3000, 3000"), 1u);
}

TEST(closing_begins_before_the_app_hears_that_its_page_goes)
{
    SlowWatch watch;
    s_while_releasing = [] { s_now += 600; };
    watch.open_and_close();
    EXPECT_EQ(times_traced("Sample closed in 600, 600"), 1u);
}

TEST(closing_has_one_limit_for_all_tasks_of_the_app_and_none_afterwards)
{
    constexpr std::chrono::hours LONG(1);
    SlowWatch watch;
    std::chrono::milliseconds while_releasing = LONG, while_destroyed = LONG;
    s_while_releasing = [&] { while_releasing = SharedStopLimit::for_this_thread(LONG); };
    s_script.on_destroy = [&] { while_destroyed = SharedStopLimit::for_this_thread(LONG); };
    watch.open_and_close();
    EXPECT_TRUE(while_releasing <= BackgroundTask::LONGEST_STOP);
    EXPECT_TRUE(while_destroyed <= while_releasing);
    EXPECT_TRUE(while_destroyed > std::chrono::milliseconds(0));
    EXPECT_TRUE(SharedStopLimit::for_this_thread(LONG) == LONG);
}

TEST(closing_while_the_clock_starts_again_at_zero_is_measured_right)
{
    for (const uint32_t app_ms : { 10u, 700u }) {
        SlowWatch watch(UINT32_MAX - 60 * 1000 - 5);        /* it overflows while the app closes */
        watch.app_ms = app_ms;
        watch.open_and_close();
        EXPECT_EQ(times_traced("Sample closed in 700, 700"), app_ms == 700 ? 1u : 0u);
        EXPECT_EQ(times_traced("Sample closed in 10, 10"), 0u);
    }
}

TEST(closing_an_app_that_threw_while_it_opened_is_measured_too)
{
    SlowWatch watch;
    watch.app_ms = 100;
    watch.parts_ms = 600;
    s_script.on_build = [] { throw std::bad_alloc(); };
    watch.host.open(watch.app);
    EXPECT_EQ(times_traced("Sample closed in 700, 100"), 1u);
    EXPECT_TRUE(watch.host.current_app() == nullptr);
}

TEST(app_sees_the_apps_of_this_watch_and_may_find_none)
{
    static const AppDescription other = fixture_app("other", "Other");
    static const AppDescription looking = app_with(create_that_looks_around);
    AppRegistry one;
    one.add(other);
    for (const AppRegistry *installed : { &NO_APPS, static_cast<const AppRegistry *>(&one) }) {
        FakeStage stage;
        FakeHeap heap;
        AppHost host{ stage, heap, *installed };
        EXPECT_TRUE(host.open(looking));
        EXPECT_TRUE(s_installed == installed);
        host.close_old_app();
    }
    EXPECT_EQ(NO_APPS.count(), 0u);
    EXPECT_TRUE(NO_APPS.at(0) == nullptr);
    EXPECT_TRUE(NO_APPS.find("other") == nullptr);
    EXPECT_EQ(one.count(), 1u);
}
#endif
