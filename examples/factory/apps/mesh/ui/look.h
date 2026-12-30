/**
 * @file  look.h
 * @brief The colours and signs of this app, the same on every board.
 */
#pragma once

#include "apps/mesh/application/shown_texts.h"

#include <lvgl.h>

namespace mesh {

lv_color_t color_of(Delivery delivery);
lv_color_t color_of(const Node &node);           /* how well it is heard, unless it is ignored */
const char *icon_of(const Message &message);

/* In the size of the rows, on as many lines as it needs. */
lv_obj_t *create_whole_text(lv_obj_t *card, const char *text);

lv_obj_t *create_switch(lv_obj_t *card, const char *icon, const char *title, bool is_on);

}   // namespace mesh
