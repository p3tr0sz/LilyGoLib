#if defined(LIFECYCLE_HOST_TEST)
#include "core/app/app_buffers.h"
#include "core/memory/tests/allocation_control.h"
#include "fake_heap.h"

#include <type_traits>
#include <vector>

namespace {

const AppBuffer THREE[] = {
    { "readings", 100, MemoryKind::Internal },
    { "picture", 5000, MemoryKind::Large },
    { "filter", 1, MemoryKind::Internal },
};

typedef std::vector<std::string> Events;

struct Desk {
    Desk()
    {
        heap.on_event = [this](const std::string &event) { events.push_back(event); };
    }

    Events events;
    FakeHeap heap;
    AppBuffers buffers{ heap };
};

bool is_zeroed(const void *block, size_t bytes)
{
    const char *const at = static_cast<const char *>(block);
    for (size_t i = 0; i < bytes; i++) {
        if (at[i] != 0) return false;
    }
    return true;
}

}   // namespace

TEST(app_buffers_of_an_app_without_any)
{
    Desk desk;
    EXPECT_TRUE(desk.buffers.allocate(nullptr, 0) == nullptr);
    EXPECT_TRUE(desk.buffers.buffer(0) == nullptr);
    desk.buffers.free_all();
    EXPECT_TRUE(desk.events.empty());
}

TEST(app_buffers_come_in_the_declared_order_size_and_kind)
{
    Desk desk;
    EXPECT_TRUE(desk.buffers.allocate(THREE, 3) == nullptr);
    EXPECT_TRUE(desk.events == (Events{ "took 100 internal", "took 5000 large", "took 1 internal" }));
    for (size_t i = 0; i < 3; i++) {
        EXPECT_TRUE(desk.buffers.buffer(i) != nullptr);
        memset(desk.buffers.buffer(i), 1, THREE[i].bytes);      /* as large as declared, says the sanitizer */
    }
    EXPECT_TRUE(is_zeroed(desk.buffers.buffer(0), 1) == false);
}

TEST(app_buffers_past_the_last_one_are_null)
{
    Desk desk;
    desk.buffers.allocate(THREE, 3);
    EXPECT_TRUE(desk.buffers.buffer(3) == nullptr);
    EXPECT_TRUE(desk.buffers.buffer(AppBuffers::MOST) == nullptr);
    EXPECT_TRUE(desk.buffers.buffer(SIZE_MAX) == nullptr);
}

TEST(app_buffers_are_zeroed_every_time)
{
    Desk desk;
    for (int opening = 0; opening < 2; opening++) {
        desk.buffers.allocate(THREE, 3);
        for (size_t i = 0; i < 3; i++) {
            EXPECT_TRUE(is_zeroed(desk.buffers.buffer(i), THREE[i].bytes));
            memset(desk.buffers.buffer(i), 0xFF, THREE[i].bytes);
        }
        desk.buffers.free_all();
    }
}

TEST(app_buffers_the_last_one_that_does_not_fit_is_named_and_none_is_kept)
{
    Desk desk;
    desk.heap.internal_blocks = 1;
    EXPECT_TRUE(desk.buffers.allocate(THREE, 3) == &THREE[2]);
    EXPECT_EQ(desk.heap.held(), 0u);
    EXPECT_TRUE(desk.buffers.buffer(0) == nullptr);
    EXPECT_TRUE(desk.events == (Events{ "took 100 internal", "took 5000 large", "no room for 1 internal",
                                        "freed 5000 large", "freed 100 internal" }));
    desk.heap.internal_blocks = 2;
    EXPECT_TRUE(desk.buffers.allocate(THREE, 3) == nullptr);
}

TEST(app_buffers_a_large_one_never_comes_from_internal_ram)
{
    Desk desk;
    desk.heap.large_blocks = 0;
    EXPECT_TRUE(desk.buffers.allocate(THREE, 3) == &THREE[1]);
    EXPECT_TRUE(desk.events == (Events{ "took 100 internal", "no room for 5000 large", "freed 100 internal" }));
}

TEST(app_buffers_are_freed_once_the_last_one_first)
{
    Desk desk;
    desk.buffers.allocate(THREE, 3);
    desk.events.clear();
    desk.buffers.free_all();
    desk.buffers.free_all();
    EXPECT_TRUE(desk.events == (Events{ "freed 1 internal", "freed 5000 large", "freed 100 internal" }));
    EXPECT_TRUE(desk.buffers.buffer(0) == nullptr);
}

TEST(app_buffers_allocated_again_without_freeing_free_the_old_ones)
{
    Desk desk;
    desk.buffers.allocate(THREE, 3);
    EXPECT_TRUE(desk.buffers.allocate(THREE, 1) == nullptr);
    EXPECT_EQ(desk.heap.held(), 1u);
    EXPECT_TRUE(desk.buffers.buffer(1) == nullptr);
}

TEST(app_buffers_still_held_are_freed_with_their_owner)
{
    FakeHeap heap;
    {
        AppBuffers buffers(heap);
        buffers.allocate(THREE, 3);
        EXPECT_EQ(heap.held(), 3u);
    }
    EXPECT_EQ(heap.held(), 0u);
}

TEST(app_buffers_as_many_as_one_app_may_have_and_one_more)
{
    Desk desk;
    const std::vector<AppBuffer> many(AppBuffers::MOST + 1, THREE[0]);
    EXPECT_TRUE(desk.buffers.allocate(many.data(), AppBuffers::MOST) == nullptr);
    EXPECT_TRUE(desk.buffers.buffer(AppBuffers::MOST - 1) != nullptr);
    EXPECT_TRUE(desk.buffers.buffer(AppBuffers::MOST) == nullptr);
    EXPECT_TRUE(desk.buffers.allocate(many.data(), AppBuffers::MOST + 1) == &many[AppBuffers::MOST]);
    EXPECT_EQ(desk.heap.held(), 0u);
}

TEST(app_buffers_without_a_size_is_refused_and_not_asked_for)
{
    Desk desk;
    const AppBuffer nothing = { "nothing", 0, MemoryKind::Large };
    EXPECT_TRUE(desk.buffers.allocate(&nothing, 1) == &nothing);
    EXPECT_TRUE(desk.events.empty());
}

/* An exception that finds no memory restarts the watch. */
TEST(app_buffers_without_any_memory_left_are_refused_without_an_exception)
{
    struct EmptyHeap final : AppHeap {
        internal_ram_t internal_ram() override { return {}; }
        bool has_large(size_t) override { return false; }
        void *take(size_t bytes, MemoryKind) override { return operator new(bytes, std::nothrow); }
        void give_back(void *block) override { operator delete(block); }
    } heap;
    AppBuffers buffers(heap);
    for (size_t left = 0; left < 3; left++) {
        const NoMemory no_memory(left);
        EXPECT_TRUE(buffers.allocate(THREE, 3) == &THREE[left]);
        EXPECT_FALSE(no_memory.would_restart());
    }
}

static_assert(!std::is_copy_constructible<AppBuffers>::value, "a copy would free the same blocks again");
#endif
