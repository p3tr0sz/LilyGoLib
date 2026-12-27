#if defined(LVGL_HOST_TEST)
/**
 * @file  app_closing_event_test.cpp
 * @brief When the page of an app hears that the app closes: page_slide.h promises that by then nothing on it has the focus
 *        or a finger, so a value that these two change is the last one.
 */
#include "app_page.h"
#include "tools/host_test.h"
#include "ui_kit/page_slide.h"

#include <string>

static void write_down(lv_event_t *event)
{
    const lv_event_code_t code = lv_event_get_code(event);
    *static_cast<std::string *>(lv_event_get_user_data(event)) += code == LV_EVENT_DEFOCUSED ? " focus"
                                                                  : code == LV_EVENT_INDEV_RESET ? " finger" : " closing";
}

TEST(app_page_hears_of_the_closing_after_its_widgets_lost_the_focus_and_the_finger)
{
    AppPage app;
    std::string order;
    lv_group_focus_obj(app.button);
    lv_area_t area;
    lv_obj_get_coords(app.button, &area);
    lv_obj_add_flag(app.other_button, LV_OBJ_FLAG_HIDDEN);
    app.screen.press(app.screen.finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
    lv_obj_add_event_cb(app.button, write_down, LV_EVENT_DEFOCUSED, &order);
    lv_obj_add_event_cb(app.button, write_down, LV_EVENT_INDEV_RESET, &order);
    lv_obj_add_event_cb(app.page(), write_down, ui_app_closing_event(), &order);
    app.close([&] { EXPECT_EQ(order, " focus finger closing"); });
    EXPECT_EQ(order, " focus finger closing");
    app.screen.lift(app.screen.finger);
}
#endif /* LVGL_HOST_TEST */
