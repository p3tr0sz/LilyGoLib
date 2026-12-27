/**
 * @file  display.h
 * @brief Whether the display may go dark after its timeout, or somebody looks at it without touching it.
 */
#pragma once

/* The display stays lit for as long as one of these exists: a code that is being scanned, a test picture. Whoever makes one
 * needs not know of the others. A member of the screen that needs it, so it goes with the app however that ends.
 *
 *     ScreenStaysOn while_the_code_is_scanned_;
 *
 * It is about the timeout only: the display still goes dark when somebody switches it off. UI thread only. */
class ScreenStaysOn {
public:
    ScreenStaysOn();
    ~ScreenStaysOn();
    ScreenStaysOn(const ScreenStaysOn &) = delete;
    ScreenStaysOn &operator=(const ScreenStaysOn &) = delete;
};

/* For the shell: nobody holds a ScreenStaysOn. */
bool display_may_go_dark();
