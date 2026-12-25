#if defined(LIFECYCLE_HOST_TEST)
/* The memory an app declares: when it is checked, taken and freed, on every way in and out. */
#include "scripted_app.h"

#include <algorithm>
#include <functional>

namespace {

const AppBuffer BUFFERS[] = {
    { "readings", 10, MemoryKind::Internal },
    { "picture", 20, MemoryKind::Large },
};

const Trace TAKEN = { "took reserve", "took 10 internal", "took 20 large" };
const Trace FREED = { "freed 20 large", "freed 10 internal" };

Trace operator+(Trace first, const Trace &second)
{
    first.insert(first.end(), second.begin(), second.end());
    return first;
}

AppDescription app_with_buffers(AppInstance (*create)(const AppContext &) = create_with_every_ability)
{
    AppDescription app = app_with(create);
    app.buffers = BUFFERS;
    app.buffer_count = 2;
    return app;
}

const Trace OPENED_WITH_BUFFERS = Trace{ "resources for sample" } + TAKEN +
                                  Trace{ "before sample", "page Sample", "build", "shown" };
const Trace CLOSED_WITH_BUFFERS = Trace{ "freed reserve", "page released", "destroyed", "page gone" } + FREED +
                                  Trace{ "resources back", "launcher" };
const Trace FAILED_WITH_BUFFERS = Trace{ "area cleared" } + FREED +
                                  Trace{ "resources back", "launcher", "stopped Sample" };

}   // namespace

TEST(host_memory_is_taken_after_the_resources_and_freed_before_they_go_back)
{
    Watch watch;
    const AppDescription app = app_with_buffers();
    EXPECT_TRUE(watch.host.open(app));
    EXPECT_TRUE(trace() == OPENED_WITH_BUFFERS);
    trace().clear();
    watch.host.close();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace() == CLOSED_WITH_BUFFERS);
}

TEST(host_memory_is_freed_once_whichever_way_the_app_closes)
{
    Watch watch;
    const AppDescription app = app_with_buffers();
    const std::function<void()> ways[] = {
        [] { press_back(); },
        [&] { watch.host.close(); watch.stage.run_jobs(); },
        [&] { watch.host.close_old_app(); },
        [&] { watch.host.close(); press_back(); watch.stage.run_jobs(); },
        [&] { watch.host.close(); watch.host.close(); watch.stage.run_jobs(); watch.host.close_old_app(); },
    };
    for (const auto &close : ways) {
        watch.host.open(app);
        trace().clear();
        close();
        trace().erase(std::remove(trace().begin(), trace().end(), "back"), trace().end());
        EXPECT_TRUE(trace() == CLOSED_WITH_BUFFERS);
        EXPECT_EQ(watch.heap.held(), 0u);
    }
}

TEST(host_memory_reaches_the_app_and_lasts_until_it_is_destroyed)
{
    Watch watch;
    void *readings = nullptr;
    s_script.on_build = [&] {
        readings = s_memory->buffer(0);
        memset(readings, 1, BUFFERS[0].bytes);
        memset(s_memory->buffer(1), 1, BUFFERS[1].bytes);
        EXPECT_TRUE(s_memory->buffer(2) == nullptr);
    };
    int destroyed = 0;
    s_script.on_destroy = [&] {
        EXPECT_TRUE(s_memory->buffer(0) == readings);
        memset(readings, 2, BUFFERS[0].bytes);
        destroyed++;
    };
    const AppDescription app = app_with_buffers();
    watch.host.open(app);
    press_back();
    EXPECT_EQ(destroyed, 1);
}

TEST(host_memory_of_an_app_without_buffers_is_empty)
{
    Watch watch;
    bool has_any = true;
    s_script.on_build = [&] { has_any = s_memory->buffer(0) != nullptr; };
    watch.host.open(watch.app);
    EXPECT_FALSE(has_any);
}

TEST(host_memory_is_zeroed_again_for_the_second_opening)
{
    Watch watch;
    const AppDescription app = app_with_buffers();
    int dirty = 0;
    s_script.on_build = [&] {
        char *const readings = static_cast<char *>(s_memory->buffer(0));
        for (size_t i = 0; i < BUFFERS[0].bytes; i++) dirty += readings[i] != 0;
        memset(readings, 0xFF, BUFFERS[0].bytes);
    };
    for (int opening = 0; opening < 2; opening++) {
        watch.host.open(app);
        press_back();
    }
    EXPECT_EQ(times_traced("destroyed"), 2u);
    EXPECT_EQ(dirty, 0);
}

TEST(host_memory_that_does_not_fit_gives_everything_back_and_opens_later)
{
    Watch watch;
    const AppDescription app = app_with_buffers();
    watch.heap.large_blocks = 1;
    EXPECT_FALSE(watch.host.open(app));
    EXPECT_TRUE(trace() == (Trace{ "resources for sample", "took reserve", "took 10 internal",
                                   "no room for 20 large", "freed 10 internal", "freed reserve",
                                   "refused Sample: Not enough memory for the picture (1 KB needed).",
                                   "resources back" }));
    EXPECT_TRUE(watch.host.current_app() == nullptr);
    trace().clear();
    watch.host.close();
    watch.host.close_old_app();
    watch.stage.run_jobs();
    EXPECT_TRUE(trace().empty());
    watch.heap.large_blocks = 2;
    EXPECT_TRUE(watch.host.open(app));
    EXPECT_TRUE(trace() == OPENED_WITH_BUFFERS);
}

