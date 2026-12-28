#if defined(LVGL_HOST_TEST)
#include "ui_kit/tests/lvgl/scripted_screen.h"

#include "ui_kit/tests/lvgl/board_of_test.h"

static const int32_t WIDTH = 410, HEIGHT = 502;     /* T-Watch Ultra */
static const uint32_t STEP_MS = 5;

uint32_t ScriptedScreen::now_ms_ = 1000;

ScriptedScreen &ScriptedScreen::get()
{
    static ScriptedScreen screen;
    return screen;
}

ScriptedScreen::ScriptedScreen()
{
    static uint8_t buffer[WIDTH * 40 * 4];
    lv_init();
    lv_tick_set_cb([]() -> uint32_t { return now_ms_; });
    lv_display_t *display = lv_display_create(WIDTH, HEIGHT);
    lv_display_set_buffers(display, buffer, nullptr, sizeof(buffer), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, [](lv_display_t *d, const lv_area_t *, uint8_t *) { lv_display_flush_ready(d); });
    start_board_of_test();
    group = lv_group_create();
    add_input(finger, LV_INDEV_TYPE_POINTER);
    add_input(encoder, LV_INDEV_TYPE_ENCODER);
    add_input(keyboard, LV_INDEV_TYPE_KEYPAD);
    run(100);
}

void ScriptedScreen::add_input(ScriptedInput &input, lv_indev_type_t type)
{
    input.device = lv_indev_create();
    lv_indev_set_type(input.device, type);
    lv_indev_set_user_data(input.device, &input);
    lv_indev_set_read_cb(input.device, [](lv_indev_t *device, lv_indev_data_t *data) {
        ScriptedInput *from = static_cast<ScriptedInput *>(lv_indev_get_user_data(device));
        data->point = from->point;
        data->key = LV_KEY_ENTER;
        data->state = from->down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
        data->enc_diff = from->turned;
        from->turned = 0;
    });
    if (type != LV_INDEV_TYPE_POINTER) lv_indev_set_group(input.device, group);
}

void ScriptedScreen::run(uint32_t ms)
{
    for (uint32_t done = 0; done < ms; done += STEP_MS) {
        now_ms_ += STEP_MS;
        lv_timer_handler();
    }
}

void ScriptedScreen::press(ScriptedInput &input, int32_t x, int32_t y)
{
    input.point = { x, y };
    input.down = true;
    run(20);                                        /* LVGL reads its input every 16 ms */
}

void ScriptedScreen::slide(ScriptedInput &input, int32_t dx, int32_t dy, uint32_t ms)
{
    const lv_point_t from = input.point;
    const int32_t steps = static_cast<int32_t>(ms / 10);
    for (int32_t i = 1; i <= steps; i++) {
        input.point = { from.x + dx * i / steps, from.y + dy * i / steps };
        run(10);
    }
}

void ScriptedScreen::lift(ScriptedInput &input)
{
    input.down = false;
    run(60);
}

#endif /* LVGL_HOST_TEST */
