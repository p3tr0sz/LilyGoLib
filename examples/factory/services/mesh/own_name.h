/**
 * @file  own_name.h
 * @brief When this watch says its name to everybody: once, every three hours, and when somebody asked for it. Not before it was put
 *        off for long enough.
 */
#pragma once

#include "radio_use.h"
#include "core/time/clock.h"

#include <cstdint>
#include <optional>

namespace mesh {

class OwnName {
public:
    static constexpr uint32_t SAID_EVERY_MS = 3 * 60 * 60 * 1000;
    static constexpr uint32_t NOT_AGAIN_MS = 10 * 60 * 1000;    /* also when the node is opened again, or somebody asks */
    static constexpr uint32_t PUT_OFF_MS = 5 * 1000;            /* a new one: the person may change the other one too. A lost one: at
                                                                 * first, then longer and longer */

    /* `use` outlives this, and has when it was said last. Whoever calls keeps it after changed() and done(). */
    OwnName(RadioUse &use, Clock now) : use_(use), now_(now) {}

    bool is_due() const;

    void changed();                     /* it has to be said again */
    void was_asked_for();               /* not answered when everybody has just heard it */
    void forget_who_asked() { is_owed_ = false; }

    void waits_as(uint32_t packet) { waiting_ = packet; }       /* until done() is told of that packet */
    void done(uint32_t packet, bool was_sent);                  /* any packet of this watch */

private:
    void put_off(uint32_t ms);

    RadioUse &use_;
    Clock now_;
    std::optional<uint32_t> put_off_at_ms_, waiting_;
    uint32_t put_off_ms_ = 0;
    bool is_owed_ = false;
};

}   // namespace mesh
