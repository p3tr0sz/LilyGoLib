/* What the app descriptions use of LVGL, so the real app list builds on the computer. */
#pragma once

typedef struct _lv_obj_t lv_obj_t;
typedef struct {
    const char *name;
} lv_image_dsc_t;

#define LV_IMG_DECLARE(name) static const lv_image_dsc_t name = { #name }
