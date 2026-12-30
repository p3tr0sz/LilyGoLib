/**
 * @file  cards.h
 * @brief Cards and the rows in them, which most screens are made of. The same on every board: a watch and a
 *        board with an encoder only draw and operate them differently.
 */
#pragma once

#include <lvgl.h>
#include <stdint.h>

lv_obj_t *ui_create_card(lv_obj_t *parent, const char *title);

/* Each of these returns the row; ui_row_control() is its slider, switch, dropdown, button, value label or `widget`.
 * icon: an LV_SYMBOL_..., or nullptr. cb: gets no user data; a callback that needs some is added to the control
 * instead, and cb is nullptr.
 * `widget` moves into the row, and what it was made in is deleted, unless that is the card. */
lv_obj_t *ui_create_card_item(lv_obj_t *card, const char *icon, const char *title, lv_obj_t *widget);
/* Not of a row without a control: a signal row, a menu row, or one made with nullptr for `widget`. */
lv_obj_t *ui_row_control(lv_obj_t *row);
lv_obj_t *ui_create_card_slider(lv_obj_t *card, const char *icon, const char *title,
                                 int32_t min, int32_t max, int32_t val, lv_event_cb_t cb);
lv_obj_t *ui_create_card_switch(lv_obj_t *card, const char *icon, const char *title,
                                 bool checked, lv_event_cb_t cb);
lv_obj_t *ui_create_card_dropdown(lv_obj_t *card, const char *icon, const char *title,
                                   const char *options, uint8_t sel, lv_event_cb_t cb);
/* The same as ui_create_card_dropdown(). The control of either is the lv_dropdown that holds the choice and sends
 * LV_EVENT_VALUE_CHANGED; on the watch it is hidden, and a tap on the row opens a page with the choices. */
lv_obj_t *ui_create_card_picker(lv_obj_t *card, const char *icon, const char *title,
                                 const char *options, uint8_t sel, lv_event_cb_t cb);
lv_obj_t *ui_create_card_button(lv_obj_t *card, const char *icon, const char *title,
                                 const char *btn_text, lv_event_cb_t cb);
lv_obj_t *ui_create_card_info(lv_obj_t *card, const char *icon, const char *title,
                               const char *value);
/* A row without a control, for a found network or device or anything else with two lines. Its children: the icon in
 * `color` if there is one, a column with the name over a grey detail line, and the value ("-52 dBm") in `color`. A
 * tap anywhere on it runs cb with user_data. */
lv_obj_t *ui_create_card_signal_row(lv_obj_t *card, const char *icon, const char *title,
                                    const char *detail, const char *value, lv_color_t color,
                                    lv_event_cb_t cb, void *user_data);
/* Watch only. Not in a card: a tappable pill row, icon in an accent disc and the title. */
lv_obj_t *ui_create_menu_row(lv_obj_t *parent, const char *symbol, const char *title,
                             lv_event_cb_t cb, void *user_data);
/* The same for what acts at once instead of leading somewhere: the icon has no disc but a colour of its own. */
lv_obj_t *ui_create_action_row(lv_obj_t *parent, const char *symbol, lv_color_t color, const char *title);
/* Hides or shows a card row together with the divider under it. */
void ui_card_row_set_hidden(lv_obj_t *row, bool hidden);

/* A grid of equal cells that stays inside its parent's side margins: a row-wrapping
 * box at the parent's full content width with `gap` between cells. Size each child
 * with ui_grid_cell_size(), so `cols` of them fill a row exactly instead of a
 * hard-coded tile size running past the screen's edges. */
lv_obj_t *ui_create_grid(lv_obj_t *parent, int32_t gap);
/* Cell size for `cols` cells per row of `grid`, at most `max_cell` (0: no cap). */
int32_t ui_grid_cell_size(lv_obj_t *grid, uint8_t cols, int32_t max_cell = 0);
