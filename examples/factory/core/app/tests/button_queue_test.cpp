#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  button_queue_test.cpp
 * @brief What comes out of the queue is what went in, each press by itself and in its order.
 */
#include "core/app/button_queue.h"
#include "tools/host_test.h"

#include <string>

namespace {

constexpr PressedButton CLICK = { AppButton::Boot, ButtonPress::Click }, LONG = { AppButton::Boot, ButtonPress::LongPress },
                        POWER = { AppButton::Power, ButtonPress::Click };

/* " B0 P2": the button, and the number of the kind of press. */
std::string taken_from(ButtonQueue &queue)
{
    std::string all;
    PressedButton pressed;
    while (queue.take(pressed)) {
        all += pressed.button == AppButton::Boot ? " B" : " P";
        all += std::to_string(static_cast<int>(pressed.press));
    }
    return all;
}

}   // namespace

TEST(button_queue_is_empty_at_first)
{
    ButtonQueue queue;
    EXPECT_EQ(taken_from(queue), "");
}

TEST(button_queue_keeps_two_fast_clicks_apart_and_the_order)
{
    ButtonQueue queue;
    for (const PressedButton &pressed : { CLICK, CLICK, POWER, LONG }) queue.add(pressed);
    EXPECT_EQ(taken_from(queue), " B0 B0 P0 B2");
    EXPECT_EQ(taken_from(queue), "");
}

TEST(button_queue_that_is_full_loses_the_newest_and_goes_on)
{
    ButtonQueue queue;
    queue.add(LONG);
    for (uint32_t i = 1; i < ButtonQueue::CAPACITY; i++) queue.add(CLICK);
    queue.add(POWER);
    const std::string taken = taken_from(queue);
    EXPECT_EQ(taken.size(), size_t(3 * ButtonQueue::CAPACITY));
    EXPECT_EQ(taken.substr(0, 3), " B2");
    EXPECT_EQ(taken.find('P'), std::string::npos);
    queue.add(POWER);
    EXPECT_EQ(taken_from(queue), " P0");
}

TEST(button_queue_forgets_what_is_in_it_and_nothing_later)
{
    ButtonQueue queue;
    for (int round = 0; round < 50; round++) {      /* many times around the ring */
        queue.add(CLICK);
        queue.add(CLICK);
        queue.forget();
        queue.add(LONG);
        EXPECT_EQ(taken_from(queue), " B2");
    }
}
#endif
