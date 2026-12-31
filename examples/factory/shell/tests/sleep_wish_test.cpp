#if defined(LIFECYCLE_HOST_TEST)
#include "shell/sleep_wish.h"

#include "tools/host_test.h"

TEST(sleep_is_wished_once_for_a_click)
{
    SleepWish wish;
    EXPECT_FALSE(wish.take());
    wish.button_was_clicked(5);
    EXPECT_TRUE(wish.take());
    EXPECT_FALSE(wish.take());
}

TEST(sleep_is_not_wished_by_the_click_that_lit_the_display)
{
    SleepWish wish;
    wish.display_was_lit(100);
    wish.button_was_clicked(1099);
    EXPECT_FALSE(wish.take());
    wish.button_was_clicked(1100);
    EXPECT_TRUE(wish.take());
}

TEST(sleep_wish_works_when_the_milliseconds_begin_again)
{
    SleepWish wish;
    wish.display_was_lit(UINT32_MAX - 10);
    wish.button_was_clicked(500);
    EXPECT_FALSE(wish.take());
    wish.button_was_clicked(2000);
    EXPECT_TRUE(wish.take());
}

/* The milliseconds come round to the same number after 50 days. */
TEST(sleep_wish_forgets_an_old_light)
{
    SleepWish wish;
    wish.display_was_lit(100);
    wish.button_was_clicked(5000);
    EXPECT_TRUE(wish.take());
    wish.button_was_clicked(200);
    EXPECT_TRUE(wish.take());
}
#endif
