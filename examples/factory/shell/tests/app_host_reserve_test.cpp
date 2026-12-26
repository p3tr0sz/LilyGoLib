#if defined(LIFECYCLE_HOST_TEST)
/* What lets an app be built and closed: the room for its page, and the reserve that is freed as closing begins. */
#include "scripted_app.h"

namespace {

const AppBuffer BUFFERS[] = { { "readings", 10, MemoryKind::Internal }, { "picture", 20, MemoryKind::Large } };

AppDescription app_with_buffers()
{
    AppDescription app = app_with(create_with_every_ability);
    app.buffers = BUFFERS;
    app.buffer_count = 2;
    return app;
}

}   // namespace

TEST(host_without_room_for_the_reserve_opens_nothing)
{
    Watch watch;
    watch.heap.large_blocks = 0;
    EXPECT_FALSE(watch.host.open(watch.app));
    EXPECT_TRUE(trace() == (Trace{ "resources for sample", "no room for reserve",
                                   "refused Sample: Not enough memory to open it safely (64 KB needed).",
                                   "resources back" }));
}

TEST(host_without_room_for_the_page_gives_back_the_buffers_and_opens_later)
{
    Watch watch;
    const AppDescription app = app_with_buffers();
    watch.heap.largest_large = OpenAppMemory::ROOM_FOR_PAGE - 1;
    EXPECT_FALSE(watch.host.open(app));
    EXPECT_TRUE(trace() == (Trace{ "resources for sample", "took reserve", "took 10 internal", "took 20 large",
                                   "freed reserve", "freed 20 large", "freed 10 internal",
                                   "refused Sample: Not enough memory for its screen (64 KB needed).",
                                   "resources back" }));
    EXPECT_EQ(watch.heap.held(), 0u);
    watch.heap.largest_large++;
    EXPECT_TRUE(watch.host.open(app));
}

/* The message is shown with the memory that was just freed. */
TEST(host_holds_nothing_when_it_says_why_an_app_does_not_open)
{
    Watch watch;
    size_t held = SIZE_MAX;
    watch.stage.on_lvgl_memory = [&] { held = watch.heap.held(); };
    watch.heap.largest_large = 0;
    EXPECT_FALSE(watch.host.open(app_with_buffers()));
    EXPECT_EQ(held, 0u);
}

TEST(host_old_app_gets_the_same_reserve_and_room)
{
    Watch watch;
    AppDescription old = watch.app;
    old.frame = AppFrame::OldApp;
    watch.heap.largest_large = OpenAppMemory::ROOM_FOR_PAGE - 1;
    EXPECT_FALSE(watch.host.open(old));
    watch.heap.largest_large++;
    trace().clear();
    EXPECT_TRUE(watch.host.open(old));
    watch.host.close_old_app();
    EXPECT_TRUE(trace() == (Trace{ "resources for sample", "took reserve", "before sample", "build", "shown",
                                   "freed reserve", "destroyed", "resources back", "launcher" }));
}

/* To be run soon takes memory too, so the reserve goes before the app asks for it. */
TEST(host_close_that_is_not_accepted_keeps_the_reserve_for_the_next)
{
    Watch watch;
    watch.host.open(watch.app);
    size_t held = SIZE_MAX;
    watch.stage.on_lvgl_memory = [&] { held = watch.heap.held(); };
    watch.stage.has_no_memory = true;
    watch.host.close();
    EXPECT_EQ(held, 0u);
    EXPECT_EQ(watch.heap.held(), 1u);
}

TEST(host_that_cannot_get_the_reserve_again_still_closes)
{
    Watch watch;
    watch.heap.large_blocks = 1;
    watch.host.open(watch.app);
    watch.stage.has_no_memory = true;
    watch.host.close();
    EXPECT_EQ(watch.heap.held(), 0u);
    EXPECT_TRUE(watch.host.current_app() != nullptr);
    watch.stage.has_no_memory = false;
    watch.host.close();
    watch.stage.run_jobs();
    EXPECT_TRUE(watch.host.current_app() == nullptr);
}

/* A host is never destroyed on the watch; if it were, the app would have to go before its buffers. */
TEST(host_destroyed_with_an_app_open_destroys_the_app_before_its_buffers)
{
    FakeStage stage;
    FakeHeap heap;
    int destroyed = 0;
    s_script = Script();
    s_script.on_destroy = [&] {
        memset(s_memory->buffer(0), 1, BUFFERS[0].bytes);
        destroyed++;
    };
    const AppDescription app = app_with_buffers();
    {
        AppHost host{ stage, heap, NO_APPS };
        host.open(app);
    }
    s_script = Script();
    EXPECT_EQ(destroyed, 1);
    EXPECT_EQ(heap.held(), 0u);
}
#endif
