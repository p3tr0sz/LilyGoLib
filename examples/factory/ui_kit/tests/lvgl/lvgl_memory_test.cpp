#if defined(LVGL_HOST_TEST)
/**
 * @file  lvgl_memory_test.cpp
 * @brief LVGL's memory in these tests runs out when a test says so, and is back afterwards.
 */
#include "lvgl_memory.h"
#include "scripted_screen.h"
#include "tools/host_test.h"

#include <initializer_list>

TEST(lvgl_gets_no_new_memory_during_a_shortage)
{
    ScriptedScreen::get();
    void *kept = lv_malloc(100);
    {
        LvglShortage shortage;
        EXPECT_TRUE(lv_malloc(8) == nullptr);
        EXPECT_TRUE(lv_realloc(kept, 100000) == nullptr);
        EXPECT_EQ(shortage.refused(), 2);
        kept = lv_realloc(kept, 50);
        EXPECT_TRUE(kept != nullptr);
        EXPECT_EQ(shortage.refused(), 2);
    }
    void *again = lv_malloc(8);
    EXPECT_TRUE(again != nullptr);
    lv_free(again);
    lv_free(kept);
}

TEST(lvgl_gets_what_is_allowed_during_a_shortage_and_no_more)
{
    ScriptedScreen::get();
    LvglShortage shortage;
    shortage.allow(100);
    void *first = lv_malloc(60);
    EXPECT_TRUE(first != nullptr);
    EXPECT_TRUE(lv_malloc(41) == nullptr);
    void *second = lv_malloc(40);
    EXPECT_TRUE(second != nullptr);
    lv_free(second);
    first = lv_realloc(first, 20);
    EXPECT_TRUE(lv_realloc(first, 81) == nullptr);      /* both are there while it is copied */
    first = lv_realloc(first, 80);
    EXPECT_TRUE(first != nullptr);
    EXPECT_EQ(shortage.refused(), 2);
    EXPECT_EQ(shortage.most_held(), 100u);
    lv_free(first);
}

TEST(lvgl_is_refused_one_block_like_another_and_only_that)
{
    ScriptedScreen::get();
    void *like = lv_malloc(48);
    LvglShortage shortage;
    shortage.allow(1024);
    shortage.refuse_one_like(like, 1);
    void *other_size = lv_malloc(40), *first = lv_malloc(48);
    EXPECT_TRUE(other_size && first);
    EXPECT_TRUE(lv_malloc(48) == nullptr);
    void *next = lv_malloc(48);
    EXPECT_TRUE(next != nullptr);
    EXPECT_EQ(shortage.refused(), 1);
    for (void *block : { like, other_size, first, next }) lv_free(block);
}

TEST(lvgl_blocks_are_counted)
{
    ScriptedScreen::get();
    const size_t before = lvgl_blocks();
    void *block = lv_malloc(10);
    block = lv_realloc(block, 1000);
    block = lv_realloc(block, 20);
    void *other = lv_realloc(nullptr, 8);
    EXPECT_EQ(lvgl_blocks(), before + 2);
    {
        LvglShortage shortage;
        EXPECT_TRUE(lv_malloc(8) == nullptr);
        EXPECT_TRUE(lv_realloc(block, 1000) == nullptr);
    }
    EXPECT_EQ(lvgl_blocks(), before + 2);
    lv_free(block);
    lv_free(other);
    lv_free(nullptr);
    EXPECT_EQ(lvgl_blocks(), before);
}
#endif /* LVGL_HOST_TEST */
