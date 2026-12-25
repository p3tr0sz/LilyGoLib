/**
 * @file  widget_life.h
 * @brief Where a widget is in its life, which LVGL does not tell.
 */
#pragma once

typedef struct _lv_obj_t lv_obj_t;

/* It or something around it is being deleted right now. LVGL calls back in between: it gives the focus to another
 * widget, which may be the next to go. */
bool ui_is_being_deleted(lv_obj_t *widget);
