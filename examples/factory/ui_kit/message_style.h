/**
 * @file  message_style.h
 * @brief What a message wants the person to do.
 */
#pragma once

enum class MessageStyle {
    Usual,              /* on the watch the last of several buttons is only a word, the others are pills */

    /* For a question after a wish that would lose something. On the watch the last button, which changes nothing, is a pill
     * above the others, and those are red words. On every board a press in the first moment counts for nothing
     * (hasty_press.h): it was meant for what was there before. */
    AdvisesAgainst,
};
