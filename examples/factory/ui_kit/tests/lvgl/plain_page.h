/**
 * @file  plain_page.h
 * @brief Stands in for the page of an app, for tests: built like the real one of ui_tools.cpp, without its looks.
 */
#pragma once

#include "ui_kit/page.h"

/* What the back swipe and the back key click, on the page made last. */
extern lv_obj_t *s_back_button;

/* false: an encoder is all there is to go back with, so the button shows. For the pages made from now on. */
extern bool s_has_touch;

/* A back swipe moves every page. */
extern bool s_pages_move;
