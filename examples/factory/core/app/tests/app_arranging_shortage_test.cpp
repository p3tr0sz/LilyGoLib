#if defined(LIFECYCLE_HOST_TEST)
/* Saving the arranged order when it does not work: LVGL calls this, so it may say no but not throw. */
#include "core/app/app_arranging.h"

#include "app_fixture.h"
#include "core/memory/tests/allocation_control.h"
#include "fake_order_card.h"
#include "tools/host_test.h"

namespace {

typedef std::vector<std::string> Ids;

/* Of different lengths, and most of them too long for a string without memory of its own. */
const AppDescription wifi = fixture_app("wifi");
const AppDescription heat = fixture_app("a-camera-that-shows-heat");
const AppDescription pulse = fixture_app("a-pulse-sensor-for-the-wrist");
const AppDescription *const KNOWN[] = { &wifi, &heat, &pulse };
const AppDescription *const ARRANGED[] = { &pulse, &wifi, &heat };

const Ids OLD = { wifi.id, heat.id, pulse.id };
const Ids NEW = { pulse.id, wifi.id, heat.id };

bool arrange(AppOrderStore &store)
{
    return save_arranged_apps(store, KNOWN, 3, ARRANGED, 3);
}

/* What the watch shows after a restart. */
Ids saved_on(FakeCard &card)
{
    return AppOrderStore(card).ids();
}

/* `after`: how many allocations still work. */
bool arrange_with_little_memory(AppOrderStore &store, size_t after)
{
    const NoMemory shortage(after);
    return arrange(store);
}

}   // namespace

TEST(arranging_saves_the_new_order)
{
    FakeCard card;
    AppOrderStore store(card);
    EXPECT_TRUE(store.save(OLD));
    EXPECT_TRUE(arrange(store));
    EXPECT_TRUE(store.ids() == NEW);
    EXPECT_TRUE(saved_on(card) == NEW);
}

TEST(arranging_keeps_the_old_order_whenever_memory_runs_out)
{
    size_t after = 0;
    for (bool is_saved = false; !is_saved; after++) {
        FakeCard card;
        AppOrderStore store(card);
        EXPECT_TRUE(store.save(OLD));
        is_saved = arrange_with_little_memory(store, after);
        EXPECT_TRUE(store.ids() == (is_saved ? NEW : OLD));
        EXPECT_TRUE(saved_on(card) == (is_saved ? NEW : OLD));
        EXPECT_TRUE(arrange(store));
        EXPECT_TRUE(saved_on(card) == NEW);
    }
    EXPECT_TRUE(after > 10);        /* it did run out, at more than one place */
}

TEST(an_order_that_there_was_no_memory_to_read_is_read_again)
{
    FakeCard card;
    EXPECT_TRUE(AppOrderStore(card).save(OLD));
    size_t after = 0;
    for (bool is_saved = false; !is_saved; after++) {
        AppOrderStore just_started(card);
        is_saved = arrange_with_little_memory(just_started, after);
        if (!is_saved) EXPECT_TRUE(just_started.ids() == OLD);
    }
    EXPECT_TRUE(after > 10);
}

/* The file has the new order then, and the person still sees the old one. */
TEST(arranging_writes_the_old_order_again_when_memory_ran_out_after_the_new_one_was_written)
{
    FakeCard card;
    AppOrderStore store(card);
    EXPECT_TRUE(store.save(OLD));
    card.has_no_memory_after_writing = true;
    EXPECT_FALSE(arrange(store));
    card.has_no_memory_after_writing = false;
    EXPECT_TRUE(store.ids() == OLD);
    EXPECT_TRUE(store.save(OLD));
    EXPECT_TRUE(saved_on(card) == OLD);
}

TEST(arranging_says_when_the_file_could_not_be_written)
{
    FakeCard card;
    AppOrderStore store(card);
    EXPECT_TRUE(store.save(OLD));
    card.is_full = true;
    EXPECT_FALSE(arrange(store));
    EXPECT_TRUE(store.ids() == NEW);        /* until the watch starts again */
    EXPECT_TRUE(saved_on(card) == OLD);
}
#endif
