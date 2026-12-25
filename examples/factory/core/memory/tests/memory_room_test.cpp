#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  memory_room_test.cpp
 * @brief Host tests for memory_has_room_for(): just enough, one byte short, nothing at all, and nothing kept.
 */
#include "tools/host_test.h"

#include "allocation_control.h"
#include "core/memory/memory_room.h"
#include "tools/lifecycle_test_platform.h"

#include <cstdint>

TEST(room_is_there_up_to_the_largest_block)
{
    test_platform_set_room(MemoryKind::kAny, 1000);
    EXPECT_TRUE(memory_has_room_for(MemoryKind::kAny, 1));
    EXPECT_TRUE(memory_has_room_for(MemoryKind::kAny, 1000));
    EXPECT_FALSE(memory_has_room_for(MemoryKind::kAny, 1001));
    test_platform_set_room(MemoryKind::kAny, SIZE_MAX);
}

TEST(room_of_one_kind_says_nothing_about_the_other)
{
    test_platform_set_room(MemoryKind::kPsram, 0);
    EXPECT_FALSE(memory_has_room_for(MemoryKind::kPsram, 100));
    EXPECT_TRUE(memory_has_room_for(MemoryKind::kAny, 100));
    test_platform_set_room(MemoryKind::kPsram, SIZE_MAX);
}

TEST(room_asked_for_with_nothing_left_is_a_no_and_not_a_restart)
{
    const NoMemory none;
    EXPECT_FALSE(memory_has_room_for(MemoryKind::kAny, 1));
    EXPECT_FALSE(memory_has_room_for(MemoryKind::kPsram, 1));
    EXPECT_FALSE(none.would_restart());
}

TEST(room_is_given_back)
{
    const PeakMemory peak;
    for (int i = 0; i < 100; i++) EXPECT_TRUE(memory_has_room_for(MemoryKind::kAny, 1000));
    EXPECT_TRUE(peak.so_far() >= 1000 && peak.so_far() < 2000);
}

#endif /* LIFECYCLE_HOST_TEST */
