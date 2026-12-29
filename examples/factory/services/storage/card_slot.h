/**
 * @file  card_slot.h
 * @brief The slot of this board and what is in it: esp/ and sim/ implement it. UI thread only.
 */
#pragma once

#include "storage.h"

class CardSlot {
public:
    virtual bool can_see_card() const = 0;          /* false: no pin of this board says whether one is in */
    virtual bool has_card() = 0;                    /* asked only where it can see it */

    virtual bool is_mounted() = 0;                  /* also while somebody else has the bus, and it does not wait for it */
    virtual std::optional<bool> is_mounted_now() = 0;       /* nothing: somebody has the bus, so an unmount would wait */
    virtual CardKind kind() = 0;                    /* this and all below only of a mounted card */
    virtual uint64_t bytes() = 0;
    virtual std::optional<CardSpace> space() = 0;
    virtual std::optional<CardSpace> space_if_known() = 0;
    virtual std::optional<uint32_t> bus_speed_hz() = 0;
    virtual SpeedTestFile &speed_test_file() = 0;

    virtual uint32_t usual_speed_hz() const = 0;    /* 0: this board has no slot */
    virtual bool mount_at(uint32_t hz) = 0;         /* is_mounted() says how it went. An old mount goes first. false: not
                                                     * tried, as somebody has the bus */
    virtual bool unmount() = 0;                     /* also when nothing is mounted. false: somebody has the bus, and it stays */

protected:
    ~CardSlot() = default;
};

CardSlot &card_slot();
