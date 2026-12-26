/**
 * @file  widget_life.h
 * @brief Where a widget is in its life: still there, on its way out, or gone.
 */
#pragma once

typedef struct _lv_obj_t lv_obj_t;

/* For a pointer that may be to a deleted widget, or nullptr: it is only compared with the widgets there are, on every
 * screen and layer, and never read. LVGL's lv_obj_is_valid() reads it with LVGL 9.6, so check_architecture.py refuses
 * that. It cannot tell whether a new widget has the address of the old one by now: where that may happen, clear the
 * pointer when the widget is deleted. It takes longer the more widgets there are. */
bool ui_exists(const lv_obj_t *widget);

/* It or something around it is being deleted right now. LVGL calls back in between: it gives the focus to another
 * widget, which may be the next to go. */
bool ui_is_being_deleted(lv_obj_t *widget);
