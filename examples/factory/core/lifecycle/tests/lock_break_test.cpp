#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lock_break_test.cpp
 * @brief Host tests for LockBreak, on the board lock of the simulator.
 */
#include "tools/host_test.h"

#include "core/lifecycle/lock_break.h"
#include "services/board/board_lock.h"

#include <signal.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

namespace {

void take(int times)
{
    for (int i = 0; i < times; i++) board_lock_take();
}

/* Gives the lock back as often as this thread holds it. */
int times_held()
{
    int times = 0;
    while (board_lock.give()) times++;
    return times;
}

/* Hangs when the lock is not free. */
void another_thread_uses_the_lock()
{
    std::thread([] {
        board_lock_take();
        board_lock_give();
    }).join();
}

bool ends_the_program(void (*run)())
{
    fflush(stdout);
    const pid_t child = fork();
    if (child == 0) {
        signal(SIGABRT, SIG_DFL);
        close(STDERR_FILENO);               /* the message of assert() */
        run();
        _exit(0);
    }
    int status = 0;
    waitpid(child, &status, 0);
    return WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT;
}

}  // namespace

TEST(lock_is_free_during_a_break_and_held_as_often_as_before_after_it)
{
    for (const int times : { 1, 3 }) {
        take(times);
        {
            const LockBreak unlocked(board_lock);
            another_thread_uses_the_lock();
        }
        EXPECT_EQ(times_held(), times);
    }
}

struct WaitFailed {};

TEST(lock_is_held_again_when_the_wait_throws)
{
    take(2);
    bool was_caught = false;
    try {
        const LockBreak unlocked(board_lock);
        another_thread_uses_the_lock();
        throw WaitFailed{};
    } catch (const WaitFailed &) {
        was_caught = true;
    }
    EXPECT_TRUE(was_caught);
    EXPECT_EQ(times_held(), 2);
}

/* Whatever runs during a break may take the lock for itself and wait in turn. */
TEST(break_inside_another_break_gives_back_only_what_was_taken_since)
{
    take(3);
    {
        const LockBreak outer(board_lock);
        take(2);
        {
            const LockBreak inner(board_lock);
            another_thread_uses_the_lock();
        }
        EXPECT_EQ(times_held(), 2);
        another_thread_uses_the_lock();
    }
    EXPECT_EQ(times_held(), 3);
}

TEST(break_inside_another_break_without_taking_the_lock_again_ends_the_program)
{
    EXPECT_TRUE(ends_the_program([] {
        board_lock_take();
        const LockBreak outer(board_lock);
        const LockBreak inner(board_lock);
    }));
}

TEST(break_of_a_lock_the_thread_does_not_hold_ends_the_program)
{
    EXPECT_TRUE(ends_the_program([] { const LockBreak unlocked(board_lock); }));
}

TEST(break_if_held_gives_back_what_the_thread_holds_and_nothing_otherwise)
{
    {
        const LockBreakIfHeld nothing_to_give(board_lock);
        EXPECT_FALSE(nothing_to_give.was_held());
        another_thread_uses_the_lock();
    }
    EXPECT_EQ(times_held(), 0);
    take(2);
    {
        const LockBreakIfHeld unlocked(board_lock);
        EXPECT_TRUE(unlocked.was_held());
        another_thread_uses_the_lock();
        const LockBreakIfHeld inside(board_lock);
        EXPECT_FALSE(inside.was_held());
    }
    EXPECT_EQ(times_held(), 2);
}

TEST(break_of_a_lock_another_thread_holds_ends_the_program)
{
    EXPECT_TRUE(ends_the_program([] {
        std::thread(board_lock_take).join();
        const LockBreak unlocked(board_lock);
    }));
}

#endif /* LIFECYCLE_HOST_TEST */
