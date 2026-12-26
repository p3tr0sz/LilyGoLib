/**
 * @file  plain_widgets.h
 * @brief Stands in for the shared widgets, the sub-pages and the keys of the board, for the tests of screens.
 *
 * The widgets are in the same places as the real ones, but without their looks: a row holds its title and, last, its
 * control, which tells the callback of the row what is done with it. A sub-page is there at once, and gone at once.
 */
#pragma once

bool are_keys_on();
void enable_keys();     /* as if a field had been edited */
