#if defined(LVGL_HOST_TEST)
/**
 * @file  slider_row_test.cpp
 * @brief ui_create_card_slider() on the watch: a value and a page to set it, with a slider that only holds the value.
 */
#include "level_on_page.h"
#include "tools/host_test.h"
#include "ui_kit/cards.h"

namespace {

int s_told = 0;

struct AppWithVolume : AppPage {
    lv_obj_t *row = ui_create_card_slider(ui_create_card(content, nullptr), nullptr, "Volume", 0, 100, 40,
                                          [](lv_event_t *) { s_told++; });
    lv_obj_t *slider = ui_row_control(row);

    AppWithVolume() { s_told = 0; }
    void tap_row()
    {
        lv_obj_send_event(row, LV_EVENT_CLICKED, nullptr);
        screen.run(SLIDE_MS);
    }
    bool shows(const char *text) { return find_text(row, text) != nullptr; }
};

}   // namespace

TEST(slider_row_shows_its_value_and_hides_its_slider)
{
    AppWithVolume app;
    EXPECT_TRUE(app.shows("Volume") && app.shows("40%") && app.shows(LV_SYMBOL_RIGHT));
    EXPECT_TRUE(lv_obj_has_flag(app.slider, LV_OBJ_FLAG_HIDDEN));
    EXPECT_EQ(lv_slider_get_value(app.slider), 40);
    EXPECT_EQ(lv_slider_get_max_value(app.slider), 100);
}

TEST(slider_row_passes_every_value_of_its_page_on)
{
    AppWithVolume app;
    app.tap_row();
    const LevelWidgets level(app);
    level.tap(level.plus);
    EXPECT_TRUE(s_told > 0 && lv_slider_get_value(app.slider) > 40);
    EXPECT_TRUE(app.shows((std::to_string(lv_slider_get_value(app.slider)) + "%").c_str()));
}

TEST(slider_row_opens_with_the_value_that_the_app_set)
{
    AppWithVolume app;
    lv_slider_set_value(app.slider, 70, LV_ANIM_OFF);
    app.tap_row();
    EXPECT_TRUE(app.shows("70%"));
    EXPECT_EQ(LevelWidgets(app).text(), "70%");
}

TEST(slider_row_that_is_disabled_opens_nothing)
{
    AppWithVolume app;
    lv_obj_add_state(app.slider, LV_STATE_DISABLED);
    app.tap_row();
    EXPECT_EQ(app.pages_over(), 0u);
}
#endif /* LVGL_HOST_TEST */
