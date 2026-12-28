/**
 * @file  card_on_page.h
 * @brief A card as wide as on a page of the board, and what a person finds in its rows.
 */
#pragma once

#include "app_on_page.h"
#include "board_of_test.h"
#include "ui_kit/cards.h"

struct CardOnPage {
    explicit CardOnPage(Board board = Board::Ultra, const char *title = nullptr) : on(board)
    {
        lv_group_set_default(screen.group);
        page = lv_obj_create(lv_screen_active());
        lv_obj_remove_style_all(page);
        lv_obj_set_size(page, LV_PCT(100), LV_PCT(100));
        lv_obj_add_flag(page, LV_OBJ_FLAG_SCROLLABLE);
        card = ui_create_card(page, title);
    }
    ~CardOnPage()
    {
        lv_obj_delete(page);
        lv_group_set_default(nullptr);
        screen.run(500);
    }
    CardOnPage(const CardOnPage &) = delete;
    CardOnPage &operator=(const CardOnPage &) = delete;

    static lv_area_t place_of(lv_obj_t *widget)
    {
        lv_obj_update_layout(widget);
        lv_area_t area;
        lv_obj_get_coords(widget, &area);
        return area;
    }
    void press(lv_obj_t *widget)
    {
        const lv_area_t place = place_of(widget);
        screen.press(screen.finger, (place.x1 + place.x2) / 2, (place.y1 + place.y2) / 2);
    }
    void tap(lv_obj_t *widget)
    {
        press(widget);
        screen.lift(screen.finger);
    }

    ScriptedScreen &screen = ScriptedScreen::get();
    const OnBoard on;
    lv_obj_t *page, *card;
};

inline lv_color_t ink_on(lv_obj_t *label) { return lv_obj_get_style_text_color(label, LV_PART_MAIN); }
inline const lv_font_t *font_of(lv_obj_t *label) { return lv_obj_get_style_text_font(label, LV_PART_MAIN); }