TEST(host_need_that_is_not_met_gives_the_resources_back_and_opens_later)
{
    Watch watch;
    AppDescription app = app_with_buffers();
    app.min_free_internal = 40 * 1024;
    watch.heap.ram = { 40 * 1024 - 1, 20 * 1024 };
    EXPECT_FALSE(watch.host.open(app));
    EXPECT_TRUE(trace() == (Trace{ "resources for sample",
                                   "refused Sample: Not enough memory (39 KB free, 40 KB needed).",
                                   "resources back" }));
    trace().clear();
    watch.heap.ram.free++;
    EXPECT_TRUE(watch.host.open(app));
    EXPECT_TRUE(trace() == OPENED_WITH_BUFFERS);
}

/* A Bluetooth app pauses Wi-Fi, which frees memory: it must count. */
TEST(host_need_is_checked_with_what_the_resources_left)
{
    Watch watch;
    AppDescription app = app_with_buffers();
    app.min_free_internal = 40 * 1024;
    watch.heap.ram = { 10 * 1024, 10 * 1024 };
    watch.stage.on_resources = [&] { watch.heap.ram = { 60 * 1024, 40 * 1024 }; };
    EXPECT_TRUE(watch.host.open(app));
}

TEST(host_memory_of_an_app_whose_resources_are_refused_is_not_touched)
{
    Watch watch;
    AppDescription app = app_with_buffers();
    app.min_free_internal = 1;
    watch.stage.refuses = true;
    EXPECT_FALSE(watch.host.open(app));
    EXPECT_TRUE(trace() == Trace{ "refused sample" });
    EXPECT_EQ(watch.heap.looks, 0);
}

TEST(host_memory_is_freed_once_when_create_fails)
{
    Watch watch;
    const Trace opened_and_failed = Trace{ "resources for sample" } + TAKEN +
        Trace{ "before sample", "page Sample", "freed reserve", "page released", "page gone" } + FAILED_WITH_BUFFERS;
    for (const auto create : { create_that_throws, fixture_create }) {
        const AppDescription app = app_with_buffers(create);
        trace().clear();
        EXPECT_TRUE(watch.host.open(app));
        EXPECT_TRUE(trace() == opened_and_failed);
        EXPECT_EQ(watch.heap.held(), 0u);
    }
}

TEST(host_memory_is_freed_once_when_build_fails_after_asking_to_close)
{
    Watch watch;
    const AppDescription app = app_with_buffers();
    s_script.on_build = [&] {
        watch.host.close();
        watch.host.close_old_app();
        throw std::bad_alloc();
    };
    watch.host.open(app);
    watch.stage.run_jobs();
    const Trace opened_and_failed = Trace{ "resources for sample" } + TAKEN +
        Trace{ "before sample", "page Sample", "build", "freed reserve", "page released", "destroyed", "page gone" } +
        FAILED_WITH_BUFFERS;
    EXPECT_TRUE(trace() == opened_and_failed);
}

TEST(host_memory_is_freed_once_when_the_app_closes_itself_while_it_is_built)
{
    Watch watch;
    const AppDescription app = app_with_buffers();
    const std::function<void()> ways[] = { [&] { watch.host.close(); }, [&] { watch.host.close_old_app(); } };
    for (const auto &close : ways) {
        s_script.on_build = [&] {
            close();
            memset(s_memory->buffer(0), 1, BUFFERS[0].bytes);       /* its own code still runs */
        };
        trace().clear();
        EXPECT_TRUE(watch.host.open(app));
        watch.stage.run_jobs();
        EXPECT_EQ(times_traced("freed reserve"), 1u);
        EXPECT_EQ(times_traced("freed 10 internal"), 1u);
        EXPECT_EQ(times_traced("freed 20 large"), 1u);
        EXPECT_EQ(watch.heap.held(), 0u);
        EXPECT_TRUE(watch.host.current_app() == nullptr);
    }
}

TEST(host_memory_of_the_open_app_stays_when_another_is_refused)
{
    Watch watch;
    const AppDescription app = app_with_buffers();
    watch.host.open(app);
    trace().clear();
    EXPECT_FALSE(watch.host.open(app));
    EXPECT_TRUE(trace().empty());
    EXPECT_EQ(watch.heap.held(), 3u);
    press_back();
}

TEST(host_old_app_may_state_a_need)
{
    Watch watch;
    AppDescription old = watch.app;
    old.frame = AppFrame::OldApp;
    old.min_largest_internal = 20 * 1024;
    watch.heap.ram = { 60 * 1024, 20 * 1024 - 1 };
    EXPECT_FALSE(watch.host.open(old));
    EXPECT_EQ(times_traced("refused Sample: Not enough memory in one piece (19 KB free, 20 KB needed)."), 1u);
    watch.heap.ram.largest++;
    EXPECT_TRUE(watch.host.open(old));
    watch.host.close_old_app();
}
#endif
