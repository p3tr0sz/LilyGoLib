#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  typed_buffer_test.cpp
 * @brief Host tests for the objects in a declared buffer: how much they declare, where they start, and that each is
 *        made and destroyed once.
 */
#include "tools/host_test.h"

#include "core/app/tests/fake_app_memory.h"
#include "core/app/typed_buffer.h"

#include <cstdint>

namespace {

/* Counts itself; the one with the number `throws_at` cannot be made. */
struct Counted {
    Counted()
    {
        if (made == throws_at) throw 7;
        made++;
        alive++;
    }
    ~Counted() { alive--; }

    static void start_again(int first_that_throws = -1)
    {
        made = alive = 0;
        throws_at = first_that_throws;
    }

    inline static int made, alive, throws_at;
    int value = 42;
};

struct alignas(16) Wide {
    char bytes[16];
};

constexpr TypedBuffer<Counted> THINGS = { 0, "things", 5, MemoryKind::Large };
constexpr TypedBuffer<uint8_t> BYTES = { 1, "bytes", 7, MemoryKind::Internal };
constexpr TypedBuffer<Wide> WIDE = { 2, "wide", 3, MemoryKind::Large };
constexpr auto BUFFERS = declared_buffers(THINGS, BYTES, WIDE);

template <typename T> bool is_aligned(const T *place)
{
    return reinterpret_cast<uintptr_t>(place) % alignof(T) == 0;
}

template <typename Make> bool has_no_room(Make make)
{
    try {
        make();
    } catch (const std::bad_alloc &) {
        return true;
    }
    return false;
}

}   // namespace

TEST(typed_buffer_declares_the_size_of_its_objects)
{
    EXPECT_EQ(BUFFERS.size(), 3u);
    EXPECT_STREQ(BUFFERS[0].name, "things");
    EXPECT_EQ(BUFFERS[0].bytes, 5 * sizeof(Counted));
    EXPECT_TRUE(BUFFERS[0].kind == MemoryKind::Large);
    EXPECT_EQ(BUFFERS[1].bytes, 7u);
    EXPECT_TRUE(BUFFERS[1].kind == MemoryKind::Internal);
    EXPECT_EQ(BUFFERS[2].bytes, 3 * sizeof(Wide) + 12);     /* a block may start 4 bytes past a multiple of 16 */
}

TEST(typed_buffer_that_is_not_at_its_place_is_refused)
{
    bool is_refused = false;
    try {
        declared_buffers(BYTES, THINGS);
    } catch (const BufferNotAtItsPlace &) {
        is_refused = true;
    }
    EXPECT_TRUE(is_refused);
}

TEST(typed_buffer_larger_than_any_memory_is_refused)
{
    const TypedBuffer<Counted> endless = { 0, "endless", SIZE_MAX / 2, MemoryKind::Large };
    EXPECT_TRUE(has_no_room([&] { endless.bytes(); }));
    TypedBuffer<Wide> at_the_edge = { 0, "edge", SIZE_MAX / sizeof(Wide), MemoryKind::Large };
    EXPECT_EQ(at_the_edge.bytes(), SIZE_MAX - 3);
    at_the_edge.count++;
    EXPECT_TRUE(has_no_room([&] { at_the_edge.bytes(); }));
}

TEST(buffer_objects_are_each_made_and_destroyed_once)
{
    const FakeAppMemory memory(BUFFERS);
    Counted::start_again();
    {
        BufferObjects<Counted> things(THINGS, memory);
        EXPECT_EQ(Counted::alive, 5);
        EXPECT_EQ(things.count(), 5u);
        EXPECT_TRUE(things.data() == memory.buffer(0));
        for (const Counted &thing : things) EXPECT_EQ(thing.value, 42);
        things[4].value = 1;
        EXPECT_EQ(std::as_const(things)[4].value, 1);
    }
    EXPECT_EQ(Counted::made, 5);
    EXPECT_EQ(Counted::alive, 0);
}

TEST(buffer_objects_without_a_constructor_start_at_zero)
{
    const FakeAppMemory memory(BUFFERS);
    memset(memory.buffer(1), 0xA5, 7);
    const BufferObjects<uint8_t> bytes(BYTES, memory);
    for (const uint8_t byte : bytes) EXPECT_EQ(byte, 0);
}

TEST(buffer_objects_are_destroyed_when_a_later_one_throws)
{
    const FakeAppMemory memory(BUFFERS);
    Counted::start_again(3);
    int thrown = 0;
    try {
        BufferObjects<Counted> things(THINGS, memory);
    } catch (int what) {
        thrown = what;
    }
    EXPECT_EQ(thrown, 7);
    EXPECT_EQ(Counted::made, 3);
    EXPECT_EQ(Counted::alive, 0);
}

TEST(buffer_objects_start_where_their_type_may_wherever_the_block_does)
{
    alignas(16) std::byte memory[WIDE.bytes() + 16];
    for (size_t offset = 0; offset < 16; offset += TypedBuffer<Wide>::BLOCK_ALIGNMENT) {
        BufferObjects<Wide> wide(memory + offset, WIDE.bytes(), WIDE.count);
        EXPECT_TRUE(is_aligned(wide.data()));
        EXPECT_TRUE(reinterpret_cast<std::byte *>(wide.end()) <= memory + offset + WIDE.bytes());
    }
}

TEST(buffer_objects_that_do_not_fit_are_refused_and_none_is_made)
{
    alignas(16) std::byte block[8 * sizeof(Counted)];
    Counted::start_again();
    EXPECT_TRUE(has_no_room([&] { BufferObjects<Counted> one_too_many(block, 2 * sizeof(Counted), 3); }));
    EXPECT_TRUE(has_no_room([&] { BufferObjects<Counted> one_byte_short(block, 3 * sizeof(Counted) - 1, 3); }));
    EXPECT_TRUE(has_no_room([&] { BufferObjects<Counted> misaligned(block + 1, 3 * sizeof(Counted), 3); }));
    EXPECT_TRUE(has_no_room([&] { BufferObjects<Counted> endless(block, sizeof(block), SIZE_MAX / 2); }));
    EXPECT_TRUE(has_no_room([&] { BufferObjects<Counted> nowhere(nullptr, sizeof(block), 1); }));
    EXPECT_EQ(Counted::made, 0);
    BufferObjects<Counted> exactly(block, 3 * sizeof(Counted), 3);
    EXPECT_EQ(Counted::alive, 3);
}

TEST(buffer_objects_of_a_buffer_the_app_does_not_have_are_refused)
{
    const FakeAppMemory nothing(nullptr, 0);
    EXPECT_TRUE(has_no_room([&] { BufferObjects<Counted> things(THINGS, nothing); }));
}

TEST(no_buffer_objects_need_no_block)
{
    Counted::start_again();
    BufferObjects<Counted> none(nullptr, 0, 0);
    EXPECT_EQ(none.count(), 0u);
    EXPECT_TRUE(none.data() == nullptr);
    EXPECT_TRUE(none.begin() == none.end());
    EXPECT_EQ(Counted::made, 0);
}

#endif /* LIFECYCLE_HOST_TEST */
