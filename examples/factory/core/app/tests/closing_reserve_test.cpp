#if defined(LIFECYCLE_HOST_TEST)
#include "core/app/closing_reserve.h"

#include "fake_heap.h"

#include <vector>

namespace {

struct Kept {
    Kept()
    {
        heap.on_event = [this](const std::string &event) { events.push_back(event); };
    }

    std::vector<std::string> events;
    FakeHeap heap;
    ClosingReserve reserve{ heap };
};

const std::string SIZE = std::to_string(ClosingReserve::BYTES) + " large";

}   // namespace

TEST(closing_reserve_is_taken_once_and_freed_once)
{
    Kept kept;
    kept.reserve.release();
    EXPECT_TRUE(kept.reserve.take());
    EXPECT_TRUE(kept.reserve.take());
    kept.reserve.release();
    kept.reserve.release();
    const std::vector<std::string> once = { "took " + SIZE, "freed " + SIZE };
    EXPECT_TRUE(kept.events == once);
}

TEST(closing_reserve_that_does_not_fit_can_be_taken_later)
{
    Kept kept;
    kept.heap.large_blocks = 0;
    EXPECT_FALSE(kept.reserve.take());
    kept.reserve.release();
    kept.heap.large_blocks = 1;
    EXPECT_TRUE(kept.reserve.take());
    EXPECT_EQ(kept.heap.held(), 1u);
}

/* The heap fails the test when a block never comes back. */
TEST(closing_reserve_goes_with_its_owner)
{
    FakeHeap heap;
    {
        ClosingReserve reserve(heap);
        reserve.take();
        EXPECT_EQ(heap.held(), 1u);
    }
    EXPECT_EQ(heap.held(), 0u);
}
#endif
