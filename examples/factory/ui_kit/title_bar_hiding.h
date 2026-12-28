/**
 * @file  title_bar_hiding.h
 * @brief The title bar goes when nobody has touched the page for a while, and gives the content its place. It is back with a
 *        touch at the top edge, a key, or a swipe up on a widget that keeps its gestures. A scroll only lets it stay longer.
 */
#pragma once

#include <lvgl.h>

/* `content` is that of a page with a title bar; nothing on another. Again: with the new time, from now on. */
void ui_app_page_enable_nav_auto_hide(lv_obj_t *content, uint32_t timeout_ms);
/* The bar is back and stays. */
void ui_app_page_disable_nav_auto_hide(lv_obj_t *content);
