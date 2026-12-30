/**
 * @file  new_text_notice.h
 * @brief Tells a person who does not look at the app that somebody has written: one message on the display at a time, and one for all
 *        that came meanwhile.
 */
#pragma once

#include "core/time/clock.h"
#include "new_texts.h"

#include <cstdint>

namespace mesh {

struct NoticeParts {
    bool (*is_there_room)();        /* no other message is on the display */
    bool (*show)(const char *title, const char *text);      /* and lights the display. false: not shown. Throws nothing */
    Clock now;
};

class NewTextNotice final : public NewTexts {
public:
    static constexpr uint32_t TRY_AGAIN_MS = 10 * 1000;

    explicit NewTextNotice(const NoticeParts &parts) : parts_(parts) {}

    /* Only notes it: this comes in the middle of other work, and while the watch sleeps. */
    void heard(const Message &message, const NodeNames &from) override;
    void seen() override { count_ = 0; }

    void poll();            /* shows it, when it can be seen */
    bool can_be_shown() const;

private:
    const NoticeParts parts_;
    uint32_t count_ = 0;                /* that nobody has been told of */
    char from_[sizeof(NodeNames::long_name)] = {};      /* of the last one */
    char text_[sizeof(Message::text)] = {};
    uint32_t failed_at_ms_ = 0;
    bool has_failed_ = false;
};

}   // namespace mesh
