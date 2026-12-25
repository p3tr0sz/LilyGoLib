#if defined(LVGL_HOST_TEST)
/**
 * @file  lvgl_memory_test.cpp
 * @brief LVGL's memory in these tests runs out when a test says so, and is back afterwards.
 */
#include "lvgl_memory.h"
#include "scripted_screen.h"
#include "tools/host_test.h"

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
#endif /* LVGL_HOST_TEST */
