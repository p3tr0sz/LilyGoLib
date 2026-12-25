#if defined(LIFECYCLE_HOST_TEST)
#include "core/app/open_app_memory.h"

#include "app_fixture.h"
#include "core/app/memory_declaration.h"
#include "fake_heap.h"

#include <vector>

namespace {

const size_t KB = 1024;
const AppBuffer PICTURE = { "picture", 150 * KB, MemoryKind::Large };

AppDescription app_that_needs(size_t min_free, size_t min_largest)
{
    AppDescription app = fixture_app("sample");
    app.buffers = &PICTURE;
    app.buffer_count = 1;
    app.min_free_internal = min_free;
    app.min_largest_internal = min_largest;
    return app;
}

const char *const NONE = "";        /* the app may open */

void expect_refusal(FakeHeap &heap, const AppDescription &app, const char *text)
{
    OpenAppMemory memory(heap);
    MemoryRefusal refusal = {};
    const bool may_open = memory.take(app, refusal);
    EXPECT_STREQ(refusal.text, text);
    EXPECT_EQ(may_open, text[0] == '\0');
    EXPECT_EQ(heap.held(), may_open ? app.buffer_count + 1 : 0u);       /* and the reserve */
}

void expect_refusal(internal_ram_t ram, const AppDescription &app, const char *text)
{
    FakeHeap heap;
    heap.ram = ram;
    expect_refusal(heap, app, text);
}

}   // namespace

TEST(app_memory_free_ram_just_enough_and_one_byte_short)
{
    expect_refusal({ 40 * KB, 0 }, app_that_needs(40 * KB, 0), NONE);
    expect_refusal({ 40 * KB - 1, 0 }, app_that_needs(40 * KB, 0), "Not enough memory (39 KB free, 40 KB needed).");
}

TEST(app_memory_largest_piece_just_enough_and_one_byte_short)
{
    expect_refusal({ 100 * KB, 20 * KB }, app_that_needs(0, 20 * KB), NONE);
    expect_refusal({ 100 * KB, 20 * KB - 1 }, app_that_needs(0, 20 * KB),
                   "Not enough memory in one piece (19 KB free, 20 KB needed).");
}

TEST(app_memory_both_too_little_says_how_much_is_free)
{
    expect_refusal({ 10 * KB, 5 * KB }, app_that_needs(40 * KB, 20 * KB),
                   "Not enough memory (10 KB free, 40 KB needed).");
}

TEST(app_memory_never_shows_the_same_number_for_free_and_needed)
{
    expect_refusal({ 40 * KB + 100, 0 }, app_that_needs(40 * KB + 200, 0),
                   "Not enough memory (40 KB free, 41 KB needed).");
}

TEST(app_memory_need_of_0_is_not_checked)
{
    FakeHeap heap;
    heap.ram = { 0, 0 };
    expect_refusal(heap, app_that_needs(0, 0), NONE);
    EXPECT_EQ(heap.looks, 0);
}

TEST(app_memory_takes_no_buffer_when_the_need_is_not_met)
{
    FakeHeap heap;
    int events = 0;
    heap.on_event = [&](const std::string &) { events++; };
    heap.ram = { 10 * KB, 10 * KB };
    expect_refusal(heap, app_that_needs(40 * KB, 0), "Not enough memory (10 KB free, 40 KB needed).");
    EXPECT_EQ(events, 0);
}

TEST(app_memory_names_the_buffer_that_does_not_fit)
{
    FakeHeap heap;
    heap.large_blocks = 1;
    expect_refusal(heap, app_that_needs(0, 0), "Not enough memory for the picture (150 KB needed).");
}

TEST(app_memory_without_room_for_the_reserve_or_the_page)
{
    FakeHeap heap;
    heap.large_blocks = 0;
    expect_refusal(heap, fixture_app("sample"), "Not enough memory to open it safely (64 KB needed).");
    heap.large_blocks = SIZE_MAX;
    heap.largest_large = OpenAppMemory::ROOM_FOR_PAGE - 1;
    expect_refusal(heap, fixture_app("sample"), "Not enough memory for its screen (64 KB needed).");
    heap.largest_large++;
    expect_refusal(heap, fixture_app("sample"), NONE);
}

TEST(app_memory_page_is_asked_about_once_every_buffer_is_taken)
{
    struct Heap final : AppHeap {
        internal_ram_t internal_ram() override { return {}; }
        bool has_large(size_t) override
        {
            taken_before = heap.held();
            return true;
        }
        void *take(size_t bytes, MemoryKind kind) override { return heap.take(bytes, kind); }
        void give_back(void *block) override { heap.give_back(block); }

        FakeHeap heap;
        size_t taken_before = 0;
    } heap;
    OpenAppMemory memory(heap);
    MemoryRefusal refusal = {};
    EXPECT_TRUE(memory.take(app_that_needs(0, 0), refusal));
    EXPECT_EQ(heap.taken_before, 2u);
}

TEST(app_memory_reserve_goes_first_and_the_buffers_stay)
{
    FakeHeap heap;
    OpenAppMemory memory(heap);
    MemoryRefusal refusal = {};
    EXPECT_TRUE(memory.take(app_that_needs(0, 0), refusal));
    memory.free_reserve();
    EXPECT_EQ(heap.held(), 1u);
    EXPECT_TRUE(memory.buffers().buffer(0) != nullptr);
    memory.keep_reserve();
    EXPECT_EQ(heap.held(), 2u);
}

TEST(app_memory_refusal_with_the_longest_name_and_number_is_whole)
{
    const std::string name(LONGEST_BUFFER_NAME, 'n');
    const AppBuffer largest = { name.c_str(), 8192 * KB, MemoryKind::Large };
    AppDescription app = fixture_app("sample");
    app.buffers = &largest;
    app.buffer_count = 1;
    FakeHeap heap;
    heap.large_blocks = 1;
    expect_refusal(heap, app, ("Not enough memory for the " + name + " (8192 KB needed).").c_str());
}

TEST(app_memory_app_with_a_mistake_does_not_open_and_says_so)
{
    FakeHeap heap;
    AppDescription app = app_that_needs(0, 0);
    app.frame = AppFrame::OldApp;
    expect_refusal(heap, app, "This app has a fault: an old app cannot have buffers.");
    app = app_that_needs(20 * KB, 40 * KB);
    expect_refusal(heap, app, "This app has a fault: it needs more in one piece than in all.");
}

TEST(app_memory_is_given_back_once_and_taken_again)
{
    FakeHeap heap;
    OpenAppMemory memory(heap);
    MemoryRefusal refusal = {};
    for (int opening = 0; opening < 3; opening++) {
        EXPECT_TRUE(memory.take(app_that_needs(40 * KB, 20 * KB), refusal));
        EXPECT_TRUE(memory.buffers().buffer(0) != nullptr);
        EXPECT_TRUE(memory.buffers().buffer(1) == nullptr);
        memory.give_back();
        memory.give_back();
        EXPECT_EQ(heap.held(), 0u);
        EXPECT_TRUE(memory.buffers().buffer(0) == nullptr);
    }
}

TEST(app_memory_refused_once_is_there_for_the_next_opening)
{
    FakeHeap heap;
    heap.large_blocks = 1;
    expect_refusal(heap, app_that_needs(0, 0), "Not enough memory for the picture (150 KB needed).");
    heap.large_blocks = 2;
    expect_refusal(heap, app_that_needs(0, 0), NONE);
}
#endif
