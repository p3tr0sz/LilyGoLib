#include "text_size.h"

#include "fonts.h"
#include "screen_size.h"

static constexpr uint8_t AS_THE_SCREEN = 0, SMALL = 1;
static uint8_t s_chosen = AS_THE_SCREEN;

void ui_set_font_size_pref(uint8_t pref) { s_chosen = pref; }
uint8_t ui_get_font_size_pref(void) { return s_chosen; }

bool ui_is_text_small() { return s_chosen == AS_THE_SCREEN ? ui_is_small_screen() : s_chosen == SMALL; }

void ui_use_chosen_text_size(lv_obj_t *label)
{
    if (ui_is_text_small()) lv_obj_set_style_text_font(label, ui_caption_font(), 0);
}
