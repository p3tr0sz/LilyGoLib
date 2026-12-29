#if defined(LVGL_HOST_TEST)
/**
 * @file  drawn_picture_test.cpp
 * @brief What LVGL sends to the display, point by point: every picture, without its words.
 */
#include "apps/display-test/tests/expected_picture.h"
#include "open_display_test.h"
#include "tools/host_test.h"

#include <vector>

using namespace display_test;

namespace {

/* What the display would show, in its 16 bits. */
class DisplayMemory {
public:
    DisplayMemory()
    {
        lv_display_t *const display = lv_display_get_default();
        width_ = lv_display_get_horizontal_resolution(display);
        points().assign(static_cast<size_t>(width_) * lv_display_get_vertical_resolution(display), 0x1234);
        lv_display_set_flush_cb(display, [](lv_display_t *d, const lv_area_t *area, uint8_t *pixels) {
            const uint32_t stride = lv_draw_buf_width_to_stride(lv_area_get_width(area), lv_display_get_color_format(d));
            for (int32_t y = area->y1; y <= area->y2; y++, pixels += stride) {
                const uint16_t *const line = reinterpret_cast<const uint16_t *>(pixels);
                for (int32_t x = area->x1; x <= area->x2; x++) points()[y * width_ + x] = line[x - area->x1];
            }
            lv_display_flush_ready(d);
        });
        lv_obj_invalidate(lv_screen_active());
    }
    ~DisplayMemory()
    {
        lv_display_set_flush_cb(lv_display_get_default(), [](lv_display_t *d, const lv_area_t *, uint8_t *) { lv_display_flush_ready(d); });
    }

    uint16_t at(int x, int y) const { return points()[y * width_ + x]; }

private:
    static std::vector<uint16_t> &points()
    {
        static std::vector<uint16_t> points;
        return points;
    }
    static inline int32_t width_ = 0;
};

bool shows(const DisplayMemory &display, int pattern, PictureSize size)
{
    for (int y = 0; y < size.height; y++) {
        for (int x = 0; x < size.width; x++) {
            if (display.at(x, y) == lv_color_to_u16(lv_color_hex(expected_color(pattern, size, x, y)))) continue;
            printf("       %s, %d x %d: another color at %d,%d\n", pattern_at(pattern).name, size.width, size.height, x, y);
            return false;
        }
    }
    return true;
}

template <typename Open> void expect_every_picture(void (*hide_words)(Open &open))
{
    Open open;
    const DisplayMemory display;
    const PictureSize size = { lv_obj_get_width(open.content), lv_obj_get_height(open.content) };
    for (int pattern = 0; pattern < PATTERN_COUNT; pattern++) {
        hide_words(open);
        EXPECT_EQ(open.words(), "");
        EXPECT_TRUE(shows(display, pattern, size));
        open.press_button(ButtonPress::Click);
    }
}

struct OpenOnItsSide : private MadeFor<Board::UltraOnItsSide>, public OpenCaption {};

}   // namespace

TEST(display_test_draws_every_picture_on_the_watch)
{
    expect_every_picture<OpenCaption>([](OpenCaption &open) { open.run(2100); });
    expect_every_picture<OpenOnItsSide>([](OpenOnItsSide &open) { open.run(2100); });
}

TEST(display_test_draws_every_picture_on_the_other_boards)
{
    const auto hide = [](auto &open) {
        if (!open.words().empty()) open.press_key('h');
        open.run(50);
    };
    expect_every_picture<OpenPanel<Board::S3>>(hide);
    expect_every_picture<OpenPanel<Board::Pager>>(hide);
}
#endif /* LVGL_HOST_TEST */
