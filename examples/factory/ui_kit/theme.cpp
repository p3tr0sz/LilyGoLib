#include "theme.h"

#include "screen_size.h"

/* Mint, until the shell has read which one was chosen. */
uint32_t ui_active_accent = 0x00D4AA;
uint32_t ui_active_accent_dim = 0x009977;
uint32_t ui_active_card_bg = 0x1A1A1A;
uint32_t ui_active_track = 0x333333;

void ui_set_accent(uint32_t accent, uint32_t accent_dim)
{
    ui_active_accent = accent;
    ui_active_accent_dim = accent_dim;
}

void ui_set_theme_colors(const ThemeColors &colors)
{
    ui_set_accent(colors.accent, colors.accent_dim);
    ui_active_card_bg = colors.card_bg;
    ui_active_track = colors.track;
}

/* On the watch at least 5.5 : 1 on every theme's card (0x888888 was 4.0 on Mono). */
lv_color_t ui_secondary_text_color()
{
    return lv_color_hex(ui_is_small_screen() ? 0x888888 : 0xA0A0A0);
}
