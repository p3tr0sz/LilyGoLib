#if defined(LIFECYCLE_HOST_TEST)
#include "shell/old_app_adapter.h"

#include "core/app/tests/app_fixture.h"
#include "core/app/tests/fake_heap.h"
#include "fake_stage.h"
#include "shell/app_host.h"
#include "tools/host_test.h"

#include <new>

static AppHost *s_host = nullptr;

static void setup(lv_obj_t *root)
{
    trace().push_back(root ? "setup" : "setup without a screen");
}

static void setup_that_throws(lv_obj_t *)
{
    trace().push_back("setup");
    throw std::bad_alloc();
}

static void clean_up(lv_obj_t *)
{
    trace().push_back("exit");
}

/* Like the old back handlers: it ends with menu_show(), which closes the app. */
static void clean_up_and_close(lv_obj_t *root)
{
    clean_up(root);
    s_host->close_old_app();
}

static app_t s_whole = { setup, clean_up, nullptr };
static app_t s_broken = { setup_that_throws, clean_up, nullptr };
static app_t s_broken_and_closing = { setup_that_throws, clean_up_and_close, nullptr };
static app_t s_broken_without_exit = { setup_that_throws, nullptr, nullptr };
static app_t s_empty = { nullptr, nullptr, nullptr };

template <app_t &App> static AppDescription old_description()
{
    AppDescription app = fixture_app("old", "Old");
    app.frame = AppFrame::OldApp;
    app.create = create_old_app<App>;
    return app;
}

namespace {

struct OldWatch {
    OldWatch() { s_host = &host; }
    ~OldWatch() { s_host = nullptr; }

    FakeStage stage;
    FakeHeap heap;
    AppHost host{ stage, heap, NO_APPS };
};

}   // namespace

TEST(old_app_is_set_up_once_and_cleans_up_itself)
{
    OldWatch watch;
    const AppDescription app = old_description<s_whole>();
    EXPECT_TRUE(watch.host.open(app));
    EXPECT_EQ(times_traced("setup"), 1u);
    /* Its own back handler: cleanup first, then menu_show(). */
    clean_up_and_close(nullptr);
    EXPECT_EQ(times_traced("setup"), 1u);
    EXPECT_EQ(times_traced("exit"), 1u);
    EXPECT_EQ(times_traced("resources back"), 1u);
}

TEST(close_rule_6_old_app_closes_at_once_and_only_once)
{
    OldWatch watch;
    const AppDescription app = old_description<s_whole>();
    watch.host.open(app);
    trace().clear();
    watch.host.close_old_app();
    EXPECT_TRUE(trace() == (Trace{ "resources back", "launcher" }));
    watch.host.close_old_app();
    EXPECT_EQ(times_traced("launcher"), 1u);
    EXPECT_EQ(times_traced("resources back"), 1u);
}

TEST(old_app_that_was_refused_is_neither_set_up_nor_cleaned_up)
{
    OldWatch watch;
    const AppDescription app = old_description<s_whole>();
    watch.stage.refuses = true;
    EXPECT_FALSE(watch.host.open(app));
    EXPECT_TRUE(trace() == Trace{ "refused old" });
}

TEST(old_app_whose_setup_throws_is_cleaned_up_once)
{
    OldWatch watch;
    const AppDescription app = old_description<s_broken>();
    EXPECT_TRUE(watch.host.open(app));
    EXPECT_TRUE(trace() == (Trace{ "resources for old", "before old", "setup", "exit", "area cleared",
                                   "resources back", "launcher", "stopped Old" }));
}

TEST(old_app_whose_cleanup_closes_it_after_a_throw_is_closed_once)
{
    OldWatch watch;
    const AppDescription app = old_description<s_broken_and_closing>();
    watch.host.open(app);
    EXPECT_EQ(times_traced("exit"), 1u);
    EXPECT_EQ(times_traced("resources back"), 1u);
    EXPECT_EQ(times_traced("launcher"), 1u);
}

TEST(old_app_without_handlers_does_not_crash)
{
    OldWatch watch;
    const AppDescription empty = old_description<s_empty>();
    EXPECT_TRUE(watch.host.open(empty));
    watch.host.close_old_app();
    EXPECT_EQ(times_traced("resources back"), 1u);
    const AppDescription broken = old_description<s_broken_without_exit>();
    EXPECT_TRUE(watch.host.open(broken));
    EXPECT_EQ(times_traced("stopped Old"), 1u);
}
#endif
