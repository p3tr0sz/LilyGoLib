/**
 * @file      ui_icon_cache.cpp
 * @license   MIT
 *
 * Pre-scaled white app icons.
 *
 * App icons are 80 px RGB565A8 images that every launcher draws white at a
 * smaller size. Asking LVGL to scale them (lv_image_set_scale) runs the
 * software image transform on every redraw, which is the most expensive thing
 * on screen while a list or page of icons is scrolling. Instead the alpha plane
 * is box-filtered down to the final size once and kept as an A8 mask; drawing
 * it afterwards is a plain masked fill in the image recolor colour.
 */
#include "ui_define.h"
#include "psram_static.h"

#define UI_ICON_CACHE_MAX  128

typedef struct {
    const lv_image_dsc_t *src;
    uint32_t target;
    lv_image_dsc_t scaled;
} ui_icon_cache_entry_t;

static ui_icon_cache_entry_t *(&icon_cache)[UI_ICON_CACHE_MAX] =
    psram_array<ui_icon_cache_entry_t *, UI_ICON_CACHE_MAX>();
static uint32_t icon_cache_count = 0;

static uint8_t *downscale_alpha(const lv_image_dsc_t *img, uint32_t dw, uint32_t dh)
{
    uint8_t *dst = (uint8_t *)lv_malloc(dw * dh);
    if (dst == NULL) return NULL;

    uint32_t sw = img->header.w;
    uint32_t sh = img->header.h;
    /* RGB565A8 keeps its alpha plane after the colour plane; A8 is alpha only. */
    uint32_t alpha_stride;
    const uint8_t *alpha;
    if (img->header.cf == LV_COLOR_FORMAT_A8) {
        alpha_stride = img->header.stride ? img->header.stride : sw;
        alpha = img->data;
    } else {
        uint32_t color_stride = img->header.stride ? img->header.stride : sw * 2;
        alpha_stride = color_stride / 2;
        alpha = img->data + color_stride * sh;
    }

    for (uint32_t y = 0; y < dh; y++) {
        uint32_t sy0 = (y * sh) / dh;
        uint32_t sy1 = LV_MAX(((y + 1) * sh) / dh, sy0 + 1);
        for (uint32_t x = 0; x < dw; x++) {
            uint32_t sx0 = (x * sw) / dw;
            uint32_t sx1 = LV_MAX(((x + 1) * sw) / dw, sx0 + 1);
            uint32_t sum = 0;
            for (uint32_t sy = sy0; sy < sy1; sy++) {
                const uint8_t *row = alpha + sy * alpha_stride;
                for (uint32_t sx = sx0; sx < sx1; sx++) sum += row[sx];
            }
            dst[y * dw + x] = (uint8_t)(sum / ((sy1 - sy0) * (sx1 - sx0)));
        }
    }
    return dst;
}

const lv_image_dsc_t *ui_icon_scaled(const lv_image_dsc_t *img, uint32_t target)
{
    if (img == NULL || img->data == NULL || target == 0) return NULL;

    uint32_t sw = img->header.w;
    uint32_t sh = img->header.h;
    uint32_t longest = LV_MAX(sw, sh);
    /* Only a downscale of the two icon formats is handled here; anything else
     * is left for the caller to scale at draw time. */
    bool a8 = img->header.cf == LV_COLOR_FORMAT_A8;
    if ((!a8 && img->header.cf != LV_COLOR_FORMAT_RGB565A8) || longest <= target) return NULL;
    if (img->data_size < (a8 ? sw : sw * 3) * sh) return NULL;

    for (uint32_t i = 0; i < icon_cache_count; i++) {
        if (icon_cache[i]->src == img && icon_cache[i]->target == target) {
            return &icon_cache[i]->scaled;
        }
    }
    if (icon_cache_count >= UI_ICON_CACHE_MAX) return NULL;

    uint32_t dw = (sw * target) / longest;
    uint32_t dh = (sh * target) / longest;
    if (dw == 0 || dh == 0) return NULL;

    ui_icon_cache_entry_t *entry = (ui_icon_cache_entry_t *)lv_malloc(sizeof(ui_icon_cache_entry_t));
    if (entry == NULL) return NULL;
    uint8_t *pixels = downscale_alpha(img, dw, dh);
    if (pixels == NULL) {
        lv_free(entry);
        return NULL;
    }

    lv_memzero(entry, sizeof(*entry));
    entry->src = img;
    entry->target = target;
    entry->scaled.header.magic = LV_IMAGE_HEADER_MAGIC;
    entry->scaled.header.cf = LV_COLOR_FORMAT_A8;
    entry->scaled.header.w = dw;
    entry->scaled.header.h = dh;
    entry->scaled.header.stride = dw;
    entry->scaled.data_size = dw * dh;
    entry->scaled.data = pixels;
    icon_cache[icon_cache_count++] = entry;
    return &entry->scaled;
}
