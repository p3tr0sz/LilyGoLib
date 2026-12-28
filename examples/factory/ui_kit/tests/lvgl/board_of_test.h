/**
 * @file  board_of_test.h
 * @brief The board that the tests of screens run on, for what ui_kit/ gets from the firmware: its size and its fonts, with
 *        LVGL's own in place of those that the T-Watch Ultra has.
 */
#pragma once

#include <initializer_list>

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
