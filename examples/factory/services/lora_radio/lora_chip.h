/**
 * @file  lora_chip.h
 * @brief The chip of the radio, one command at a time: esp/ and sim/ implement it.
 */
#pragma once

#include "lora_radio.h"

#include <optional>

/* What the chip has noticed since the last command. */
struct LoraSigns {
    bool packet_begins;         /* a header was understood; the rest is on its way */
    bool packet_ended;          /* also one that is damaged */
    bool channel_seen;          /* the look at the channel is over, */
    bool channel_busy;          /* and somebody was heard */
    bool sent;
};

class LoraChip {
public:
    virtual bool set(const LoraSettings &settings) = 0;         /* and does nothing else until told */
    virtual void put_back() = 0;                                /* the settings of the other users, and rest */
    virtual bool listen() = 0;
    virtual bool look_at_channel() = 0;
    virtual bool send(const uint8_t *bytes, size_t length) = 0;
    virtual std::optional<LoraSigns> signs() = 0;               /* nothing: it does not answer */
    virtual bool read(LoraPacket &packet) = 0;                  /* false: damaged */

protected:
    ~LoraChip() = default;
};

LoraChip &lora_chip();
