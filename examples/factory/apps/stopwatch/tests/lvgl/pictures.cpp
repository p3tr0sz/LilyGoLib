#if defined(LVGL_HOST_TEST)
/* Stand-ins for the pictures of src/img_watch_icons.c: a test asks only which one is shown. */
#include "ui_kit/round_button.h"

static const uint8_t ONE_PIXEL[] = { 0xFF };

static constexpr lv_image_dsc_t one_pixel()
{
    lv_image_dsc_t picture = {};
    picture.header.magic = LV_IMAGE_HEADER_MAGIC;
    picture.header.cf = LV_COLOR_FORMAT_A8;
    picture.header.w = 1;
    picture.header.h = 1;
    picture.header.stride = 1;
    picture.data_size = sizeof(ONE_PIXEL);
    picture.data = ONE_PIXEL;
    return picture;
}

extern const lv_image_dsc_t img_watch_lap = one_pixel();
extern const lv_image_dsc_t img_watch_reset = one_pixel();
#endif
