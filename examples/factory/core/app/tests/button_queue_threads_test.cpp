#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  button_queue_threads_test.cpp
 * @brief The board presses while the UI thread takes; also under the thread sanitizer, which the queues are on the heap for:
 *        it does not see what is wrong with one on the stack.
 */
#include "core/app/button_queue.h"
#include "tools/host_test.h"

#include <memory>
#include <thread>

TEST(button_queue_gives_every_press_once_while_another_thread_adds)
{
    constexpr int PRESSES = 30000;
    const auto queue = std::make_unique<ButtonQueue>();
    std::atomic<int> taken{ 0 };
    std::thread board([&] {
        for (int i = 0; i < PRESSES; i++) {
            while (i - taken.load() >= static_cast<int>(ButtonQueue::CAPACITY)) std::this_thread::yield();
            queue->add({ i % 2 ? AppButton::Power : AppButton::Boot, static_cast<ButtonPress>(i % 3) });
        }
    });
    int wrong = 0;
    PressedButton pressed;
    while (taken.load() < PRESSES) {
        if (!queue->take(pressed)) {
            std::this_thread::yield();
            continue;
        }
        const int i = taken.load();
        if (pressed.button != (i % 2 ? AppButton::Power : AppButton::Boot) || static_cast<int>(pressed.press) != i % 3) wrong++;
        taken.store(i + 1);
    }
    board.join();
    EXPECT_EQ(wrong, 0);
    EXPECT_FALSE(queue->take(pressed));
}

TEST(button_queue_can_be_emptied_while_another_thread_adds)
{
    const auto queue = std::make_unique<ButtonQueue>();
    std::atomic<bool> is_over{ false };
    std::thread board([&] {
        for (int i = 0; i < 30000; i++) queue->add({ AppButton::Boot, ButtonPress::Click });
        is_over = true;
    });
    int wrong = 0;
    PressedButton pressed{};
    while (!is_over) {
        queue->forget();
        if (queue->take(pressed) && (pressed.button != AppButton::Boot || pressed.press != ButtonPress::Click)) wrong++;
    }
    board.join();
    EXPECT_EQ(wrong, 0);
    queue->forget();
    EXPECT_FALSE(queue->take(pressed));
}
#endif
