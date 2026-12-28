#include "length_buttons.h"

#include "apps/timer/domain/length_text.h"
#include "ui_kit/cards.h"
#include "ui_kit/fonts.h"
#include "ui_kit/made.h"
#include "ui_kit/round_button.h"

namespace timer {

static constexpr int32_t LARGEST_BUTTON = 112;      /* smaller when three do not fit */
static constexpr int32_t BETWEEN_BUTTONS = 28;

lv_obj_t *add_length_grid(lv_obj_t *parent, int32_t space_above, int32_t space_between_rows)
{
    lv_obj_t *const grid = ui_made(ui_create_grid(parent, BETWEEN_BUTTONS));
    lv_obj_set_style_pad_top(grid, space_above, 0);
    lv_obj_set_style_pad_row(grid, space_between_rows, 0);
    return grid;
}

int32_t length_button_size(lv_obj_t *grid) { return ui_grid_cell_size(grid, 3, LARGEST_BUTTON); }

void add_length_button(lv_obj_t *grid, int32_t size, uint32_t seconds, lv_event_cb_t tapped, void *user_data)
{
    LengthText text;
    write_length(seconds, text);
    lv_obj_t *const button = ui_made(ui_create_round_button(grid, size, RoundButton::Quiet, tapped, user_data));
    lv_obj_set_user_data(button, reinterpret_cast<void *>(static_cast<uintptr_t>(seconds)));
    ui_made(ui_add_button_text(button, text, ui_button_font()));
}

uint32_t tapped_length_s(lv_event_t *event)
{
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(lv_obj_get_user_data(lv_event_get_current_target_obj(event))));
}

}   // namespace timer
