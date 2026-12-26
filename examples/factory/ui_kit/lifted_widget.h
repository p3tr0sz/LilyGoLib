/**
 * @file  lifted_widget.h
 * @brief A widget of a page that shows above everything for a while: the keyboard, or the card being typed into.
 *
 * LVGL has it on its top layer then. It still belongs to the parent it was lifted from, and is deleted with it.
 */
#pragma once

typedef struct _lv_obj_t lv_obj_t;

/* Does nothing when it is on the top layer already, or is being deleted with its parent. */
void ui_lift(lv_obj_t *widget);
bool ui_is_lifted(lv_obj_t *widget);
/* To its parent again, as the last child. false: it is not lifted. */
bool ui_put_back(lv_obj_t *widget);
