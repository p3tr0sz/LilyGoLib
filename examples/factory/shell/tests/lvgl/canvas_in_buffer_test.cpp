#if defined(LVGL_HOST_TEST)
/**
 * @file  canvas_in_buffer_test.cpp
 * @brief With LVGL's own drawing: a canvas on a declared buffer can use it until the page is deleted.
 */
#include "nosy_app.h"

namespace {

constexpr int32_t SIDE = 64;
const AppBuffer PICTURE = { "picture", SIDE * SIDE * sizeof(uint16_t), MemoryKind::Large };

int s_white_pixels;         /* that were there when the canvas was deleted */

/* What LVGL itself may do with a picture until then. An app must not listen for this. */
void canvas_deleted_cb(lv_event_t *event)
{
    const uint16_t *pixels = static_cast<const uint16_t *>(lv_event_get_user_data(event));
    for (int32_t i = 0; i < SIDE * SIDE; i++) s_white_pixels += pixels[i] == 0xFFFF;
}

class CanvasApp final : public AppScreen {
public:
    explicit CanvasApp(const AppMemory &memory) : pixels_(memory.buffer(0)) {}
    ~CanvasApp() override { lv_canvas_fill_bg(canvas_, lv_color_white(), LV_OPA_COVER); }

    void build(lv_obj_t *root) override
    {
        canvas_ = lv_canvas_create(root);
        lv_canvas_set_buffer(canvas_, pixels_, SIDE, SIDE, LV_COLOR_FORMAT_RGB565);
        lv_obj_add_event_cb(canvas_, canvas_deleted_cb, LV_EVENT_DELETE, pixels_);
    }

private:
    void *const pixels_;
    lv_obj_t *canvas_ = nullptr;
};

AppInstance create_canvas_app(const AppContext &context)
{
    AppInstance instance;
    instance.screen = std::make_unique<CanvasApp>(context.memory);
    return instance;
}

}   // namespace

TEST(canvas_on_a_declared_buffer_is_deleted_before_the_buffer_is_freed)
{
    LvglStage stage;
    FakeHeap heap;
    AppHost host{ stage, heap, NO_APPS };
    AppDescription app = fixture_app("canvas");
    app.create = create_canvas_app;
    app.buffers = &PICTURE;
    app.buffer_count = 1;
    for (int opening = 0; opening < 3; opening++) {
        s_white_pixels = 0;
        EXPECT_TRUE(host.open(app));
        stage.screen.run(50);
        host.close();
        stage.screen.run(500);
        EXPECT_EQ(s_white_pixels, SIDE * SIDE);
        EXPECT_EQ(heap.held(), 0u);
    }
}
#endif /* LVGL_HOST_TEST */
