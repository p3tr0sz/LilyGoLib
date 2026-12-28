/**
 * @file  board_of_test.h
 * @brief The board that the tests of screens run on, for what ui_kit/ gets from the firmware: its size, its keys, its pages
 *        for the rows of a card, and its fonts, with LVGL's own in place of those that the T-Watch Ultra has.
 */
#pragma once

#include "ui_kit/theme.h"      /* brings LVGL, which tests may not include themselves */

#include <initializer_list>
#include <string>

enum class Board { Ultra, UltraOnItsSide, S3, Pager };
constexpr std::initializer_list<Board> ALL_BOARDS = { Board::Ultra, Board::UltraOnItsSide, Board::S3, Board::Pager };

/* Once, by ScriptedScreen, before the first widget: the Ultra. */
void start_board_of_test();

/* What is made while it lives is on that board; then it is the Ultra again. */
class OnBoard {
public:
    explicit OnBoard(Board board);
    ~OnBoard();
    OnBoard(const OnBoard &) = delete;
    OnBoard &operator=(const OnBoard &) = delete;
};

/* The first base of a screen under test that is not for the Ultra. */
template <Board BOARD> class MadeFor {
    const OnBoard board_{ BOARD };
};

/* The setting of a board with a back key, which is on when an OnBoard begins. */
void set_backspace_back(bool goes_back);

/* Those of the keyboard, for typing. Where a board has none, as if it had: an app switches them all the same. */
bool are_keys_on();

/* The Ultra's page for typing is not in ui_kit/: here only what it was asked for last. */
struct FieldPage {
    lv_obj_t *row = nullptr;
    std::string title;
    lv_obj_t *field = nullptr;
};
const FieldPage &last_field_page();
