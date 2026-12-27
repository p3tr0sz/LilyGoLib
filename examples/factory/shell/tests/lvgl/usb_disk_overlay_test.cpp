#if defined(LVGL_HOST_TEST)
/**
 * @file  usb_disk_overlay_test.cpp
 * @brief USB Disk while a computer has the card: nothing on the watch can light the display then, so it stays lit.
 */
#include "lvgl_stage.h"

#include "services/display/display.h"
#include "shell/usb_disk_overlay.h"
#include "tools/host_test.h"

TEST(usb_disk_overlay_keeps_the_display_lit_until_the_computer_lets_go)
{
    LvglStage stage;
    EXPECT_TRUE(display_may_go_dark());
    lv_obj_t *overlay = create_usb_disk_overlay("SD Card");
    lv_indev_enable(stage.screen.finger.device, false);
    stage.screen.run(60 * 1000);
    EXPECT_FALSE(display_may_go_dark());
    lv_obj_delete(overlay);
    lv_indev_enable(stage.screen.finger.device, true);
    EXPECT_TRUE(display_may_go_dark());
}

TEST(usb_disk_overlay_covers_the_screen_and_names_what_the_computer_has)
{
    LvglStage stage;
    lv_obj_t *overlay = create_usb_disk_overlay("Internal Flash");
    lv_obj_update_layout(overlay);
    EXPECT_EQ(lv_obj_get_width(overlay), lv_display_get_horizontal_resolution(nullptr));
    EXPECT_EQ(lv_obj_get_height(overlay), lv_display_get_vertical_resolution(nullptr));
    EXPECT_STREQ(lv_label_get_text(lv_obj_get_child(overlay, 2)), "Internal Flash exposed");
    lv_obj_delete(overlay);
}
#endif /* LVGL_HOST_TEST */
