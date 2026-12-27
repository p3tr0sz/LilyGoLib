/**
 * @file  display.h
 * @brief How dim the display may be, and whether it may go dark after its timeout, or somebody looks at it without touching
 *        it.
 */
#pragma once

#include <cstdint>

/* Of 255, on a watch whose display goes dark while it is used. Level 0 is off: a touch lights the display then and presses
 * nothing, which it could not know of a lit picture that nobody can see. How dim it can still be read is to be seen on the
 * watch. */
constexpr uint8_t DIMMEST_LIT_LEVEL = 10;

/* The clock that "Always on" shows for hours. Only a touch that leaves it acts there. */
constexpr uint8_t DIM_CLOCK_LEVEL = 1;

/* The display stays lit for as long as one of these exists: a code that is being scanned, a test picture. Whoever makes one
 * needs not know of the others. A member of the screen that needs it, so it goes with the app however that ends.
 *
 *     ScreenStaysOn while_the_code_is_scanned_;
 *
 * It is about the timeout only, which starts when the last of them is gone: the display still goes dark when somebody
 * switches it off. UI thread only. */
class ScreenStaysOn {
public:
    ScreenStaysOn();
    ~ScreenStaysOn();
    ScreenStaysOn(const ScreenStaysOn &) = delete;
    ScreenStaysOn &operator=(const ScreenStaysOn &) = delete;
};

/* For the shell: nobody holds a ScreenStaysOn. */
bool display_may_go_dark();
